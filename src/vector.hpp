#pragma once

#include <algorithm>
#include <stdexcept>
#include <cstddef>
#include <utility>
#include "macros.hpp"

// allocation scaling factor
const size_t CAPACITY_FACTOR = 2;
// smallest allocation
const size_t CAPACITY_FLOOR = 1;

template<typename T>
class Vector {
public:
  // explicit 'cause we have not designed for type coercion
  template <typename N>
  explicit Vector(N size, T const &val)
    : m_capacity(static_cast<size_t>(size))
    , m_size(static_cast<size_t>(size))
    , m_data(nullptr)
  {
    comp_assert_size_type(size);
    if (size > 0u) {
      m_data = allocate_memory(size);
      for (size_t i = 0; i < size; ++i) {
        m_data[i] = val;
      }
    }
  }

  template <typename N>
  explicit Vector(N size)
    : m_capacity(static_cast<size_t>(size))
    , m_size(static_cast<size_t>(size))
    , m_data(nullptr)
  {
    comp_assert_size_type(size);
    if (size > 0u) {
      m_data = allocate_memory(size);
    }
  }

  explicit Vector()
    : m_capacity(0)
    , m_size(0)
    , m_data(nullptr)
  {}

  /// Copy constructor
  Vector(Vector const &other)
    : m_capacity(other.m_capacity)
    , m_size(other.m_size)
    , m_data(nullptr) {
    if (m_capacity > 0) {
      m_data = allocate_memory(m_capacity);
      for (size_t i = 0; i < m_size; ++i) {
        new (&m_data[i]) T(other.m_data[i]);
      }
      ASSERT(m_size == other.m_size, "size of vector broken", 0);
    }
  }

  /// Move constructor
  Vector(Vector &&other) noexcept
    : m_capacity(other.m_capacity)
    , m_size(other.m_size)
    , m_data(other.m_data) {
    other.m_data = nullptr;
    other.m_size = 0;
    other.m_capacity = 0;
  }

  Vector &operator=(Vector &&other) {
    if (this != &other) {
      // cleanup this object
      if (m_data) {
        for (size_t i = 0; i < m_size; ++i) {
          m_data[i].~T();
        }
        operator delete[](m_data);
      }

      // steal
      m_capacity = other.m_capacity;
      m_data = other.m_data;
      m_size = other.m_size;
    }
    return *this;
  }

  Vector &operator=(Vector const &other) {
    if (this != &other) {
      Vector tmp(other);
      *this = std::move(tmp);
    }
    return *this;
  }

  ~Vector() noexcept;

  size_t size() const {
    return m_size;
  }

  size_t capacity() const {
    return m_capacity;
  }

  T const &top() const {
    return at(m_size-1);
  }

  T &top() {
    return at(m_size-1);
  }

  // doesn't check bounds but forces data truncation
  // TODO does this require default constructor to be defined on T
  // I assume it does because the N elements are getting initialised
  // providing overload version with an init would work
  // this also has the issue that basic types are not initialised
  // so Vector<T*>::resize(4) followed by Vector<T*>::at(3) returns a random pointer
  void resize(size_t new_size);
  void reserve(size_t new_capacity);

  // tail modification
  template<typename... Args>
  void emblace_back(Args&&... val) {
    if (m_capacity < m_size+1) {
      reallocate_(std::max(CAPACITY_FACTOR*m_capacity, CAPACITY_FLOOR));
    }
    ASSERT(m_data != nullptr, "m_data is nullptr", 0);
    new (&m_data[m_size]) T(std::forward<Args>(val)...);
    m_size++;
  }

  void push(const T& val) {
    emblace_back(val);
  }
  void push(T&& val) {
    emblace_back(std::move(val));
  }

  T pop();

  // no push front, it's a bad idea. users should have to explicitly write it out
  // either with manual move (loop) or push_back + reverse instead

  // todo implement reverse

  // random access
  T &operator[](size_t index) {
      return at(index);
  }
  T const &operator[](size_t index) const {
      return at(index);
  }

  T &at(size_t index);
  T const& at(size_t index) const;

private:
  // impl doesn't modify m_size
  void reallocate_(size_t size);

  // allocate raw memory without initialising it
  // only [0, size) is ever accessable leaving [size, capacity)
  // unnecessary to initialise
  // but even the [0, size) range is always overwriten by push
  // or assigment
  static T* allocate_memory(size_t size) {
    return static_cast<T *>(::operator new[](sizeof(T) * size));
  }

  size_t m_capacity;
  size_t m_size;
  T* m_data;
};

template<typename T>
std::ostream &operator<<(std::ostream &os, Vector<T> const &vec) {
  os << "(";
  for (size_t i = 0; i < vec.size()-1; ++i) {
    os << vec.at(i) << ", ";
  }
  os << vec.at(vec.size()-1) << ")";
  return os;
}

template <typename T>
Vector<T>::~Vector() noexcept {
  for (size_t i = 0; i < m_size; ++i) {
    m_data[i].~T();
  }
  operator delete[](m_data);
}

template <typename T>
void Vector<T>::resize(size_t size) {
  reallocate_(size);
  m_size = size;
}
template <typename T>
void Vector<T>::reserve(size_t size) {
  // don't truncate
  if (size < m_capacity) {
    return;
  }
  reallocate_(size);
}

// TODO handle 0 size
template <typename T>
void Vector<T>::reallocate_(size_t capacity) {
  // truncate
  // todo should this be defined elsewhere and only grow here
  // then we can move this to ::reserve instead
  const size_t n_elems = std::min(m_size, capacity);

  m_capacity = capacity;
  ASSERT(m_capacity > 0, "Can't allocate a zero sized array.", 0);
  T *tmp = allocate_memory(m_capacity);
  ASSERT(m_data != nullptr || n_elems == 0, "m_data is nullptr but we should copy {} elements", n_elems);
  for (size_t i = 0; i < n_elems; ++i) {
    new (&tmp[i]) T(std::move(m_data[i]));
  }
  for (size_t i = 0; i < m_size; ++i) {
    m_data[i].~T();
  }
  ::operator delete[](m_data);
  m_size = n_elems;
  m_data = tmp;
}

template <typename T>
T Vector<T>::pop() {
  if (m_size == 0) {
    throw std::out_of_range("Empty vector");
  }
  m_size--;
  ASSERT(m_data != nullptr, "m_data is nullptr", 0);
  // NOTE can't return const & if the vector gets dowscaled
  return std::move(m_data[m_size]);
}

template <typename T>
T & Vector<T>::at(size_t index) {
  if (index >= m_size) {
    // TODO add sizes
    throw std::out_of_range("Vector too small");
  }
  ASSERT(m_data != nullptr, "m_data is nullptr", 0);
  return m_data[index];
}

template <typename T>
T const & Vector<T>::at(size_t index) const {
  if (index >= m_size) {
    // TODO add sizes
    throw std::out_of_range("Vector too small");
  }
  ASSERT(m_data != nullptr, "m_data is nullptr", 0);
  return m_data[index];
}
