cmake_minimum_required(VERSION 3.10)
project(TradingSystem)

set(CMAKE_CXX_STANDARD 17)

# Common library
add_subdirectory(Common)

# Console Applications
add_subdirectory(MatchingEngine)
add_subdirectory(OMS)
add_subdirectory(RMS)
add_subdirectory(Gateway)
add_subdirectory(OrderGenerator)
