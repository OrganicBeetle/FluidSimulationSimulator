#include "shader_manager.hpp"
#include <fstream>
#include <iostream>

ShaderManager::ShaderManager() {
}

ShaderManager::~ShaderManager() {
    cleanup();
}

GLuint ShaderManager::createComputeShader(const std::string& name, const std::string& source) {
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    
    // Check compilation status
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
        std::cerr << "Error compiling compute shader " << name << ": " << infoLog << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    
    shaders[name] = shader;
    return shader;
}

GLuint ShaderManager::createComputeProgram(const std::string& name, GLuint shader) {
    GLuint program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    
    // Check linking status
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLchar infoLog[1024];
        glGetProgramInfoLog(program, 1024, nullptr, infoLog);
        std::cerr << "Error linking compute program " << name << ": " << infoLog << std::endl;
        glDeleteProgram(program);
        return 0;
    }
    
    programs[name] = program;
    return program;
}

GLuint ShaderManager::getProgram(const std::string& name) const {
    auto it = programs.find(name);
    return (it != programs.end()) ? it->second : 0;
}

GLuint ShaderManager::getShader(const std::string& name) const {
    auto it = shaders.find(name);
    return (it != shaders.end()) ? it->second : 0;
}

void ShaderManager::cleanup() {
    for (auto& program : programs) {
        glDeleteProgram(program.second);
    }
    programs.clear();
    
    for (auto& shader : shaders) {
        glDeleteShader(shader.second);
    }
    shaders.clear();
}

// Predefined shader sources
const std::string ShaderManager::ADVECTION_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;
layout(rg32f, binding = 1) uniform image2D velocityFieldPrev;

uniform float dt;
uniform int width;
uniform int height;

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    // Get current velocity
    vec2 velocity = imageLoad(velocityFieldPrev, coord).xy;
    
    // Backward trace
    vec2 pos = vec2(coord) - velocity * dt;
    
    // Clamp to grid bounds
    pos.x = clamp(pos.x, 0.5, float(width) - 0.5);
    pos.y = clamp(pos.y, 0.5, float(height) - 0.5);
    
    // Bilinear interpolation
    ivec2 i = ivec2(floor(pos));
    vec2 f = pos - vec2(i);
    
    vec2 v00 = imageLoad(velocityFieldPrev, i).xy;
    vec2 v10 = imageLoad(velocityFieldPrev, i + ivec2(1, 0)).xy;
    vec2 v01 = imageLoad(velocityFieldPrev, i + ivec2(0, 1)).xy;
    vec2 v11 = imageLoad(velocityFieldPrev, i + ivec2(1, 1)).xy;
    
    vec2 interpolated = mix(mix(v00, v10, f.x), mix(v01, v11, f.x), f.y);
    
    imageStore(velocityField, coord, vec4(interpolated, 0.0, 1.0));
}
)";

const std::string ShaderManager::DIFFUSION_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;
layout(rg32f, binding = 1) uniform image2D velocityFieldPrev;

uniform float alpha;
uniform int width;
uniform int height;

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    // Skip boundary cells
    if (coord.x == 0 || coord.x == width - 1 || coord.y == 0 || coord.y == height - 1) {
        return;
    }
    
    vec2 current = imageLoad(velocityFieldPrev, coord).xy;
    
    vec2 left = imageLoad(velocityFieldPrev, coord + ivec2(-1, 0)).xy;
    vec2 right = imageLoad(velocityFieldPrev, coord + ivec2(1, 0)).xy;
    vec2 up = imageLoad(velocityFieldPrev, coord + ivec2(0, -1)).xy;
    vec2 down = imageLoad(velocityFieldPrev, coord + ivec2(0, 1)).xy;
    
    float denominator = 1.0 + 4.0 * alpha;
    vec2 result = (current + alpha * (left + right + up + down)) / denominator;
    
    imageStore(velocityField, coord, vec4(result, 0.0, 1.0));
}
)";

const std::string ShaderManager::PROJECTION_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;
layout(r32f, binding = 1) uniform image2D pressureField;
layout(r32f, binding = 2) uniform image2D divergenceField;

uniform int width;
uniform int height;

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    // Skip boundary cells
    if (coord.x == 0 || coord.x == width - 1 || coord.y == 0 || coord.y == height - 1) {
        return;
    }
    
    // Compute divergence
    vec2 v_right = imageLoad(velocityField, coord + ivec2(1, 0)).xy;
    vec2 v_left = imageLoad(velocityField, coord + ivec2(-1, 0)).xy;
    vec2 v_up = imageLoad(velocityField, coord + ivec2(0, -1)).xy;
    vec2 v_down = imageLoad(velocityField, coord + ivec2(0, 1)).xy;
    
    float divergence = -0.5 * ((v_right.x - v_left.x) + (v_up.y - v_down.y));
    imageStore(divergenceField, coord, vec4(divergence, 0.0, 0.0, 1.0));
    
    // Solve pressure (Jacobi iteration)
    float p_left = imageLoad(pressureField, coord + ivec2(-1, 0)).r;
    float p_right = imageLoad(pressureField, coord + ivec2(1, 0)).r;
    float p_up = imageLoad(pressureField, coord + ivec2(0, -1)).r;
    float p_down = imageLoad(pressureField, coord + ivec2(0, 1)).r;
    
    float pressure = (divergence + p_left + p_right + p_up + p_down) / 4.0;
    imageStore(pressureField, coord, vec4(pressure, 0.0, 0.0, 1.0));
    
    // Apply pressure gradient
    float p_grad_x = (p_right - p_left) / 2.0;
    float p_grad_y = (p_up - p_down) / 2.0;
    
    vec2 velocity = imageLoad(velocityField, coord).xy;
    velocity.x -= p_grad_x;
    velocity.y -= p_grad_y;
    
    imageStore(velocityField, coord, vec4(velocity, 0.0, 1.0));
}
)";

const std::string ShaderManager::BOUNDARY_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;
layout(r32f, binding = 1) uniform image2D pressureField;

uniform int width;
uniform int height;
uniform int boundaryType; // 0: scalar, 1: x-component, 2: y-component

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    bool isBoundary = (coord.x == 0 || coord.x == width - 1 || coord.y == 0 || coord.y == height - 1);
    
    if (!isBoundary) {
        return;
    }
    
    if (boundaryType == 0) {
        // Scalar field boundary conditions
        if (coord.x == 0) {
            float value = imageLoad(pressureField, ivec2(1, coord.y)).r;
            imageStore(pressureField, coord, vec4(value, 0.0, 0.0, 1.0));
        } else if (coord.x == width - 1) {
            float value = imageLoad(pressureField, ivec2(width - 2, coord.y)).r;
            imageStore(pressureField, coord, vec4(value, 0.0, 0.0, 1.0));
        }
        
        if (coord.y == 0) {
            float value = imageLoad(pressureField, ivec2(coord.x, 1)).r;
            imageStore(pressureField, coord, vec4(value, 0.0, 0.0, 1.0));
        } else if (coord.y == height - 1) {
            float value = imageLoad(pressureField, ivec2(coord.x, height - 2)).r;
            imageStore(pressureField, coord, vec4(value, 0.0, 0.0, 1.0));
        }
    } else if (boundaryType == 1) {
        // X-component boundary conditions
        vec2 velocity = imageLoad(velocityField, coord).xy;
        
        if (coord.x == 0) {
            vec2 neighbor = imageLoad(velocityField, ivec2(1, coord.y)).xy;
            velocity.x = -neighbor.x;
            velocity.y = neighbor.y;
        } else if (coord.x == width - 1) {
            vec2 neighbor = imageLoad(velocityField, ivec2(width - 2, coord.y)).xy;
            velocity.x = -neighbor.x;
            velocity.y = neighbor.y;
        }
        
        if (coord.y == 0) {
            vec2 neighbor = imageLoad(velocityField, ivec2(coord.x, 1)).xy;
            velocity.x = -neighbor.x;
            velocity.y = neighbor.y;
        } else if (coord.y == height - 1) {
            vec2 neighbor = imageLoad(velocityField, ivec2(coord.x, height - 2)).xy;
            velocity.x = -neighbor.x;
            velocity.y = neighbor.y;
        }
        
        imageStore(velocityField, coord, vec4(velocity, 0.0, 1.0));
    } else if (boundaryType == 2) {
        // Y-component boundary conditions
        vec2 velocity = imageLoad(velocityField, coord).xy;
        
        if (coord.x == 0) {
            vec2 neighbor = imageLoad(velocityField, ivec2(1, coord.y)).xy;
            velocity.x = neighbor.x;
            velocity.y = -neighbor.y;
        } else if (coord.x == width - 1) {
            vec2 neighbor = imageLoad(velocityField, ivec2(width - 2, coord.y)).xy;
            velocity.x = neighbor.x;
            velocity.y = -neighbor.y;
        }
        
        if (coord.y == 0) {
            vec2 neighbor = imageLoad(velocityField, ivec2(coord.x, 1)).xy;
            velocity.x = neighbor.x;
            velocity.y = -neighbor.y;
        } else if (coord.y == height - 1) {
            vec2 neighbor = imageLoad(velocityField, ivec2(coord.x, height - 2)).xy;
            velocity.x = neighbor.x;
            velocity.y = -neighbor.y;
        }
        
        imageStore(velocityField, coord, vec4(velocity, 0.0, 1.0));
    }
}
)";

const std::string ShaderManager::FORCE_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;

uniform int width;
uniform int height;
uniform vec2 forcePosition;
uniform vec2 forceVector;
uniform float forceRadius;

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    vec2 pos = vec2(coord);
    float distance = length(pos - forcePosition);
    
    if (distance < forceRadius) {
        float strength = 1.0 - (distance / forceRadius);
        strength = strength * strength; // Smooth falloff
        
        vec2 currentVelocity = imageLoad(velocityField, coord).xy;
        vec2 newVelocity = currentVelocity + forceVector * strength;
        
        imageStore(velocityField, coord, vec4(newVelocity, 0.0, 1.0));
    }
}
)";

const std::string ShaderManager::VISUALIZATION_SHADER_SOURCE = R"(
#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

layout(rg32f, binding = 0) uniform image2D velocityField;
layout(rgba8, binding = 1) uniform image2D outputImage;

uniform int width;
uniform int height;

void main() {
    ivec2 coord = ivec2(gl_GlobalInvocationID.xy);
    
    if (coord.x >= width || coord.y >= height) {
        return;
    }
    
    vec2 velocity = imageLoad(velocityField, coord).xy;
    float magnitude = length(velocity);
    
    // Color based on velocity magnitude and direction
    vec3 color = vec3(0.0);
    
    if (magnitude > 0.01) {
        vec2 normalized = normalize(velocity);
        
        // Hue based on direction
        float hue = atan(normalized.y, normalized.x) / (2.0 * 3.14159) + 0.5;
        
        // Convert HSV to RGB
        vec3 rgb = vec3(1.0);
        float h = hue * 6.0;
        float c = magnitude * 2.0;
        float x = c * (1.0 - abs(mod(h, 2.0) - 1.0));
        
        if (h < 1.0) rgb = vec3(c, x, 0.0);
        else if (h < 2.0) rgb = vec3(x, c, 0.0);
        else if (h < 3.0) rgb = vec3(0.0, c, x);
        else if (h < 4.0) rgb = vec3(0.0, x, c);
        else if (h < 5.0) rgb = vec3(x, 0.0, c);
        else rgb = vec3(c, 0.0, x);
        
        color = rgb;
    }
    
    imageStore(outputImage, coord, vec4(color, 1.0));
}
)";
