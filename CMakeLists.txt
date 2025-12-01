cmake_minimum_required(VERSION 3.16)

project(SketchTo3D
    VERSION 0.2.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable Qt's automatic MOC processing for QObject-based classes.
set(CMAKE_AUTOMOC ON)

# Find Qt (prefer Qt 6, fall back to Qt 5) for the new GUI.
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets OpenGL)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets OpenGL)

# Core OpenGL library for fixed-function calls in the 3D view.
find_package(OpenGL REQUIRED)

# Source code lives in the src/ directory
add_subdirectory(src)

