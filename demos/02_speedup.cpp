#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <thread>

double sum(int lo, int hi) {
    double total = 0;
    for (int i = lo; i < hi; ++i)
        total += std::sqrt(static_cast<double>(i));
    return total;
}

double sum_two(int lo, int hi) {
    const int mid = lo + (hi - lo) / 2;
    double left = 0;
    std::jthread worker([&] { left = sum(lo, mid); });
    const double right = sum(mid, hi);
    worker.join();
    return left + right;
}

int main() {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    constexpr int n = 100'000'000;
    constexpr int runs = 7;
    std::array<double, runs> one_ms{}, two_ms{};
    double one = 0, two = 0;

    for (int i = 0; i < runs; ++i) {
        // 略微改变区间起点，以免复用前一轮的计算结果。
        auto start = Clock::now();
        one = sum(1 + i, 1 + i + n);
        one_ms[i] = Ms(Clock::now() - start).count();

        start = Clock::now();
        two = sum_two(1 + i, 1 + i + n);
        two_ms[i] = Ms(Clock::now() - start).count();

        if (std::abs(one - two) > 1e-10 * std::abs(one)) {
            std::cerr << "Sums differ in run " << i + 1 << '\n';
            return 1;
        }
    }

    std::sort(one_ms.begin(), one_ms.end());
    std::sort(two_ms.begin(), two_ms.end());
    const double one_mid = one_ms[runs / 2], two_mid = two_ms[runs / 2];
    std::cout << "Terms per mode: " << n << '\n'
              << "Sums agree (rel. tol. 1e-10)\n"
              << std::fixed << std::setprecision(2)
              << "1 thread:  " << one_mid << " ms\n"
              << "2 threads: " << two_mid << " ms\n"
              << "Speedup:   " << one_mid / two_mid << "x\n";
}
