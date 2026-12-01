cmake_minimum_required(VERSION 3.16)
project(sdds_textDisplaySpike LANGUAGES CXX)

# header only; needs sdds
add_library(sdds_textDisplaySpike INTERFACE)

target_include_directories(sdds_textDisplaySpike INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
