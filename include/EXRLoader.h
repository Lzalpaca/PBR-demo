#ifndef _EXRLOADER_H
#define _EXRLOADER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <string>

struct HDRImage
{
    int width;
    int height;

    std::vector<float> data;
};

class EXRLoader
{
private:
    HDRImage LoadEXR(const std::string& path);
public:
    GLuint LoadHDRTexture(const std::string& path);
};

#endif 
