#include "particle_system.hpp"
#include <chrono>
#include <iostream>
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#include "GL/gl3w.h"
#include "GL/glcorearb.h"
#include "components.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "project_path.hpp"
#include "render_system.hpp"
#include "macros.hpp"

GLuint ParticleSystem::sVAOs[]{};

bool gl_has_errors()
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

bool framebuffer_has_errors()
{
    if (auto retVal = glCheckFramebufferStatus(GL_FRAMEBUFFER); retVal != GL_FRAMEBUFFER_COMPLETE)
    {
        switch (retVal)
        {
            case GL_FRAMEBUFFER_UNDEFINED:
                DEBUG_PRINTLN("UNDEFINED");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                DEBUG_PRINTLN("INCOMPLETE_ATTACHMENT");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                DEBUG_PRINTLN("INCOMPLETE_MISSING_ATTACHMENT");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
                DEBUG_PRINTLN("INCOMPLETE_DRAW_BUFFER");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
                DEBUG_PRINTLN("INCOMPLETE_READ_BUFFER");
                break;
            case GL_FRAMEBUFFER_UNSUPPORTED:
                DEBUG_PRINTLN("UNSUPPORTED");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:
                DEBUG_PRINTLN("INCOMPLETE_MULTISAMPLE");
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:
                DEBUG_PRINTLN("INCOMPLETE_LAYER_TARGETS");
                break;
            default:
                DEBUG_PRINTLN("WHAT");
        }
        assert(false && "FRAMEBUFFER NOT SET PROPERLY");
        return true;
    }
    return false;
}

void ParticleSystem::init()
{
    // gen vertex arrays
    std::cout << "ParticleSystem init()" << std::endl;
    gl_has_errors();
    std::cout << "ParticleSystem init() passed error check" << std::endl;

    glGenVertexArrays((int)VAO::Count, sVAOs);
    gl_has_errors();
    std::cout << "genVertexArray passed error check" << std::endl;

    glEnable(GL_PROGRAM_POINT_SIZE);

    for (int iVAO = 0; iVAO < (int)VAO::Count; ++iVAO)
    {
        // init shaders
        emitterSetups[iVAO]();
    }
    glBindVertexArray(0);
    gl_has_errors();
}

void ParticleSystem::update(float dt)
{
    for (int iVAO = 0; iVAO < (int)VAO::Count; ++iVAO)
    {
        glBindVertexArray(sVAOs[iVAO]);
        emitterUpdates[iVAO](dt);
    }

    glBindVertexArray(0);
}

void ParticleSystem::simpleColoredUpdate(ParticleSystem* ps, float dt)
{
    glUseProgram(ps->mShaders[(int)VAO::SimpleColored]);

    std::vector<entt::entity> toRemove{};
    // run the simple colored compute shader against every emitter
    for (auto emitterEntity: ps->registry.view<SimpleColoredParticleEmitter>())
    {
        SimpleColoredParticleEmitter const& emitter = ps->registry.get<SimpleColoredParticleEmitter>(emitterEntity);

        if (emitter.stopEmitting && !emitter.destroyOnStop && emitter.waitToDestroy.count() <= 0.f)
            continue;

        // set up the uniforms
        auto& locs = ps->mSimpleColoredUniformLocs;
        glUniform2fv(locs.source, 1, glm::value_ptr(emitter.source));
        glUniform2fv(locs.emitDir, 1, glm::value_ptr(emitter.emitDir));
        glUniform1f(locs.randomDirStrength, emitter.randomDirStrength);
        glUniform1i(locs.shape, (int)emitter.shape);
        glUniform2fv(locs.wh, 1, glm::value_ptr(emitter.wh));
        glUniform4fv(locs.startColor, 1, glm::value_ptr(emitter.color.start));
        glUniform4fv(locs.endColor, 1, glm::value_ptr(emitter.color.end));
        glUniform2fv(locs.lifetimeMinMax, 1, glm::value_ptr(emitter.totalLifetime));
        glUniform2fv(locs.scaleMinMax, 1, glm::value_ptr(emitter.scaleMinMax));
        glUniform1i(locs.stopEmitting, emitter.stopEmitting);
        glUniform1f(locs.deltaTime, dt);
        glUniform1i(locs.numElems, emitter.maxParticles);

        // bind the correct array buffers
        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[0]);
        // set the data layout
        // inPos (float*2)
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT1), 0);
        glEnableVertexAttribArray(0);
        // inLifetime (float)
        glVertexAttribPointer(
            1, 1, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT1), (void*)(sizeof(float) * 2)
        );
        glEnableVertexAttribArray(1);
        // inMaxLifetime (float)
        glVertexAttribPointer(
            2, 1, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT1), (void*)(sizeof(float) * 3)
        );
        glEnableVertexAttribArray(2);

        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[1]);
        // inScale (float)
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(InternalSimpleColoredParticleRT2), 0);
        glEnableVertexAttribArray(3);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // bind the correct frame buffers
        const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        glBindFramebuffer(GL_FRAMEBUFFER, emitter.fbo);
        for (int i = 0; i < 2; ++i)
        {
            glFramebufferTexture1D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_1D, emitter.texs[i], 0);
            // glFramebufferTexture2D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_2D, emitter.texs[i], 0);
            framebuffer_has_errors();
        }
        /*
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_has_errors();
    */
        glDrawBuffers(2, attachments);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cerr << "Frame Buffer was not set correctly" << std::endl;

        // store viewport data
        /*
        GLint vals[4];
        glGetIntegerv(GL_VIEWPORT, vals);
        gl_has_errors();
        glViewport(0, 0, emitter.maxParticles, 1);
        gl_has_errors();
        glDrawArrays(GL_POINTS, 0, emitter.maxParticles);
        gl_has_errors();
        glViewport(vals[0], vals[1], vals[2], vals[3]);
        gl_has_errors();
        */
        glViewport(0, 0, emitter.maxParticles, 1);
        gl_has_errors();
        glBlendFunc(GL_ONE, GL_ZERO); /// AHHHHH I DIDNT KNOW THIS WAS MESSING W THE RENDERING !!!!!!!!!
                                      /// IM GUESING IT'S SET BY RENDER SYSTEM!!!!
        glDrawArrays(GL_POINTS, 0, emitter.maxParticles);

        // now, we want to copy the data back into our vertex array buffers
        /*
        glBindBuffer(GL_COPY_READ_BUFFER, emitter.texs[0]);
        gl_has_errors();
        glBindBuffer(GL_COPY_WRITE_BUFFER, emitter.vbos[0]);
        gl_has_errors();
        glCopyBufferSubData(
            GL_COPY_READ_BUFFER,
            GL_COPY_WRITE_BUFFER,
            0,
            0,
            sizeof(InternalSimpleColoredParticleRT1) * emitter.maxParticles
        );
        gl_has_errors();
        glBindBuffer(GL_COPY_READ_BUFFER, emitter.texs[1]);
        gl_has_errors();
        glBindBuffer(GL_COPY_WRITE_BUFFER, emitter.vbos[1]);
        gl_has_errors();
        glCopyBufferSubData(
            GL_COPY_READ_BUFFER,
            GL_COPY_WRITE_BUFFER,
            0,
            0,
            sizeof(InternalSimpleColoredParticleRT2) * emitter.maxParticles
        );
        gl_has_errors();

        glBindBuffer(GL_COPY_READ_BUFFER, 0);
        gl_has_errors();
        glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
        gl_has_errors();
        */

        // MOVED TO RENDER SYSTEM, SO THAT WE DON'T BLOCK ON THIS
        /*
        glBindFramebuffer(GL_FRAMEBUFFER, emitter.fbo);
        gl_has_errors();

        for (int i = 0; i < 2; ++i)
        {
            glBindBuffer(GL_PIXEL_PACK_BUFFER, emitter.vbos[i]);
            gl_has_errors();
            glReadBuffer(attachments[i]);
            gl_has_errors();
            glReadPixels(0, 0, emitter.maxParticles, 1, GL_RGBA, GL_FLOAT, NULL);
            gl_has_errors();
        }
        */

        // TO DEBUG THE FRAGMENT SHADER
        /*
        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[0]);
        gl_has_errors();
        InternalSimpleColoredParticleRT1* buf1 =
            (InternalSimpleColoredParticleRT1*)glMapBuffer(GL_ARRAY_BUFFER, GL_READ_ONLY);
        gl_has_errors();
        if (buf1 == nullptr)
            continue;

        DEBUG_PRINTLN("dt: " << dt);
        for (size_t i = 0; i < emitter.maxParticles; ++i)
        {
            DEBUG_PRINTLN(
                "pos: "
                << buf1[i].pos.x
                << ","
                << buf1[i].pos.y
                << std::endl
                << "lifetime: "
                << buf1[i].lifetime
                << std::endl
                << "lifetimeMax: "
                << buf1[i].maxLifetime
            );
        }
        glUnmapBuffer(GL_ARRAY_BUFFER);
        glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[1]);
        gl_has_errors();
        InternalSimpleColoredParticleRT2* buf2 =
            (InternalSimpleColoredParticleRT2*)glMapBuffer(GL_ARRAY_BUFFER, GL_READ_ONLY);
        gl_has_errors();
        if (buf2 == nullptr)
            continue;

        for (size_t i = 0; i < emitter.maxParticles; ++i)
        {
            DEBUG_PRINTLN(
                "scale: "
                << buf2[i].scale
                << std::endl
                << "color: "
                << buf2[i].color.r
                << ","
                << buf2[i].color.g
                << ","
                << buf2[i].color.b
            );
        }
        DEBUG_PRINTLN(std::endl);
        glUnmapBuffer(GL_ARRAY_BUFFER);
        // assert(false);
    */
        if (emitter.stopEmitting && emitter.waitToDestroy.count() <= 0.f)
            toRemove.push_back(emitterEntity);
        else if (emitter.stopEmitting)
            ps->registry.patch<SimpleColoredParticleEmitter>(
                emitterEntity,
                [dt](SimpleColoredParticleEmitter& em) { em.waitToDestroy -= std::chrono::duration<float>(dt); }
            );
    }

    for (auto e: toRemove) ps->registry.remove<SimpleColoredParticleEmitter>(e);

    glUseProgram(0);
}

void ParticleSystem::simpleColoredSetup(ParticleSystem* ps)
{
    glBindVertexArray(ps->sVAOs[(int)VAO::SimpleColored]);
    // read shader
    std::string vertexShaderFile =
        RenderSystem::readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/coloredParticleCompute.vs.glsl"));
    std::string fragmentShaderFile =
        RenderSystem::readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/coloredParticleCompute.fs.glsl"));

    DEBUG_PRINTLN("compiling vs...");
    GLuint vertexShader = RenderSystem::compileShader(vertexShaderFile.c_str(), GL_VERTEX_SHADER);
    DEBUG_PRINTLN("compiling fs...");
    GLuint fragmentShader = RenderSystem::compileShader(fragmentShaderFile.c_str(), GL_FRAGMENT_SHADER);

    // link shaders
    ps->mShaders[(int)VAO::SimpleColored] = glCreateProgram();
    GLuint program                        = ps->mShaders[(int)VAO::SimpleColored];

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
        std::cerr << "Shader program linking failed\n";

    // cleanup
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // set up uniform locations
    ps->mSimpleColoredUniformLocs = {
        .source            = glGetUniformLocation(program, "source"),
        .emitDir           = glGetUniformLocation(program, "emitDir"),
        .randomDirStrength = glGetUniformLocation(program, "randomDirStrength"),
        .shape             = glGetUniformLocation(program, "shape"),
        .wh                = glGetUniformLocation(program, "wh"),
        .startColor        = glGetUniformLocation(program, "startColor"),
        .endColor          = glGetUniformLocation(program, "endColor"),
        .lifetimeMinMax    = glGetUniformLocation(program, "lifetimeMinMax"),
        .scaleMinMax       = glGetUniformLocation(program, "scaleMinMax"),
        .stopEmitting      = glGetUniformLocation(program, "stopEmitting"),
        .deltaTime         = glGetUniformLocation(program, "deltaTime"),
        .numElems          = glGetUniformLocation(program, "numElems"),
    };
    gl_has_errors();

    glBindVertexArray(0);
}

// allocators and deletors
void ParticleSystem::allocateSimpleColoredParticleEmitter(entt::registry& r, entt::entity e)
{
    r.patch<SimpleColoredParticleEmitter>(
        e,
        [this](SimpleColoredParticleEmitter& emitter)
        {
            assert(emitter.maxParticles > 0);
            glBindVertexArray(sVAOs[(int)VAO::SimpleColored]);

            // setup buffers
            void* zerodData = calloc(emitter.maxParticles, sizeof(InternalSimpleColoredParticleRT1));
            glGenBuffers(2, emitter.vbos);
            for (int i = 0; i < 2; ++i)
            {
                glBindBuffer(GL_ARRAY_BUFFER, emitter.vbos[i]);
                glBufferData(
                    GL_ARRAY_BUFFER,
                    emitter.maxParticles * sizeof(InternalSimpleColoredParticleRT1),
                    zerodData,
                    GL_DYNAMIC_DRAW
                );
            }
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            glGenFramebuffers(1, &emitter.fbo);
            glBindFramebuffer(GL_FRAMEBUFFER, emitter.fbo);

            glGenTextures(2, emitter.texs);
            for (int i = 0; i < 2; ++i)
            {
                glBindTexture(GL_TEXTURE_1D, emitter.texs[i]);
                // glBindTexture(GL_TEXTURE_2D, emitter.texs[i]);
                glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA32F, emitter.maxParticles, 0, GL_RGBA, GL_FLOAT, NULL);
                /// glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, emitter.maxParticles, 1,  0, GL_RGBA, GL_FLOAT, NULL);

                // glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                // gl_has_errors();
                // glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                // gl_has_errors();
            }
            glBindTexture(GL_TEXTURE_1D, 0);
            // glBindTexture(GL_TEXTURE_2D, 0);

            constexpr const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
            for (int i = 0; i < 2; ++i)
            {
                glFramebufferTexture1D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_1D, emitter.texs[i], 0);
                // glFramebufferTexture2D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_2D, emitter.texs[i], 0);
                framebuffer_has_errors();
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            glBindVertexArray(0);
            free(zerodData);
        }
    );
}

void ParticleSystem::freeSimpleColoredParticleEmitter(entt::registry& r, entt::entity e)
{
    glBindVertexArray(sVAOs[(int)VAO::SimpleColored]);
    SimpleColoredParticleEmitter const& emitter = r.get<SimpleColoredParticleEmitter>(e);
    glDeleteBuffers(2, emitter.vbos);
    glDeleteTextures(2, emitter.texs);
    glDeleteFramebuffers(1, &emitter.fbo);
    glBindVertexArray(0);
}

/*
  void ParticleSystem::allocateSimpleTexturedParticleEmitter(entt::registry& r, entt::entity e)
  {
    r.patch<SimpleTexturedParticleEmitter>(
        e,
        [](SimpleTexturedParticleEmitter& emitter)
        {
          assert(emitter.maxParticles > 0);
          emitter.particles = (InternalSimpleTexturedParticle*)malloc(sizeof(InternalSimpleTexturedParticle) *
  emitter.maxParticles);
        });
  }
  void ParticleSystem::freeSimpleTexturedParticleEmitter(entt::registry& r, entt::entity e)
  {
    free(r.get<SimpleTexturedParticleEmitter>(e).particles);
  }
  */
