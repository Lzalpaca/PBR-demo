#ifndef _TEXTRENDER_H
#define _TEXTRENDER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <ft2build.h>
#include FT_FREETYPE_H  

#include <iostream>
#include <vector>
#include <map>
#include <string>

#include "Shader.h"

//const char* WindowsFontsDirectory = "C://Windows//Fonts//";

struct Character {
    GLuint     TextureID;  
    glm::ivec2 Size;       
    glm::ivec2 Bearing;    
    GLuint     Advance;    
};

class TextRender
{
private:
	std::string fontType;
    unsigned int fontSize;
    std::map<GLchar, Character> Characters;
    GLuint fontVAO = 0;
    GLuint fontVBO = 0;
    bool is_initialized = false;

public:
    TextRender(std::string type, unsigned int size);
    void RenderText(Shader& shader, std::string text, GLfloat x, GLfloat y, GLfloat scale, glm::vec3 color);
    std::string GetFontType();
    unsigned int GetFontSize();
};

#endif 
