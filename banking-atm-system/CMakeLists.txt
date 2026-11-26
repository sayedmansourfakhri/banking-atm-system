cmake_minimum_required(VERSION 3.10)
project(BankingATMSystem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SOURCES src/*.cpp)
add_executable(bank ${SOURCES})
target_include_directories(bank PRIVATE include)

if(MSVC)
    target_compile_options(bank PRIVATE /W4)
else()
    target_compile_options(bank PRIVATE -Wall -Wextra -Wpedantic)
endif()
