project(MatchingEngine)

include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/Common/include)

# Find threads package for threading
find_package(Threads REQUIRED)

add_executable(MatchingEngine 
    src/MatchingEngine.cpp 
    src/OrderBook.cpp 
    main.cpp
)

target_link_libraries(MatchingEngine Common Threads::Threads)
