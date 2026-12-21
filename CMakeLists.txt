cmake_minimum_required(VERSION 3.10)
project(proj8)

set(CMAKE_CXX_STANDARD 17)

add_library(glad STATIC ../../glad/src/glad.c)
target_include_directories(glad PUBLIC ../../glad/include)

# ── ImGui ──────────────────────────────────────────
set(IMGUI_DIR ../../imgui-master)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
target_link_libraries(imgui glfw)
# ───────────────────────────────────────────────────

find_package(glfw3 REQUIRED)

add_executable(proj8 src/main.cpp src/particle.cpp)

target_include_directories(proj8 PRIVATE ../../glm)

target_link_libraries(proj8
    glad
    glfw
    imgui
    ${CMAKE_DL_LIBS}
)