cmake_minimum_required(VERSION 3.16)
project(ModernCalculator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/calculator.cpp
    src/calculator.h
)

target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets)
