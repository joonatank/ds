#include <thread>
#include <cstdlib>
#include <vector>
#include "macros.hpp"

// Toggle if we should have a race condition
#define SHOULD_FAIL

const int N_STEPS = 100*1000;
const int N_WRITERS = 10;

COMPILE_TIME_ASSERT(N_WRITERS >= 2, "Error: Only multiple writers cause race conditions");
COMPILE_TIME_ASSERT(N_STEPS >= 1000, "Error: Too few steps, false positive likely");

#ifdef SHOULD_FAIL
int g_counter = 0;
#else
#include <atomic>
std::atomic<int> g_counter = 0;
#endif

// potentially introduce a race
void increment() {
  g_counter++;
}

// wrap global into a function so atomic gets type casted
int read() {
  return g_counter;
}

void worker(size_t max_steps) {
  for (size_t i = 0; i < max_steps; ++i) {
    increment();
  }
}

int main() {
  auto writers = std::vector<std::thread>(N_WRITERS);
  for (size_t i = 0; i < N_WRITERS; ++i) {
    writers[i] = std::thread(worker, N_STEPS);
  }

  for (auto &t: writers) {
    t.join();
  }
  const int total = N_WRITERS * N_STEPS;
  const int final_value = read();
  ASSERT(final_value == total, "Final is not expected total {} != {} based on {} * {}", final_value, total, N_WRITERS, N_STEPS);
}
