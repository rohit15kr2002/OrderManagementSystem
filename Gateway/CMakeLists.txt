project(Gateway)

include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/Common/include)

find_package(Threads REQUIRED)

add_executable(Gateway 
    main.cpp
)

target_link_libraries(Gateway Common Threads::Threads)
