#include <chrono>
#include <iostream>
#include <random>
#include <syncstream>
#include <thread>

void print(int n) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution delay(1, 40);
    // std::this_thread::sleep_for(std::chrono::milliseconds(delay(rng)));
    std::osyncstream(std::cout) << n << '\n';
}

int main() {
    std::jthread a(print, 1), b(print, 2);
    std::jthread c(print, 3), d(print, 4);
    // jthread 离开作用域时会等待工作线程结束。
}
