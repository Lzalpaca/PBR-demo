#ifndef _SHADER_H
#define _SHADER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

class Shader
{
public:
    unsigned int ID; 

    Shader(const char* vertexPath, const char* fragmentPath); 
    Shader(const char* vertexPath, const char* geometryPath, const char* fragmentPath);
    Shader(const char* computePath);

    void use(); 
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, glm::vec2 vec) const;
    void setVec3(const std::string& name, float v0, float v1, float v2) const;
    void setVec3(const std::string& name, glm::vec3 vec) const;
    void setMat4(const std::string& name, glm::mat4 mat) const;
};

#endif
