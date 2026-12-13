cmake_minimum_required(VERSION 3.16)
project(FindItGui CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Same modules as the console app, plus the no-I/O claims core and the GUI.
add_executable(findit_gui
    gui/gui_main.cpp
    claims_core.cpp
    claims_admin.cpp
    storage.cpp
    validation.cpp
    search.cpp)
target_include_directories(findit_gui PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(findit_gui PRIVATE Qt6::Widgets)
