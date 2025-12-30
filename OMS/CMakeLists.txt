project(OMS)

include_directories(include)
include_directories(${CMAKE_SOURCE_DIR}/Common/include)

find_package(Threads REQUIRED)

# Exclude Windows specific files if on Linux to allow compilation of logic
if(WIN32)
    set(OMS_SOURCES
        src/OrderManager.cpp
        src/IOCPNetwork.cpp
        main.cpp
    )
    add_definitions(-D_WIN32_WINNT=0x0601)
else()
    # Mocking or Excluding IOCP for Linux build
    set(OMS_SOURCES
        src/OrderManager.cpp
        # src/IOCPNetwork.cpp # Exclude IO
        main.cpp
    )
endif()

add_executable(OMS ${OMS_SOURCES})

target_link_libraries(OMS Common Threads::Threads)
if(WIN32)
    target_link_libraries(OMS ws2_32) # Winsock
endif()
