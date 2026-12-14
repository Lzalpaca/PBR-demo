#include "Model.h"

void Model::Draw(Shader shader)
{
	for (unsigned int i = 0; i < meshes.size(); i++)
		meshes[i].Draw(shader);
}

void Model::loadModel(std::string path)
{
    Assimp::Importer import;
    const aiScene* scene = import.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
    {
        std::cout << "ERROR::ASSIMP::" << import.GetErrorString() << std::endl;
        return;
    }
    directory = path.substr(0, path.find_last_of('/') - 1);

    processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode* node, const aiScene* scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;

        glm::vec3 vector;
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;
        vertex.Position = vector;

        vector.x = mesh->mNormals[i].x;
        vector.y = mesh->mNormals[i].y;
        vector.z = mesh->mNormals[i].z;
        vertex.Normal = vector;

        vertex.Tangent = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);

        if (mesh->mTextureCoords[0])
        {
            glm::vec2 vec;
            vec.x = mesh->mTextureCoords[0][i].x;
            vec.y = mesh->mTextureCoords[0][i].y;
            vertex.TexCoords = vec;
        }
        else
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);
        
        vertices.push_back(vertex);
    }

    bool texture_normals_valid = false;
    if (mesh->mMaterialIndex >= 0)
    {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        struct MaterialTextureInfo
        {
            aiTextureType type;
            const char* typeName;
        };
        static const MaterialTextureInfo materialTextures[] =
        {
            { aiTextureType_AMBIENT,            "texture_ao" },
            { aiTextureType_DIFFUSE,            "texture_base_color" },
            { aiTextureType_HEIGHT,             "texture_height" },
            { aiTextureType_METALNESS,          "texture_metallic" },
            { aiTextureType_SHININESS,          "texture_metallic_smoothness" },
            { aiTextureType_NORMALS,            "texture_normal" },
            { aiTextureType_OPACITY,            "texture_opacity" },
            { aiTextureType_DIFFUSE_ROUGHNESS,  "texture_roughness" },
        };

        for (const MaterialTextureInfo& info : materialTextures)
        {
            std::vector<Texture> maps = loadMaterialTextures(material, info.type, info.typeName);
            textures.insert(textures.end(), maps.begin(), maps.end());
            if (info.type == aiTextureType_NORMALS && maps.size() > 0)
                texture_normals_valid = true;
        }
    }

    const float mindet = 1e-8;

    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
        {
            indices.push_back(face.mIndices[j]);
        }
        if (texture_normals_valid)
        {
            if (face.mNumIndices != 3) continue;
            float u1 = vertices[face.mIndices[1]].TexCoords[0] - vertices[face.mIndices[0]].TexCoords[0];
            float u2 = vertices[face.mIndices[2]].TexCoords[0] - vertices[face.mIndices[0]].TexCoords[0];
            float v1 = vertices[face.mIndices[1]].TexCoords[1] - vertices[face.mIndices[0]].TexCoords[1];
            float v2 = vertices[face.mIndices[2]].TexCoords[1] - vertices[face.mIndices[0]].TexCoords[1];
            float det = u1 * v2 - u2 * v1;
            if (fabs(det) < mindet) continue;
            glm::vec3 E1 = vertices[face.mIndices[1]].Position - vertices[face.mIndices[0]].Position;
            glm::vec3 E2 = vertices[face.mIndices[2]].Position - vertices[face.mIndices[0]].Position;
            glm::vec3 tangent = (1 / det) * (E1 * v2 - E2 * v1);
            glm::vec3 bitangent = (1 / det) * (E2 * u1 - E1 * u2);
            vertices[face.mIndices[0]].Tangent += glm::vec4(tangent, 0.0f);
            vertices[face.mIndices[1]].Tangent += glm::vec4(tangent, 0.0f);
            vertices[face.mIndices[2]].Tangent += glm::vec4(tangent, 0.0f);
            float w = glm::dot(glm::cross(vertices[face.mIndices[0]].Normal, tangent), bitangent);
            vertices[face.mIndices[0]].Tangent.w += w;
            w = glm::dot(glm::cross(vertices[face.mIndices[1]].Normal, tangent), bitangent);
            vertices[face.mIndices[1]].Tangent.w += w;
            w = glm::dot(glm::cross(vertices[face.mIndices[2]].Normal, tangent), bitangent);
            vertices[face.mIndices[2]].Tangent.w += w;
        }
    }

    return Mesh(vertices, indices, textures);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial* mat, aiTextureType type, std::string typeName)
{
    std::vector<Texture> textures;
    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);
        bool skip = false;
        for (unsigned int j = 0; j < textures_loaded.size(); j++)
        {
            if (std::strcmp(textures_loaded[j].path.C_Str(), str.C_Str()) == 0)
            {
                textures.push_back(textures_loaded[j]);
                skip = true;
                break;
            }
        }
        if (!skip)
        {
            Texture texture;
            texture.id = TextureFromFile(str.C_Str(), directory);
            texture.type = typeName;
            texture.path = str.C_Str();
            textures.push_back(texture);
            textures_loaded.push_back(texture);
        }
    }
    return textures;
}

unsigned int Model::TextureFromFile(const char* type, std::string directory)
{
    std::string filepath = std::string(type);
    filepath = directory + "//" + filepath;
    
    unsigned int id;
    glGenTextures(1, &id);
    int width, height, nrChannels;
    unsigned char* data = stbi_load(filepath.data(), &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format;
        if (nrChannels == 1)
            format = GL_RED;
        else if (nrChannels == 3)
            format = GL_RGB;
        else if (nrChannels == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << filepath << std::endl;
    }
    stbi_image_free(data);

    return id;
}