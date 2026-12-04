cmake_minimum_required(VERSION 3.16)
project(jocky_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB_RECURSE FRONTEND_SRC "src/frontend/*.cpp")
file(GLOB_RECURSE MIDDLEEND_SRC "src/middleend/*.cpp")
file(GLOB_RECURSE BACKEND_SRC "src/backend/*.cpp")

add_executable(jocky
    src/main.cpp
    ${FRONTEND_SRC}
    ${MIDDLEEND_SRC}
    ${BACKEND_SRC}
)

add_library(jocky_runtime STATIC runtime/jocky_runtime.cpp)
if(WIN32)
    target_link_libraries(jocky_runtime PRIVATE bcrypt advapi32)
endif()