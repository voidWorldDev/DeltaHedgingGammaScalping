cmake_minimum_required(VERSION 3.15)
project(DeltaHedgeSimulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)

set(SOURCES
    src/market.cpp
    src/options.cpp
    src/portfolio.cpp
    src/hedger.cpp
    src/analyzer.cpp
    src/main.cpp
)

add_executable(delta_hedge ${SOURCES})

target_compile_options(delta_hedge PRIVATE -Wall -Wextra -O2)