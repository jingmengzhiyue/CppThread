#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <random>
#include <string_view>
#include <thread>

constexpr int min_points = 16'000'000;
constexpr int max_points = 64'000'000;

int hits(int seed, int n) {
  std::mt19937 rng(seed);
  constexpr double unit = 1.0 / 4'294'967'296.0;
  int count = 0;
  for (int i = 0; i < n; ++i) {
    const double x = rng() * unit;
    const double y = rng() * unit;
    if (x * x + y * y <= 1)
      ++count;
  }
  return count;
}

void run(int threads, std::string_view mode, int batch_size, double tol,
         bool live) {
  using Clock = std::chrono::steady_clock;
  using Ms = std::chrono::duration<double, std::milli>;
  int points = 0, total = 0, streak = 0;
  double ms = 0;

  for (int seed = 0; points < max_points; seed += 4) {
    const int n = std::min(2 * batch_size, max_points - points);
    // 现场逐点展示的停顿不属于采样耗时。
    if (live)
      std::this_thread::sleep_for(std::chrono::milliseconds(650));
    const auto start = Clock::now();
    std::array<int, 4> counts{};
    // 固定四份样本和种子，各模式只改变同一份工作由谁负责。
    const auto work = [&](int lane) {
      for (int part = lane * 4 / threads; part < (lane + 1) * 4 / threads;
           ++part)
        counts[part] = hits(seed + part, n / 4 + (part < n % 4));
    };
    std::array<std::jthread, 3> workers;
    for (int lane = 1; lane < threads; ++lane)
      workers[lane - 1] = std::jthread(work, lane);
    work(0);
    for (int lane = 1; lane < threads; ++lane)
      workers[lane - 1].join();

    total += counts[0] + counts[1] + counts[2] + counts[3];
    points += n;
    const double pi = 4.0 * total / points;
    ms += Ms(Clock::now() - start).count();

    const bool inside =
        points >= min_points && std::abs(pi - std::numbers::pi) <= tol;
    streak = inside ? streak + 1 : 0;
    const char *status = streak == 3            ? "reached"
                         : points == max_points ? "limit"
                                                : "running";
    std::cout << mode << ',' << points << ',' << pi << ',' << ms << ','
              << status << ',' << tol << '\n';
    if (live)
      std::cout << std::flush;
    if (streak == 3)
      break;
  }
}

int main(int argc, char **argv) {
  int batch_size = 1'000'000;
  double tol = 0.001;
  bool live = false;
  const auto usage = [] {
    std::cerr << "Usage: 10_pi [--live] [--tol positive-error] [--batch "
                 "points-per-batch (1..32000000)]\n";
    return 1;
  };

  for (int i = 1; i < argc;) {
    const std::string_view option = argv[i++];
    if (option == "--live") {
      live = true;
      continue;
    }
    if (i == argc)
      return usage();
    const std::string_view value = argv[i++];
    const char *end = value.data() + value.size();
    if (option == "--tol") {
      const auto [ptr, ec] = std::from_chars(value.data(), end, tol);
      if (ec != std::errc{} || ptr != end || !std::isfinite(tol) || tol <= 0)
        return usage();
    } else if (option == "--batch") {
      const auto [ptr, ec] = std::from_chars(value.data(), end, batch_size);
      if (ec != std::errc{} || ptr != end || batch_size < 1 ||
          batch_size > max_points / 2)
        return usage();
    } else {
      return usage();
    }
  }

  std::cout << std::setprecision(17) << "mode,points,pi,ms,status,tol\n";
  run(1, "one", batch_size, tol, live);
  run(2, "two", batch_size, tol, live);
  run(4, "four", batch_size, tol, live);
}
