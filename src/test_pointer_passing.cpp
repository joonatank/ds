#include <algorithm>
#include <optional>
#include <thread>
#include "hazard_ptr.hpp"
#include "lifo.hpp"
#include "simple_queue.hpp"
#include "spinlock.hpp"

const size_t N_READ_THREADS = 4;
const size_t N_WRITE_THREADS = 4;
const size_t N_ELEMS = 1*1000*1000; //*1000;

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
void reader(SimpleQueue *buffer, SimpleQueue *out_buffer, size_t n_elems) {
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
        out_buffer->push(new_val.value()*2);
      }
    } while (!new_val.has_value());
    prev = new_val;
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
  ASSERT(buffer != nullptr, "global buffer is null", 0);
  for (size_t i = 0; i < n_elems; ++i) {
    auto v = i; // Point(i, i);
    auto fn = [&]() { return buffer->is_full(); };
    SpinLock lock(&fn);
    buffer->push(v);
  }
}

int main() {
  std::cout << "Running int passing through lock less queue demo." << std::endl
    << "Maximum number of hardware cores: " << std::thread::hardware_concurrency() << std::endl
    << "Transfering " << N_ELEMS << " using " << N_WRITE_THREADS << " write threads and "
    << N_READ_THREADS << " read threads" << std::endl;
  SimpleQueue *in_buffer = new SimpleQueue();
  SimpleQueue *out_buffer = new SimpleQueue();
  std::vector<std::thread> readers(N_READ_THREADS);
  std::vector<std::thread> writers(N_WRITE_THREADS);
  for (size_t i = 0; i < N_READ_THREADS; ++i) {
    readers.at(i) = std::thread(reader, in_buffer, out_buffer, N_ELEMS / N_READ_THREADS);
  }
  for (size_t i = 0; i < N_WRITE_THREADS; ++i) {
    writers.at(i) = std::thread(writer, in_buffer, N_ELEMS / N_WRITE_THREADS);
  }
  for (auto &t: readers) {
    t.join();
  }
  for (auto &t: writers) {
    t.join();
  }
  delete in_buffer;
  size_t count = 0;
  while (!out_buffer->is_empty()) {
    count++;
    out_buffer->pop();
  }
  std::cout << "Total number of final elements " << count << std::endl;
  delete out_buffer;
  HazardPointerManager::instance().force_scan();
  return 0;
}
