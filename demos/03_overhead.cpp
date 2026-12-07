#include <chrono>
#include <iomanip>
#include <iostream>
#include "sum.hpp"

int main() {
    using Clock = std::chrono::steady_clock;
    using Us = std::chrono::duration<double, std::micro>;
    constexpr int n = 8;
    constexpr int runs = 10'000;
    double one = 0, two = 0;

    // 每轮使用不同输入，最后校验两轮批量累加的结果。
    auto start = Clock::now();
    for (int lo = 1; lo <= runs; ++lo)
        one += sum(lo, lo + n);
    const double one_us = Us(Clock::now() - start).count() / runs;

    start = Clock::now();
    for (int lo = 1; lo <= runs; ++lo)
        two += sum_two(lo, lo + n);
    const double two_us = Us(Clock::now() - start).count() / runs;

    start = Clock::now();
    for (int i = 0; i < runs; ++i) {
        std::jthread worker([] {});
        worker.join();
    }
    const double empty_us = Us(Clock::now() - start).count() / runs;

    if (std::abs(one - two) > 1e-10 * std::abs(one)) {
        std::cerr << "Batch sums differ\n";
        return 1;
    }
    std::cout << "Terms per call: " << n << " | runs: " << runs << '\n'
              << "Batch sums agree (rel. tol. 1e-10)\n"
              << std::fixed << std::setprecision(3)
              << "1 thread:     " << one_us << " us/call\n"
              << "2 threads:    " << two_us << " us/call\n"
              << "Empty + join: " << empty_us << " us/call\n";
}
