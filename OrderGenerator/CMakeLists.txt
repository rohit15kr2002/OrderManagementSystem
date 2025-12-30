project(OrderGenerator)

include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/Common/include)

find_package(Threads REQUIRED)

add_executable(OrderGenerator 
    main.cpp
)

target_link_libraries(OrderGenerator Common Threads::Threads)
