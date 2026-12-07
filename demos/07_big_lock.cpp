#include <iostream>
#include <mutex>
#include <thread>

std::mutex both_mutex;
int a = 0, b = 0;

void work(bool a_first) {
    std::lock_guard lock(both_mutex);
    if (a_first) {
        ++a;
        ++b;
    } else {
        ++b;
        ++a;
    }
}

int main() {
    std::jthread first(work, true);
    std::jthread second(work, false);
    first.join();
    second.join();
    std::cout << "A=" << a << ", B=" << b << '\n';
    return a == 2 && b == 2 ? 0 : 1;
}
