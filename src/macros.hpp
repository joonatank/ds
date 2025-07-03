// templates require header guards unlike macros
#pragma once

#include <cassert>
#include <iostream>
#include <format>
#include <type_traits>
#include <atomic>

/// Always on assert
/// terminate on fail: the world state is incorrect
/// NOTE do NOT use inside SIMD / GPU loops (in a loop invariant is iffy)
/// Use DEBUG_ASSERT if you need more expensive checks.
// TODO make vargs optional
#define ASSERT(condition, format_str, ...) \
  do { \
    if (!(condition)) { \
      std::cerr << std::format("\n*** ASSERTION FAILED ***\n"); \
      std::cerr << std::format("  Condition: {}\n", #condition); \
      std::cerr << std::format("  File:      {}\n", __FILE__); \
      std::cerr << std::format("  Line:      {}\n", __LINE__); \
      std::cerr << std::format("  Function:  {}\n", __func__); \
      std::cerr << std::format("  Details:   " format_str "\n", __VA_ARGS__); \
      std::cerr << std::format("**************************\n"); \
      std::abort(); \
    } \
  } while(0)

#define DEBUG_ASSERT(condition) assert(condition)

#define COMPILE_TIME_ASSERT(condition, message) static_assert(condition, message)

/// @desc wrap a function call to expect error thrown block
/// succeeds only if that error is thrown (children are accepted)
/// @param fn a function without arguments to call
/// @param error_type the class of the specific error to catch
// TODO add easier way to pass fn arguments than using lambdas
#define ASSERT_SHOULD_THROW(fn, error_type) \
  do { \
    try { \
      fn(); \
    } catch (error_type const &) { \
      break; \
    }\
    std::abort(); \
  } while(0)

/// @desc disallow type coercion to unsigned int (size_t)
/// C relic but without this allows stupid stuff like Vector(-1) for max size or Vector(0.212) for segfault
/// template rather than a macro but similar utility
template<typename N>
void comp_assert_size_type(N) {
  static_assert(std::is_integral_v<N>, "only accepts integral types.");
  static_assert(!std::is_same_v<N, bool>, "does not accept boolean types.");
  // NOTE this might be bit pendatic since it forces using 1u instead of 1 similar to Rust et all 1.0 over 1
  // the alternative is to check >= 0
  static_assert(std::is_unsigned_v<N>, "only accepts unsigned integral types.");
}

#ifdef FORCE_NON_ATOMIC_TEST
    #define ATOMIC_TYPE(T) T
    #define ATOMIC_LOAD(var) (var)
    #define ATOMIC_LOAD_RELAX(var) (var)
    #define ATOMIC_STORE(var, val) (var = val)
    #define ATOMIC_CAS(var, expected, desired) \
        ({ bool success = (var == *(expected)); if (success) var = desired; success; })
#else
    #define ATOMIC_TYPE(T) std::atomic<T>
    #define ATOMIC_LOAD(var) (var.load(std::memory_order_acquire))
    #define ATOMIC_LOAD_RELAX(var) (var.load(std::memory_order_relaxed))
    #define ATOMIC_STORE(var, val) (var.store(val, std::memory_order_release))
    #define ATOMIC_CAS(var, expected, desired) \
        (var.compare_exchange_weak(expected, desired, std::memory_order_release, std::memory_order_acquire))
#endif
