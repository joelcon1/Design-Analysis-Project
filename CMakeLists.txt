cmake_minimum_required(VERSION 3.20)

project(FGCUCampusRoutes)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(FGCUCampusRoutes main.cpp)

configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/fgcu_campus.csv
        ${CMAKE_CURRENT_BINARY_DIR}/fgcu_campus.csv
        COPYONLY
)