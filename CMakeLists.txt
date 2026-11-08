cmake_minimum_required(VERSION 3.11)
project(https_frame)
add_executable(${CMAKE_PROJECT_NAME} src/main.cpp)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC src)
