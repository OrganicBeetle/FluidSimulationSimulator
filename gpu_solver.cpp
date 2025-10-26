#include "gpu_solver.hpp"
#include "shader_manager.hpp"
#include <iostream>
#include <cstring>

GPUSolver::GPUSolver(int width, int height) 
    : window(nullptr), windowWidth(800), windowHeight(600), 
      gridWidth(width), gridHeight(height), currentBuffer(0) {
    timeStep = 0.02f;
    viscosity = 5.0f;
    alpha = viscosity * timeStep / (1.0f * 1.0f); // dx = 1
}

GPUSolver::~GPUSolver() {
    cleanup();
}

bool GPUSolver::initialize() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }
    
    // Configure GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    
    // Create window
    window = glfwCreateWindow(windowWidth, windowHeight, "Navier-Stokes GPU Solver", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync
    
    // Initialize GLEW
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return false;
    }
    
    // Check for compute shader support
    if (!GLEW_ARB_compute_shader) {
        std::cerr << "Compute shaders not supported!" << std::endl;
        return false;
    }
    
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;
    
    // Create textures
    velocityTexture[0] = createTexture(gridWidth, gridHeight, GL_RG32F);
    velocityTexture[1] = createTexture(gridWidth, gridHeight, GL_RG32F);
    pressureTexture[0] = createTexture(gridWidth, gridHeight, GL_R32F);
    pressureTexture[1] = createTexture(gridWidth, gridHeight, GL_R32F);
    divergenceTexture = createTexture(gridWidth, gridHeight, GL_R32F);
    
    // Initialize shader manager
    ShaderManager shaderManager;
    
    // Create compute shaders
    advectionShader = shaderManager.createComputeShader("advection", ShaderManager::ADVECTION_SHADER_SOURCE);
    diffusionShader = shaderManager.createComputeShader("diffusion", ShaderManager::DIFFUSION_SHADER_SOURCE);
    projectionShader = shaderManager.createComputeShader("projection", ShaderManager::PROJECTION_SHADER_SOURCE);
    boundaryShader = shaderManager.createComputeShader("boundary", ShaderManager::BOUNDARY_SHADER_SOURCE);
    forceShader = shaderManager.createComputeShader("force", ShaderManager::FORCE_SHADER_SOURCE);
    
    // Create compute programs
    advectionProgram = shaderManager.createComputeProgram("advection", advectionShader);
    diffusionProgram = shaderManager.createComputeProgram("diffusion", diffusionShader);
    projectionProgram = shaderManager.createComputeProgram("projection", projectionShader);
    boundaryProgram = shaderManager.createComputeProgram("boundary", boundaryShader);
    forceProgram = shaderManager.createComputeProgram("force", forceShader);
    
    if (!advectionProgram || !diffusionProgram || !projectionProgram || !boundaryProgram || !forceProgram) {
        std::cerr << "Failed to create compute programs" << std::endl;
        return false;
    }
    
    // Set up viewport
    glViewport(0, 0, windowWidth, windowHeight);
    
    std::cout << "GPU Solver initialized successfully!" << std::endl;
    return true;
}

GLuint GPUSolver::createTexture(int width, int height, GLenum format) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, 
                 (format == GL_RG32F) ? GL_RG : GL_RED, GL_FLOAT, nullptr);
    
    return texture;
}

void GPUSolver::cleanup() {
    if (velocityTexture[0]) glDeleteTextures(1, &velocityTexture[0]);
    if (velocityTexture[1]) glDeleteTextures(1, &velocityTexture[1]);
    if (pressureTexture[0]) glDeleteTextures(1, &pressureTexture[0]);
    if (pressureTexture[1]) glDeleteTextures(1, &pressureTexture[1]);
    if (divergenceTexture) glDeleteTextures(1, &divergenceTexture);
    
    if (advectionShader) glDeleteShader(advectionShader);
    if (diffusionShader) glDeleteShader(diffusionShader);
    if (projectionShader) glDeleteShader(projectionShader);
    if (boundaryShader) glDeleteShader(boundaryShader);
    if (forceShader) glDeleteShader(forceShader);
    
    if (advectionProgram) glDeleteProgram(advectionProgram);
    if (diffusionProgram) glDeleteProgram(diffusionProgram);
    if (projectionProgram) glDeleteProgram(projectionProgram);
    if (boundaryProgram) glDeleteProgram(boundaryProgram);
    if (forceProgram) glDeleteProgram(forceProgram);
    
    if (window) {
        glfwDestroyWindow(window);
        glfwTerminate();
    }
}

void GPUSolver::swapBuffers() {
    currentBuffer = 1 - currentBuffer;
}

void GPUSolver::applyForces() {
    // This will be implemented with user interaction
    // For now, we'll add a simple force in the center
    glUseProgram(forceProgram);
    
    glBindImageTexture(0, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
    
    glUniform2f(glGetUniformLocation(forceProgram, "forcePosition"), gridWidth * 0.5f, gridHeight * 0.5f);
    glUniform2f(glGetUniformLocation(forceProgram, "forceVector"), 2.0f, 0.0f);
    glUniform1f(glGetUniformLocation(forceProgram, "forceRadius"), 10.0f);
    glUniform1i(glGetUniformLocation(forceProgram, "width"), gridWidth);
    glUniform1i(glGetUniformLocation(forceProgram, "height"), gridHeight);
    
    glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void GPUSolver::diffuse() {
    for (int iter = 0; iter < 25; iter++) {
        glUseProgram(diffusionProgram);
        
        glBindImageTexture(0, velocityTexture[1 - currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
        glBindImageTexture(1, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RG32F);
        
        glUniform1f(glGetUniformLocation(diffusionProgram, "alpha"), alpha);
        glUniform1i(glGetUniformLocation(diffusionProgram, "width"), gridWidth);
        glUniform1i(glGetUniformLocation(diffusionProgram, "height"), gridHeight);
        
        glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        
        swapBuffers();
    }
}

void GPUSolver::advect() {
    glUseProgram(advectionProgram);
    
    glBindImageTexture(0, velocityTexture[1 - currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
    glBindImageTexture(1, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RG32F);
    
    glUniform1f(glGetUniformLocation(advectionProgram, "dt"), timeStep);
    glUniform1i(glGetUniformLocation(advectionProgram, "width"), gridWidth);
    glUniform1i(glGetUniformLocation(advectionProgram, "height"), gridHeight);
    
    glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    
    swapBuffers();
}

void GPUSolver::project() {
    // Solve pressure field using Jacobi iteration
    for (int iter = 0; iter < 20; iter++) {
        glUseProgram(projectionProgram);
        
        glBindImageTexture(0, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
        glBindImageTexture(1, pressureTexture[0], 0, GL_FALSE, 0, GL_READ_WRITE, GL_R32F);
        glBindImageTexture(2, divergenceTexture, 0, GL_FALSE, 0, GL_READ_WRITE, GL_R32F);
        
        glUniform1i(glGetUniformLocation(projectionProgram, "width"), gridWidth);
        glUniform1i(glGetUniformLocation(projectionProgram, "height"), gridHeight);
        
        glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        
        // Apply boundary conditions
        glUseProgram(boundaryProgram);
        glBindImageTexture(0, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
        glBindImageTexture(1, pressureTexture[0], 0, GL_FALSE, 0, GL_READ_WRITE, GL_R32F);
        
        glUniform1i(glGetUniformLocation(boundaryProgram, "width"), gridWidth);
        glUniform1i(glGetUniformLocation(boundaryProgram, "height"), gridHeight);
        glUniform1i(glGetUniformLocation(boundaryProgram, "boundaryType"), 0); // Scalar
        
        glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    }
    
    // Apply velocity boundary conditions
    glUseProgram(boundaryProgram);
    glBindImageTexture(0, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
    
    glUniform1i(glGetUniformLocation(boundaryProgram, "width"), gridWidth);
    glUniform1i(glGetUniformLocation(boundaryProgram, "height"), gridHeight);
    glUniform1i(glGetUniformLocation(boundaryProgram, "boundaryType"), 1); // X-component
    
    glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    
    glUniform1i(glGetUniformLocation(boundaryProgram, "boundaryType"), 2); // Y-component
    glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void GPUSolver::uploadVelocityData(const std::vector<std::vector<Vec>>& velocities) {
    // Convert Vec data to float array
    std::vector<float> data(gridWidth * gridHeight * 2);
    for (int i = 0; i < gridHeight; i++) {
        for (int j = 0; j < gridWidth; j++) {
            int index = (i * gridWidth + j) * 2;
            data[index] = velocities[i][j].x;
            data[index + 1] = velocities[i][j].y;
        }
    }
    
    glBindTexture(GL_TEXTURE_2D, velocityTexture[currentBuffer]);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, gridWidth, gridHeight, GL_RG, GL_FLOAT, data.data());
}

void GPUSolver::downloadVelocityData(std::vector<std::vector<Vec>>& velocities) {
    std::vector<float> data(gridWidth * gridHeight * 2);
    
    glBindTexture(GL_TEXTURE_2D, velocityTexture[currentBuffer]);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RG, GL_FLOAT, data.data());
    
    for (int i = 0; i < gridHeight; i++) {
        for (int j = 0; j < gridWidth; j++) {
            int index = (i * gridWidth + j) * 2;
            velocities[i][j] = Vec(data[index], data[index + 1]);
        }
    }
}

void GPUSolver::render() {
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Simple rendering - just display the velocity field as a texture
    glBindTexture(GL_TEXTURE_2D, velocityTexture[currentBuffer]);
    
    // Draw a full-screen quad with the velocity texture
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glEnd();
    
    glfwSwapBuffers(window);
}

bool GPUSolver::shouldClose() {
    return glfwWindowShouldClose(window);
}

void GPUSolver::pollEvents() {
    glfwPollEvents();
}

void GPUSolver::addForce(int x, int y, float fx, float fy) {
    glUseProgram(forceProgram);
    
    glBindImageTexture(0, velocityTexture[currentBuffer], 0, GL_FALSE, 0, GL_READ_WRITE, GL_RG32F);
    
    glUniform2f(glGetUniformLocation(forceProgram, "forcePosition"), (float)x, (float)y);
    glUniform2f(glGetUniformLocation(forceProgram, "forceVector"), fx, fy);
    glUniform1f(glGetUniformLocation(forceProgram, "forceRadius"), 5.0f);
    glUniform1i(glGetUniformLocation(forceProgram, "width"), gridWidth);
    glUniform1i(glGetUniformLocation(forceProgram, "height"), gridHeight);
    
    glDispatchCompute((gridWidth + 15) / 16, (gridHeight + 15) / 16, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void GPUSolver::addDye(int x, int y, float intensity) {
    // Dye implementation would go here
    // For now, we'll just add a small force
    addForce(x, y, 0.0f, intensity * 0.1f);
}
