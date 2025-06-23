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

/*
template <typename BufferType>
void reader(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
  */
/*
void reader(Queue<Point> *buffer) {
  Point prev = Point(0, 0);
  for (size_t i = 0; i < N_ELEMS; ++i) {
    while (buffer->is_full()) {
      // spin
    }
    prev = buffer->pop();
  }
  std::cout << "Last value read (" << prev.x << ", " << prev.y << ")" << std::endl;
}
*/

/*
template <typename BufferType>
void writer(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
  */
/*
void writer(Queue<Point> *buffer) {
  for (size_t i = 0; i < N_ELEMS; ++i) {
    auto v = Point(i, i);
    while (buffer->is_empty()) {
      // spin
    }
    buffer->push(v);
  }
}
*/

int main() {
  /*
  auto buf = Queue<Point>();
  auto read_t = std::thread(read, &buf);
  auto write_t = std::thread(write, &buf);
  write_t.join();
  read_t.join();
  */
  return 0;
}
