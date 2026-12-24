cmake_minimum_required(VERSION 3.10)

project(OUTBREAK VERSION 1.0)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "-g")

set(SOURCES
    main.cpp
    ContactTree.cpp
    TriageAVL.cpp
    Outbreak.cpp
)

set(HEADERS
    Person.h
    GroupNode.h
    ContactTree.h
    TriageAVL.h
    Outbreak.h
)

add_executable(outbreak ${SOURCES} ${HEADERS})
target_include_directories(outbreak PRIVATE ${CMAKE_SOURCE_DIR})
