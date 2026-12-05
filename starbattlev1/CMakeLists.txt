cmake_minimum_required(VERSION 4.3)
project(starbattlev1)

set(CMAKE_CXX_STANDARD 14)

include_directories(.)

add_executable(starbattlev1
        starbattle-provided.h
        starbattle.cpp)
