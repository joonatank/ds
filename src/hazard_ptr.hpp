#pragma once

#include <mutex> // For the retired list, can be made lock-free too, but adds complexity
#include <algorithm> // For std::find
#include <stdexcept>
#include <vector>
#include <atomic>

// --- 1. Hazard Pointer Manager ---
// This class manages the global pool of hazard pointers and the retired list.
// TODO turn into a template so we can call the correct destructors
class HazardPointerManager {
public:
  // Max number of hazard pointers any single thread can concurrently hold.
  // E.g., for a lock-free queue, a thread might need to guard 'head' and 'tail'.
  static constexpr int MAX_HAZARD_PTS_PER_THREAD = 2;

  // Maximum number of threads that can use hazard pointers simultaneously.
  // In a real application, this might be dynamic or based on std::thread::hardware_concurrency().
  static constexpr int MAX_THREADS = 16; 

  // Threshold for retired list size to trigger a scan.
  static constexpr int RETIRED_THRESHOLD = 2 * MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD; 

  // Global array of hazard pointers. Each entry is for one thread's slot.
  // We use void* because it can point to any type.
  std::atomic<void*> hazard_pointers[MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD];

  // Global retired list. Pointers here are candidates for deletion.
  std::vector<void*> retired_list;
  std::mutex retired_mutex; // Protects access to retired_list

private:
  // We need to keep track of which thread owns which hazard pointer slots.
  // A simple approach is to assign a unique ID to each thread upon first use.
  // More robust solutions use a free list of HP slots or a hash map.
  // For simplicity, we'll use a thread_local index.
  thread_local static int thread_hp_idx_start;
  thread_local static bool is_thread_initialized; // Tracks if thread_local cleanup is registered

  // For simplicity, we'll assign thread IDs sequentially.
  // In a production system, you'd want a more robust thread ID manager or
  // a mechanism to reuse slots from exited threads.
  std::atomic<int> next_thread_id = 0;
  std::mutex thread_id_mutex; // Protects next_thread_id assignment

  // Private constructor for singleton pattern
  HazardPointerManager() {
    for (int i = 0; i < MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD; ++i) {
      hazard_pointers[i].store(nullptr, std::memory_order_relaxed);
    }
  }

  // Static instance for the singleton
  static HazardPointerManager instance_;

public:
  // Get the singleton instance
  static HazardPointerManager& instance() {
      return instance_;
  }

  // Get a specific hazard pointer slot for the current thread.
  // 'idx_in_thread' is 0 for the first HP, 1 for the second, etc.
  std::atomic<void*>* get_hp_slot(int idx_in_thread) {
    if (thread_hp_idx_start == -1) {
      std::lock_guard<std::mutex> lock(thread_id_mutex);
      thread_hp_idx_start = next_thread_id.fetch_add(1) * MAX_HAZARD_PTS_PER_THREAD;
      if (thread_hp_idx_start >= MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD) {
        // This indicates we've exceeded MAX_THREADS. Handle appropriately.
        // For this example, we'll just throw.
        throw std::runtime_error("Exceeded maximum number of threads using Hazard Pointers.");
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
    return &hazard_pointers[thread_hp_idx_start + idx_in_thread];
  }

  // Clear all hazard pointers for the current thread.
  void clear_current_thread_hps() {
    if (thread_hp_idx_start != -1) {
      for (int i = 0; i < MAX_HAZARD_PTS_PER_THREAD; ++i) {
        hazard_pointers[thread_hp_idx_start + i].store(nullptr, std::memory_order_release);
      }
    }
  }

  // Add a pointer to the retired list.
  void retire(void* ptr) {
    if (!ptr) {
      return;
    }

    {
      std::lock_guard<std::mutex> lock(retired_mutex);
      retired_list.push_back(ptr);
    }

    // Trigger a scan if the retired list is too large
    if (retired_list.size() >= RETIRED_THRESHOLD) {
      scan();
    }
  }

  // Perform the reclamation scan.
  void scan() {
    // Step 1: Collect all active hazard pointers from all threads.
    std::vector<void*> hazard_set;
    for (int i = 0; i < MAX_THREADS * MAX_HAZARD_PTS_PER_THREAD; ++i) {
      void* p = hazard_pointers[i].load(std::memory_order_acquire);
      if (p) {
        hazard_set.push_back(p);
      }
    }

    // Sort the hazard set for faster searching (e.g., std::binary_search)
    // or for more efficient iteration if the retired list is also sorted.
    std::sort(hazard_set.begin(), hazard_set.end());

    // Step 2: Move safe pointers from retired_list to a to_delete list.
    std::vector<void*> to_delete;
    std::vector<void*> remaining_retired;

    {
      std::lock_guard<std::mutex> lock(retired_mutex);
      for (void* p : retired_list) {
        // If 'p' is NOT in the hazard_set, it's safe to delete.
        if (!std::binary_search(hazard_set.begin(), hazard_set.end(), p)) {
          to_delete.push_back(p);
        } else {
          remaining_retired.push_back(p);
        }
      }
      retired_list = std::move(remaining_retired); // Update retired_list
    }

    // Step 3: Delete the safe pointers.
    for (void* p : to_delete) {
      // Note: We need to know the original type to delete correctly.
      // For a generic manager, this is a limitation.
      // In a real system, you'd use a type-erased deleter or a specific manager per type.
      // For this example, we'll assume we know the type in the data structure itself.
      // We'll cast to Node<T> later in the example.
      // std::cout << "DELETING: " << p << std::endl; // Debugging
      delete static_cast<char*>(p); // Generic delete; this is problematic for classes.
                                  // A better approach is to store a lambda/function pointer
                                  // for the correct deleter in the retired_list.
    }
  }
    
  // Call scan explicitly if needed (e.g., on shutdown)
  void force_scan() {
    scan();
  }
};

// Initialize static members
HazardPointerManager HazardPointerManager::instance_;
thread_local bool HazardPointerManager::is_thread_initialized = false;
thread_local int HazardPointerManager::thread_hp_idx_start = -1;

// --- 2. RAII Guard for Hazard Pointers ---
// This ensures hazard pointers are properly set and cleared.
template<typename T>
class HazardPointerGuard {
private:
  std::atomic<void*>* hp_slot;

public:
  // Constructor: Acquires a slot and sets it to the guarded_ptr.
  // `idx_in_thread` specifies which of the thread's HP slots to use (0, 1, etc.)
  HazardPointerGuard(T* guarded_ptr = nullptr, int idx_in_thread = 0) {
    hp_slot = HazardPointerManager::instance().get_hp_slot(idx_in_thread);
    hp_slot->store(guarded_ptr, std::memory_order_release);
  }

  // Destructor: Clears the hazard pointer slot.
  ~HazardPointerGuard() {
    if (hp_slot) {
      hp_slot->store(nullptr, std::memory_order_release);
    }
  }

  // Allow changing the guarded pointer.
  void reset(T* new_ptr) {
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
