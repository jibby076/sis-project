cmake_minimum_required(VERSION 3.16)
project(sis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED libpqxx)

# Everything except main(), shared by the application and the tests.
add_library(sis_core STATIC
  src/cli.cpp
  src/database.cpp
  src/logger.cpp
  src/repository.cpp
  src/validation.cpp)
target_include_directories(sis_core PUBLIC include ${PQXX_INCLUDE_DIRS})
target_link_libraries(sis_core PUBLIC ${PQXX_LIBRARIES})
target_compile_options(sis_core PRIVATE -Wall -Wextra)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)

enable_testing()
add_executable(sis_tests tests/tests.cpp)
target_link_libraries(sis_tests PRIVATE sis_core)
add_test(NAME unit COMMAND sis_tests unit)
add_test(NAME integration COMMAND sis_tests integration)
