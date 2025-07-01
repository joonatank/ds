#include <memory>
#include <random>
#include <ranges>
#include <stdexcept>
#include "macros.hpp"
#include "vector.hpp"
#include "ringbuffer.hpp"
#include "queue.hpp"
#include "simple_test_framework.hpp"

TEST_CASE(VectorPush) {
  auto vec = Vector<int>();
  EXPECT_HAS_SIZE(vec, 0);
  vec.push(2);
  EXPECT_HAS_SIZE(vec, 1);
  EXPECT_EQ(vec.at(0), 2);
  vec.push(3);
  EXPECT_HAS_SIZE(vec, 2);
  EXPECT_EQ(vec.at(1), 3);
  vec.push(4);
  EXPECT_HAS_SIZE(vec, 3);
  EXPECT_EQ(vec.at(2), 4);
  auto top = vec.top();
  EXPECT_EQ(top, 4);
  EXPECT_HAS_CAPACITY(vec, 4);
  auto tmp = vec.pop();
  EXPECT_EQ(tmp, top);
  EXPECT_HAS_CAPACITY(vec, 4);
}

TEST_CASE(VectorPushResize) {
  std::random_device r;
  std::default_random_engine e1(r());
  std::uniform_int_distribution<size_t> random(100, 5000);
  const size_t size = random(e1);
  auto vec = Vector<int>();
  EXPECT_HAS_SIZE(vec, 0);
  for (size_t i = 0; i < size; ++i) {
    vec.push(i);
  }
  EXPECT_HAS_SIZE(vec, size);
  EXPECT_GT(vec.capacity(), size, "capacity is larger than size");
}

TEST_CASE(VectorRandomAccess) {
  std::random_device r;
  std::default_random_engine e1(r());
  std::uniform_int_distribution<size_t> random(100, 5000);
  const size_t size = random(e1);
  auto v2 = Vector<int>(size, 10);
  for (size_t i = 0; i < size; ++i) {
    EXPECT_EQ(v2.at(i), 10);
    EXPECT_EQ(v2[i], 10);
  }
}

TEST_CASE(VectorReserve) {
  auto v3 = Vector<int>();
  EXPECT_HAS_CAPACITY(v3, 0);
  EXPECT_HAS_SIZE(v3, 0);
  v3.reserve(8);
  EXPECT_HAS_CAPACITY(v3, 8);
  EXPECT_HAS_SIZE(v3, 0);
  v3.reserve(321);
  EXPECT_HAS_CAPACITY(v3, 321);
  EXPECT_HAS_SIZE(v3, 0);
}

TEST_CASE(VectorReserveShouldNotClip) {
  auto v4 = Vector<int>(8u, 11);
  EXPECT_HAS_SIZE(v4, 8);
  EXPECT_EQ(v4.top(), 11);
  v4.reserve(4);
  EXPECT_HAS_SIZE(v4, 8);
  EXPECT_HAS_CAPACITY(v4, 8);
}

TEST_CASE(VectorRuntimeErrors) {
  auto v5 = Vector<int>();
  // TODO replace with expect and don't terminate on failures
  ASSERT_SHOULD_THROW([&](){ v5.at(4); }, std::out_of_range);
  ASSERT_SHOULD_THROW([&](){ v5.pop(); }, std::out_of_range);
  ASSERT_SHOULD_THROW([&](){ v5.at(0); }, std::out_of_range);
  v5.push(4);
  v5.push(12121);
  ASSERT_SHOULD_THROW([&](){ v5.at(3); }, std::out_of_range);
  ASSERT_SHOULD_THROW([&](){ v5[3]; }, std::out_of_range);
  v5.pop();
  v5.pop();
  ASSERT_SHOULD_THROW([&](){ v5.pop(); }, std::out_of_range);
}

TEST_CASE(VectorCopy) {
  std::vector<int> data = {212, 323, 11, 93, -21};
  auto vec = Vector<int>();
  vec.reserve(data.size());
  for (auto val: data) {
    vec.push(val);
  }
  EXPECT_HAS_SIZE(vec, data.size());
  auto copy = Vector<int>(vec);
  EXPECT_HAS_SIZE(vec, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(vec[i], data[i]);
  }
  EXPECT_HAS_SIZE(copy, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(copy[i], data[i]);
  }
}

TEST_CASE(VectorAssigment) {
  std::vector<int> data = {212, 323, 11, 93, -21};
  auto vec = Vector<int>();
  vec.reserve(data.size());
  for (auto val: data) {
    vec.push(val);
  }
  EXPECT_HAS_SIZE(vec, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(vec.at(i), data.at(i));
  }
  auto copy = vec;
  EXPECT_HAS_SIZE(copy, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(copy[i], data[i]);
  }
}

TEST_CASE(VectorUniquePtr) {
  auto vec1 = Vector<std::unique_ptr<int>>();
  auto val = std::unique_ptr<int>(new int(2));
  vec1.push(std::move(val));
  EXPECT_EQ(val.get(), nullptr);
  EXPECT_HAS_SIZE(vec1, 1);
  auto v = vec1.pop();
  EXPECT_HAS_SIZE(vec1, 0);
  EXPECT_EQ(*v, 2);
}

TEST_CASE(VectorUniquePtrReserve) {
  std::vector<int> data = {212, 323, 11, 93, -21};
  const size_t max_cap = data.size();
  auto vec = Vector<std::unique_ptr<int>>();
  vec.reserve(max_cap);
  EXPECT_HAS_CAPACITY(vec, max_cap);
  for (auto val: data) {
    auto ptr = std::unique_ptr<int>(new int(val));
    vec.push(std::move(ptr));
  }
  EXPECT_HAS_CAPACITY(vec, max_cap);
}

TEST_CASE(VectorUniquePtrPushResize) {
  // TODO randomize the data (and the size)
  std::vector<int> data = {212, 323, 11, 93, -21};
  const size_t max_cap = data.size();
  auto vec = Vector<std::unique_ptr<int>>();
  EXPECT_HAS_CAPACITY(vec, 0);
  for (auto val: data) {
    auto ptr = std::unique_ptr<int>(new int(val));
    vec.push(std::move(ptr));
  }
  EXPECT_GT(vec.capacity(), max_cap, "capacity is larger than size");
}

TEST_CASE(VectorMoveConstructor) {
  std::vector<int> data = {212, 323, 11, 93, -21};
  auto vec = Vector<std::unique_ptr<int>>();
  vec.reserve(data.size());
  for (auto val: data) {
    auto ptr = std::unique_ptr<int>(new int(val));
    vec.push(std::move(ptr));
  }
  EXPECT_HAS_SIZE(vec, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(*vec[i], data[i]);
  }
  Vector<std::unique_ptr<int>> copy(std::move(vec));
  // vec was moved
  EXPECT_HAS_SIZE(vec, 0);
  EXPECT_HAS_CAPACITY(vec, 0);
  EXPECT_HAS_SIZE(copy, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(*copy[i], data[i]);
  }
}

TEST_CASE(VectorMoveAssigment) {
  std::vector<int> data = {212, 323, 11, 93, -21};
  auto vec = Vector<std::unique_ptr<int>>();
  vec.reserve(data.size());
  for (auto val: data) {
    auto ptr = std::unique_ptr<int>(new int(val));
    vec.push(std::move(ptr));
  }
  EXPECT_HAS_SIZE(vec, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(*vec[i], data[i]);
  }
  auto copy = std::move(vec);
  // vec was moved
  EXPECT_HAS_SIZE(vec, 0);
  EXPECT_HAS_CAPACITY(vec, 0);
  EXPECT_HAS_SIZE(copy, data.size());
  for (size_t i = 0; i < data.size(); ++i) {
    EXPECT_EQ(*copy[i], data[i]);
  }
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

TEST_CASE(QueueLoop) {
  auto q = Queue<int>();
  for (size_t i = 0; i < 100; ++i) {
    q.push(i);
  }
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
  for (int i = 0; i < 100; ++i) {
    auto val = q.pop();
    EXPECT_EQ(val, i);
  }
  EXPECT_TRUE(q.is_empty(), "queue should be empty");
}

TEST_CASE(QueueLoopAccessPattern) {
  std::random_device r;
  std::default_random_engine e1(r());
  std::uniform_int_distribution<size_t> random(200, 500);
  const size_t N_STEPS = random(e1);
  std::cout << "Running loop tests for max size: " << N_STEPS << std::endl;

  using std::ranges::views::transform;
  // could be writen simpler with C++23
  // auto data = views::iota(1) | take(N_STEPS) | transform(...)  | to
  auto view = std::vector<size_t>(N_STEPS)
    | transform([&random, &e1](size_t) { return random(e1); });
  std::vector<size_t> data(view.begin(), view.end());

  size_t push_length = 0;
  auto q = Queue<size_t>();
  for (; push_length < N_STEPS-100; ++push_length) {
    ASSERT(push_length < data.size(), "incorrect data {} length with index {}", data.size(), push_length);
    q.push(data[push_length]);
  }
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
  size_t pop_length = 0;
  for (; pop_length  < 50; ++pop_length) {
    ASSERT(pop_length < data.size(), "incorrect data {} length with index {}", data.size(), pop_length);
    auto val = q.pop();
    auto expect = data.at(pop_length);
    EXPECT_EQ(val, expect);
  }
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
  for (; push_length < N_STEPS; ++push_length) {
    ASSERT(push_length < data.size(), "incorrect data {} length with index {}", data.size(), push_length);
    q.push(data[push_length]);
  }
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
  for (; pop_length < data.size(); ++pop_length) {
    ASSERT(pop_length < data.size(), "incorrect data {} length with index {}", data.size(), pop_length);
    auto val = q.pop();
    auto expected = data.at(pop_length);
    EXPECT_EQ(val, expected);
  }
  EXPECT_TRUE(q.is_empty(), "queue should be empty");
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
  q.push(std::move(p));
  EXPECT_FALSE(q.is_empty(), "queue should be empty");
  // move
  EXPECT_EQ(p.get(), nullptr);
  // You can't take a const ref to unique_ptr
  // so no head
  EXPECT_EQ(*q.pop(), val);
  EXPECT_TRUE(q.is_empty(), "queue should be empty");
  p = std::unique_ptr<int>(new int(val+1));
  EXPECT_NE(p.get(), nullptr, "valid unique ptr");
  q.push(std::move(p));
  EXPECT_FALSE(q.is_empty(), "queue should not be empty");
}

TEST_CASE(QueueUniquePtrLoop) {
  auto q = Queue<std::unique_ptr<int>>();
  // force template initiation for the partial specialisation
  for (size_t i = 0; i < 100; ++i) {
    auto p = std::unique_ptr<int>(new int(i));
    q.push(std::move(p));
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
