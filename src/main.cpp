#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "stb_image.h"

#include "Shader.h"
#include "ComputeGL.h"
#include "Camera.h"
#include "Mesh.h"
#include "Model.h"
#include "TextRender.h"
#include "EXRLoader.h"
#include "Monitor.h"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <string>

const char* geometryVertexShaderPath = "..//src//glsl//geometry.vs";
const char* geometryFragmentShaderPath = "..//src//glsl//geometry.fs";
const char* lightingVertexShaderPath = "..//src//glsl//lighting.vs";
const char* lightingFragmentShaderPath = "..//src//glsl//lighting.fs";
const char* shadowVertexShaderPath = "..//src//glsl//shadow.vs";
const char* shadowFragmentShaderPath = "..//src//glsl//shadow.fs";
const char* fontVertexShaderPath = "..//src//glsl//font.vs";
const char* fontFragmentShaderPath = "..//src//glsl//font.fs";
const char* envCubeMapVertexShaderPath = "..//src//glsl//envCubeMap.vs";
const char* envCubeMapFragmentShaderPath = "..//src//glsl//envCubeMap.fs";
const char* irradianceMapVertexShaderPath = "..//src//glsl//irradianceMap.vs";
const char* irradianceMapFragmentShaderPath = "..//src//glsl//irradianceMap.fs";
const char* cubemapVertexShaderPath = "..//src//glsl//cubemap.vs";
const char* cubemapFragmentShaderPath = "..//src//glsl//cubemap.fs";
const char* prefilterMapVertexShaderPath = "..//src//glsl//prefilterMap.vs";
const char* prefilterMapFragmentShaderPath = "..//src//glsl//prefilterMap.fs";
const char* brdfLUTVertexShaderPath = "..//src//glsl//brdfLUT.vs";
const char* brdfLUTFragmentShaderPath = "..//src//glsl//brdfLUT.fs";
const char* clusterComputeShaderPath = "..//src//glsl//cluster.cs";
const char* taaVertexShaderPath = "..//src//glsl//taa.vs";
const char* taaFragmentShaderPath = "..//src//glsl//taa.fs";
const char* displayFragmentShaderPath = "..//src//glsl//display.fs";

// const char* cottageModelPath = "..//data//dirt//Cottage_FREE.obj";
const char* cottageModelPath = "..//data//clean//Cottage_FREE.obj";

const char* ligntingEXRImagepath = "..//data//HdrOutdoorFieldBaseballDayClear001//HdrOutdoorFieldBaseballDayClear001_HDR_8K.exr";

const int screenWidth = 800;
const int screenHeight = 600;

float deltaTime = 0.0f; 
float lastFrame = 0.0f; 

bool startAA = true;

Camera ourCamera(screenWidth, screenHeight, glm::vec3(0.0f, 3.0f, 10.0f));

struct PointLight
{
    glm::vec4 positionRadius;
    glm::vec4 color;
    glm::vec4 attenuation;
};

struct DirectionalLight
{
    glm::vec3 direction;
    glm::vec3 color;
};

struct ClusterSettings
{
    int tileSizeX;
    int tileSizeY;
    int sliceCountZ;
    int countX;
    int countY;
    int totalCount;
    int maxLightsPerCluster;
    float nearPlane;
    float farPlane;
};

struct ClusterRecord
{
    unsigned int offset;
    unsigned int count;
};

const float cameraMinHeight = 1.0f;

void RenderQuad();
void RenderCube(Shader& shader);
void RenderGround(Shader& shader);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
float Halton(unsigned int index, unsigned int base);

int main()
{
	glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    //glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "PBR Pipeline", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    LoadComputeGLFunctions((GLADloadproc)glfwGetProcAddress);

    TextRender textRender("Arial", 48);

    glViewport(0, 0, screenWidth, screenHeight);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    Shader geometryShader(geometryVertexShaderPath, geometryFragmentShaderPath);
    Shader lightingShader(lightingVertexShaderPath, lightingFragmentShaderPath);
    Shader shadowShader(shadowVertexShaderPath, shadowFragmentShaderPath);
    Shader fontShader(fontVertexShaderPath, fontFragmentShaderPath);
    Shader envCubeMapShader(envCubeMapVertexShaderPath, envCubeMapFragmentShaderPath);
    Shader irradianceMapShader(irradianceMapVertexShaderPath, irradianceMapFragmentShaderPath);
    Shader cubemapShader(cubemapVertexShaderPath, cubemapFragmentShaderPath);
    Shader prefilterMapShader(prefilterMapVertexShaderPath, prefilterMapFragmentShaderPath);
    Shader brdfLUTShader(brdfLUTVertexShaderPath, brdfLUTFragmentShaderPath);
    Shader clusterShader(clusterComputeShaderPath);
    Shader taaShader(taaVertexShaderPath, taaFragmentShaderPath);
    Shader displayShader(taaVertexShaderPath, displayFragmentShaderPath);

    Monitor monitor;
    monitor.AddObject("ShadowPass");
    monitor.AddObject("GeometryPass");
    monitor.AddObject("ClusterPass");
    monitor.AddObject("LightingPass");
    monitor.AddObject("TAAPass");

    //stbi_set_flip_vertically_on_load(true);
    Model cottage(cottageModelPath);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    EXRLoader exrLoader;
    GLuint hdrTexture = exrLoader.LoadHDRTexture(ligntingEXRImagepath);

    GLuint gBuffer;
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    GLuint gPositionDepth, gNormal, gBaseColorAO, gMMSOR, gVelocity;
    glGenTextures(1, &gPositionDepth);
    glBindTexture(GL_TEXTURE_2D, gPositionDepth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPositionDepth, 0);
    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, screenWidth, screenHeight, 0, GL_RGB, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormal, 0);
    glGenTextures(1, &gBaseColorAO);
    glBindTexture(GL_TEXTURE_2D, gBaseColorAO);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gBaseColorAO, 0);
    glGenTextures(1, &gMMSOR);
    glBindTexture(GL_TEXTURE_2D, gMMSOR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, gMMSOR, 0);
    glGenTextures(1, &gVelocity);
    glBindTexture(GL_TEXTURE_2D, gVelocity);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, screenWidth, screenHeight, 0, GL_RG, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT4, GL_TEXTURE_2D, gVelocity, 0);
    GLuint attachments[5] = {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1,
        GL_COLOR_ATTACHMENT2,
        GL_COLOR_ATTACHMENT3,
        GL_COLOR_ATTACHMENT4
    };
    glDrawBuffers(5, attachments);
    GLuint rboDepth;
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, screenWidth, screenHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Framebuffer not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const GLuint shadowWidth = 1024, shadowHeight = 1024;
    GLuint shadowMapFBO;
    glGenFramebuffers(1, &shadowMapFBO);
    GLuint shadowMap;
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, shadowWidth, shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float shadowBorderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, shadowBorderColor);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Framebuffer not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    unsigned int captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 512, 512);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);
    
    unsigned int envCubemap;
    glGenTextures(1, &envCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 512, 512, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glm::mat4 captureProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    glm::mat4 captureViews[] =
    {
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f))
    };
    glDisable(GL_CULL_FACE);
    envCubeMapShader.use();
    envCubeMapShader.setInt("equirectangularMap", 0);
    envCubeMapShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdrTexture);
    glViewport(0, 0, 512, 512);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    for (unsigned int i = 0; i < 6; ++i)
    {
        envCubeMapShader.setMat4("view", captureViews[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, envCubemap, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        RenderCube(envCubeMapShader);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    unsigned int irradianceMap;
    glGenTextures(1, &irradianceMap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, irradianceMap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 32, 32, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 32, 32);

    irradianceMapShader.use();
    irradianceMapShader.setInt("environmentMap", 0);
    irradianceMapShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
    glViewport(0, 0, 32, 32);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    for (unsigned int i = 0; i < 6; ++i)
    {
        irradianceMapShader.setMat4("view", captureViews[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, irradianceMap, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        RenderCube(irradianceMapShader);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_CULL_FACE);
    glViewport(0, 0, screenWidth, screenHeight);

    unsigned int prefilterMap;
    glGenTextures(1, &prefilterMap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, prefilterMap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 128, 128, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
    prefilterMapShader.use();
    prefilterMapShader.setInt("environmentMap", 0);
    prefilterMapShader.setMat4("projection", captureProjection);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    unsigned int maxMipLevels = 5;
    for (unsigned int mip = 0; mip < maxMipLevels; ++mip)
    {
        unsigned int mipWidth = 128 * std::pow(0.5, mip);
        unsigned int mipHeight = 128 * std::pow(0.5, mip);
        glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, mipWidth, mipHeight);
        glViewport(0, 0, mipWidth, mipHeight);
        float roughness = (float)mip / (float)(maxMipLevels - 1);
        prefilterMapShader.setFloat("roughness", roughness);
        for (unsigned int i = 0; i < 6; ++i)
        {
            prefilterMapShader.setMat4("view", captureViews[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, prefilterMap, mip);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            RenderCube(prefilterMapShader);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_CULL_FACE);

    unsigned int brdfLUTTexture;
    glGenTextures(1, &brdfLUTTexture);
    glBindTexture(GL_TEXTURE_2D, brdfLUTTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, 512, 512, 0, GL_RG, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 512, 512);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, brdfLUTTexture, 0);
    glViewport(0, 0, 512, 512);
    brdfLUTShader.use();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    RenderQuad();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);

    GLuint currentHDRFBO, currentHDRTexture;
    glGenFramebuffers(1, &currentHDRFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, currentHDRFBO);
    glGenTextures(1, &currentHDRTexture);
    glBindTexture(GL_TEXTURE_2D, currentHDRTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, currentHDRTexture, 0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "HDR framebuffer not complete!" << std::endl;

    GLuint taaHistoryFBO[2];
    GLuint taaHistoryTexture[2];
    GLuint taaHistoryDepth[2];
    GLuint taaHistoryNormal[2];
    for (int i = 0; i < 2; ++i)
    {
        glGenFramebuffers(1, &taaHistoryFBO[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, taaHistoryFBO[i]);

        glGenTextures(1, &taaHistoryTexture[i]);
        glBindTexture(GL_TEXTURE_2D, taaHistoryTexture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, taaHistoryTexture[i], 0);

        glGenTextures(1, &taaHistoryDepth[i]);
        glBindTexture(GL_TEXTURE_2D, taaHistoryDepth[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, screenWidth, screenHeight, 0, GL_RED, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, taaHistoryDepth[i], 0);

        glGenTextures(1, &taaHistoryNormal[i]);
        glBindTexture(GL_TEXTURE_2D, taaHistoryNormal[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, screenWidth, screenHeight, 0, GL_RGB, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, taaHistoryNormal[i], 0);

        GLuint historyAttachments[3] = {
            GL_COLOR_ATTACHMENT0,
            GL_COLOR_ATTACHMENT1,
            GL_COLOR_ATTACHMENT2
        };
        glDrawBuffers(3, historyAttachments);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cout << "TAA history framebuffer not complete!" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const int pointLightCount = 10;
    PointLight pointLights[pointLightCount] = {
        { glm::vec4(  4.0f, 24.0f,  6.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(-18.0f,  8.0f, -18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(  0.0f,  8.0f, -18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4( 18.0f,  8.0f, -18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(-18.0f,  8.0f,   0.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4( 18.0f,  8.0f,   0.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(-18.0f,  8.0f,  18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(  0.0f,  8.0f,  18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4( 18.0f,  8.0f,  18.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) },
        { glm::vec4(  0.0f,  8.0f,   0.0f, 35.0f), glm::vec4(1.0f), glm::vec4(1.0f, 0.035f, 0.0025f, 0.0f) }
    };
    const DirectionalLight directionalLight = {
        glm::vec3(-20.0f, -100.0f, 0.0f),
        glm::vec3(0.8f, 0.8f, 0.8f)
    };

    ClusterSettings clusterSettings = {
        16, 16, 24,
        (screenWidth + 15) / 16,
        (screenHeight + 15) / 16,
        ((screenWidth + 15) / 16) * ((screenHeight + 15) / 16) * 24,
        64,
        0.1f, 100.0f
    };

    GLuint lightBuffer;
    glGenBuffers(1, &lightBuffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, lightBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(pointLights), pointLights, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, lightBuffer);

    std::vector<ClusterRecord> clusterRecords(clusterSettings.totalCount, { 0, 0 });
    std::vector<unsigned int> lightIndices(clusterSettings.totalCount * clusterSettings.maxLightsPerCluster, 0);

    GLuint clusterBuffer;
    glGenBuffers(1, &clusterBuffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, clusterBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, clusterRecords.size() * sizeof(ClusterRecord), clusterRecords.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, clusterBuffer);

    GLuint lightIndexBuffer;
    glGenBuffers(1, &lightIndexBuffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, lightIndexBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, lightIndices.size() * sizeof(unsigned int), lightIndices.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, lightIndexBuffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    struct CottageTransform
    {
        glm::vec3 position;
        glm::vec3 scale;
    };

    const CottageTransform cottageTransforms[10] = {
        { glm::vec3(-20.0f, 0.0f, -20.0f), glm::vec3(1.00f) },
        { glm::vec3(  0.0f, 0.0f, -20.0f), glm::vec3(1.00f) },
        { glm::vec3( -20.0f, 0.0f, 0.0f), glm::vec3(1.00f) },
        { glm::vec3(-20.0f, 0.0f, 20.0f), glm::vec3(1.00f) },
        { glm::vec3( 20.0f, 0.0f, -20.0f), glm::vec3(1.00f) },
        { glm::vec3(  0.0f, 0.0f, 20.0f), glm::vec3(1.00f) },
        { glm::vec3( 20.0f, 0.0f, 0.0f), glm::vec3(1.00f) },
        { glm::vec3( 20.0f, 0.0f, 20.0f), glm::vec3(1.00f) },
        { glm::vec3(  0.0f, 0.0f, 0.0f), glm::vec3(1.00f) }
    };

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    const int updateFrame = 200;
    int updateFlag = 0;
    float lastUpdate = 0;
    unsigned int frameRate = 0;

    lastFrame = glfwGetTime();
    lastUpdate = lastFrame;

    glm::mat4 previousViewProjection(1.0f);
    unsigned int taaFrameIndex = 0;
    int taaHistoryRead = 0;
    bool taaHistoryValid = false;

    monitor.Disbale();

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glfwPollEvents();

        glm::vec3 camaraPosition = ourCamera.GetCameraPosition();
        glm::vec3 shadowCenter(camaraPosition.x, 0.0f, camaraPosition.z);
        glm::vec3 lightDirection = glm::normalize(directionalLight.direction);
        glm::vec3 directionalLightPosition = shadowCenter - lightDirection * 80.0f;
        glm::mat4 shadowView = glm::lookAt(directionalLightPosition, shadowCenter, glm::vec3(0.0f, 0.0f, 1.0f));
        glm::mat4 shadowProjection = glm::ortho(-15.0f, 15.0f, -15.0f, 15.0f, 1.0f, 180.0f);
        glm::mat4 lightSpaceMatrix = shadowProjection * shadowView;

        monitor.Start("ShadowPass");
        {
            glViewport(0, 0, shadowWidth, shadowHeight);
            glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            glCullFace(GL_FRONT);
            shadowShader.use();
            shadowShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
            for (const CottageTransform& transform : cottageTransforms)
            {
                glm::mat4 cottageModel = glm::translate(glm::mat4(1.0f), transform.position);
                cottageModel = glm::scale(cottageModel, transform.scale);
                shadowShader.setMat4("model", cottageModel);
                cottage.Draw(shadowShader);
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glCullFace(GL_BACK);
        }
        monitor.End("ShadowPass");

        glDisable(GL_CULL_FACE);
        glViewport(0, 0, screenWidth, screenHeight);
        glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        monitor.Start("GeometryPass");
        glm::mat4 view = ourCamera.GetViewMatrix();
        glm::mat4 unjitteredProjection = glm::perspective(glm::radians(ourCamera.GetZoom()), (float)screenWidth / (float)screenHeight, 0.1f, 100.0f);
        glm::vec2 jitter(Halton(taaFrameIndex % 8 + 1, 2) - 0.5f, Halton(taaFrameIndex % 8 + 1, 3) - 0.5f);
        taaFrameIndex++;
        glm::mat4 projection = unjitteredProjection;
        if (startAA)
        {
            projection[2][0] += 2.0f * jitter.x / (float)screenWidth;
            projection[2][1] += 2.0f * jitter.y / (float)screenHeight;
        }
        geometryShader.use();
        geometryShader.setInt("reverse_normals", 0);
        geometryShader.setMat4("view", view);
        geometryShader.setMat4("projection", projection);
        geometryShader.setMat4("previousViewProjection", previousViewProjection);
        geometryShader.setFloat("nearPlane", 0.1f);
        geometryShader.setFloat("farPlane", 100.0f);
        geometryShader.setVec3("viewPos", camaraPosition);
        geometryShader.setFloat("height_scale", 0.001f);
        geometryShader.setBool("groundMaterial_valid", false);
        for (const CottageTransform& transform : cottageTransforms)
        {
            glm::mat4 cottageModel = glm::translate(glm::mat4(1.0f), transform.position);
            cottageModel = glm::scale(cottageModel, transform.scale);
            geometryShader.setMat4("model", cottageModel);
            geometryShader.setMat4("previousModel", cottageModel);
            cottage.Draw(geometryShader);
        }
        RenderGround(geometryShader);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        monitor.End("GeometryPass");

        monitor.Start("ClusterPass");
        clusterShader.use();
        clusterShader.setMat4("projection", projection);
        clusterShader.setMat4("inverseProjection", glm::inverse(projection));
        clusterShader.setMat4("view", view);
        clusterShader.setInt("screenWidth", screenWidth);
        clusterShader.setInt("screenHeight", screenHeight);
        clusterShader.setInt("clusterCountX", clusterSettings.countX);
        clusterShader.setInt("clusterCountY", clusterSettings.countY);
        clusterShader.setInt("clusterCountZ", clusterSettings.sliceCountZ);
        clusterShader.setFloat("nearPlane", clusterSettings.nearPlane);
        clusterShader.setFloat("farPlane", clusterSettings.farPlane);
        clusterShader.setInt("lightCount", pointLightCount);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, lightBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, clusterBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, lightIndexBuffer);
        glDispatchCompute((clusterSettings.totalCount + 63) / 64, 1, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
        monitor.End("ClusterPass");

        glBindFramebuffer(GL_FRAMEBUFFER, currentHDRFBO);
        glClear(GL_COLOR_BUFFER_BIT);
        monitor.Start("LightingPass");
        lightingShader.use();
        lightingShader.setMat4("view", view);
        lightingShader.setMat4("projection", projection);
        lightingShader.setInt("screenWidth", screenWidth);
        lightingShader.setInt("screenHeight", screenHeight);
        lightingShader.setInt("clusterCountX", clusterSettings.countX);
        lightingShader.setInt("clusterCountY", clusterSettings.countY);
        lightingShader.setInt("clusterCountZ", clusterSettings.sliceCountZ);
        lightingShader.setFloat("nearPlane", clusterSettings.nearPlane);
        lightingShader.setFloat("farPlaneCluster", clusterSettings.farPlane);
        lightingShader.setVec3("dirLight.direction", directionalLight.direction);
        lightingShader.setVec3("dirLight.color", directionalLight.color);
        lightingShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, lightBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, clusterBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, lightIndexBuffer);
        lightingShader.setVec3("viewPos", camaraPosition);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gPositionDepth);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, gNormal);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, gBaseColorAO);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, gMMSOR);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, shadowMap);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_CUBE_MAP, irradianceMap);
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_CUBE_MAP, prefilterMap);
        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_2D, brdfLUTTexture);
        lightingShader.setInt("gPositionDepth", 0);
        lightingShader.setInt("gNormal", 1);
        lightingShader.setInt("gBaseColorAO", 2);
        lightingShader.setInt("gMMSOR", 3);
        lightingShader.setInt("shadowMap", 4);
        lightingShader.setInt("envLight.irradianceMap", 5);
        lightingShader.setInt("envLight.prefilterMap", 6);
        lightingShader.setInt("envLight.brdfLUTMap", 7);
        lightingShader.setBool("envLight.irradianceMap_valid", true);
        lightingShader.setBool("envLight.prefilterMap_valid", true);
        lightingShader.setBool("envLight.brdfLUTMap_valid", true);
        RenderQuad();
        monitor.End("LightingPass");

        monitor.Start("TAAPass");
        int taaHistoryWrite = 1 - taaHistoryRead;
        glBindFramebuffer(GL_FRAMEBUFFER, taaHistoryFBO[taaHistoryWrite]);
        GLuint taaAttachments[3] = {
            GL_COLOR_ATTACHMENT0,
            GL_COLOR_ATTACHMENT1,
            GL_COLOR_ATTACHMENT2
        };
        glDrawBuffers(3, taaAttachments);
        glClear(GL_COLOR_BUFFER_BIT);
        taaShader.use();
        taaShader.setInt("currentHDRTexture", 0);
        taaShader.setInt("historyTexture", 1);
        taaShader.setInt("gPositionDepth", 2);
        taaShader.setInt("gVelocity", 3);
        taaShader.setInt("previousHistoryDepth", 4);
        taaShader.setInt("gNormal", 5);
        taaShader.setInt("previousHistoryNormal", 6);
        taaShader.setBool("historyValid", taaHistoryValid && startAA);
        taaShader.setFloat("historyWeight", 0.90f);
        taaShader.setVec2("inverseScreenSize", glm::vec2(1.0f / screenWidth, 1.0f / screenHeight));
        taaShader.setBool("startAA", startAA);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, currentHDRTexture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, taaHistoryTexture[taaHistoryRead]);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, gPositionDepth);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, gVelocity);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, taaHistoryDepth[taaHistoryRead]);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, gNormal);
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D, taaHistoryNormal[taaHistoryRead]);
        RenderQuad();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        displayShader.use();
        displayShader.setInt("screenTexture", 0);
        displayShader.setInt("historyDepth", 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, taaHistoryTexture[taaHistoryWrite]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, taaHistoryDepth[taaHistoryWrite]);
        RenderQuad();
        monitor.End("TAAPass");

        taaHistoryRead = taaHistoryWrite;
        taaHistoryValid = true;
        previousViewProjection = projection * view;
        monitor.NextFrame();

        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        cubemapShader.use();
        cubemapShader.setInt("environmentMap", 0);
        cubemapShader.setMat4("projection", unjitteredProjection);
        cubemapShader.setMat4("view", view);
        glActiveTexture(GL_TEXTURE0);
        //glBindTexture(GL_TEXTURE_CUBE_MAP, prefilterMap);
        //glBindTexture(GL_TEXTURE_CUBE_MAP, irradianceMap);
        glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
        RenderCube(cubemapShader);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glEnable(GL_CULL_FACE);

        updateFlag++;
        if (updateFlag == updateFrame)
        {
            updateFlag = 0;
            float updateTime = currentFrame - lastUpdate;
            frameRate = updateFrame / updateTime;
            lastUpdate = currentFrame;
        }
        glDisable(GL_DEPTH_TEST);
        glm::mat4 FramerateTextProjection = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
        fontShader.use();
        fontShader.setMat4("projection", FramerateTextProjection);
        std::ostringstream ossp;
        ossp << "Position:(" << std::fixed << std::setprecision(1) << camaraPosition[0] << ", ";
        ossp << std::fixed << std::setprecision(1) << camaraPosition[1] << ", ";
        ossp << std::fixed << std::setprecision(1) << camaraPosition[2] << ")";
        std::string text = ossp.str();
        textRender.RenderText(fontShader, text, 640.0f, 580.0f, 0.3f, glm::vec3(0.5, 0.8f, 0.2f));

        std::ostringstream ossf;
        ossf << "FPS:" << std::to_string(frameRate);
        text = ossf.str();
        textRender.RenderText(fontShader, text, 640.0f, 560.0f, 0.3f, glm::vec3(0.5, 0.8f, 0.2f));
        glEnable(GL_DEPTH_TEST);

        glfwSwapBuffers(window);
    }

    glDeleteFramebuffers(1, &gBuffer);

    glfwTerminate();

	return 0;
}

GLuint quadVAO = 0;
GLuint quadVBO;
void RenderQuad()
{
    if (quadVAO == 0)
    {
        GLfloat quadVertices[] = {
            // Positions        // Texture Coords
            -1.0f, 1.0f, 0.0f, 0.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
            1.0f, 1.0f, 0.0f, 1.0f, 1.0f,
            1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
        };
        // Setup plane VAO
        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (GLvoid*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(GLfloat)));
    }
    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

GLuint cubeVAO = 0;
GLuint cubeVBO;
void RenderCube(Shader& shader)
{
    if (cubeVAO == 0)
    {
        GLfloat cubeVertices[] = {
            // +Y
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
            // -Y
            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
            // +X
             1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
            // -X
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,
            // +Z
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            // -Z
             1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
        };

        glGenVertexArrays(1, &cubeVAO);
        glGenBuffers(1, &cubeVBO);
        glBindVertexArray(cubeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
    }

    shader.use();
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

GLuint groundVAO = 0;
GLuint groundVBO;
void RenderGround(Shader& shader)
{
    static GLuint groundTextures[5] = { 0, 0, 0, 0, 0 };
    static bool groundTexturesLoaded = false;

    if (!groundTexturesLoaded)
    {
        const char* groundTexturePaths[] = {
            "..//data//Poliigon_GrassPatchyGround_4585//2K//Poliigon_GrassPatchyGround_4585_AmbientOcclusion.jpg",
            "..//data//Poliigon_GrassPatchyGround_4585//2K//Poliigon_GrassPatchyGround_4585_BaseColor.jpg",
            "..//data//Poliigon_GrassPatchyGround_4585//2K//Poliigon_GrassPatchyGround_4585_Metallic.jpg",
            "..//data//Poliigon_GrassPatchyGround_4585//2K//Poliigon_GrassPatchyGround_4585_Normal.png",
            "..//data//Poliigon_GrassPatchyGround_4585//2K//Poliigon_GrassPatchyGround_4585_Roughness.jpg"
        };

        glGenTextures(5, groundTextures);
        for (int i = 0; i < 5; ++i)
        {
            int width, height, channels;
            unsigned char* data = stbi_load(groundTexturePaths[i], &width, &height, &channels, 0);
            if (!data)
            {
                std::cout << "Ground texture failed to load: " << groundTexturePaths[i] << std::endl;
                continue;
            }

            GLenum format = channels == 1 ? GL_RED : channels == 4 ? GL_RGBA : GL_RGB;
            GLenum internalFormat = (i == 1 && format == GL_RGB) ? GL_SRGB8 : format;
            glBindTexture(GL_TEXTURE_2D, groundTextures[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            stbi_image_free(data);
        }
        glBindTexture(GL_TEXTURE_2D, 0);
        groundTexturesLoaded = true;
    }

    if (groundVAO == 0)
    {
        GLfloat groundVertices[] = {
            // Positions              // Normals
            // +Y (top)
            -1.0f,  1.0f, -1.0f,   0.0f,  1.0f,  0.0f,
            -1.0f,  1.0f,  1.0f,   0.0f,  1.0f,  0.0f,
             1.0f,  1.0f,  1.0f,   0.0f,  1.0f,  0.0f,
            -1.0f,  1.0f, -1.0f,   0.0f,  1.0f,  0.0f,
             1.0f,  1.0f,  1.0f,   0.0f,  1.0f,  0.0f,
             1.0f,  1.0f, -1.0f,   0.0f,  1.0f,  0.0f,
            // -Y
            -1.0f, -1.0f,  1.0f,   0.0f, -1.0f,  0.0f,
            -1.0f, -1.0f, -1.0f,   0.0f, -1.0f,  0.0f,
             1.0f, -1.0f, -1.0f,   0.0f, -1.0f,  0.0f,
            -1.0f, -1.0f,  1.0f,   0.0f, -1.0f,  0.0f,
             1.0f, -1.0f, -1.0f,   0.0f, -1.0f,  0.0f,
             1.0f, -1.0f,  1.0f,   0.0f, -1.0f,  0.0f,
            // +X
             1.0f, -1.0f,  1.0f,   1.0f,  0.0f,  0.0f,
             1.0f, -1.0f, -1.0f,   1.0f,  0.0f,  0.0f,
             1.0f,  1.0f, -1.0f,   1.0f,  0.0f,  0.0f,
             1.0f, -1.0f,  1.0f,   1.0f,  0.0f,  0.0f,
             1.0f,  1.0f, -1.0f,   1.0f,  0.0f,  0.0f,
             1.0f,  1.0f,  1.0f,   1.0f,  0.0f,  0.0f,
            // -X
            -1.0f, -1.0f, -1.0f,  -1.0f,  0.0f,  0.0f,
            -1.0f, -1.0f,  1.0f,  -1.0f,  0.0f,  0.0f,
            -1.0f,  1.0f,  1.0f,  -1.0f,  0.0f,  0.0f,
            -1.0f, -1.0f, -1.0f,  -1.0f,  0.0f,  0.0f,
            -1.0f,  1.0f,  1.0f,  -1.0f,  0.0f,  0.0f,
            -1.0f,  1.0f, -1.0f,  -1.0f,  0.0f,  0.0f,
            // +Z
            -1.0f, -1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
             1.0f, -1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
             1.0f,  1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
             1.0f,  1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,   0.0f,  0.0f,  1.0f,
            // -Z
             1.0f, -1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
             1.0f, -1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
             1.0f,  1.0f, -1.0f,   0.0f,  0.0f, -1.0f,
        };

        glGenVertexArrays(1, &groundVAO);
        glGenBuffers(1, &groundVBO);
        glBindVertexArray(groundVAO);
        glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(groundVertices), groundVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(GLfloat)));
    }

    const float groundSize = 1000.0f;
    const glm::vec3 groundCenter(0.0f, 0.0f, 0.0f);
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(groundCenter.x, -groundSize, groundCenter.z));
    model = glm::scale(model, glm::vec3(groundSize, groundSize, groundSize));
    shader.setMat4("model", model);
    shader.setMat4("previousModel", model);
    shader.setVec3("groundCenter", groundCenter);
    shader.setFloat("groundSize", groundSize);
    shader.setFloat("groundTextureScale", 100.0f);
    shader.setBool("groundMaterial_valid", true);

    for (int i = 0; i < 5; ++i)
    {
        glActiveTexture(GL_TEXTURE8 + i);
        glBindTexture(GL_TEXTURE_2D, groundTextures[i]);
    }
    shader.setInt("groundMaterial.texture_ao", 8);
    shader.setInt("groundMaterial.texture_base_color", 9);
    shader.setInt("groundMaterial.texture_metallic", 10);
    shader.setInt("groundMaterial.texture_normal", 11);
    shader.setInt("groundMaterial.texture_roughness", 12);
    shader.setBool("groundMaterial.texture_ao_valid", groundTextures[0] != 0);
    shader.setBool("groundMaterial.texture_base_color_valid", groundTextures[1] != 0);
    shader.setBool("groundMaterial.texture_metallic_valid", groundTextures[2] != 0);
    shader.setBool("groundMaterial.texture_normal_valid", groundTextures[3] != 0);
    shader.setBool("groundMaterial.texture_roughness_valid", groundTextures[4] != 0);

    glBindVertexArray(groundVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    shader.setBool("groundMaterial_valid", false);
    shader.setBool("groundMaterial.texture_ao_valid", false);
    shader.setBool("groundMaterial.texture_base_color_valid", false);
    shader.setBool("groundMaterial.texture_metallic_valid", false);
    shader.setBool("groundMaterial.texture_normal_valid", false);
    shader.setBool("groundMaterial.texture_roughness_valid", false);
}

float Halton(unsigned int index, unsigned int base)
{
    float result = 0.0f;
    float fraction = 1.0f / (float)base;
    while (index > 0)
    {
        result += (float)(index % base) * fraction;
        index /= base;
        fraction /= (float)base;
    }
    return result;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    float cameraSpeed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        ourCamera.ProcessKeyboard(Camera_Movement::FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        ourCamera.ProcessKeyboard(Camera_Movement::BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        ourCamera.ProcessKeyboard(Camera_Movement::LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        ourCamera.ProcessKeyboard(Camera_Movement::RIGHT, deltaTime);
    static bool previousBState = false;
    bool currentBState = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;

    if (currentBState && !previousBState)
    {
        startAA = !startAA;
    }

    previousBState = currentBState;

    glm::vec3 position = ourCamera.GetCameraPosition();
    if (position.y < cameraMinHeight)
    {
        position.y = cameraMinHeight;
        ourCamera.SetCameraPosition(position);
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    ourCamera.ProcessMouseMovement(xpos, ypos, true);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    ourCamera.ProcessMouseScroll(yoffset);
}
