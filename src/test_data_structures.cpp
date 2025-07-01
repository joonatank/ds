#include "simple_test_framework.hpp"

// test files
#include "vector.test.cpp"
#include "queue.test.cpp"
#include "ringbuffer.test.cpp"

int main() {
  return run_all_tests(); // Execute all registered tests and return exit code
}
