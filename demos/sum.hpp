#pragma once

#include <cmath>
#include <thread>

inline double sum(int lo, int hi) {
    double total = 0;
    for (int i = lo; i < hi; ++i)
        total += std::sqrt(static_cast<double>(i));
    return total;
}

inline double sum_two(int lo, int hi) {
    const int mid = lo + (hi - lo) / 2;
    double left = 0;
    std::jthread worker([&] { left = sum(lo, mid); });
    const double right = sum(mid, hi);
    worker.join();
    return left + right;
}
