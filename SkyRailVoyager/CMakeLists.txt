cmake_minimum_required(VERSION 3.16)
project(SkyRailVoyager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# agar karakter Unicode (\u2708, \u2192, dst.) tampil benar di MSVC
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Bisa Qt6 maupun Qt5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(SkyRailVoyager
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/Engine.h
    src/Engine.cpp
    src/DataStore.h
    src/DataStore.cpp
    src/Models.h
    src/Sorting.h
    src/Searching.h
    src/Graph.h
    src/Heap.h
    src/Stack.h
    src/Queue.h
    src/BST.h
)

target_link_libraries(SkyRailVoyager PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
