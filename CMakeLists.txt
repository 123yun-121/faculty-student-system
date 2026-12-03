cmake_minimum_required(VERSION 3.16)
project(faculty_student_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE SMS_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/src/core/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/service/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/ui/*.cpp")

add_executable(sms src/main.cpp ${SMS_SOURCES})
target_include_directories(sms PRIVATE include)

set_target_properties(sms PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
