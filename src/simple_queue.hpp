#pragma once

#include <optional>
#include <stdexcept>
#include "hazard_ptr.hpp"
#include "macros.hpp"

namespace {
class Node;

struct alignas(16) TaggedNode {
  Node *ptr;
  long counter;

  // allow automatic casting of nullptr to TaggedNode
  TaggedNode(Node *ptr_ = nullptr, long counter_ = 0)
    : ptr(ptr_)
    , counter(counter_)
  {}
};

class Node {
  Node(const Node &) = delete;
  Node &operator=(const Node &) = delete;
public: 
  Node(): next(nullptr) {}

  Node(int v): next(nullptr), value(v) {}

  // TODO change to TaggedNode (we need counter here)
  ATOMIC_TYPE(TaggedNode) next;
  // TODO use void* for value
  // requires more testing (i.e. the value is allocated / freed properly
  // for example that storing `int` doesn't take the pointer of a temporary object
  int value;
};

bool operator==(TaggedNode const &a, TaggedNode const &b) {
  // don't check value check the counter instead
  return a.ptr == b.ptr && a.counter == b.counter;
}
bool operator!=(TaggedNode const &a, TaggedNode const &b) {
  return !operator==(a,b);
}
}

namespace {
inline void delete_node(void *ptr) {
  delete reinterpret_cast<Node *>(ptr);
}
}

/// Non template (C style) version of MPMC queue
class SimpleQueue {
  // Never acceptable since we'd copy pointers to internal Nodes
  // implement deep copy / move if necessary instead
  // though both of them have same problems as Destructor
  // an active writer will hang the program.
  // What happens if you copy a container of raw / shared pointers or unique_ptr?
  // potentially have same pointers in two different threads
  // or one thread just had it's data stolen from under it
  // -> it's popping hundreds of empty unique_ptrs instead
  SimpleQueue(SimpleQueue const &) = delete;
  SimpleQueue &operator=(SimpleQueue const &) = delete;

public:
  ~SimpleQueue() {
    // use the same primitives as readers to ensure no data corruption
    // if there is an active writer this will hang / process forever
    // we could add a member for it and throw from push if delete is in process.
    while (!is_empty()) {
      pop();
    }
    auto head = ATOMIC_LOAD(m_head);
    if (head.ptr) {
      delete head.ptr;
      head.ptr = nullptr;
    }

    HazardPointerManager::instance().force_scan();
  }

  SimpleQueue(): m_head(nullptr), m_tail(nullptr) {
    // allocate a dummy node
    auto dummy = TaggedNode(new Node());
    ATOMIC_STORE(m_head, dummy);
    ATOMIC_STORE(m_tail, dummy);
  }

  // enqueue
  void push(int val) {
    // create a new node
    Node *node = new Node(val);

    auto tail = ATOMIC_LOAD(m_tail);
    HazardPointerGuard guard_tail(nullptr, 2);
    while (1) {
      guard_tail.reset(tail.ptr);
      // auto head = ATOMIC_LOAD(m_head);
      ASSERT(tail != nullptr, "queue tail dummy was destroyed", 0);
      // TODO make a debug only version of asserts for this
      // ASSERT(head != nullptr, "queue head dummy was destroyed", 0);
      // bool first = head == tail;

      // TODO add count to the Node so we don't accidentially swap
      // the tail under another writer thread
      if (tail == ATOMIC_LOAD(m_tail)) {
        auto next = ATOMIC_LOAD(tail.ptr->next);
        if (next == nullptr) {
          // FIXME count should be next.count  (but next is not tagged atm)
          if (ATOMIC_CAS(tail.ptr->next, next, node)) {
            break;
          }
        } else {
          // help move the tail forward
          // FIXME construct a new node
          ATOMIC_CAS(m_tail, tail, TaggedNode(next.ptr, 0));
        }
      }
      tail = ATOMIC_LOAD(m_tail);
    }
    // try to swap the queue tail -> if this fails it will be fixed later
    ATOMIC_CAS(m_tail, tail, node);
  }

  // dequeue
  // prefer optional over throwing, this operation will fail with multiple readers
  std::optional<int> pop() {
    HazardPointerGuard guard_head(nullptr);
    HazardPointerGuard guard_next(nullptr, 1);
    HazardPointerGuard guard_tail(nullptr, 2);
    while (1) {
      // update head inside the loop
      auto head = ATOMIC_LOAD(m_head);
      guard_head.reset(head.ptr);
      ASSERT(head != nullptr, "queue head got destroyed under us", 0);
      auto tail = ATOMIC_LOAD(m_tail);
      auto next = ATOMIC_LOAD(head.ptr->next);
      guard_tail.reset(tail.ptr);
      guard_next.reset(next.ptr);
      if (next == ATOMIC_LOAD(ATOMIC_LOAD(m_head).ptr->next)) {
        if (ATOMIC_LOAD(tail.ptr->next) == ATOMIC_LOAD(head.ptr->next)) {
          if (next == nullptr) {
            return std::nullopt;
          }
          ATOMIC_CAS(m_tail, tail, TaggedNode(next.ptr, tail.counter+1));
        } else {
          int value = next.ptr->value;
          if (ATOMIC_CAS(m_head, head, TaggedNode(next.ptr, head.counter+1))) {
            HazardPointerManager::instance().retire(head.ptr, &delete_node);
            return std::make_optional(value);
          }
        }
      }
    }
  }

  int head() const {
    ASSERT(m_head != nullptr, "head dummy was destroyed", 0);
    auto head = ATOMIC_LOAD(m_head);
    auto next = ATOMIC_LOAD(head.ptr->next);
    if (next == nullptr) {
      throw std::out_of_range("No head");
    }
    return next.ptr->value;
  }

  bool is_empty() const noexcept {
    auto head = ATOMIC_LOAD(m_head);
    auto next = ATOMIC_LOAD(head.ptr->next);
    return next == nullptr;
  }

  bool is_full() const noexcept {
    return false;
  }

private:
  ATOMIC_TYPE(TaggedNode) m_head;
  ATOMIC_TYPE(TaggedNode) m_tail;
};
