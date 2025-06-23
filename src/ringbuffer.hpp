#include <cstddef>
#include <stdexcept>
#include "macros.hpp"

// TODO add defines for CAS
#define ATOMIC_SIZE size_t

/// basic building block for lock free queues
template<typename T>
class RingBuffer {
  RingBuffer(RingBuffer const &other);
  RingBuffer & operator=(RingBuffer const &other);
public:
  template<typename N>
  explicit RingBuffer(N size)
    : m_size(static_cast<size_t>(size))
    , m_head(0)
    , m_tail(0)
    , m_data(NULL)  // don't construct with invalid size
  {
    comp_assert_size_type(size);
    if (m_size == 0) {
      throw std::range_error("Ringbuffer can't be zero sized");
    }
    m_data = new T[m_size];
  }

  ~RingBuffer() noexcept {
    delete[] m_data;
  }

  /// @desc safe access
  void push(T const &);
  T pop();

  size_t is_empty() const {
    return m_head == m_tail;
  }

  size_t is_full() const {
    // point to same slot -> empty
    // their distance == size
    // e.g. 4 and 4 (for size 4) is empty but 0 and 4 is full same for 4 and 8
    return !is_empty() && (m_tail % m_size == m_head % m_size); // - m_head) % m_size == m_size;
  }

  /// --------------------------- internal -------------------------------------

  /// @desc access without removal
  /// don't allow mutable refs without popping
  /// do NOT use in production code though primitives might be safe
  /// use smart_prts with move schematics and pop instead
  T const &head() const;
  T const &tail() const;

  // internal never safe to call in multi thread
  // can be made safe by adding CAS to all variables
  size_t size() {
    if (is_empty()) {
      return 0;
    }
    const size_t val = (m_tail - m_head) % m_size;
    return val == 0 ? m_size : val;
  }
  size_t capacity() {
    return m_size;
  }

private:
  const ATOMIC_SIZE m_size;
  ATOMIC_SIZE m_head;
  ATOMIC_SIZE m_tail;
  T *m_data;
};

template <typename T>
void RingBuffer<T>::push(T const &val) {
  if (is_full()) {
    throw std::range_error("Ring buffer is full");
  }
  ASSERT(m_data != NULL, "Data is NULL", 0);
  m_data[(m_tail % m_size)] = val;
  m_tail++;
}

template <typename T>
T RingBuffer<T>::pop() {
  if (is_empty()) {
    throw std::range_error("Ring buffer is empty");
  }
  ASSERT(m_data != NULL, "Data is NULL", 0);
  auto tmp = m_data[(m_head % m_size)];
  m_head++;
  return tmp;
}

template <typename T>
T const &RingBuffer<T>::head() const {
  if (is_empty()) {
    throw std::range_error("Ring buffer is empty");
  }
  ASSERT(m_data != NULL, "Data is NULL", 0);
  return m_data[(m_head % m_size)];
}

template <typename T>
T const &RingBuffer<T>::tail() const {
  if (is_empty()) {
    throw std::range_error("Ring buffer is empty");
  }
  ASSERT(m_data != NULL, "Data is NULL", 0);
  return m_data[((m_tail-1) % m_size)];
}
