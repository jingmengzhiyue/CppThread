#include <cuda_runtime.h>

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "matrix.hpp"

__global__ void multiply_gpu(const int* a, const int* b, int* c, int n) {
    const int col = blockIdx.x * blockDim.x + threadIdx.x;
    const int row = blockIdx.y * blockDim.y + threadIdx.y;
    if (row >= n || col >= n) return;

    int sum = 0;
    for (int k = 0; k < n; ++k)
        sum += a[row * n + k] * b[k * n + col];
    c[row * n + col] = sum;
}

void check(cudaError_t status, const char* operation) {
    if (status != cudaSuccess) {
        std::cerr << operation << ": " << cudaGetErrorString(status) << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void copy_to_device(int* device, const Matrix& host) {
    const auto bytes = host.size() * sizeof(int);
    check(cudaMemcpy(device, host.data(), bytes, cudaMemcpyHostToDevice),
          "copy input to device");
}

void launch_multiply(const int* a, const int* b, int* c) {
    const dim3 block(16, 16);
    const dim3 grid((side + block.x - 1) / block.x,
                    (side + block.y - 1) / block.y);
    multiply_gpu<<<grid, block>>>(a, b, c, side);
    check(cudaGetLastError(), "launch matrix kernel");
}

int main() {
    const auto a = make_matrix(1);
    const auto b = make_matrix(7);
    Matrix serial(side * side), parallel(side * side), gpu(side * side);

    const auto single_start = std::chrono::steady_clock::now();
    multiply_rows(a, b, serial, 0, side);
    const double single_ms = elapsed_ms(single_start);

    const auto two_start = std::chrono::steady_clock::now();
    multiply_two_threads(a, b, parallel);
    const double two_ms = elapsed_ms(two_start);

    const auto bytes = a.size() * sizeof(int);
    int *device_a, *device_b, *device_c;
    check(cudaMalloc(&device_a, bytes), "allocate A");
    check(cudaMalloc(&device_b, bytes), "allocate B");
    check(cudaMalloc(&device_c, bytes), "allocate C");

    // 提前初始化数据和启动一次核函数，避免把首次启动开销混入计时。
    copy_to_device(device_a, a);
    copy_to_device(device_b, b);
    launch_multiply(device_a, device_b, device_c);
    check(cudaDeviceSynchronize(), "warm up");

    cudaEvent_t start, stop;
    check(cudaEventCreate(&start), "create start event");
    check(cudaEventCreate(&stop), "create stop event");
    check(cudaEventRecord(start), "record start");
    launch_multiply(device_a, device_b, device_c);
    check(cudaEventRecord(stop), "record stop");
    check(cudaEventSynchronize(stop), "wait for stop event");
    float kernel_ms = 0;
    check(cudaEventElapsedTime(&kernel_ms, start, stop), "measure kernel");

    const auto transfer_start = std::chrono::steady_clock::now();
    copy_to_device(device_a, a);
    copy_to_device(device_b, b);
    launch_multiply(device_a, device_b, device_c);
    check(cudaMemcpy(gpu.data(), device_c, bytes, cudaMemcpyDeviceToHost),
          "copy result");
    const double transfer_ms = elapsed_ms(transfer_start);

    check(cudaEventDestroy(start), "destroy start event");
    check(cudaEventDestroy(stop), "destroy stop event");
    check(cudaFree(device_a), "free A");
    check(cudaFree(device_b), "free B");
    check(cudaFree(device_c), "free C");

    if (serial != parallel || serial != gpu) {
        std::cerr << "CPU and GPU results differ\n";
        return 1;
    }
    std::cout << std::fixed << std::setprecision(2)
              << "CPU 1 thread:        " << single_ms << " ms\n"
              << "CPU 2 threads:       " << two_ms << " ms\n"
              << "GPU kernel:          " << kernel_ms << " ms\n"
              << "GPU with transfers:  " << transfer_ms << " ms\n"
              << "Speedup incl. copies: " << single_ms / transfer_ms << "x\n";
}
