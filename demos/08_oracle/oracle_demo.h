#pragma once

#include <vector>

class Db {
public:
    struct State;
    explicit Db(State& s) : s(s) {}

    // Reads all YPOS values and closes the recordset before returning.
    const std::vector<long long>& Select(const char* sql);
    void Update(const char* sql, long long ypos);

private:
    State& s;
};

// Opens two independent connections using the UDL paths from the command line.
using Task = void (*)(Db&);
int Run(int argc, char** argv, Task a, Task b);
