#pragma once
#include "system.hpp"
#include <entt/entt.hpp>
#include "components.hpp"
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#include <GL/glcorearb.h>

using namespace std::placeholders;

class ParticleSystem : public System
{
public:
    enum class VAO : int
    {
        SimpleColored = 0,

        Count,
    };
    // a little.... ew but we have a cross-dependency with render system
    static GLuint sVAOs[(int)VAO::Count];

private:
    bool isEvenFrame;

    GLuint mShaders[(int)VAO::Count]{};

    // UNIFORMS
    struct
    {
        GLint source;
        GLint emitDir;
        GLint randomDirStrength;
        GLint shape;
        GLint wh;
        GLint startColor;
        GLint endColor;
        GLint lifetimeMinMax;
        GLint scaleMinMax;
        GLint stopEmitting;
        GLint deltaTime;
        GLint numElems;
    } mSimpleColoredUniformLocs;

    static void simpleColoredSetup(ParticleSystem* ps);
    static void simpleColoredUpdate(ParticleSystem* ps, float dt);

    void                       init();
    std::function<void()>      emitterSetups[(int)VAO::Count]{std::bind(simpleColoredSetup, this)};
    std::function<void(float)> emitterUpdates[(int)VAO::Count]{std::bind(simpleColoredUpdate, this, _1)};

public:
    ParticleSystem(entt::registry& r, GameGrid& g)
        : System(r, g)
    {
        init();

        registry.on_construct<SimpleColoredParticleEmitter>()
            .connect<&ParticleSystem::allocateSimpleColoredParticleEmitter>(this);
        registry.on_destroy<SimpleColoredParticleEmitter>().connect<&ParticleSystem::freeSimpleColoredParticleEmitter>(
            this
        );

        /*
        registry.on_construct<SimpleTexturedParticleEmitter>().connect<&ParticleSystem::allocateSimpleTexturedParticleEmitter>(this);
        registry.on_destroy<SimpleTexturedParticleEmitter>().connect<&ParticleSystem::freeSimpleTexturedParticleEmitter>(this);
        */
    }

    virtual ~ParticleSystem()
    {
        registry.on_construct<SimpleColoredParticleEmitter>().disconnect(this);
        registry.on_destroy<SimpleColoredParticleEmitter>().disconnect(this);

        /*
        registry.on_construct<SimpleTexturedParticleEmitter>().disconnect(this);
        registry.on_destroy<SimpleTexturedParticleEmitter>().disconnect(this);
        */
    }

    void allocateSimpleColoredParticleEmitter(entt::registry& r, entt::entity e);
    void freeSimpleColoredParticleEmitter(entt::registry& r, entt::entity e);

    /*
    void allocateSimpleTexturedParticleEmitter(entt::registry& r, entt::entity e);
    void freeSimpleTexturedParticleEmitter(entt::registry& r, entt::entity e);
    */

    virtual void update(float dt) override;
};
