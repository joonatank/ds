#include <cstdlib>
#include <memory>
#include <stdexcept>
#include "macros.hpp"
#include "vector.hpp"
#include "ringbuffer.hpp"
#include "queue.hpp"
#include "simple_test_framework.hpp"

TEST_CASE(VectorPush) {
  auto vec1 = Vector<int>();
  EXPECT_HAS_SIZE(vec1, 0);
  vec1.push(2);
  EXPECT_HAS_SIZE(vec1, 1);
  EXPECT_EQ(vec1.at(0), 2);
  vec1.push(3);
  EXPECT_HAS_SIZE(vec1, 2);
  EXPECT_EQ(vec1.at(1), 3);
  vec1.push(4);
  EXPECT_HAS_SIZE(vec1, 3);
  EXPECT_EQ(vec1.at(2), 4);
  auto top = vec1.top();
  EXPECT_EQ(top, 4);
  EXPECT_HAS_CAPACITY(vec1, 4);
  auto tmp = vec1.pop();
  EXPECT_EQ(tmp, top);
  EXPECT_HAS_CAPACITY(vec1, 4);
}

TEST_CASE(VectorRandomAccess) {
  const size_t size = rand() % 1000;
  auto v2 = Vector<int>(size, 10);
  for (size_t i = 0; i < size; ++i) {
    EXPECT_EQ(v2.at(i), 10);
    EXPECT_EQ(v2[i], 10);
  }
}

TEST_CASE(VectorReserveAccess) {
  std::cout << "Reserve tests." << std::endl;
  auto v3 = Vector<int>();
  EXPECT_HAS_CAPACITY(v3, 0);
  EXPECT_HAS_SIZE(v3, 0);
  v3.reserve(8);
  EXPECT_HAS_CAPACITY(v3, 8);
  EXPECT_HAS_SIZE(v3, 0);
  v3.reserve(321);
  EXPECT_HAS_CAPACITY(v3, 321);
  EXPECT_HAS_SIZE(v3, 0);

  std::cout << "Reserve should not clip data" << std::endl;
  auto v4 = Vector<int>(8u, 11);
  EXPECT_HAS_SIZE(v4, 8);
  EXPECT_EQ(v4.top(), 11);
  v4.reserve(4);
  EXPECT_HAS_SIZE(v4, 8);
  EXPECT_HAS_CAPACITY(v4, 8);
}

TEST_CASE(VectorRuntimeErrors) {
  std::cout << "Running error tests." << std::endl;
  auto v5 = Vector<int>();
  ASSERT_SHOULD_THROW([&](){ v5.at(4); }, std::range_error);
  ASSERT_SHOULD_THROW([&](){ v5.pop(); }, std::range_error);
  ASSERT_SHOULD_THROW([&](){ v5.at(0); }, std::range_error);
  v5.push(4);
  v5.push(12121);
  ASSERT_SHOULD_THROW([&](){ v5.at(3); }, std::range_error);
  ASSERT_SHOULD_THROW([&](){ v5[3]; }, std::range_error);
  v5.pop();
  v5.pop();
  ASSERT_SHOULD_THROW([&](){ v5.pop(); }, std::range_error);
}

TEST_CASE(VectorDestructor) {
  // some destructor tests
  // todo should check number of allocations / deallocations but have to override allocator for that
  auto v6_ptr = new Vector<int>();
  delete v6_ptr;

  // TODO add tests for T* and T&
  // understand and document the behaviour
}

TEST_CASE(RingBufferBasic) {
  std::cout << "Ring buffer tests." << std::endl;
  auto buf = RingBuffer<int>((size_t)8);
  EXPECT_HAS_CAPACITY(buf, 8);
  EXPECT_HAS_SIZE(buf, 0);
  EXPECT_TRUE(buf.is_empty(), "Ring buffer is empty");
  EXPECT_FALSE(buf.is_full(), "Ring buffer is full");

  buf.push(4);
  EXPECT_FALSE(buf.is_empty(), "Ring buffer is empty");
  EXPECT_FALSE(buf.is_full(), "Ring buffer is full");
  EXPECT_HAS_CAPACITY(buf, 8);
  EXPECT_HAS_SIZE(buf, 1);
  EXPECT_EQ(buf.head(), 4);
}

TEST_CASE(RingBufferFull) {
  const size_t len = 8;
  auto buf = RingBuffer<int>(len);
  for (size_t i = 0; i < len; ++i) {
    buf.push(i);
  }
  EXPECT_FALSE(buf.is_empty(), "Ring buffer is empty");
  EXPECT_TRUE(buf.is_full(), "Ring buffer is full");
  EXPECT_HAS_SIZE(buf, 8);
  EXPECT_EQ(buf.head(), 0);
  EXPECT_EQ(buf.tail(), 7);
}

TEST_CASE(RingBufferRollOverBasic) {
  const size_t len = 8;
  auto buf = RingBuffer<int>(len);
  for (size_t i = 0; i < len; ++i) {
    buf.push(i);
  }
  EXPECT_EQ(buf.head(), 0);
  EXPECT_EQ(buf.tail(), 7);
  EXPECT_EQ(buf.pop(), 0);
  EXPECT_EQ(buf.head(), 1);

  EXPECT_FALSE(buf.is_empty(), "Ring buffer is empty");
  EXPECT_FALSE(buf.is_full(), "Ring buffer is full");
  EXPECT_HAS_SIZE(buf, 7);
  buf.push(8);
  EXPECT_HAS_SIZE(buf, 8);
  EXPECT_EQ(buf.head(), 1);
  EXPECT_EQ(buf.tail(), 8);
  EXPECT_EQ(buf.pop(), 1);
  EXPECT_EQ(buf.head(), 2);
}

TEST_CASE(RingBufferRollOver) {
  const size_t len = 8;
  auto buf = RingBuffer<int>(len);
  for (size_t i = 0; i < len; ++i) {
    for (size_t j = 0; j < len; ++j) {
      const int val = i * j;
      buf.push(val);
    }
    EXPECT_TRUE(buf.is_full(), "Ring buffer is full");
    for (size_t j = 0; j < len; ++j) {
      const int val = i * j;
      // buf.pop();
      EXPECT_EQ(buf.pop(), val);
    }
    EXPECT_TRUE(buf.is_empty(), "Ring buffer is empty");
  }
}

// TODO add pointer (and smart pointer) tests for ring buffers
// requires partial specialization

TEST_CASE(QueueBasic) {
  auto q = Queue<int>();
  EXPECT_HAS_SIZE(q, 0);
  EXPECT_TRUE(q.is_empty(), "Queue is empty");
  q.push(4);
  EXPECT_HAS_SIZE(q, 1);
  EXPECT_FALSE(q.is_empty(), "Queue is empty");
  EXPECT_EQ(q.head(), 4);
  EXPECT_EQ(q.pop(), 4);
  EXPECT_HAS_SIZE(q, 0);
  EXPECT_TRUE(q.is_empty(), "Queue is empty");
}

TEST_CASE(QueueEmpty) {
  // TODO add empty throw checks
}

TEST_CASE(QueuePointers) {
  auto q = Queue<int *>();
  int val = 4;
  q.push(&val);
  EXPECT_EQ(*q.head(), val);
  EXPECT_EQ(*q.pop(), val);
}

TEST_CASE(QueueUniquePtr) {
  auto q = Queue<std::unique_ptr<int>>();
  // force template initiation for the partial specialisation
  EXPECT_FALSE(q.is_full(), "queue should never be full");
  EXPECT_TRUE(q.is_empty(), "queue should be empty");
  int val = 4;
  auto p = std::unique_ptr<int>(new int(val));
  q.push(p);
  // move
  EXPECT_EQ(p.get(), nullptr);
  // You can't take a const ref to unique_ptr
  // so no head
  EXPECT_EQ(*q.pop(), val);
  EXPECT_TRUE(q.is_empty(), "queue should be empty");
  p = std::unique_ptr<int>(new int(val+1));
  q.push(p);
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
}

TEST_CASE(QueueUniquePtrLoop) {
  auto q = Queue<std::unique_ptr<int>>();
  // force template initiation for the partial specialisation
  for (size_t i = 0; i < 100; ++i) {
    auto p = std::unique_ptr<int>(new int(i));
    q.push(p);
    // move
    EXPECT_EQ(p.get(), nullptr);
  }
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
  for (size_t i = 0; i < 100; ++i) {
    auto val = q.pop();
    EXPECT_NE(val.get(), nullptr, "should not be null");
    EXPECT_EQ(*val.get(), (int)i);
  }
}

int main() {
  return run_all_tests(); // Execute all registered tests and return exit code
}
