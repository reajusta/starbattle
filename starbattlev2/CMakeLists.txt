cmake_minimum_required(VERSION 4.3)
project(starbattlev2)

set(CMAKE_CXX_STANDARD 14)

include_directories(.)

add_executable(starbattlev2
        starbattle-provided.h
        starbattle.cpp)
