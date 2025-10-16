cmake_minimum_required(VERSION 3.31)
project(tsa_test)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 11)

# Original C++ target
add_executable(tsa_test main.cpp)

# Thread Safety Analysis C example
add_executable(tsa_locking_order tsa_locking_order.c)

# Enable Thread Safety Analysis warnings for Clang
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(tsa_locking_order PRIVATE -Wthread-safety)
endif()

# Link pthread library
find_package(Threads REQUIRED)
target_link_libraries(tsa_locking_order Threads::Threads)
