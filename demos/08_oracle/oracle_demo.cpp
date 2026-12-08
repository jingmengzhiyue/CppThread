#include "oracle_demo.h"

#include "AutoSQL.h"

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace {

struct Demo {
    std::mutex mutex;
    std::condition_variable ready;
    bool cancelled = false;
    int readers = 0;
    int firstLocks = 0;
    std::vector<long long> positions[2];
    std::string sessions[2];

    void error(char name, const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex);
        std::cerr << name << ": " << message.substr(0, message.find_last_not_of("\r\n") + 1) << '\n';
    }

    void cancel() {
        std::lock_guard<std::mutex> lock(mutex);
        cancelled = true;
        ready.notify_all();
    }

    bool waitForBoth(int& arrivals) {
        std::unique_lock<std::mutex> lock(mutex);
        ++arrivals;
        ready.notify_all();
        ready.wait(lock, [&] { return cancelled || arrivals == 2; });
        return !cancelled;
    }
};

struct ComApartment {
    ComApartment() {
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(hr)) _com_issue_error(hr);
    }
    ~ComApartment() { CoUninitialize(); }
};

void ExecSQL(Database& db, _RecordsetPtr& rs, const char* sql) {
    if (ExecSQL(db, rs, false, "%s", sql) != ErrorCode::SUCCESS) {
        throw std::runtime_error(std::string("AutoSQL failed: ") + sql);
    }
}

long ExecSQL(const _ConnectionPtr& conn, const char* sql) {
    _variant_t affected;
    conn->Execute(sql, &affected, adCmdText | adExecuteNoRecords);
    return affected.vt == VT_EMPTY || affected.vt == VT_NULL ? -1 : static_cast<long>(affected);
}

std::string errorText(const _com_error& error) {
    const _bstr_t description = error.Description();
    const char* text = description;
    return text && *text ? text : "ADO error " + std::to_string(error.Error());
}

} // namespace

struct Db::State {
    Demo& demo;
    Database& db;
    int index;
    bool probe;
    _ConnectionPtr conn;
    FormatString fmt;
    size_t updated = 0;
    bool reverse = false;
};

const std::vector<long long>& Db::Select(const char* sql) {
    auto& positions = s.demo.positions[s.index];
    {
        _RecordsetPtr rs;
        ExecSQL(s.db, rs, sql);
        if (!rs) throw std::runtime_error("The ordered SELECT returned no recordset.");
        while (!rs->adoEOF) {
            // Every NUMBER(10) integer fits exactly in a double and a long long.
            double value = 0;
            if (SafeVal(rs, "YPOS", value) != ErrorCode::SUCCESS ||
                !std::isfinite(value) || std::abs(value) > 9999999999.0 || std::trunc(value) != value) {
                throw std::runtime_error("Expected an integer YPOS in NUMBER(10) range.");
            }
            positions.push_back(static_cast<long long>(value));
            rs->MoveNext();
        }
        rs->Close();
    }

    if (!s.demo.waitForBoth(s.demo.readers)) throw std::runtime_error("The other session could not read its positions.");
    const auto& a = s.demo.positions[0];
    const auto& b = s.demo.positions[1];
    s.reverse = a != b;
    if (s.demo.sessions[0] == s.demo.sessions[1] || a.size() != b.size() ||
        (s.reverse && !std::equal(a.begin(), a.end(), b.rbegin()))) {
        throw std::runtime_error("Expected two sessions reading the same positions in matching or opposite order.");
    }
    if (!s.probe && positions.size() < 2) throw std::runtime_error("The demo requires at least two distinct YPOS values.");

    // The recordset is closed. All updates now use this one transaction connection.
    const _ConnectionPtr conn(s.db.CreateCommand()->GetActiveConnection());
    conn->BeginTrans();
    s.conn = conn;
    return positions;
}

void Db::Update(const char* sql, long long ypos) {
    if (s.probe) return;
    if (ExecSQL(s.conn, s.fmt(sql, ypos)) == 0) {
        throw std::runtime_error("No rows found at YPOS=" + std::to_string(ypos));
    }
    // With the same order, the other session may be waiting at this position.
    if (++s.updated == 1 && s.reverse && !s.demo.waitForBoth(s.demo.firstLocks)) {
        throw std::runtime_error("The other session could not lock its first YPOS.");
    }
}

namespace {

bool run(Demo& demo, int index, const char* udl, Task task, bool probe) {
    const char name = index == 0 ? 'A' : 'B';
    try {
        ComApartment com;
        Database db;
        db.Connect(udl);
        if (!db.IsValid()) throw std::runtime_error("ADO connection failed. Check the UDL and x86 Oracle client.");
        {
            _RecordsetPtr rs;
            ExecSQL(db, rs, "SELECT SYS_CONTEXT('USERENV', 'INSTANCE') || ':' || "
                            "SYS_CONTEXT('USERENV', 'SID') AS SESSION_ID FROM DUAL");
            if (!rs || rs->adoEOF || SafeVal(rs, "SESSION_ID", demo.sessions[index]) != ErrorCode::SUCCESS) {
                throw std::runtime_error("Could not read Oracle instance and session ID.");
            }
            rs->Close();
        }

        Db::State s{demo, db, index, probe};
        Db dba(s);
        std::string failure;
        try {
            task(dba);
            if (probe) ExecSQL(s.conn, "BEGIN NULL; END;");
        } catch (const _com_error& error) {
            failure = errorText(error);
        } catch (const std::exception& error) {
            failure = error.what();
        }
        if (!failure.empty()) {
            demo.cancel();
            demo.error(name, failure);
        }
        if (s.conn) {
            // Release the locks acquired by earlier successful UPDATE statements.
            s.conn->RollbackTrans();
        }
        return failure.empty();
    } catch (const _com_error& error) {
        demo.error(name, errorText(error));
    } catch (const std::exception& error) {
        demo.error(name, error.what());
    }
    demo.cancel();
    return false;
}

} // namespace

int Run(int argc, char** argv, Task aTask, Task bTask) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (argc != 4 || (mode != "probe" && mode != "run")) {
        std::cout << "Usage: 08_oracle.exe <probe|run> <session-a.udl> <session-b.udl>\n";
        return mode == "--help" ? 0 : 2;
    }
    Demo demo;
    bool a = false;
    const bool probe = mode == "probe";
    std::thread worker([&] { a = run(demo, 0, argv[2], aTask, probe); });
    // This entry thread runs session B, so exactly two threads use ADO.
    const bool b = run(demo, 1, argv[3], bTask, probe);
    worker.join();

    if (!a || !b) return 1;
    if (probe) {
        std::cout << "Connected. YPOS: " << demo.positions[0].size() << '\n';
    } else {
        std::cout << "Done.\n";
    }
    return 0;
}
