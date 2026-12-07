#include <iostream>
#include <thread>

int counter = 0;

void add() {
    for (int i = 0; i < 100'000; ++i)
        counter++; // 故意演示数据竞争。程序行为未定义。
}

int main() {
    std::jthread first(add);
    std::jthread second(add);
    first.join();
    second.join();
    std::cout << counter << '\n';
}
