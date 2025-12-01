set(SRC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

find_package(OpenCV REQUIRED)

add_executable(sketch_to_3d
    ${SRC_ROOT}/main.cpp
    ${SRC_ROOT}/core/contour.cpp
    ${SRC_ROOT}/core/mesh.cpp
    ${SRC_ROOT}/core/contour_extraction.cpp
    ${SRC_ROOT}/core/contour_simplification.cpp
    ${SRC_ROOT}/core/mesh_generation.cpp
    ${SRC_ROOT}/io/obj_export.cpp
    ${SRC_ROOT}/rendering/camera.cpp
    ${SRC_ROOT}/ui/main_window.cpp
    ${SRC_ROOT}/ui/mesh_view_widget.cpp
    ${SRC_ROOT}/ui/sketch_canvas_widget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../include/ui/main_window.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../include/ui/mesh_view_widget.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../include/ui/sketch_canvas_widget.hpp
)

target_include_directories(sketch_to_3d PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(sketch_to_3d PRIVATE
    ${OpenCV_LIBS}
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::OpenGL
    OpenGL::GL
)

# Headless C++ service used by the new React frontend.
add_executable(sketch3d_service
    ${SRC_ROOT}/service/api.cpp
    ${SRC_ROOT}/service/main.cpp
    ${SRC_ROOT}/core/contour.cpp
    ${SRC_ROOT}/core/mesh.cpp
    ${SRC_ROOT}/core/contour_extraction.cpp
    ${SRC_ROOT}/core/contour_simplification.cpp
    ${SRC_ROOT}/core/mesh_generation.cpp
    ${SRC_ROOT}/io/obj_export.cpp
    ${SRC_ROOT}/rendering/camera.cpp
)

target_include_directories(sketch3d_service PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(sketch3d_service PRIVATE
    ${OpenCV_LIBS}
)
