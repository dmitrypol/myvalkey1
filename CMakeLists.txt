cmake_minimum_required(VERSION 3.20)
project(myvalkey C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(myvalkey-server src/main.c)
target_compile_options(myvalkey-server PRIVATE -Wall -Wextra -Werror)

enable_testing()
add_test(NAME integration
         COMMAND tclsh ${CMAKE_SOURCE_DIR}/tests/integration_test.tcl $<TARGET_FILE:myvalkey-server>)
