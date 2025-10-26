cmake_minimum_required(VERSION 3.16)
project(NavierStokesSolver)

set(CMAKE_CXX_STANDARD 17)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

# Include directories
include_directories(${OPENGL_INCLUDE_DIRS})

# Add executables
add_executable(NavierStokesSolver
        main.cpp
        grid.cpp
        coords.cpp
)

add_executable(NavierStokesSolverGPU
        main_gpu.cpp
        grid.cpp
        coords.cpp
        gpu_solver.cpp
        shader_manager.cpp
)

# Link libraries
target_link_libraries(NavierStokesSolverGPU 
    ${OPENGL_LIBRARIES}
    glfw
    GLEW::GLEW
)

# Set C++ standard
target_compile_features(NavierStokesSolver PRIVATE cxx_std_17)
target_compile_features(NavierStokesSolverGPU PRIVATE cxx_std_17)

# Raylib-based visualizer
find_package(raylib QUIET)
if (raylib_FOUND)
        include_directories(${raylib_INCLUDE_DIRS})
        add_executable(NavierStokesVisualizer
                main_visualizer.cpp
                raylib_visualizer.cpp
                grid.cpp
                coords.cpp
        )
        target_link_libraries(NavierStokesVisualizer PRIVATE ${raylib_LIBRARIES})
        target_compile_features(NavierStokesVisualizer PRIVATE cxx_std_17)
else()
        message(STATUS "raylib not found; NavierStokesVisualizer target will not be created. Install raylib or set raylib_DIR to enable it.")
endif()