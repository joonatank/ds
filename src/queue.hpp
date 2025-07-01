#include "macros.hpp"
#include <atomic>
#include <cstddef>
#include <memory>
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

    Node<T> *m_next;
    T m_value;
  };

  template<typename T>
  class Node<T *> {
    Node(Node<T *> const &other) = delete;
    Node<T *> &operator=(Node<T *> const &other) = delete;
  public:
    Node(T *elem)
      : m_next(nullptr)
      , m_value(elem)
    {}

    Node<T *> *m_next;
    T *m_value;
  };

  template<typename T>
  class Node<std::unique_ptr<T>> {
    Node(Node<std::unique_ptr<T>> const &other) = delete;
    Node<std::unique_ptr<T>> &operator=(Node<std::unique_ptr<T>> const &other) = delete;
  public:
    Node(std::unique_ptr<T> &elem)
      : m_next(nullptr)
      , m_value(std::move(elem))
    {}

    Node<std::unique_ptr<T>> *m_next;
    std::unique_ptr<T> m_value;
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

  void push(T const &);
  T pop();

  // don't allow mutable refs without popping even though 
  // this doesn't block pointers and smart_ptrs force copy / move
  T const &head() const {
    if (!m_head) {
      throw std::range_error("No head");
    }
    return m_head.load()->m_value;
  }

  // expensive has to travers the whole list
  // will never be multi thread safe since we are touching every element
  size_t size() const;

  bool is_empty() const noexcept {
    return m_head == nullptr;
  }

  bool is_full() const noexcept {
    return false;
  }

private:
  std::atomic<Node<T> *>m_head;
  std::atomic<Node<T> *>m_tail;
};

template<typename T>
class Queue<T*> {
public:
  void push(T *val) {
    auto node = new Node(val);
    if (m_tail == nullptr) {
      m_head = node;
      m_tail = node;
    } else {
      ASSERT(m_tail->m_next == nullptr, "list tail next should be null", 0);
      m_tail->m_next = node;
      m_tail = node;
    }
  }

  T *pop() {
    if (!m_head) {
      throw std::range_error("No head");
    }
    auto tmp = m_head;
    auto val = tmp->m_value;
    m_head = m_head->m_next;
    // unlink tail since head == tail
    if (m_head == nullptr) {
      m_tail = nullptr;
    }
    delete tmp;
    return val;
  }

  T const *head() const {
    if (!m_head) {
      throw std::range_error("No head");
    }
    return m_head->m_value;
  }

  bool is_empty() const noexcept {
    return m_head == nullptr;
  }

  bool is_full() const noexcept {
    return false;
  }

private:
  Node<T *> *m_head;
  Node<T *> *m_tail;
};

template<typename T>
class Queue<std::unique_ptr<T>> {
public:
  void push(std::unique_ptr<T> &val) {
    Node<std::unique_ptr<T>> *node = new Node(val);
    if (m_tail == nullptr) {
      m_head = node;
      m_tail = node;
    } else {
      ASSERT(m_tail->m_next == nullptr, "list tail next should be null", 0);
      m_tail->m_next = node;
      m_tail = node;
    }
  }

  std::unique_ptr<T> pop() {
    if (!m_head) {
      throw std::range_error("No head");
    }
    auto tmp = m_head;
    std::unique_ptr<T> val = std::move(tmp->m_value);
    m_head = m_head->m_next;
    // unlink tail since head == tail
    if (m_head == nullptr) {
      m_tail = nullptr;
    }
    delete tmp;
    return std::move(val);
  }

  T head() const = delete;

  bool is_empty() const noexcept {
    return m_head == nullptr;
  }

  bool is_full() const noexcept {
    return false;
  }

private:
  Node<std::unique_ptr<T>> *m_head;
  Node<std::unique_ptr<T>> *m_tail;
};

template<typename T>
void Queue<T>::push(T const &val) {
  auto node = new Node(val);
  auto tmp = m_tail.load();
  if (tmp == nullptr) {
    m_head.store(node);
    m_tail.store(node);
  } else {
    ASSERT(tmp->m_next == nullptr, "list tail next should be null", 0);
    tmp->m_next = node;
    // swap
    m_tail.store(node);
  }
}

template<typename T>
T Queue<T>::pop() {
  if (!m_head) {
    throw std::range_error("No head");
  }
  // TODO this should be CAS
  auto tmp = m_head.load();
  auto val = tmp->m_value;
  // unlink tail since head == tail
  // unlink tail before store
  // because otherwise push can access incorrect tail
  if (tmp == nullptr) {
    m_tail.store(nullptr);
  }
  m_head.store(tmp->m_next);
  delete tmp;
  return val;
}

template<typename T>
size_t Queue<T>::size() const {
  auto elem = m_head.load();
  int counter = 0;
  while (elem) {
    counter++;
    elem = elem->m_next;
  }
  return counter;
}
