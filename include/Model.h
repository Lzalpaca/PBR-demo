#ifndef _MODEL_H
#define _MODEL_H

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector> 

#include "Mesh.h"
#include "Shader.h"

class Model
{
public:

    Model(const char* path)
    {
        loadModel(path);
    }
    void Draw(Shader shader);
private:
    std::vector<Texture> textures_loaded;

    std::vector<Mesh> meshes;
    std::string directory;
    void loadModel(std::string path);
    void processNode(aiNode* node, const aiScene* scene);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene);
    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, std::string typeName);
    unsigned int TextureFromFile(const char* type, std::string directory);
};

#endif 
