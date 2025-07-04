#pragma once

#include <atomic>
#include <optional>
#include "hazard_ptr.hpp"
#include "macros.hpp"

namespace {
template<typename T>
struct Node {
  T data;
  ATOMIC_TYPE(Node<T>*) next;

  Node(T val) : data(val), next(nullptr) {}
  Node(Node const &) = default;
  Node &operator=(Node const &) = default;
};

template<typename T>
void delete_node(void *ptr) {
  delete reinterpret_cast<Node<T> *>(ptr);
}
}

template<typename T>
class LockFreeStack {
public:
  LockFreeStack() : top(nullptr) {}

  // Destructor: Clean up remaining nodes
  ~LockFreeStack() {
    Node<T>* current = top.load();
    while (current) {
        Node<T>* next_node = ATOMIC_LOAD(current->next);
        // Don't retire, just delete directly as no other threads are active
        delete current; 
        current = next_node;
    }
    // Force a final scan to clean up any still-retired nodes
    HazardPointerManager::instance().force_scan();
  }

  void push(T val) {
    Node<T>* new_node = new Node<T>(val);
    auto old_top = ATOMIC_LOAD_RELAX(top);
    new_node->next.store(old_top);
    while (!ATOMIC_CAS(top, old_top, new_node)) {
      // new_node->next has been updated by compare_exchange_weak to the new top
    }
  }

  std::optional<T> pop() {
    Node<T>* old_top;
    // HazardPointerGuard will set hp_slot[0] to nullptr on exit

    HazardPointerGuard guard_top(nullptr, 0);
    while (true) {
      old_top = ATOMIC_LOAD(top);
      if (!old_top) {
        return std::nullopt;
      }

      // (2) Place old_top in the hazard pointer slot.
      // This tells other threads: "I might access this node."
      guard_top.reset(old_top);

      // (3) Re-read top to ensure it hasn't changed *after* we set the hazard pointer.
      // This is CRUCIAL. If 'top' changed, 'old_top' is not the current top,
      // and we might be guarding a stale pointer that's already gone.
      if (ATOMIC_LOAD(top) != old_top) { //.load(std::memory_order_acquire) != old_top) {
        // Someone else modified top. Retry the loop to get the new top.
        continue; 
      }

      // At this point, old_top is guaranteed to be guarded by this thread's HP.
      // We can now safely read old_top->next.
      Node<T>* next_node = old_top->next.load(std::memory_order_relaxed);

      // (4) Attempt to pop.
      if (ATOMIC_CAS(top, old_top, next_node)) {
          // Success! old_top is now logically removed from the stack.
          // We no longer need to guard it with our hazard pointer immediately,
          // as it's about to be retired.
          // The guard_top's destructor will clear the HP automatically.
          HazardPointerManager::instance().retire(old_top, &delete_node<T>);
          return old_top->data;
      }
      // If compare_exchange_weak failed, another thread intervened. Loop and retry.
    }
  }

private:
  ATOMIC_TYPE(Node<T> *) top;
};
