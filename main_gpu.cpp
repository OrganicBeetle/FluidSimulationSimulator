#include "gpu_solver.hpp"
#include "grid.hpp"
#include <iostream>
#include <chrono>

int main() {
    const int gridWidth = 256;
    const int gridHeight = 256;
    
    // Initialize GPU solver
    GPUSolver gpuSolver(gridWidth, gridHeight);
    if (!gpuSolver.initialize()) {
        std::cerr << "Failed to initialize GPU solver" << std::endl;
        return 1;
    }
    
    // Initialize CPU grid for comparison
    grid cpuGrid;
    cpuGrid.init();
    
    std::cout << "Starting GPU-accelerated fluid simulation..." << std::endl;
    std::cout << "Grid size: " << gridWidth << "x" << gridHeight << std::endl;
    std::cout << "Press ESC to exit, click and drag to add forces" << std::endl;
    
    auto lastTime = std::chrono::high_resolution_clock::now();
    int frameCount = 0;
    
    // Main simulation loop
    while (!gpuSolver.shouldClose()) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;
        
        // Handle input
        gpuSolver.pollEvents();
        
        // Check for ESC key
        if (glfwGetKey(gpuSolver.window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            break;
        }
        
        // Handle mouse input for force injection
        static bool mousePressed = false;
        static double lastMouseX = 0, lastMouseY = 0;
        
        double mouseX, mouseY;
        glfwGetCursorPos(gpuSolver.window, &mouseX, &mouseY);
        
        // Convert screen coordinates to grid coordinates
        int gridX = (int)(mouseX / gpuSolver.getWidth() * gridWidth);
        int gridY = (int)(mouseY / gpuSolver.getHeight() * gridHeight);
        
        if (glfwGetMouseButton(gpuSolver.window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            if (mousePressed) {
                // Add force based on mouse movement
                float forceX = (mouseX - lastMouseX) * 0.1f;
                float forceY = (mouseY - lastMouseY) * 0.1f;
                gpuSolver.addForce(gridX, gridY, forceX, forceY);
            }
            mousePressed = true;
        } else {
            mousePressed = false;
        }
        
        lastMouseX = mouseX;
        lastMouseY = mouseY;
        
        // Run simulation steps
        gpuSolver.applyForces();
        gpuSolver.diffuse();
        gpuSolver.advect();
        gpuSolver.project();
        
        // Render
        gpuSolver.render();
        
        frameCount++;
        if (frameCount % 60 == 0) {
            std::cout << "FPS: " << (1.0f / deltaTime) << std::endl;
        }
    }
    
    std::cout << "Simulation completed. Total frames: " << frameCount << std::endl;
    
    return 0;
}
