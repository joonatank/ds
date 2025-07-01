#include <random>
#include <memory>
#include "vector.hpp"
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


