cmake_minimum_required(VERSION 3.20)
project(embedded_sensor_core C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(sensor_core STATIC src/sensor_core.c)
target_include_directories(sensor_core PUBLIC src)
target_compile_options(sensor_core PRIVATE -Wall -Wextra -Werror)

enable_testing()
add_executable(sensor_tests tests/test_sensor_core.c)
target_link_libraries(sensor_tests PRIVATE sensor_core)
target_compile_options(sensor_tests PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME sensor_tests COMMAND sensor_tests)
