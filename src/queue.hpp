#include "macros.hpp"
#include <atomic>
#include <cstddef>
#include <stdexcept>

namespace {
  template<typename T>
  class Node {
    Node(Node<T> const &other) = delete;
    Node<T> &operator=(Node<T> const &other) = delete;
  public:
    Node(T const &elem)
      : m_next(nullptr)
      , m_value(elem)
    {}

    Node(T&& elem)
      : m_next(nullptr)
      , m_value(std::move(elem))
    {}

    Node<T> *m_next;
    T m_value;
  };
}

// Single ended queue, single threaded version used as a jumping
// point for lock-free queue
template<typename T>
class Queue {
  Queue(Queue<T> const &other) = delete;
  Queue<T> & operator=(Queue<T> const &other) = delete;
public:
  Queue()
    : m_head(nullptr)
    , m_tail(nullptr)
  {}

  // TODO add proper CAS (loop till success, swing the tail)
  template<typename... Args>
  void emblace(Args&&... val) {
    auto node = new Node(T(std::forward<Args>(val)...));
    auto tmp = ATOMIC_LOAD(m_tail);
    if (tmp == nullptr) {
      ATOMIC_STORE(m_head, node);
      ATOMIC_STORE(m_tail, node);
    } else {
      ASSERT(tmp->m_next == nullptr, "list tail next should be null", 0);
      tmp->m_next = node;
      // swap
      ATOMIC_STORE(m_tail, node);
    }
  }

  void push(T const &val) {
    emblace(val);
    // TODO needs to be inside a loop because CAS can fail
  }

  void push(T &&val) {
    emblace(std::move(val));
  }

  // TODO add proper CAS
  T pop() {
    if (!m_head) {
      throw std::out_of_range("No head");
    }
    // TODO this should be CAS
    auto tmp = ATOMIC_LOAD(m_head);
    auto val = std::move(tmp->m_value);
    // unlink tail since head == tail
    // unlink tail before store
    // because otherwise push can access incorrect tail
    if (tmp == nullptr) {
      ATOMIC_STORE(m_tail, nullptr);
    }
    ATOMIC_STORE(m_head, tmp->m_next);
    delete tmp;
    return std::move(val);

  }

  // don't allow mutable refs without popping even though 
  // this doesn't block pointers and smart_ptrs force copy / move
  T const &head() const {
    auto head = ATOMIC_LOAD(m_head);
    if (!head) {
      throw std::out_of_range("No head");
    }
    return head->m_value;
  }

  // expensive has to travers the whole list
  // will never be multi thread safe since we are touching every element
  size_t size() const {
    auto elem = ATOMIC_LOAD(m_head);
    int counter = 0;
    while (elem) {
      counter++;
      elem = elem->m_next;
    }
    return counter;
  }

  bool is_empty() const noexcept {
    return ATOMIC_LOAD(m_head) == nullptr;
  }

  bool is_full() const noexcept {
    return false;
  }

private:
  ATOMIC_TYPE(Node<T> *)m_head;
  ATOMIC_TYPE(Node<T> *)m_tail;
};
