#include <concepts>    // For std::same_as, requires
#include <type_traits> // For std::declval (used in requires clause)
#include <iostream>
#include <array>
#include <vector>
#include <stdexcept>   // For exceptions in buffer implementations
//
// LIFO_Buffer Concept Definition
// B: The type of the buffer implementation itself
// T: The type of the elements stored in the buffer
template <typename B, typename T>
concept LIFO_Buffer = requires(B buffer, const B const_buffer, T value) {
    // 1. `is_empty()`: Must be a const method, return bool, and be noexcept.
    { const_buffer.is_empty() } -> std::same_as<bool>;
    requires noexcept(const_buffer.is_empty());

    // 2. `is_full()`: Must be a const method, return bool, and be noexcept.
    //    Note: For dynamic buffers like std::vector, this might always return false,
    //    but the signature must still exist.
    { const_buffer.is_full() } -> std::same_as<bool>;
    requires noexcept(const_buffer.is_full());

    // 3. `push(const T&)`: Must take a const T reference and return void.
    //    This allows pushing lvalue references.
    { buffer.push(std::declval<const T&>()) } -> std::same_as<void>;

    // 4. `push(T&&)`: Must take a T rvalue reference and return void.
    //    This allows efficient moving of temporary objects.
    // { buffer.push(std::declval<T&&>()) } -> std::same_as<void>;

    // 5. `head()`: Must be a const method, return a const T reference.
    //    Accesses the top element without removing it.
    { const_buffer.head() } -> std::same_as<const T&>;

    // 6. `pop()`: Must be a non-const method, return void.
    //    Removes the top element.
    { buffer.pop() } -> std::same_as<void>;
};
