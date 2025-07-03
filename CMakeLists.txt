# Minimum required CMake version (e.g., 3.18 is good for modern features)
cmake_minimum_required(VERSION 3.18)

# Define the project name and supported languages
project(DataStructures LANGUAGES CXX)

# Specify the C++ standard
# Use CXX_STANDARD and CXX_STANDARD_REQUIRED to enforce C++20
set(CMAKE_CXX_STANDARD 20)           # Request C++20 standard
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # Make C++20 requirement strict
set(CMAKE_CXX_EXTENSIONS OFF)        # Optional: Disable compiler extensions

if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  # setting compiler flags manually so doesn't work
  message(WARN "We don't support MS Visual Studio")
endif()

list(APPEND FLAGS 
  "-Wall"
  "-Wextra"
  "-pedantic"
  # Make sure we are using atomics
  "-UFORCE_NON_ATOMIC_TEST"
)

add_executable(test_thread_race src/test_thread_race.cpp)
target_compile_options(test_thread_race PRIVATE "${FLAGS}")

add_executable(test_pointer_passing src/test_pointer_passing.cpp)
target_compile_options(test_pointer_passing PRIVATE "${FLAGS}")
target_link_libraries(test_pointer_passing PRIVATE atomic)

add_executable(test_data_structures src/test_data_structures.cpp)
target_compile_options(test_data_structures PRIVATE "${FLAGS}")

add_executable(test_pointers src/test_pointers.cpp)
target_compile_options(test_pointers PRIVATE "${FLAGS}")

add_executable(test_stack src/test_stack.cpp)
target_compile_options(test_stack PRIVATE "${FLAGS}")
target_link_libraries(test_stack PRIVATE atomic)

# debug compilers
if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  # using Clang
  message(STATUS "Using Clang compiler")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  # using GCC
  message(STATUS "Using GCC compiler")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
  # using Intel C++
  message(STATUS "Using Intel C++ compiler")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  # using Visual Studio C++
  message(STATUS "Using MSVC compiler")
endif()
