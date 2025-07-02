#pragma once

#include <cstdlib>
#include <exception>
#include <iostream>
#include <vector>
#include <string>
#include <functional> // For std::function

// --- Global Test Counters ---
static int g_total_tests = 0;
static int g_failed_tests = 0;

// --- Test Case Registration ---
// A vector to store all test functions
static std::vector<std::function<void()>> g_test_cases;

// A helper struct whose constructor registers the test function
struct TestRegister {
    TestRegister(std::function<void()> test_func) {
        g_test_cases.push_back(test_func);
    }
};

#define COLOR_RED "\033[31m"
#define COLOR_NEUTRAL "\033[0m"
#define FAIL_TAG COLOR_RED"FAIL" COLOR_NEUTRAL ": "

// Macro to define a test case function and automatically register it.
// This uses a static object whose constructor adds the test function to our list.
// TODO allow spaces in names
#define TEST_CASE(name) \
    void test_##name(); /* Forward declaration for some compilers/standards */ \
    static TestRegister register_test_##name([](){ \
        std::cout << "\n\033[1mRunning Test: " << #name << "\033[0m\n"; /* Bold test name */ \
        test_##name(); \
    }); \
    void test_##name()

#define SIMPLE_TEST_COMMON_ASSERT(condition, msg_stream) \
    do { \
        g_total_tests++; \
        if (!(condition)) { \
            g_failed_tests++; \
            std::cerr << FAIL_TAG << __FILE__ << ":" << __LINE__ << " (" << __func__ << ") - Condition failed: " #condition; \
            msg_stream; /* This inserts the custom message part */ \
            std::cerr << std::endl; \
        } \
    } while (0)

#define EXPECT_TRUE(condition, message) SIMPLE_TEST_COMMON_ASSERT(condition, (std::cerr << " -> " << message))

#define EXPECT_FALSE(condition, message) SIMPLE_TEST_COMMON_ASSERT(!(condition), (std::cerr << " -> " << message))

#define EXPECT_EQ(actual, expected)\
   do { \
      auto e = (expected); \
      auto a = (actual); \
      SIMPLE_TEST_COMMON_ASSERT(e == a, (std::cerr << " -> Expected: " << e << ", Actual: " << a)); \
    } while (0)

#define EXPECT_EQ_MSG(actual, expected, message)\
   do { \
      auto e = (expected); \
      auto a = (actual); \
      SIMPLE_TEST_COMMON_ASSERT(e == a, (std::cerr << " -> Expected: " << e << ", Actual: " << a) << " -> " << message) ;\
    } while (0)

#define EXPECT_NE(val1, val2, message) \
    do { \
        auto v1 = (val1); \
        auto v2 = (val2); \
        SIMPLE_TEST_COMMON_ASSERT(v1 != v2, (std::cerr << " -> Value1: " << v1 << ", Value2: " << v2 << " -> " << message)); \
    } while (0)

#define EXPECT_GT(val1, val2, message) \
    do { \
        auto v1 = (val1); \
        auto v2 = (val2); \
        SIMPLE_TEST_COMMON_ASSERT(v1 > v2, (std::cerr << " -> Expected " #val1 " (" << v1 << ") to be greater than " #val2 " (" << v2 << ") -> " << message)); \
    } while (0)

#define EXPECT_HAS_SIZE(vec, length) \
  EXPECT_EQ_MSG(vec.size(), (size_t)length, "size of a container")

#define EXPECT_HAS_CAPACITY(vec, cap) \
  EXPECT_EQ_MSG(vec.capacity(), (size_t)cap, "capacity of a container")

#define EXPECT_SHOULD_THROW(fn, error_type) \
  do { \
    try { \
      fn(); \
    } catch (error_type const &) { \
      break; \
    } catch (std::exception &e) { \
      SIMPLE_TEST_COMMON_ASSERT(false, (std::cerr << " -> Expected function to throw -> it threw a different std::exception -> " << e.what())); \
      break; \
    } catch (...) { \
      SIMPLE_TEST_COMMON_ASSERT(false, (std::cerr << " -> Expected function to throw -> it threw unknown exception"));\
      break; \
    } \
      SIMPLE_TEST_COMMON_ASSERT(false, (std::cerr << " -> Expected function to throw -> it did not")); \
  } while(0)

// --- Main Test Runner ---
int run_all_tests() {
    std::cout << "--- Starting Custom Unit Tests ---\n";

    for (const auto& test_case : g_test_cases) {
      try {
        test_case();
      } catch (std::exception &e) {
        std::cout << FAIL_TAG << COLOR_RED << "Test case threw unexpectedly -> " << e.what() << COLOR_NEUTRAL << std::endl;
      } catch (...) {
        std::cout << FAIL_TAG << COLOR_RED << "Test case threw unexpectedly" << COLOR_NEUTRAL << std::endl;
      }
    }

    std::cout << "\n--- Test Summary ---\n";
    if (g_failed_tests == 0) {
        std::cout << "\033[32mAll " << g_total_tests << " tests passed!\033[0m\n";
        return 0; // Success
    } else {
        std::cout << COLOR_RED << g_failed_tests << " of " << g_total_tests << " tests failed." << COLOR_NEUTRAL << std::endl;
        return 1; // Failure
    }
}
