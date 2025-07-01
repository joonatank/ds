#include <chrono>
#include <thread>
#include "lifo.hpp"
#include "queue.hpp"

const size_t N_ELEMS = 10*1000;
// TODO create a linked list
// - spawn two threads (reader / writer pair)
// - allocate memory on one thread
// - pass to the other
// - deallocate there
// 1. no atomics / CAS -> should break
// 2. atomics / CAS -> should not break
// then add multiple writers
// finally multiple readers
// MPMC would be the general case for work stealing algo
// - using dynamic linked list makes the code easier
struct Point {
  size_t x;
  size_t y;

  Point(size_t x_, size_t y_): x(x_), y(y_)
  {}
};

std::ostream &operator<<(std::ostream &os, Point const &p) {
  os << "(" << p.x << ", " << p.y << ")";
  return os;
}

// FIXME Because we don't have lock protection in the tail
// this fails consistantly with sleep 0 (higher values give us false positives)
// solution is to do the operations in correct order and swap the values
// never access the shared value multiple times
const size_t SLEEP_MS = 0;

// TODO test the ring buffer version (it's easier for now)
// -> add the concept guards
// -> move this into other file
//  -> this for pointer version, other for regular
// -> add pointer version here (or alternatively add test cases for both)
// -> fix the queue version
// -> add Read / Write buffer type that splits a channel
//
// (later we can add CAS protections to the head / tail to make it into MPMC)
//
// never allow copy of the channel (head / tail should be copied / moved to threads instead)
// -> allowing move for the channel is problematic
//   -> because it allows moving the whole channel to another thread
//   or to another scope / object that gets deleted
//   there is no mechanic to stop this in c++ (e.g. borrow checker)
//   e.g.
//   1st thread:
//     - split a channel
//     - hold the write handle
//   !!! move a channel to another thread
//   2nd thread
//     - finishes
//     - deletes the channel (goes out of scope)
//   1st thread:
//     - writes to the buffer handle
//     - seg fault because of dangling handle
//   -> Technically we probably have to ref count the channel anyway at least for MPMC
//      or can we assume that all handles go out of scope (are joined) before the channel
//      is destroyed? because atomic ref counting is another problem

/*
template <typename BufferType>
void reader(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
  */
void reader(Queue<Point> *buffer) {
  std::cout << "Starting a reader thread" << std::endl;
  ASSERT(buffer != nullptr, "global buffer is null", 0);
  Point prev = Point(0, 0);
  for (size_t i = 0; i < N_ELEMS; ++i) {
    while (buffer->is_empty()) {
      // NOTE don't spin without a backoff
      // because this might be run on a single core
      std::this_thread::sleep_for(std::chrono::milliseconds(SLEEP_MS));
    }
    prev = buffer->pop();
    // std::cout << "Value read: " << prev << std::endl;
  }
  std::cout << "Last value read " << prev << std::endl;
}

/*
template <typename BufferType>
void writer(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
  */
void writer(Queue<Point> *buffer) {
  std::cout << "Starting a writer thread" << std::endl;
  ASSERT(buffer != nullptr, "global buffer is null", 0);
  for (size_t i = 0; i < N_ELEMS; ++i) {
    auto v = Point(i, i);
    while (buffer->is_full()) {
      // NOTE don't spin without a backoff
      // because this might be run on a single core
      std::this_thread::sleep_for(std::chrono::milliseconds(SLEEP_MS));
    }
    // std::cout << "Pushing " << i << std::endl;
    buffer->push(v);
  }
}

int main() {
  Queue<Point> *buffer = new Queue<Point>();
  auto read_t = std::thread(reader, buffer);
  auto write_t = std::thread(writer, buffer);
  write_t.join();
  read_t.join();
  delete buffer;
  return 0;
}
