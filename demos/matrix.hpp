#pragma once

#include <chrono>
#include <functional>
#include <vector>
#include <thread>

inline constexpr int side = 768;
using Matrix = std::vector<int>;

inline Matrix make_matrix(int seed) {
    Matrix matrix(side * side);
    for (int i = 0; i < side * side; ++i)
        matrix[i] = (i + i / side + seed) % 13;
    return matrix;
}

// 每个调用只写输出矩阵中属于自己的行。
inline void multiply_rows(const Matrix& a, const Matrix& b, Matrix& c,
                          int first, int last) {
    for (int row = first; row < last; ++row) {
        for (int col = 0; col < side; ++col) {
            int sum = 0;
            for (int k = 0; k < side; ++k)
                sum += a[row * side + k] * b[k * side + col];
            c[row * side + col] = sum;
        }
    }
}

inline void multiply_two_threads(const Matrix& a, const Matrix& b, Matrix& c) {
    // jthread 默认复制参数。用引用让两个线程操作同一组矩阵。
    std::jthread upper(multiply_rows, std::cref(a), std::cref(b),
                       std::ref(c), 0, side / 2);
    multiply_rows(a, b, c, side / 2, side);
    upper.join();
}

inline double elapsed_ms(std::chrono::steady_clock::time_point start) {
    const auto elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration<double, std::milli>(elapsed).count();
}
