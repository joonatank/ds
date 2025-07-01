
#include "simple_test_framework.hpp"
#include "ringbuffer.hpp"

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


