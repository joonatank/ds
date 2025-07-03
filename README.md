# README

## TOC

TODO

## Description

This repo has the following parts

1. Simple Lock free queue implementations.
2. Traditional data structure implementations.
3. Synchronisation primitives
4. Simple Unit testing framework and helper macros.

### Lock free queues

Both templated and non templated implementations.
Why both?
- non templated is easier debug and write test cases for
- templated provides type safety while not relaying on dynamic dispatch

#### Channels

Channels are implemented on top of the lock free queues.
Providing safer and easier user interface for passing data between threads.

Channels doesn't allow copy / move due to dangers moving them to other threads
e.g. moving to worker thread that finishes before the main thread (typical),
but the main thread still holds a dangling buffer handler.
They allow splitting into read and write buffer handlers that can be moved to threads.

### Traditional data structures

1. Vector (dynamic array)
2. Ringbuffer
3. List

### Synchronisation primitives

1. Mutex
2. Spinlock

These are primarily used for testing and reference for the queues.

### Unit testing framework

`EXPECT_*` macros.

Simple to use, LSP works for macros better than templates.
Single function call runs all test cases defined in included files.
Provides a report split by test case -> failed expects.

#### Other utilities

`ASSERT` macro used for runtime state checks for things that should never happen.

`comp_time_assert` used for enforcing strict type casting (e.g. disallow coercion from `-1` or `0.1` to type `size_t`).

## How to use

TODO

## Organisation

Naming conventions for executables / source code

- `demo_` is a short use case demo.
- `test_` is a test set using the simple test runner.
- `*.test.cpp` files contain tests related to that class / file.

Test cases try to cover all implemented functions and types that are supported,
because C++ templates are not compiled unless they are used.
