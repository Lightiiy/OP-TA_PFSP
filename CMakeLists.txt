cmake_minimum_required(VERSION 4.1)
project(projects)

set(CMAKE_CXX_STANDARD 20)

add_executable(projects main.cpp
        PFSP_Structures/PFSP_Structures.h
        PFSP_Structures/PFSP_structures.cpp)
