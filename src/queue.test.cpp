#include <memory>
#include <random>
#include <ranges>
#include "simple_test_framework.hpp"
#include "macros.hpp"
#include "queue.hpp"

TEST_CASE(QueueBasic) {
  auto q = Queue<int>();
  EXPECT_HAS_SIZE(q, 0);
  EXPECT_TRUE(q.is_empty(), "Queue should be empty");
  q.push(4);
  EXPECT_HAS_SIZE(q, 1);
  EXPECT_FALSE(q.is_empty(), "Queue should not be empty");
  EXPECT_EQ(q.head(), 4);
  EXPECT_EQ(q.pop(), 4);
  EXPECT_HAS_SIZE(q, 0);
  EXPECT_TRUE(q.is_empty(), "Queue should be empty");
  q.push(4);
  EXPECT_HAS_SIZE(q, 1);
  EXPECT_FALSE(q.is_empty(), "Queue should not be empty");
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
  auto queue = Queue<int>();
  EXPECT_SHOULD_THROW([&](){ queue.pop(); }, std::out_of_range);
  queue.push(3);
  queue.push(4);
  queue.pop();
  queue.pop();
  EXPECT_SHOULD_THROW([&](){ queue.pop(); }, std::out_of_range);
}

TEST_CASE(QueuePointers) {
  auto q = Queue<int *>();
  int val = 4;
  q.push(&val);
  EXPECT_EQ(q.head(), &val);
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
  EXPECT_HAS_SIZE(q, 1);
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
