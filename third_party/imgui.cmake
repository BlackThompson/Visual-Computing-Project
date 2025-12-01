cmake_minimum_required(VERSION 3.16)

# Simple helper to add Dear ImGui from source files you place under third_party/imgui
# This keeps imgui as part of the project without requiring a system-wide install.

# Define IMGUI_DIR once, based on the location of this file, so calls from src/ still
# point to third_party/imgui.
set(IMGUI_DIR ${CMAKE_CURRENT_LIST_DIR}/imgui)

function(add_imgui_library TARGET_NAME)
    set(IMGUI_SOURCES
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_demo.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    add_library(${TARGET_NAME} ${IMGUI_SOURCES})
    target_include_directories(${TARGET_NAME} PUBLIC
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
    )
endfunction()


