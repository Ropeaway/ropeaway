// GPL-3.0. CI probe (temporary): Azahar's thread pools stop their std::jthreads waiting on a condition_variable_any with
// a stop_token; does that pattern survive on this toolchain?
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>
int main() {
  std::mutex m;
  std::condition_variable_any cv;
  {
    std::vector<std::jthread> threads;
    for (int i = 0; i < 4; i++)
      threads.emplace_back([&](std::stop_token st) {
        std::unique_lock lock{m};
        cv.wait(lock, st, [] { return false; });
      });
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  std::puts("jthread probe: ok");
  return 0;
}
