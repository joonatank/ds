#pragma once

#include <map>
#include <mutex> // For the retired list, can be made lock-free too, but adds complexity
#include <algorithm> // For std::find
#include <thread>
#include <utility>
#include <vector>
#include <atomic>
#include "macros.hpp"

template<typename T>
class Array {
  Array &operator=(Array const &other) = delete;
  Array(Array const &other) = delete;
public:
  Array(): m_data(nullptr) {}
  explicit Array(size_t size): m_data(new T[size]) {}
  ~Array() {
    delete [] m_data;
  }

  Array(Array &&other): m_data(other.m_data) {
    other.m_data = nullptr;
  }
  Array &operator=(Array &&other) {
    m_data = other.m_data;
    other.m_data = nullptr;
    return *this;
  }

  T &operator[](size_t index) {
    return m_data[index];
  }

  T const &operator[](size_t index) const {
    return m_data[index];
  }
private:
  T *m_data;
};

// --- 1. Hazard Pointer Manager ---
// This class manages the global pool of hazard pointers and the retired list.
// TODO turn into a template so we can call the correct destructors
class HazardPointerManager {
private:
  // Max number of hazard pointers any single thread can concurrently hold.
  // E.g., for a lock-free queue, a thread might need to guard 'head' and 'tail'.
  static constexpr size_t MAX_HAZARD_PTS_PER_THREAD = 16;

  // Maximum number of threads that can use hazard pointers simultaneously.
  // In a real application, this might be dynamic or based on std::thread::hardware_concurrency().
  static constexpr size_t MAX_THREADS = 16;

  // Threshold for retired list size to trigger a scan.
  static constexpr size_t RETIRED_THRESHOLD = 2 * MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD;

  std::map<std::thread::id, Array<std::atomic<void *>>> hazard_pointers;

  typedef std::vector<std::pair<void *, void (*)(void *)>> RetiredList;
  // Global retired list. Pointers here are candidates for deletion.
  RetiredList retired_list;
  std::mutex retired_mutex; // Protects access to retired_list
  inline thread_local static bool is_thread_initialized = false; // Tracks if thread_local cleanup is registered
  std::mutex map_mutex;

  HazardPointerManager() {}

public:
  // Get the singleton instance
  static HazardPointerManager& instance() {
    static HazardPointerManager instance_;
    return instance_;
  }

  // Get a specific hazard pointer slot for the current thread.
  // 'idx_in_thread' is 0 for the first HP, 1 for the second, etc.
  std::atomic<void *> *get_hp_slot(std::thread::id idx_in_thread, size_t index) {
    std::thread::id this_id = std::this_thread::get_id();
    std::lock_guard<std::mutex> lock(map_mutex);
    if (!hazard_pointers.contains(this_id)) {
      // initialise for this thread
      ASSERT(!is_thread_initialized, "Hazard pointers and initialise are out of sync", 0);
      hazard_pointers.insert_or_assign(this_id, Array<std::atomic<void *>>(MAX_HAZARD_PTS_PER_THREAD));
      for (size_t j = 0; j < MAX_HAZARD_PTS_PER_THREAD; ++j) {
        hazard_pointers[this_id][j].store(nullptr, std::memory_order_relaxed);
      }
      // Register thread_local destructor to clear HPs on thread exit
      if (!is_thread_initialized) {
        is_thread_initialized = true;
        // This ensures clear_current_thread_hps is called when the thread exits.
        // This mechanism is C++11 and later.
        struct ThreadLocalDestructor {
          ~ThreadLocalDestructor() {
            HazardPointerManager::instance().clear_current_thread_hps();
          }
        };
        static thread_local ThreadLocalDestructor dtor;
      }
    }
    return &(hazard_pointers[idx_in_thread][index]);
  }

  // Clear all hazard pointers for the current thread.
  void clear_current_thread_hps() {
    std::thread::id this_id = std::this_thread::get_id();
    std::lock_guard<std::mutex> lock(map_mutex);
    if (hazard_pointers.contains(this_id)) {
      hazard_pointers.erase(this_id);
    }
  }

  // Add a pointer to the retired list.
  void retire(void *ptr, void (* del)(void *)) {
    if (!ptr) {
      return;
    }

    {
      std::lock_guard<std::mutex> lock(retired_mutex);
      retired_list.push_back(std::make_pair(ptr, del));
    }

    // Trigger a scan if the retired list is too large
    if (retired_list.size() >= RETIRED_THRESHOLD) {
      scan();
    }
  }

  // Perform the reclamation scan.
  void scan() {
    // Step 1: Collect all active hazard pointers from all threads.
    std::vector<void *> hazard_set;
    {
      std::lock_guard<std::mutex> lock(map_mutex);
      for (auto& [key, value] : hazard_pointers) {
        for (size_t j = 0; j < MAX_HAZARD_PTS_PER_THREAD; ++j) {
          void *p = value[j].load(std::memory_order_acquire);
          if (p) {
            hazard_set.push_back(p);
          }
        }
      }
    }

    // Sort the hazard set for faster searching (e.g., std::binary_search)
    // or for more efficient iteration if the retired list is also sorted.
    std::sort(hazard_set.begin(), hazard_set.end());

    // Step 2: Move safe pointers from retired_list to a to_delete list.
    RetiredList to_delete;
    RetiredList remaining_retired;

    {
      std::lock_guard<std::mutex> lock(retired_mutex);
      for (auto elem : retired_list) {
        // If 'p' is NOT in the hazard_set, it's safe to delete.
        if (!std::binary_search(hazard_set.begin(), hazard_set.end(), elem.first)) {
          to_delete.push_back(elem);
        } else {
          remaining_retired.push_back(elem);
        }
      }
      retired_list = std::move(remaining_retired); // Update retired_list
    }

    // Step 3: Delete the safe pointers.
    for (auto elem : to_delete) {
      elem.second(elem.first);
    }
  }
    
  // Call scan explicitly if needed (e.g., on shutdown)
  void force_scan() {
    scan();
  }
};

// --- 2. RAII Guard for Hazard Pointers ---
// This ensures hazard pointers are properly set and cleared.
class HazardPointerGuard {
private:
  std::atomic<void *>* hp_slot;

public:
  // Constructor: Acquires a slot and sets it to the guarded_ptr.
  // `idx_in_thread` specifies which of the thread's HP slots to use (0, 1, etc.)
  HazardPointerGuard(void *guarded_ptr = nullptr, size_t index = 0) {
    std::thread::id this_id = std::this_thread::get_id();
    hp_slot = HazardPointerManager::instance().get_hp_slot(this_id, index);
    hp_slot->store(guarded_ptr, std::memory_order_release);
  }

  // Destructor: Clears the hazard pointer slot.
  ~HazardPointerGuard() {
    if (hp_slot) {
      hp_slot->store(nullptr, std::memory_order_release);
    }
  }

  // Allow changing the guarded pointer.
  void reset(void *new_ptr) {
    hp_slot->store(new_ptr, std::memory_order_release);
  }

  // Prevent copy/move
  HazardPointerGuard(const HazardPointerGuard&) = delete;
  HazardPointerGuard& operator=(const HazardPointerGuard&) = delete;
  HazardPointerGuard(HazardPointerGuard&& other) noexcept : hp_slot(other.hp_slot) {
      other.hp_slot = nullptr;
  }
  HazardPointerGuard& operator=(HazardPointerGuard&& other) noexcept {
    if (this != &other) {
      if (hp_slot) {
        hp_slot->store(nullptr, std::memory_order_release);
      }
      hp_slot = other.hp_slot;
      other.hp_slot = nullptr;
    }
    return *this;
  }
};
