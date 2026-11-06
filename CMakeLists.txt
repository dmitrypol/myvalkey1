cmake_minimum_required(VERSION 3.20)
project(myvalkey C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Build every .c file in src/. CONFIGURE_DEPENDS re-runs CMake when files are added or removed.
file(GLOB SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.c)
add_executable(myvalkey-server ${SOURCES})
target_compile_options(myvalkey-server PRIVATE -Wall -Wextra -Werror)

enable_testing()
add_test(NAME integration
         COMMAND tclsh ${CMAKE_SOURCE_DIR}/tests/integration_test.tcl $<TARGET_FILE:myvalkey-server>)
