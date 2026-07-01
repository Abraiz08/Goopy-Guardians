#pragma once
#include <unordered_map>
#include "freetype/ftcache.h"
#include "freetype/ftglyph.h"
#include "freetype/fttypes.h"
#ifndef NOMINMAX
    #define NOMINMAX
#endif

#include <array>
#include <string>
#include <vector>

#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <components.hpp>
#include <GLFW/glfw3.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <project_path.hpp>
#include "animation_bank.hpp"

// Declared type here or else compiler throws a fit
// TextureHandle just wraps a GL id and size
struct TextureHandle
{
    GLuint texture_id = 0;
    int    width      = 0;
    int    height     = 0;
};

class ResourceManager
{
public:
    TextureHandle getTexture(const std::string& name);
    void          unloadAll();

private:
    std::unordered_map<std::string, TextureHandle> textures;
};

struct WorldQuadInstance
{
    glm::vec2 translation;
    float     rotation;
    glm::vec2 scale;
    float     bakeStrength;
    glm::vec4 tint;

    glm::vec4 albedoRectPx; // x,y,w,h
    glm::vec4 normalRectPx;
    glm::vec4 heightRectPx;
};

struct PointLightInstance
{
    glm::vec4 positionRadius;
    glm::vec4 colorFalloff;
};

struct InfiniteLightInstance
{
    glm::vec4 directionRayLength;
    glm::vec4 color;
};

struct UIQuadInstance
{
    glm::vec3 translation;
    float     rotation;
    glm::vec2 scale;

    float     opacity;
    glm::vec4 tint;
    glm::vec4 atlasRectPx;
};

class RenderSystem
{
public:
    RenderSystem(entt::registry& r, AnimationBank& a, GLFWwindow* w);
    ~RenderSystem();

    void render();

    void setCamera(glm::vec2 cameraPos, float zoom);

    inline glm::mat4 getViewMat() { return viewMat; }

    static GLuint      compileShader(const char* source, GLenum type);
    static std::string readShaderFile(const std::string& filepath);

private:
    enum Shader
    {
        Shader_Geometry = 0,
        Shader_Lighting,
        Shader_Mesh,
        Shader_SimpleColoredParticle,
        Shader_UI,
        Shader_ScreenQuad,
        Shader_Count,
    };

    const char* shaderNames[Shader_Count] = {"geometry", "lighting", "mesh", "coloredParticle", "ui", "screenQuad"};

    enum UBOBinding : GLuint
    {
        UBO_SIMPLE_LIGHTS   = 0,
        UBO_SHADOW_LIGHTS   = 1,
        UBO_INFINITE_LIGHTS = 2,
    };

    entt::registry& registry;
    AnimationBank&  animationBank;
    GLFWwindow*     window;
    ResourceManager resourceManager;

    std::vector<WorldQuadInstance>     worldQuadInstances;
    std::vector<PointLightInstance>    simpleLightInstances;
    std::vector<PointLightInstance>    shadowLightInstances;
    std::vector<InfiniteLightInstance> infiniteLightInstances;
    std::vector<UIQuadInstance>        uiQuadInstances;

    glm::vec2 cameraPosition;
    glm::vec2 cameraDimensions = {640.0f, 360.0f};

    glm::vec2 paddedCameraDimensions = {640.0f + 2.0f * 32.0f, 360.0f + 2.0f * 18.0f};

    GLuint    atlasTexture = -1;
    glm::vec2 atlasDimensions;

    glm::mat4 paddedViewMat;
    glm::mat4 paddedProjectionMat;

    glm::mat4 viewMat;
    glm::mat4 projectionMat;

    glm::mat4 paddingCorrectedProjectionMat;

    SpriteFrame defaultNormalSpriteFrame;
    SpriteFrame defaultHeightSpriteFrame;
    SpriteFrame defaultBakeStrengthSpriteFrame;
    SpriteFrame enabledBakeStrengthSpriteFrame;

    GLuint shaderPrograms[Shader_Count];

    GLuint quadVBO = 0;
    GLuint quadIBO = 0;

    GLuint worldQuadVAO     = 0;
    GLuint worldQuadInstVBO = 0;

    GLuint gBuffer          = 0;
    GLuint gAlbedoTex       = 0;
    GLuint gNormalTex       = 0;
    GLuint gHeightTex       = 0;
    GLuint gBakeStrengthTex = 0;
    GLuint gDepthRBO        = 0;

    GLuint simpleLightUBO   = 0;
    GLuint shadowLightUBO   = 0;
    GLuint infiniteLightUBO = 0;

    GLuint lightingOutFBO = 0;
    GLuint lightingOutTex = 0;

    GLint simpleColoredParticleTransformLoc = -1;

    GLuint meshVAO = 0;
    GLuint meshVBO = 0;
    GLuint meshIBO = 0;

    GLuint uiQuadVAO     = 0;
    GLuint uiQuadInstVBO = 0;

    GLuint screenQuadVAO = 0;
    GLuint screenQuadFBO = 0;

    std::function<void(RenderSystem*)> shaderInit[Shader_Count] = {
        initGeometryShader,
        initLightingShader,
        initMeshShader,
        initSimpleColoredParticleShader,
        initUIShader,
        initScreenQuadShader
    };

    // ============================================================================
    // RenderSystem: shader init
    // ============================================================================
    void loadShaders();

    static void initGeometryShader(RenderSystem* rs);
    static void initLightingShader(RenderSystem* rs);
    static void initMeshShader(RenderSystem* rs);
    static void initSimpleColoredParticleShader(RenderSystem* rs);
    static void initUIShader(RenderSystem* rs);
    static void initScreenQuadShader(RenderSystem* rs);

    // ============================================================================
    // RenderSystem: init() helpers
    // ============================================================================
    void init();

    void initQuadVBO();
    void initQuadIBO();

    void initWorldQuadVAO();
    void initWorldQuadInstVBO();
    void initGBuffer();

    void initSimpleLightUBO();
    void initShadowLightUBO();
    void initInfiniteLightUBO();
    void initLightingOutFBO();

    void initMeshVAO();
    void initMeshVBO();
    void initMeshIBO();

    void initUIQuadVAO();
    void initUIQuadInstVBO();

    void initScreenQuadVAO();
    void initScreenQuadFBO();

    // ============================================================================
    // RenderSystem: render() helpers
    // ============================================================================

    void renderWorldQuads();
    void renderMeshes();
    void renderHighlights();
    void renderSimpleColoredParticles();
    void renderUI();
    void renderUpscale();

    void insertText(TextRenderer tr, glm::vec3 pos, bool isUI);

    void insertWorldQuadInstance(
        glm::vec2 position,
        float     rotation,
        glm::vec2 scale,
        float     bakeStrength,
        glm::vec4 tint,

        SpriteFrame& albedoFrame,
        SpriteFrame& normalFrame,
        SpriteFrame& heightFrame
    );
    void insertWorldSprites();
    void insertWorldTexts();
    void uploadWorldQuads();

    void insertPointLightInstance(
        std::vector<PointLightInstance>& instances, PointLight& pointLight, Position& position
    );

    void insertSimpleLights();
    void uploadSimpleLights();

    void insertShadowLights();
    void uploadShadowLights();

    void insertInfiniteLights();
    void uploadInfiniteLights();

    void uploadAmbientLight();

    void insertUIQuadInstance(
        glm::vec3 position, float rotation, glm::vec2 scale, float opacity, glm::vec4 tint, SpriteFrame& spriteFrame
    );
    float calculateLayerDepth(int layerN);
    void  insertUISprites();
    void  insertUITexts();
    void  uploadUIQuads();

    void drawMesh(
        const std::vector<glm::vec2>& vertices,
        const std::vector<uint16_t>&  indices,
        const glm::mat4&              transform,
        const glm::vec4&              color,
        GLenum                        mode
    );
};
