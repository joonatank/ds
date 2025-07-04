#include <iostream>
#include <atomic>
#include <thread>
#include <optional>
#include <vector>
#include "stack.hpp"
#include "hazard_ptr.hpp"

const int N_THREADS = 4;
const int ITEMS_PER_THREAD = 10000;

int main() {
  LockFreeStack<int> stack;

  std::vector<std::thread> threads;

  // Push items
  for (int i = 0; i < N_THREADS; ++i) {
    threads.emplace_back([&stack, i]() {
      for (int j = 0; j < ITEMS_PER_THREAD; ++j) {
        stack.push(i * ITEMS_PER_THREAD + j);
      }
    });
  }

  for (auto& t : threads) {
      t.join();
  }
  threads.clear();

  std::cout << "Total items pushed: " << N_THREADS * ITEMS_PER_THREAD << std::endl;

  // Pop items
  std::atomic<int> pop_count(0);
  for (int i = 0; i < N_THREADS; ++i) {
    threads.emplace_back([&stack, &pop_count]() {
      for (int j = 0; j < ITEMS_PER_THREAD; ++j) {
        std::optional<int> val = stack.pop();
        if (val) {
          pop_count.fetch_add(1);
        }
      }
    });
  }

  for (auto& t : threads) {
      t.join();
  }

  std::cout << "Total items popped: " << pop_count.load() << std::endl;

  // Force a final scan to clean up any remaining retired nodes
  LockFreeStack<int>::HazardPointerMgr::instance().force_scan();

  // The stack destructor will also attempt to clean up any remaining nodes
  // and force a final scan.
  return 0;
}
