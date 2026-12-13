cmake_minimum_required(VERSION 3.16)
project(AttendanceApp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/utf-8)   # عشان النصوص العربية في الكود
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort Sql)

add_executable(AttendanceApp
    main.cpp
    mainwindow.h
    mainwindow.cpp
    resources.qrc
)

target_link_libraries(AttendanceApp PRIVATE Qt6::Widgets Qt6::SerialPort Qt6::Sql)

if(WIN32)
    set_target_properties(AttendanceApp PROPERTIES WIN32_EXECUTABLE ON)
endif()
