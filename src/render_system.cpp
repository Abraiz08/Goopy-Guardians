#include "GL/glcorearb.h"
#include "freetype/freetype.h"
#include "freetype/ftglyph.h"
#include "freetype/ftimage.h"
#include "freetype/fttypes.h"
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "particle_system.hpp"
#ifndef NOMINMAX
    #define NOMINMAX
#endif

#include "render_system.hpp"
#include <iostream>
#include <GL/gl3w.h>
#include <entt/entt.hpp>

#include <fstream>
#include <sstream>
#include "project_path.hpp"
#include "components.hpp"
#include "collision_mesh.hpp"

#include <GLFW/glfw3.h>

#include "macros.hpp"

bool gl_errs()
{
    GLenum error = glGetError();

    if (error == GL_NO_ERROR)
        return false;

    while (error != GL_NO_ERROR)
    {
        const char* error_str = "";
        switch (error)
        {
            case GL_INVALID_OPERATION:
                error_str = "INVALID_OPERATION";
                break;
            case GL_INVALID_ENUM:
                error_str = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error_str = "INVALID_VALUE";
                break;
            case GL_OUT_OF_MEMORY:
                error_str = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error_str = "INVALID_FRAMEBUFFER_OPERATION";
                break;
            default:
                error_str = "DEFAULT ERR";
                break;
        }

        std::cerr << "OpenGL: " << error_str << std::endl;
        error = glGetError();
        assert(false);
    }

    return true;
}

// game res
const float INTERNAL_WIDTH  = 640.0f;
const float INTERNAL_HEIGHT = 360.0f;

const glm::vec2 INTERNAL_DISPLAY_DIMENSIONS = glm::vec2(640.0f, 360.0f);
const glm::vec2 INTERNAL_CENTER             = INTERNAL_DISPLAY_DIMENSIONS / glm::vec2(2.0f);

// Assumes 64 x 64 world with 16 x 16 tiles
const glm::vec2 WORLD_DIMENSIONS = glm::vec2(1024.0f, 1024.0f);

// 32 pixels of padding on left and right margins, 18 pixels of padding on top and bottom
const glm::vec2 CAMERA_PADDING = glm::vec2(32.0f, 18.0f);

glm::vec2 PADDED_INTERNAL_DISPLAY_DIMENSIONS = INTERNAL_DISPLAY_DIMENSIONS + (glm::vec2(2.0f) * CAMERA_PADDING);

const float GLYPH_HEIGHT = 48.0f;
const float GLYPH_WIDTH  = 30.0f;

const float     NO_ROTATION  = 0.0f;
const glm::vec3 NO_SCALING   = {1.0f, 1.0f, 1.0f};
const float     FULL_OPACITY = 1.0f;
const float     NO_BAKE      = 0.0f;
const float     FULL_BAKE    = 1.0f;

const float NEAR_PLANE = 0.01f;
const float FAR_PLANE  = 100.0f;
const float EPSILON    = 0.05f;

const float AVAILABLE_DEPTH = FAR_PLANE - NEAR_PLANE;
const float DEPTH_PER_LAYER = AVAILABLE_DEPTH / RenderLayer_Count;

const float UI_DISTANCE = NEAR_PLANE + EPSILON;

int MAX_SIMPLE_LIGHTS   = 100;
int MAX_SHADOW_LIGHTS   = 100;
int MAX_INFINITE_LIGHTS = 1;

RenderSystem::RenderSystem(entt::registry& r, AnimationBank& a, GLFWwindow* w)
    : registry(r)
    , animationBank(a)
    , window(w)
{
    gl_errs();
    loadShaders();
    gl_errs();

    init();
    gl_errs();

    // initialize shader
    for (auto f: shaderInit) f(this);
    gl_errs();
}

RenderSystem::~RenderSystem()
{
    if (quadVBO)
        glDeleteBuffers(1, &quadVBO);
    if (quadIBO)
        glDeleteBuffers(1, &quadIBO);

    if (worldQuadVAO)
        glDeleteVertexArrays(1, &worldQuadVAO);
    if (worldQuadInstVBO)
        glDeleteBuffers(1, &worldQuadInstVBO);

    if (gBuffer)
        glDeleteFramebuffers(1, &gBuffer);

    if (meshVBO)
        glDeleteBuffers(1, &meshVBO);
    if (meshIBO)
        glDeleteBuffers(1, &meshIBO);
    if (meshVAO)
        glDeleteBuffers(1, &meshVAO);

    if (screenQuadVAO)
        glDeleteVertexArrays(1, &screenQuadVAO);
    if (screenQuadFBO)
        glDeleteFramebuffers(1, &screenQuadFBO);

    for (size_t i = 0; i < Shader_Count; ++i)
    {
        if (shaderPrograms[i])
            glDeleteProgram(shaderPrograms[i]);
    }

    resourceManager.unloadAll();
}

void RenderSystem::setCamera(glm::vec2 cameraPos, float zoom)
{
    cameraPosition = cameraPos;

    // At zoom == 1.0, 1 world unit = 1 internal screen unit
    cameraDimensions = INTERNAL_DISPLAY_DIMENSIONS * glm::vec2(zoom);

    glm::vec2 halfView = cameraDimensions * glm::vec2(0.5f);

    viewMat = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f / zoom, 1.0f / zoom, 1.0f));
    viewMat = glm::translate(viewMat, glm::vec3(halfView.x - cameraPos.x, halfView.y - cameraPos.y, 0.0f));

    glm::vec2 totalPadding = glm::vec2(2.0f) * CAMERA_PADDING;
    paddedCameraDimensions = cameraDimensions + totalPadding;

    glm::vec2 paddedHalfView = paddedCameraDimensions * glm::vec2(0.5f);

    glm::vec2 unpadScaling = (paddedCameraDimensions / cameraDimensions);

    glm::vec3 paddedViewMatScale = glm::vec3(1.0f / (zoom * unpadScaling.x), 1.0f / (zoom * unpadScaling.y), 1.0f);
    paddedViewMat                = glm::scale(glm::mat4(1.0f), paddedViewMatScale);
    paddedViewMat =
        glm::translate(paddedViewMat, glm::vec3(paddedHalfView.x - cameraPos.x, paddedHalfView.y - cameraPos.y, 0.0f));
};

// function taken from SimpleGL excercise
std::string RenderSystem::readShaderFile(const std::string& filename)
{
    std::cout << "Loading shader filename: " << filename << std::endl;

    std::ifstream ifs(filename);

    if (!ifs.good())
    {
        std::cerr << "ERROR: invalid filename loading shader from file: " << filename << std::endl;
        return "";
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

GLuint RenderSystem::compileShader(const char* source, GLenum type)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char info[512];
        glGetShaderInfoLog(shader, 512, nullptr, info);
        std::cerr << "Shader compile error: " << info << "\n";
    }
    return shader;
}

void RenderSystem::loadShaders()
{
    for (size_t i = 0; i < Shader_Count; ++i)
    {
        // get shaders
        std::string vertexShaderSource =
            readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/") + shaderNames[i] + ".vs.glsl");
        std::string fragmentShaderSource =
            readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/") + shaderNames[i] + ".fs.glsl");
        const char* vertexShaderSource_c   = vertexShaderSource.c_str();
        const char* fragmentShaderSource_c = fragmentShaderSource.c_str();
        GLuint      vertexShader           = compileShader(vertexShaderSource_c, GL_VERTEX_SHADER);
        GLuint      fragmentShader         = compileShader(fragmentShaderSource_c, GL_FRAGMENT_SHADER);

        // link shaders
        shaderPrograms[i] = glCreateProgram();
        glAttachShader(shaderPrograms[i], vertexShader);
        glAttachShader(shaderPrograms[i], fragmentShader);
        glLinkProgram(shaderPrograms[i]);
        GLint success;
        glGetProgramiv(shaderPrograms[i], GL_LINK_STATUS, &success);
        if (!success)
            std::cerr << "Shader program linking failed\n";

        // cleanup
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }
}

void RenderSystem::initGeometryShader(RenderSystem* rs)
{
    glUseProgram(rs->shaderPrograms[Shader_Geometry]);
    gl_errs();

    GLint atlasTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Geometry], "atlasTex");
    glUniform1i(atlasTexLoc, 0);
    gl_errs();

    GLint atlasSizePxLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Geometry], "atlasSizePx");
    glUniform2f(atlasSizePxLoc, rs->atlasDimensions.x, rs->atlasDimensions.y);
    gl_errs();

    GLint projectionMatLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Geometry], "projectionMat");
    glUniformMatrix4fv(projectionMatLoc, 1, GL_FALSE, glm::value_ptr(rs->projectionMat));
    gl_errs();

    glUseProgram(0);
    gl_errs();
}

void RenderSystem::initLightingShader(RenderSystem* rs)
{
    glUseProgram(rs->shaderPrograms[Shader_Lighting]);

    GLint gBufferMaxDimeneionsLoc =
        glGetUniformLocation(rs->shaderPrograms[Shader_Lighting], "G_BUFFER_MAX_DIMENSIONS");
    glUniform2fv(gBufferMaxDimeneionsLoc, 1, glm::value_ptr(WORLD_DIMENSIONS));

    GLint albedoTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Lighting], "albedoTex");
    glUniform1i(albedoTexLoc, 0);

    GLint normalTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Lighting], "normalTex");
    glUniform1i(normalTexLoc, 1);

    GLint heightTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Lighting], "heightTex");
    glUniform1i(heightTexLoc, 2);

    GLint bakeStrengthTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_Lighting], "bakeStrengthTex");
    glUniform1i(bakeStrengthTexLoc, 3);

    glUseProgram(0);
    gl_errs();
}

void RenderSystem::initMeshShader(RenderSystem* rs)
{
    auto shader = rs->shaderPrograms[Shader_Mesh];
    glUseProgram(shader);

    GLint projectionLoc = glGetUniformLocation(shader, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(rs->projectionMat));

    glUseProgram(0);
    gl_errs();
}

void RenderSystem::initSimpleColoredParticleShader(RenderSystem* rs)
{
    auto shader = rs->shaderPrograms[Shader_SimpleColoredParticle];
    glUseProgram(shader);

    GLint projectionLoc = glGetUniformLocation(shader, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(rs->projectionMat));

    rs->simpleColoredParticleTransformLoc = glGetUniformLocation(shader, "transform");

    glUseProgram(0);
    gl_errs();
}

void RenderSystem::initUIShader(RenderSystem* rs)
{
    glUseProgram(rs->shaderPrograms[Shader_UI]);

    GLint atlasTexLoc = glGetUniformLocation(rs->shaderPrograms[Shader_UI], "atlasTex");
    glUniform1i(atlasTexLoc, 0);

    GLint atlasDimensionsPxLoc = glGetUniformLocation(rs->shaderPrograms[Shader_UI], "atlasDimensionsPx");
    glUniform2f(atlasDimensionsPxLoc, rs->atlasDimensions.x, rs->atlasDimensions.y);

    GLint projectionMatLoc = glGetUniformLocation(rs->shaderPrograms[Shader_UI], "projectionMat");
    glUniformMatrix4fv(projectionMatLoc, 1, GL_FALSE, glm::value_ptr(rs->projectionMat));

    glUseProgram(0);
    gl_errs();
}

void RenderSystem::initScreenQuadShader(RenderSystem* rs)
{
    auto shader = rs->shaderPrograms[Shader_ScreenQuad];
    glUseProgram(shader);

    GLint textureDimensionsLoc = glGetUniformLocation(rs->shaderPrograms[Shader_ScreenQuad], "textureDimensions");
    glUniform2fv(textureDimensionsLoc, 1, glm::value_ptr(WORLD_DIMENSIONS));

    GLint texLoc = glGetUniformLocation(rs->shaderPrograms[Shader_ScreenQuad], "atlasTex");
    glUniform1i(texLoc, 0);

    gl_errs();
}

void RenderSystem::init()
{
    TextureHandle th = resourceManager.getTexture("master_atlas");

    atlasTexture    = th.texture_id;
    atlasDimensions = glm::vec2(static_cast<float>(th.width), static_cast<float>(th.height));

    paddedViewMat       = glm::mat4(1.0f);
    paddedProjectionMat = glm::ortho(
        0.0f,
        PADDED_INTERNAL_DISPLAY_DIMENSIONS.x,
        PADDED_INTERNAL_DISPLAY_DIMENSIONS.y,
        0.0f,
        abs(NEAR_PLANE),
        abs(FAR_PLANE)
    );

    viewMat       = glm::mat4(1.0f);
    projectionMat = glm::ortho(
        0.0f, INTERNAL_DISPLAY_DIMENSIONS.x, INTERNAL_DISPLAY_DIMENSIONS.y, 0.0f, abs(NEAR_PLANE), abs(FAR_PLANE)
    );

    defaultNormalSpriteFrame = animationBank.getFrame("default_normal");
    defaultHeightSpriteFrame = animationBank.getFrame("default_height");

    gl_errs();

    gl_errs();

    initQuadVBO();
    initQuadIBO();

    gl_errs();

    glBindVertexArray(worldQuadVAO);
    initWorldQuadInstVBO();
    glGenVertexArrays(1, &worldQuadVAO);
    initWorldQuadVAO();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTexture);
    glBindVertexArray(0);

    initGBuffer();

    initSimpleLightUBO();
    initShadowLightUBO();
    initInfiniteLightUBO();

    glBindVertexArray(screenQuadVAO);
    initLightingOutFBO();

    glGenVertexArrays(1, &screenQuadVAO);
    initScreenQuadVAO();

    glGenVertexArrays(1, &meshVAO);
    glBindVertexArray(meshVAO);
    initMeshVBO();
    initMeshIBO();
    initMeshVAO();
    glBindVertexArray(0);

    initUIQuadInstVBO();
    glGenVertexArrays(1, &uiQuadVAO);
    initUIQuadVAO();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void RenderSystem::initQuadVBO()
{
    static const float quad[20] = {-0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 0.5f,  -0.5f, 0.0f, 1.0f, 0.0f,
                                   0.5f,  0.5f,  0.0f, 1.0f, 1.0f, -0.5f, 0.5f,  0.0f, 0.0f, 1.0f};

    glGenBuffers(1, &quadVBO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
}

void RenderSystem::initQuadIBO()
{
    static const unsigned index[6] = {0, 1, 2, 0, 2, 3};

    glGenBuffers(1, &quadIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index), index, GL_STATIC_DRAW);
}

void RenderSystem::initWorldQuadInstVBO()
{
    glGenBuffers(1, &worldQuadInstVBO);
    glBindBuffer(GL_ARRAY_BUFFER, worldQuadInstVBO);
}

void RenderSystem::initWorldQuadVAO()
{
    glBindVertexArray(worldQuadVAO);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIBO);

    // Per-vertex stream
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    // Per-instance stream
    glBindBuffer(GL_ARRAY_BUFFER, worldQuadInstVBO);
    const GLsizei stride = sizeof(WorldQuadInstance);

    // translation at 5
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, translation));
    glVertexAttribDivisor(5, 1);

    // rotation at 6
    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, rotation));
    glVertexAttribDivisor(6, 1);

    // scale at 7
    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, scale));
    glVertexAttribDivisor(7, 1);

    // bakeStrength at 8
    glEnableVertexAttribArray(8);
    glVertexAttribPointer(8, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, bakeStrength));
    glVertexAttribDivisor(8, 1);

    // tint at 9
    glEnableVertexAttribArray(9);
    glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, tint));
    glVertexAttribDivisor(9, 1);

    // albedoRect at 10
    glEnableVertexAttribArray(10);
    glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, albedoRectPx));
    glVertexAttribDivisor(10, 1);

    // normalRect at 11
    glEnableVertexAttribArray(11);
    glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, normalRectPx));
    glVertexAttribDivisor(11, 1);

    // heightRect at 12
    glEnableVertexAttribArray(12);
    glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(WorldQuadInstance, heightRectPx));
    glVertexAttribDivisor(12, 1);

    glBindVertexArray(0);
}

void RenderSystem::initGBuffer()
{
    int width  = static_cast<int>(WORLD_DIMENSIONS.x);
    int height = static_cast<int>(WORLD_DIMENSIONS.y);

    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);

    glGenTextures(1, &gAlbedoTex);
    glBindTexture(GL_TEXTURE_2D, gAlbedoTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gAlbedoTex, 0);

    glGenTextures(1, &gNormalTex);
    glBindTexture(GL_TEXTURE_2D, gNormalTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormalTex, 0);

    glGenTextures(1, &gHeightTex);
    glBindTexture(GL_TEXTURE_2D, gHeightTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, width, height, 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gHeightTex, 0);

    glGenTextures(1, &gBakeStrengthTex);
    glBindTexture(GL_TEXTURE_2D, gBakeStrengthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, gBakeStrengthTex, 0);

    glGenRenderbuffers(1, &gDepthRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, gDepthRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gDepthRBO);

    GLenum drawBuffers[] = {
        GL_COLOR_ATTACHMENT0, // albedo
        GL_COLOR_ATTACHMENT1, // normal
        GL_COLOR_ATTACHMENT2, // height
        GL_COLOR_ATTACHMENT3  // bakeStrength
    };
    glDrawBuffers(4, drawBuffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "G-buffer init incomplete" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void RenderSystem::initLightingOutFBO()
{
    glGenFramebuffers(1, &lightingOutFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, lightingOutFBO);

    glGenTextures(1, &lightingOutTex);
    glBindTexture(GL_TEXTURE_2D, lightingOutTex);

    // Allocated dimensions must match that of GBuffer
    int width  = static_cast<int>(WORLD_DIMENSIONS.x);
    int height = static_cast<int>(WORLD_DIMENSIONS.y);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lightingOutTex, 0);

    glDrawBuffer(GL_COLOR_ATTACHMENT0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Lighting out texture init incomplete" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void RenderSystem::initUIQuadInstVBO()
{
    glGenBuffers(1, &uiQuadInstVBO);
    glBindBuffer(GL_ARRAY_BUFFER, uiQuadInstVBO);
}

void RenderSystem::initUIQuadVAO()
{
    glBindVertexArray(uiQuadVAO);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIBO);

    // Per-vertex stream
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    // Per-instance stream
    glBindBuffer(GL_ARRAY_BUFFER, uiQuadInstVBO);
    const GLsizei stride = sizeof(UIQuadInstance);

    // translation at 5
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, translation));
    glVertexAttribDivisor(5, 1);

    // rotation at 6
    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, rotation));
    glVertexAttribDivisor(6, 1);

    // scale at 7
    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, scale));
    glVertexAttribDivisor(7, 1);

    // opacity at 8
    glEnableVertexAttribArray(8);
    glVertexAttribPointer(8, 1, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, opacity));
    glVertexAttribDivisor(8, 1);

    // tint at 9
    glEnableVertexAttribArray(9);
    glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, tint));
    glVertexAttribDivisor(9, 1);

    // atlasRect at 10
    glEnableVertexAttribArray(10);
    glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(UIQuadInstance, atlasRectPx));
    glVertexAttribDivisor(10, 1);

    glBindVertexArray(0); // add this
}

void RenderSystem::initScreenQuadVAO()
{
    glBindVertexArray(screenQuadVAO);

    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIBO);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);
}

void RenderSystem::initScreenQuadFBO() {}

void RenderSystem::initMeshVBO()
{
    glGenBuffers(1, &meshVBO);
    glBindBuffer(GL_ARRAY_BUFFER, meshVBO);
}

void RenderSystem::initMeshIBO()
{
    glGenBuffers(1, &meshIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshIBO);
}

void RenderSystem::initMeshVAO()
{
    glBindVertexArray(meshVAO);

    glBindBuffer(GL_ARRAY_BUFFER, meshVBO);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshIBO);
    glBindVertexArray(0);
}

void RenderSystem::initSimpleLightUBO()
{
    glGenBuffers(1, &simpleLightUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, simpleLightUBO);

    // Simple light and point lights share same structure
    glBufferData(GL_UNIFORM_BUFFER, sizeof(PointLightInstance) * MAX_SIMPLE_LIGHTS, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    GLuint program    = shaderPrograms[Shader_Lighting];
    GLuint blockIndex = glGetUniformBlockIndex(program, "simpleLightsBlock");

    glUniformBlockBinding(program, blockIndex, UBO_SIMPLE_LIGHTS);

    glBindBufferBase(GL_UNIFORM_BUFFER, UBO_SIMPLE_LIGHTS, simpleLightUBO);
}

void RenderSystem::initShadowLightUBO()
{
    glGenBuffers(1, &shadowLightUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, shadowLightUBO);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(PointLightInstance) * MAX_SHADOW_LIGHTS, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    GLuint program    = shaderPrograms[Shader_Lighting];
    GLuint blockIndex = glGetUniformBlockIndex(program, "shadowLightsBlock");

    glUniformBlockBinding(program, blockIndex, UBO_SHADOW_LIGHTS);

    glBindBufferBase(GL_UNIFORM_BUFFER, UBO_SHADOW_LIGHTS, shadowLightUBO);
}

void RenderSystem::initInfiniteLightUBO()
{
    glGenBuffers(1, &infiniteLightUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, infiniteLightUBO);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(InfiniteLightInstance) * MAX_INFINITE_LIGHTS, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    GLuint program    = shaderPrograms[Shader_Lighting];
    GLuint blockIndex = glGetUniformBlockIndex(program, "infiniteLightsBlock");

    glUniformBlockBinding(program, blockIndex, UBO_INFINITE_LIGHTS);

    glBindBufferBase(GL_UNIFORM_BUFFER, UBO_INFINITE_LIGHTS, infiniteLightUBO);
}

void RenderSystem::render()
{
    renderWorldQuads();

    renderUpscale();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    renderSimpleColoredParticles();
    renderMeshes();

    renderHighlights();

    renderUI();

    gl_errs();
}

void RenderSystem::renderWorldQuads()
{
    int width  = static_cast<int>(paddedCameraDimensions.x);
    int height = static_cast<int>(paddedCameraDimensions.y);

    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    glViewport(0, 0, width, height);

    const GLenum gbufs[4] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3};
    glDrawBuffers(4, gbufs);

    glDisable(GL_BLEND);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderPrograms[Shader_Geometry]);
    glBindVertexArray(worldQuadVAO);

    worldQuadInstances.clear();
    insertWorldSprites();
    insertWorldTexts();
    uploadWorldQuads();

    glActiveTexture(GL_TEXTURE0);               // select texture unit 0
    glBindTexture(GL_TEXTURE_2D, atlasTexture); // your atlas GL texture handle

    GLint viewMatLoc = glGetUniformLocation(shaderPrograms[Shader_Geometry], "viewMat");
    glUniformMatrix4fv(viewMatLoc, 1, GL_FALSE, glm::value_ptr(paddedViewMat));

    glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, static_cast<GLsizei>(worldQuadInstances.size()));

    glBindFramebuffer(GL_FRAMEBUFFER, lightingOutFBO);
    glViewport(0, 0, width, height);

    glDisable(GL_DEPTH_TEST); // layer ordering done MANUALLY
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderPrograms[Shader_Lighting]);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gAlbedoTex);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gNormalTex);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gHeightTex);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, gBakeStrengthTex);

    insertSimpleLights();
    uploadSimpleLights();

    insertShadowLights();
    uploadShadowLights();

    insertInfiniteLights();
    uploadInfiniteLights();

    uploadAmbientLight();

    GLint cameraPositionLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "cameraPosition");
    glUniform2fv(cameraPositionLoc, 1, glm::value_ptr(cameraPosition));

    GLint cameraDimensionsLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "cameraDimensions");
    glUniform2fv(cameraDimensionsLoc, 1, glm::value_ptr(paddedCameraDimensions));

    // Draw a single quad that covers the screen
    glBindVertexArray(screenQuadVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
    glUseProgram(0);
}

void RenderSystem::renderUI()
{
    auto program = shaderPrograms[Shader_UI];
    glUseProgram(program);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasTexture);

    uiQuadInstances.clear();
    insertUISprites();
    insertUITexts();

    uploadUIQuads();

    glBindVertexArray(uiQuadVAO);

    glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, static_cast<GLsizei>(uiQuadInstances.size()));
}

void RenderSystem::renderUpscale()
{
    glUseProgram(shaderPrograms[Shader_ScreenQuad]);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    int windowWidth, windowHeight;
    glfwGetFramebufferSize(window, &windowWidth, &windowHeight);
    glViewport(0, 0, windowWidth, windowHeight);

    GLint sampleDimensionsLoc = glGetUniformLocation(shaderPrograms[Shader_ScreenQuad], "sampleDimensions");
    glUniform2fv(sampleDimensionsLoc, 1, glm::value_ptr(cameraDimensions));

    GLint sampleBottomLeftLoc = glGetUniformLocation(shaderPrograms[Shader_ScreenQuad], "sampleBottomLeft");
    glUniform2fv(sampleBottomLeftLoc, 1, glm::value_ptr(CAMERA_PADDING));

    glm::vec2 screenCenter    = cameraDimensions / glm::vec2(2.0);
    GLint     quadPositionLoc = glGetUniformLocation(shaderPrograms[Shader_ScreenQuad], "quadPosition");
    glUniform2fv(quadPositionLoc, 1, glm::value_ptr(screenCenter));

    GLint quadDimensionsLoc = glGetUniformLocation(shaderPrograms[Shader_ScreenQuad], "quadDimensions");
    glUniform2fv(quadDimensionsLoc, 1, glm::value_ptr(cameraDimensions)); // ALSO NOT TYPO

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, lightingOutTex);

    glBindVertexArray(screenQuadVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void RenderSystem::renderMeshes()
{
    auto program = shaderPrograms[Shader_Mesh];
    glUseProgram(program);

    glBindVertexArray(meshVAO);

    for (entt::entity entity: registry.view<MeshRenderer, Position, Motion>())
    {
        auto [mr, pos, motion] = registry.get<MeshRenderer, Position, Motion>(entity);

        // skip if not visible
        if (!mr.visible)
            continue;

        glm::mat4 modelMat(1.0);
        modelMat = glm::translate(modelMat, glm::vec3(pos.x, pos.y, -FAR_PLANE + EPSILON));
        modelMat = glm::rotate(modelMat, motion.rotation, glm::vec3(0.0, 0.0, 1.0));
        modelMat = glm::scale(modelMat, mr.scale);

        glm::mat4 transform = viewMat * modelMat;
        drawMesh(mr.mesh->vertices, mr.mesh->indices, transform, mr.color, GL_TRIANGLES);
    }
}

void RenderSystem::insertWorldSprites()
{
    auto view = registry.view<SpriteRenderer, Position>(entt::exclude<IsUI>);

    for (entt::entity e: view)
    {
        SpriteRenderer& sr = this->registry.get<SpriteRenderer>(e);

        if (!sr.visible)
            continue;

        Position p = this->registry.get<Position>(e);

        float rotation = 0.0f;
        if (Motion* motion = registry.try_get<Motion>(e))
        {
            rotation = motion->rotation;
        }

        SpriteFrame albedoFrame;
        SpriteFrame normalFrame;
        SpriteFrame heightFrame;

        AnimationPlayer* ap = registry.try_get<AnimationPlayer>(e);

        albedoFrame = ap ? animationBank.getFrame(sr.spriteName, *ap) : animationBank.getFrame(sr.spriteName);

        if (sr.defaultNormal)
        {
            normalFrame = defaultNormalSpriteFrame;
        }
        else
        {
            normalFrame = ap ? animationBank.getFrame(sr.spriteName + "_normal", *ap)
                             : animationBank.getFrame(sr.spriteName + "_normal");
        }

        if (sr.defaultHeight)
        {
            heightFrame = defaultHeightSpriteFrame;
        }
        else
        {
            heightFrame = ap ? animationBank.getFrame(sr.spriteName + "_height", *ap)
                             : animationBank.getFrame(sr.spriteName + "_height");
        }

        insertWorldQuadInstance(
            p.pos, rotation, sr.scale, sr.bakeStrength, sr.tint, albedoFrame, normalFrame, heightFrame
        );
    }
}

void RenderSystem::uploadWorldQuads()
{
    std::sort(
        worldQuadInstances.begin(),
        worldQuadInstances.end(),
        [](const WorldQuadInstance& a, const WorldQuadInstance& b) { return a.translation.y < b.translation.y; }
    );

    glBindBuffer(GL_ARRAY_BUFFER, worldQuadInstVBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        worldQuadInstances.size() * sizeof(WorldQuadInstance),
        worldQuadInstances.data(),
        GL_DYNAMIC_DRAW
    );
}

void RenderSystem::insertPointLightInstance(
    std::vector<PointLightInstance>& instances, PointLight& pointLight, Position& position
)
{
    PointLightInstance pointLightInst;

    pointLightInst.positionRadius = glm::vec4(position.pos, pointLight.height, pointLight.radius);
    pointLightInst.colorFalloff   = glm::vec4(pointLight.color, pointLight.falloff);

    instances.push_back(pointLightInst);
}

void RenderSystem::insertSimpleLights()
{
    simpleLightInstances.clear();

    auto view = registry.view<PointLight>((entt::exclude<CastShadow>));

    for (entt::entity e: view)
    {
        PointLight& pointLight = registry.get<PointLight>(e);

        if (!pointLight.lightOn)
            continue;

        Position& position = registry.get<Position>(e);

        insertPointLightInstance(simpleLightInstances, pointLight, position);
    }
}

void RenderSystem::uploadSimpleLights()
{
    glBindBuffer(GL_UNIFORM_BUFFER, simpleLightUBO);

    int numSimpleLightsInUse = simpleLightInstances.size();

    if (simpleLightInstances.size() > MAX_SIMPLE_LIGHTS)
    {
        std::cerr
            << "Warning: number of simple lights in scene ("
            << simpleLightInstances.size()
            << ") exceeds MAX_SIMPLE_LIGHTS ("
            << MAX_SIMPLE_LIGHTS
            << "). Extra lights will be ignored."
            << std::endl;

        numSimpleLightsInUse = MAX_SIMPLE_LIGHTS;
    }

    glBufferSubData(
        GL_UNIFORM_BUFFER, 0, sizeof(PointLightInstance) * numSimpleLightsInUse, simpleLightInstances.data()
    );

    GLint numSimpleLightsInUseLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "numSimpleLightsInUse");
    glUniform1i(numSimpleLightsInUseLoc, numSimpleLightsInUse);
}

void RenderSystem::insertShadowLights()
{
    shadowLightInstances.clear();

    auto view = registry.view<PointLight, CastShadow>();

    for (entt::entity e: view)
    {
        PointLight& pointLight = registry.get<PointLight>(e);

        if (!pointLight.lightOn)
            continue;

        Position& position = registry.get<Position>(e);

        insertPointLightInstance(shadowLightInstances, pointLight, position);
    }
}

void RenderSystem::uploadShadowLights()
{
    glBindBuffer(GL_UNIFORM_BUFFER, shadowLightUBO);

    int numShadowLightsInUse = shadowLightInstances.size();

    if (shadowLightInstances.size() > MAX_SHADOW_LIGHTS)
    {
        std::cerr
            << "Warning: number of shadow lights in scene ("
            << shadowLightInstances.size()
            << ") exceeds MAX_SHADOW_LIGHTS ("
            << MAX_SHADOW_LIGHTS
            << "). Extra lights will be ignored."
            << std::endl;

        numShadowLightsInUse = MAX_SHADOW_LIGHTS;
    }

    glBufferSubData(
        GL_UNIFORM_BUFFER, 0, sizeof(PointLightInstance) * numShadowLightsInUse, shadowLightInstances.data()
    );

    GLint numPointLightsInUseLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "numShadowLightsInUse");
    glUniform1i(numPointLightsInUseLoc, numShadowLightsInUse);
}

void RenderSystem::insertInfiniteLights()
{
    infiniteLightInstances.clear();

    auto view = registry.view<InfiniteLight>();

    for (entt::entity e: view)
    {
        InfiniteLight infiniteLight = registry.get<InfiniteLight>(e);

        if (!infiniteLight.lightOn)
            continue;

        InfiniteLightInstance infiniteLightInst;

        infiniteLightInst.directionRayLength = glm::vec4(infiniteLight.direction, infiniteLight.rayLength);
        infiniteLightInst.color              = glm::vec4(infiniteLight.color, 1.0);

        infiniteLightInstances.push_back(infiniteLightInst);
    }
}

void RenderSystem::uploadInfiniteLights()
{
    glBindBuffer(GL_UNIFORM_BUFFER, infiniteLightUBO);

    int numInfiniteLightsInUse = infiniteLightInstances.size();

    if (infiniteLightInstances.size() > MAX_INFINITE_LIGHTS)
    {
        std::cerr
            << "Warning: number of infinite lights in scene ("
            << infiniteLightInstances.size()
            << ") exceeds MAX_INFNINTE_LIGHTS ("
            << MAX_INFINITE_LIGHTS
            << "). Extra lights will be ignored."
            << std::endl;

        numInfiniteLightsInUse = MAX_INFINITE_LIGHTS;
    }

    glBufferSubData(
        GL_UNIFORM_BUFFER, 0, sizeof(InfiniteLightInstance) * numInfiniteLightsInUse, infiniteLightInstances.data()
    );

    GLint numInfiniteLightsInUseLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "numInfiniteLightsInUse");

    glUniform1i(numInfiniteLightsInUseLoc, numInfiniteLightsInUse);
}

void RenderSystem::uploadAmbientLight()
{
    glm::vec3 ambientLight;

    auto view = registry.view<AmbientLight>();

    if (view.size() >= 1)
    {
        AmbientLight al = registry.get<AmbientLight>(view.front());
        ambientLight    = al.color;
    }
    else
    {
        ambientLight = glm::vec3(0.0);
    }

    if (view.size() > 1)
    {
        std::cerr
            << "Warning: number of ambient lights in scene ("
            << view.size()
            << ") exceeds 1. Extra lights will be ignored."
            << std::endl;
    }

    glUseProgram(shaderPrograms[Shader_Lighting]);
    GLint ambientColorLoc = glGetUniformLocation(shaderPrograms[Shader_Lighting], "ambientLight");

    glUniform3fv(ambientColorLoc, 1, glm::value_ptr(ambientLight));
}

void RenderSystem::insertWorldQuadInstance(

    glm::vec2 position,
    float     rotation,
    glm::vec2 scale,
    float     bakeStrength,
    glm::vec4 tint,

    SpriteFrame& albedoFrame,
    SpriteFrame& normalFrame,
    SpriteFrame& heightFrame
)
{
    WorldQuadInstance worldQuadInst;
    worldQuadInst.translation  = position;
    worldQuadInst.rotation     = rotation;
    worldQuadInst.scale        = scale;
    worldQuadInst.bakeStrength = bakeStrength;
    worldQuadInst.tint         = tint;
    worldQuadInst.albedoRectPx = glm::vec4({albedoFrame.atlas_coords, albedoFrame.dimensions});
    worldQuadInst.normalRectPx = glm::vec4({normalFrame.atlas_coords, normalFrame.dimensions});
    worldQuadInst.heightRectPx = glm::vec4({heightFrame.atlas_coords, heightFrame.dimensions});

    worldQuadInstances.push_back(worldQuadInst);
}

void RenderSystem::insertWorldTexts()
{
    auto view = registry.view<TextRenderer>(entt::exclude<IsUI>);

    for (entt::entity e: view)
    {
        TextRenderer tr  = this->registry.get<TextRenderer>(e);
        Position     pos = this->registry.get<Position>(e);

        if (!tr.visible)
        {
            continue;
        }

        insertText(tr, glm::vec3(pos.pos + tr.startPos, 0.0), false);
    }
}

void RenderSystem::insertText(TextRenderer tr, glm::vec3 pos, bool isUI)
{
    glm::vec2 startPos = glm::vec2(pos.x, pos.y);

    // cursor represents top left of current glyph position
    glm::vec2 cursorPos = startPos;

    // tr.fontScale set to GLYPH_HEIGHT should render a glyph that's actually that tall
    float scale = (tr.fontScale / GLYPH_HEIGHT);

    float     baseGlyphWidth    = GLYPH_WIDTH * scale;
    float     baseGlyphHeight   = GLYPH_HEIGHT * scale;
    glm::vec2 glphyCenterOffset = {baseGlyphWidth / 2.0, baseGlyphHeight / 2.0};

    float nextLineOffset = baseGlyphHeight;

    std::string spriteName;
    for (size_t i = 0; i < tr.text.size(); i++)
    {
        glm::vec2 glyphOffset;

        if (tr.text[i] == '\n')
        {
            cursorPos.x = startPos.x;
            cursorPos.y += nextLineOffset;
            nextLineOffset = baseGlyphHeight;
            continue;
        }
        else if (tr.text[i] == '@')
        {
            i++;
            std::string specialString;

            while (tr.text[i] != '@')
            {
                specialString.push_back(tr.text[i]);
                i++;
            }
            spriteName = specialString;
        }
        else
        {
            spriteName = tr.text.substr(i, 1);
        }

        SpriteFrame albedoSpriteFrame = animationBank.getFrame(spriteName);

        glm::vec2 glyphCenter =
            cursorPos + (glm::vec2(albedoSpriteFrame.dimensions) * glm::vec2(scale) / glm::vec2(2.0f));

        float spriteHeight = albedoSpriteFrame.dimensions.y * scale;
        float spriteWidth  = albedoSpriteFrame.dimensions.x * scale;

        // If a image that's taller than the base glyphs is inserted, next line should be pushed down further
        // Conventional text editors align existing text with the bottom edge of images, but that's way harder
        // then aligning with the top edge which is how we do it
        nextLineOffset = spriteHeight > nextLineOffset ? spriteHeight : nextLineOffset;

        if (isUI)
        {
            insertUIQuadInstance(
                glm::vec3(glyphCenter, pos.z), NO_ROTATION, glm::vec2(scale), FULL_OPACITY, tr.color, albedoSpriteFrame
            );
        }
        else
        {
            insertWorldQuadInstance(
                glyphCenter,
                NO_ROTATION,
                glm::vec2(scale),
                FULL_BAKE,
                tr.color,
                albedoSpriteFrame,
                defaultNormalSpriteFrame,
                defaultHeightSpriteFrame
            );
        }

        cursorPos.x += spriteWidth;

        if (tr.wrapWidth > 0.0 && cursorPos.x + baseGlyphWidth > tr.wrapWidth)
        {
            cursorPos.x = startPos.x;
            cursorPos.y += nextLineOffset;
            nextLineOffset = baseGlyphHeight;
        }
    }
}

void RenderSystem::insertUIQuadInstance(
    glm::vec3 position, float rotation, glm::vec2 scale, float opacity, glm::vec4 tint, SpriteFrame& spriteFrame
)
{
    UIQuadInstance uiQuadInst;
    uiQuadInst.translation = position;
    uiQuadInst.rotation    = rotation;

    uiQuadInst.scale   = scale;
    uiQuadInst.opacity = opacity;
    uiQuadInst.tint    = tint;

    uiQuadInst.atlasRectPx = glm::vec4({spriteFrame.atlas_coords, spriteFrame.dimensions});

    uiQuadInstances.push_back(uiQuadInst);
}

float RenderSystem::calculateLayerDepth(int layerN)
{
    return -NEAR_PLANE - (static_cast<float>(layerN) * DEPTH_PER_LAYER) - EPSILON;
}

void RenderSystem::insertUISprites()
{
    auto renderFunc = [&](auto layerN) constexpr
    {
        auto view = registry.view<RenderLayer<layerN>, SpriteRenderer, IsUI>();

        for (entt::entity e: view)
        {
            SpriteRenderer& sr = this->registry.get<SpriteRenderer>(e);

            if (!sr.visible)
                continue;

            Position p = this->registry.get<Position>(e);

            float rotation = 0.0f;
            if (Motion* motion = registry.try_get<Motion>(e))
            {
                rotation = motion->rotation;
            }

            SpriteFrame albedoFrame;

            AnimationPlayer* ap = registry.try_get<AnimationPlayer>(e);

            albedoFrame = ap ? animationBank.getFrame(sr.spriteName, *ap) : animationBank.getFrame(sr.spriteName);

            insertUIQuadInstance(
                glm::vec3(p.pos, calculateLayerDepth(layerN)), rotation, sr.scale, sr.opacity, sr.tint, albedoFrame
            );
        }
    };

    constexpr_for<0, RenderLayer_Count, 1>(renderFunc);
}

void RenderSystem::insertUITexts()
{
    auto renderFunc = [&](auto layerN) constexpr
    {
        auto view = registry.view<RenderLayer<layerN>, TextRenderer, IsUI>();

        for (entt::entity e: view)
        {
            TextRenderer tr  = this->registry.get<TextRenderer>(e);
            Position     pos = this->registry.get<Position>(e);

            if (!tr.visible)
            {
                continue;
            }

            float textBias = EPSILON; // Text will always be drawn ontop of sprites in the same layer
            insertText(tr, glm::vec3(pos.pos + tr.startPos, calculateLayerDepth(layerN) + textBias), true);
        }
    };

    constexpr_for<0, RenderLayer_Count, 1>(renderFunc);
}

void RenderSystem::uploadUIQuads()
{
    std::sort(
        uiQuadInstances.begin(),
        uiQuadInstances.end(),
        [](const UIQuadInstance& a, const UIQuadInstance& b) { return a.translation.z < b.translation.z; }
    );

    glBindBuffer(GL_ARRAY_BUFFER, uiQuadInstVBO);
    glBufferData(
        GL_ARRAY_BUFFER, uiQuadInstances.size() * sizeof(UIQuadInstance), uiQuadInstances.data(), GL_DYNAMIC_DRAW
    );
}

void RenderSystem::renderHighlights()
{
    glUseProgram(shaderPrograms[Shader_Mesh]);
    glBindVertexArray(meshVAO);

    for (entt::entity e: registry.view<HighlightBox, Position>())
    {
        auto [hb, pos] = registry.get<HighlightBox, Position>(e);

        if (!hb.visible)
            continue;

        // create outline
        glm::vec2              gridSize(16.0f, 16.0f);
        float                  hw       = hb.size * gridSize.x * 0.5f;
        float                  hh       = hb.size * gridSize.y * 0.5f;
        std::vector<glm::vec2> vertices = {
            {-hw, -hh},
            { hw, -hh},
            { hw,  hh},
            {-hw,  hh}
        };
        std::vector<uint16_t> indices = {0, 1, 2, 3};

        glm::mat4 modelMat =
            glm::translate(glm::mat4(1.0f), glm::vec3(pos.pos.x, pos.pos.y + hh / 4, -(FAR_PLANE - EPSILON)));
        glm::mat4 transform = viewMat * modelMat;

        glm::vec4 white(1.0f, 1.0f, 1.0f, 1.0f);

        drawMesh(vertices, indices, transform, white, GL_LINE_LOOP);
    }
}

void RenderSystem::drawMesh(
    const std::vector<glm::vec2>& vertices,
    const std::vector<uint16_t>&  indices,
    const glm::mat4&              transform,
    const glm::vec4&              color,
    GLenum                        mode = GL_TRIANGLES
)
{
    auto program = shaderPrograms[Shader_Mesh];
    glUseProgram(program);
    glBindVertexArray(meshVAO);

    // set transform
    if (auto loc = glGetUniformLocation(program, "transform"); loc >= 0)
        glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(transform));

    // set color
    if (auto loc = glGetUniformLocation(program, "inColor"); loc >= 0)
        glUniform4fv(loc, 1, glm::value_ptr(color));

    // upload vertex/index data
    glBindBuffer(GL_ARRAY_BUFFER, meshVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec2), vertices.data(), GL_STREAM_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint16_t), indices.data(), GL_STREAM_DRAW);

    glDrawElements(mode, indices.size(), GL_UNSIGNED_SHORT, 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void RenderSystem::renderSimpleColoredParticles()
{
    auto program = shaderPrograms[Shader_SimpleColoredParticle];
    glUseProgram(program);
    glBindVertexArray(ParticleSystem::sVAOs[(int)ParticleSystem::VAO::SimpleColored]);

    const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    for (auto e: registry.view<SimpleColoredParticleEmitter>())
    {
        SimpleColoredParticleEmitter const& emitter = registry.get<SimpleColoredParticleEmitter>(e);

        // early out
        if (emitter.stopEmitting && emitter.waitToDestroy.count() <= 0.f)
            continue;

        // perform copy-back
        glBindFramebuffer(GL_FRAMEBUFFER, emitter.fbo);
        gl_errs();
        for (int i = 0; i < 2; ++i)
        {
            glBindBuffer(GL_PIXEL_PACK_BUFFER, emitter.vbos[i]);
            gl_errs();
            glReadBuffer(attachments[i]);
            gl_errs();
            glReadPixels(0, 0, emitter.maxParticles, 1, GL_RGBA, GL_FLOAT, NULL);
            gl_errs();
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        Position const* pos = registry.try_get<Position>(e);

        glm::mat4 modelMat(1.0);
        if (pos)
            modelMat = glm::translate(modelMat, glm::vec3(pos->x, pos->y, 0.f));

        glm::mat4 transform = glm::scale(modelMat, glm::vec3(1.0f));
        if (pos)
        {
            float z   = -FAR_PLANE * (1.0f - (pos->y / (pos->y + 1.0f)));
            transform = glm::translate(transform, glm::vec3(0.0f, 0.0f, z));
        }
        transform = viewMat * transform;

        glUniformMatrix4fv(simpleColoredParticleTransformLoc, 1, GL_FALSE, glm::value_ptr(transform));

        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[0]);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT1), 0);
        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[1]);
        glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT2), 0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT2), (void*)sizeof(float));
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glEnableVertexAttribArray(2);

        glDrawArrays(GL_POINTS, 0, emitter.maxParticles);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}
