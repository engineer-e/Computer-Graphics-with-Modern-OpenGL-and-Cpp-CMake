cmake_minimum_required(VERSION 3.25)

project(
    ComputerGraphics
    VERSION 1.0.0
    LANGUAGES CXX
)

# ------------------------------------------------------------
# C++ Standard
# ------------------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------
# Find dependencies
# ------------------------------------------------------------

find_package(OpenGL REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

# ------------------------------------------------------------
# Executable
# ------------------------------------------------------------

add_executable(
    ComputerGraphics

    src/main.cpp
)

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------

target_include_directories(
    ComputerGraphics
    PRIVATE

    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ------------------------------------------------------------
# Link libraries
# ------------------------------------------------------------

target_link_libraries(
    ComputerGraphics
    PRIVATE

    OpenGL::GL
    GLEW::GLEW
    glfw
    glm::glm
    assimp::assimp
)

# ------------------------------------------------------------
# Copy shaders
# ------------------------------------------------------------

add_custom_command(
    TARGET ComputerGraphics
    POST_BUILD

    COMMAND
        ${CMAKE_COMMAND} -E copy_directory

        ${CMAKE_CURRENT_SOURCE_DIR}/shaders

        $<TARGET_FILE_DIR:ComputerGraphics>/shaders
)

# ------------------------------------------------------------
# Copy assets
# ------------------------------------------------------------

add_custom_command(
    TARGET ComputerGraphics
    POST_BUILD

    COMMAND
        ${CMAKE_COMMAND} -E copy_directory

        ${CMAKE_CURRENT_SOURCE_DIR}/assets

        $<TARGET_FILE_DIR:ComputerGraphics>/assets
)

# ------------------------------------------------------------
# Compiler warnings
# ------------------------------------------------------------

if(MSVC)

    target_compile_options(
        ComputerGraphics
        PRIVATE

        /W4
        /permissive-
    )

else()

    target_compile_options(
        ComputerGraphics
        PRIVATE

        -Wall
        -Wextra
        -Wpedantic
    )

endif()