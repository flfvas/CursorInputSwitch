cmake_minimum_required(VERSION 3.16)
project(CursorInputSwitch VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

add_executable(CursorInputSwitch WIN32
    main.cpp
    inputswitcher.h
    inputswitcher.cpp
)

target_link_libraries(CursorInputSwitch
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

if(WIN32)
    target_link_libraries(CursorInputSwitch user32)
    # 设置为Windows子系统，不显示控制台
    set_target_properties(CursorInputSwitch PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
