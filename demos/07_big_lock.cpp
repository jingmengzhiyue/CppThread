#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

std::mutex both_mutex;
int a = 0, b = 0;

void work(int& first, int& second) {
    std::lock_guard lock(both_mutex);
    ++first;
    ++second;
}

int main() {
    std::jthread first(work, std::ref(a), std::ref(b));
    std::jthread second(work, std::ref(b), std::ref(a));
    first.join();
    second.join();
    std::cout << "a=" << a << ", b=" << b << '\n';
    return a == 2 && b == 2 ? 0 : 1;
}
