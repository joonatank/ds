#pragma once

#include <algorithm>
#include <stdexcept>
#include <cstddef>
#include "macros.hpp"

// allocation scaling factor
const size_t CAPACITY_FACTOR = 2;
// smallest allocation
const size_t CAPACITY_FLOOR = 1;

template<typename T>
class Vector {
  // don't use defaults
  // TODO implement
  Vector(Vector const &other);
  Vector &operator=(Vector const &other);

public:
  // explicit 'cause we have not designed for type coercion
  template <typename N>
  explicit Vector(N size, T const &val)
    : m_capacity(static_cast<size_t>(size))
    , m_size(static_cast<size_t>(size))
    , m_data(NULL)
  {
    comp_assert_size_type(size);
    if (size > (size_t)0) {
      m_data = new T[size];
      for (size_t i = 0; i < size; ++i) {
        m_data[i] = val;
      }
    }
  }
  template <typename N>
  explicit Vector(N size)
    : m_capacity(static_cast<size_t>(size))
    , m_size(static_cast<size_t>(size))
    , m_data(NULL)
  {
    comp_assert_size_type(size);
    if (size > (size_t)0) {
      m_data = new T[size];
    }
  }
  explicit Vector()
    : m_capacity(0)
    , m_size(0)
    , m_data(NULL)
  {}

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
  void push(T const &val);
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
  void _resize(size_t size);

  size_t m_capacity;
  size_t m_size;
  T* m_data;
};


template <typename T>
Vector<T>::~Vector() noexcept {
  delete[] m_data;
}

template <typename T>
void Vector<T>::resize(size_t size) {
  _resize(size);
  m_size = size;
}
template <typename T>
void Vector<T>::reserve(size_t size) {
  // don't truncate
  if (size < m_capacity) {
    return;
  }
  _resize(size);
}

template <typename T>
void Vector<T>::_resize(size_t capacity) {
  // truncate
  // todo should this be defined elsewhere and only grow here
  // then we can move this to ::reserve instead
  const size_t n_elems = std::min(m_size, capacity);

  m_size = n_elems;
  m_capacity = capacity;
  ASSERT(m_capacity > 0, "Can't allocate a zero sized array.", 0);
  T *tmp = new T[m_capacity];
  ASSERT(m_data != NULL || n_elems == 0, "m_data is NULL but we should copy {} elements", n_elems); 
  for (size_t i = 0; i < n_elems; ++i) {
    tmp[i] = m_data[i];
  }
  delete[] m_data;
  m_data = tmp;
}

template <typename T>
void Vector<T>::push(T const &val) {
  if (m_capacity <= m_size+1) {
    _resize(std::max(CAPACITY_FACTOR*m_capacity, CAPACITY_FLOOR));
  }
  ASSERT(m_data != NULL, "m_data is NULL", 0); 
  m_data[m_size] = val;
  m_size++;
}

template <typename T>
T Vector<T>::pop() {
  if (m_size == 0) {
    throw std::range_error("Empty vector");
  }
  m_size--;
  ASSERT(m_data != NULL, "m_data is NULL", 0); 
  // NOTE can't return const & if the vector gets dowscaled
  T tmp = m_data[m_size];

  return tmp;
}

template <typename T>
T & Vector<T>::at(size_t index) {
  if (index >= m_size) {
    // TODO add sizes
    throw std::range_error("Vector too small");
  }
  ASSERT(m_data != NULL, "m_data is NULL", 0); 
  return m_data[index];
}

template <typename T>
T const & Vector<T>::at(size_t index) const {
  if (index >= m_size) {
    // TODO add sizes
    throw std::range_error("Vector too small");
  }
  ASSERT(m_data != NULL, "m_data is NULL", 0); 
  return m_data[index];
}
