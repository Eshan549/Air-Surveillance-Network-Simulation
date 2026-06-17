cmake_minimum_required(VERSION 3.16)
project(AirSurveillanceNetwork LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(console_smoke_test console_smoke_test.cpp)

target_include_directories(console_smoke_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
    add_executable(air_surveillance WIN32 windows_ui.cpp)
    target_include_directories(air_surveillance PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()
