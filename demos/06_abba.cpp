#include <barrier>
#include <functional>
#include <iostream>
#include <mutex>
#include <syncstream>
#include <thread>

std::mutex a, b;
std::barrier<> both_locked(2);

void work(char name, std::mutex& first, std::mutex& second,
          char held, char next) {
    std::lock_guard lock(first);
    // 两个线程都持有第一把锁以后，才报告并申请第二把。
    both_locked.arrive_and_wait();
    std::osyncstream(std::cout) << name << " holds " << held
                              << ", waits for " << next << std::endl;
    std::lock_guard wait(second);
}

int main() {
    std::jthread first(work, 'A', std::ref(a), std::ref(b), 'a', 'b');
    std::jthread second(work, 'B', std::ref(b), std::ref(a), 'b', 'a');
}
