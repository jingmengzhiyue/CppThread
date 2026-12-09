#include <barrier>
#include <functional>
#include <iostream>
#include <mutex>
#include <syncstream>
#include <thread>

std::mutex a_mutex, b_mutex;
std::barrier<> both_locked(2);
int a = 0, b = 0;

void work(char name, int& first, int& second,
          std::mutex& first_mutex, std::mutex& second_mutex) {
    std::lock_guard first_lock(first_mutex);
    // 两个线程都持有第一把锁以后，才报告并申请第二把。
    both_locked.arrive_and_wait();
    std::osyncstream(std::cout) << name << " holds "
                              << (name == 'A' ? "a, waits for b" : "b, waits for a")
                              << std::endl;
    std::lock_guard second_lock(second_mutex);
    ++first;
    ++second;
}

int main() {
    std::jthread first(work, 'A', std::ref(a), std::ref(b),
                       std::ref(a_mutex), std::ref(b_mutex));
    std::jthread second(work, 'B', std::ref(b), std::ref(a),
                        std::ref(b_mutex), std::ref(a_mutex));
    first.join();
    second.join();
    std::cout << "a=" << a << ", b=" << b << '\n';
    return a == 2 && b == 2 ? 0 : 1;
}
