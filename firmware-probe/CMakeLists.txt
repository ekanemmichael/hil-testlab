cmake_minimum_required(VERSION 3.20)
project(hil_firmware_probe LANGUAGES CXX)

add_library(hil_packet INTERFACE)
target_include_directories(hil_packet INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hil_packet INTERFACE cxx_std_20)

add_executable(hil_packet_tests tests/hil_packet_tests.cpp)
target_link_libraries(hil_packet_tests PRIVATE hil_packet)

add_executable(hil_packet_cli tools/hil_packet_cli.cpp)
target_link_libraries(hil_packet_cli PRIVATE hil_packet)

enable_testing()
add_test(NAME hil_packet_tests COMMAND hil_packet_tests)
