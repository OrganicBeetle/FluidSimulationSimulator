#pragma once

#include "grid.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <string>

class GPUSolver {
private:
    // OpenGL context and window
    GLFWwindow* window;
    int windowWidth, windowHeight;
    
    // GPU textures for velocity fields
    GLuint velocityTexture[2];  // Ping-pong buffers
    GLuint pressureTexture[2];  // Ping-pong buffers for pressure
    GLuint divergenceTexture;   // Divergence field
    
    // Compute shaders
    GLuint advectionShader;
    GLuint diffusionShader;
    GLuint projectionShader;
    GLuint boundaryShader;
    GLuint forceShader;
    
    // Shader programs
    GLuint advectionProgram;
    GLuint diffusionProgram;
    GLuint projectionProgram;
    GLuint boundaryProgram;
    GLuint forceProgram;
    
    // Grid dimensions
    int gridWidth, gridHeight;
    
    // Simulation parameters
    float timeStep;
    float viscosity;
    float alpha;
    
    // Current buffer index (for ping-pong)
    int currentBuffer;
    
    // Helper functions
    GLuint createTexture(int width, int height, GLenum format);
    GLuint createComputeShader(const std::string& source);
    GLuint createComputeProgram(GLuint shader);
    void swapBuffers();
    
public:
    GPUSolver(int width, int height);
    ~GPUSolver();
    
    // Initialization
    bool initialize();
    void cleanup();
    
    // GPU simulation steps
    void applyForces();
    void diffuse();
    void advect();
    void project();
    
    // Data transfer
    void uploadVelocityData(const std::vector<std::vector<Vec>>& velocities);
    void downloadVelocityData(std::vector<std::vector<Vec>>& velocities);
    
    // Rendering
    void render();
    bool shouldClose();
    void pollEvents();
    
    // User interaction
    void addForce(int x, int y, float fx, float fy);
    void addDye(int x, int y, float intensity);
    
    // Getters
    int getWidth() const { return gridWidth; }
    int getHeight() const { return gridHeight; }
};
