#include <iostream>
#include <syncstream>
#include <thread>

void print(int n) {
    std::osyncstream(std::cout) << n << '\n';
}

int main() {
    std::jthread a(print, 1);
    std::jthread b(print, 2);
    std::jthread c(print, 3);
    std::jthread d(print, 4);
}
