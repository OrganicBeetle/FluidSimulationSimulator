#pragma once

#include <GL/glew.h>
#include <string>
#include <unordered_map>

class ShaderManager {
private:
    std::unordered_map<std::string, GLuint> shaders;
    std::unordered_map<std::string, GLuint> programs;
    
public:
    ShaderManager();
    ~ShaderManager();
    
    // Shader creation
    GLuint createComputeShader(const std::string& name, const std::string& source);
    GLuint createComputeProgram(const std::string& name, GLuint shader);
    
    // Shader access
    GLuint getProgram(const std::string& name) const;
    GLuint getShader(const std::string& name) const;
    
    // Cleanup
    void cleanup();
    
    // Predefined shader sources
    static const std::string ADVECTION_SHADER_SOURCE;
    static const std::string DIFFUSION_SHADER_SOURCE;
    static const std::string PROJECTION_SHADER_SOURCE;
    static const std::string BOUNDARY_SHADER_SOURCE;
    static const std::string FORCE_SHADER_SOURCE;
    static const std::string VISUALIZATION_SHADER_SOURCE;
};
