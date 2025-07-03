#pragma once

#include <chrono>
#include <thread>
#include <immintrin.h>

/// @class SpinLock
/// @description spin lock for a short while and backoff
/// Designed for lock free (but not wait free) structures
/// Primarily avoids starvation / livelocks
///
/// Other benefits
/// 1. Avoids high resource usage for constant spinning
/// but resource usage should only be a concern if the writing thread
/// is not producing enough data to fill the buffer.
/// 2. Running on a single core (is never a designed use case but can happen in test cases)
class SpinLock {
  SpinLock(SpinLock &) = delete;
  SpinLock& operator=(SpinLock const &) = delete;

  // maximum spin time before sleeping
  const std::chrono::microseconds MAX_SPIN_TIME = std::chrono::microseconds(50u);
  const std::chrono::microseconds MAX_YIELD_TIME = std::chrono::microseconds(500u);
public:
  template<typename F>
  SpinLock(F *func): m_elapsed(0) {
    lock(func);
  }
  ~SpinLock() {
    unlock();
  }
private:
  template<typename F>
  void lock(F *func) {
    m_elapsed = std::chrono::nanoseconds(0);
    auto start = std::chrono::steady_clock::now();
    while ((*func)()) {
      if (m_elapsed > MAX_YIELD_TIME) {
        // sleep time > 0 otherwise this might livelock
        // 1ms is the minimum reliable wait time for Linux
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
      }
      if (m_elapsed > MAX_SPIN_TIME) {
        std::this_thread::yield();
      }
      // TODO add a exponential backoff with nops
      _mm_pause();
      auto end = std::chrono::steady_clock::now();
      m_elapsed = end - start;
    }
  }
  void unlock() {
  }
  std::chrono::nanoseconds m_elapsed;
};
