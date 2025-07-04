#include <algorithm>
#include <optional>
#include <thread>
#include "hazard_ptr.hpp"
#include "lifo.hpp"
#include "simple_queue.hpp"
#include "spinlock.hpp"

const size_t N_READ_THREADS = 4;
const size_t N_WRITE_THREADS = 4;
const size_t N_ELEMS = 10*1000*1000; //*1000;

struct Point {
  size_t x;
  size_t y;

  Point(size_t x_, size_t y_): x(x_), y(y_) {}
  Point(): x(0), y(0) {}
};

std::ostream &operator<<(std::ostream &os, Point const &p) {
  os << "(" << p.x << ", " << p.y << ")";
  return os;
}

/*
template <typename BufferType>
void reader(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
*/
// Seems to read the correct amount of things with two reader split
void reader(SimpleQueue *buffer, size_t n_elems) {
  std::cout << "Starting a reader thread" << std::endl;
  ASSERT(buffer != nullptr, "global buffer is null", 0);
  std::vector<int> data;
  data.reserve(n_elems);
  std::optional<int> prev = std::nullopt; //Point(0, 0);
  for (size_t i = 0; i < n_elems; ++i) {
    auto fn = [&]() { return buffer->is_empty(); };
    std::optional<int> new_val = std::nullopt;
    do {
      SpinLock lock(&fn);
      new_val = buffer->pop();
      if (new_val.has_value()) {
        // ignore read errors, the resource was stolen under us
        data.push_back(new_val.value());
        // new_val = maybe;
      }
    } while (!new_val.has_value());
    prev = new_val;
    // std::cout << "Value read: " << prev << std::endl;
  }
  int max = -1;
  for (size_t i = 0; i < data.size(); ++i) {
    max = std::max(max, data.at(i));
  }
  std::cout
    << "Read " << data.size() << " elements \n"
    << " with largest element " << max << "\n"
    << "Last value read " << prev.value() << std::endl;
}

/*
template <typename BufferType>
void writer(BufferType &buffer)
requires LIFO_Buffer<BufferType, Point> {
*/
void writer(SimpleQueue *buffer, size_t n_elems) {
  std::cout << "Starting a writer thread" << std::endl;
  ASSERT(buffer != nullptr, "global buffer is null", 0);
  for (size_t i = 0; i < n_elems; ++i) {
    auto v = i; // Point(i, i);
    auto fn = [&]() { return buffer->is_full(); };
    SpinLock lock(&fn);
    // std::cout << "Pushing " << i << std::endl;
    buffer->push(v);
  }
}

int main() {
  std::cout << "Running int passing through lock less queue demo." << std::endl
    << "Maximum number of hardware cores: " << std::thread::hardware_concurrency() << std::endl
    << "Transfering " << N_ELEMS << " using " << N_WRITE_THREADS << " write threads and "
    << N_READ_THREADS << " read threads" << std::endl;
  SimpleQueue *buffer = new SimpleQueue();
  std::vector<std::thread> readers(N_READ_THREADS);
  std::vector<std::thread> writers(N_WRITE_THREADS);
  for (size_t i = 0; i < N_READ_THREADS; ++i) {
    readers.at(i) = std::thread(reader, buffer, N_ELEMS / N_READ_THREADS);
  }
  for (size_t i = 0; i < N_WRITE_THREADS; ++i) {
    writers.at(i) = std::thread(writer, buffer, N_ELEMS / N_WRITE_THREADS);
  }
  for (auto &t: readers) {
    t.join();
  }
  for (auto &t: writers) {
    t.join();
  }
  delete buffer;
  HazardPointerManager::instance().force_scan();
  return 0;
}
