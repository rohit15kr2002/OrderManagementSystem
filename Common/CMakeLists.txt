project(Common)

include_directories(include)

add_library(Common 
    src/Common.cpp
    include/DataStructs.h
    include/Message.h
    include/Interfaces.h
    include/Mocks.h
    include/FileMessageQueue.h
)

target_include_directories(Common PUBLIC include)
