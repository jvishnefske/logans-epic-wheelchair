# Host-side unit tests for the Arduino sketches, against the fakes in
# fakes/ (Arduino core and Wave Shield library). Not part of the firmware
# build, which the Arduino IDE does.
#   cmake -S tests -B build && cmake --build build && ctest --test-dir build
# -DCOVERAGE=ON adds gcc --coverage, for gcovr.
cmake_minimum_required(VERSION 3.16)
project(logans_epic_wheelchair_tests CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(COVERAGE "Build with gcc --coverage" OFF)
if(COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

set(SKETCH ${CMAKE_CURRENT_SOURCE_DIR}/../arduino-code/controls)

add_library(fake_arduino STATIC fakes/fake_arduino.cpp)
target_include_directories(fake_arduino PUBLIC fakes ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(test_tasks test_tasks.cpp)
target_include_directories(test_tasks PRIVATE ${SKETCH})
target_link_libraries(test_tasks PRIVATE fake_arduino)

# controls.ino is C++ as the Arduino IDE compiles it; like the IDE (which
# passes -fpermissive) this lets its string literals bind to char *.
find_package(Threads REQUIRED)
add_executable(test_controls test_controls.cpp)
target_include_directories(test_controls PRIVATE ${SKETCH})
target_link_libraries(test_controls PRIVATE fake_arduino Threads::Threads)
target_compile_options(test_controls PRIVATE -Wno-write-strings)

enable_testing()
add_test(NAME tasks COMMAND test_tasks)
add_test(NAME controls COMMAND test_controls)
