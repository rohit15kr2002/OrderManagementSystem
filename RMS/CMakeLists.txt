project(RMS)

include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/Common/include)

find_package(Threads REQUIRED)

add_executable(RMS 
    src/RiskEngine.cpp 
    main.cpp
)

target_link_libraries(RMS Common Threads::Threads)
