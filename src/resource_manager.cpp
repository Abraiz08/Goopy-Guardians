#ifndef NOMINMAX
    #define NOMINMAX
#endif

#ifndef STB_IMAGE_IMPLEMENTATION
    #define STB_IMAGE_IMPLEMENTATION
    #include "stb_image.h"
#endif

#include <GL/gl3w.h>
#include <iostream>

#include "project_path.hpp"
#include "render_system.hpp"

TextureHandle ResourceManager::getTexture(const std::string& name)
{
    // check if sprite is already loaded
    if (auto it = textures.find(name); it != textures.end())
    {
        return it->second;
    }

    // load now
    int width  = 0;
    int height = 0;

    std::string path   = PROJECT_SOURCE_DIR + std::string("assets/" + name + ".png");
    stbi_uc*    pixels = stbi_load(path.c_str(), &width, &height, nullptr, STBI_rgb_alpha);
    if (!pixels)
    {
        std::cerr << "Failed to load texture: " << name << std::endl;
    }
    else
    {
        std::cout << "Successfully loaded texture: " << name << std::endl;
    }

    GLuint texture_id = 0;

    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    // basic sampling params
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);

    TextureHandle handle{texture_id, width, height};
    std::cout << "Texture ID: " << texture_id << std::endl;
    textures.emplace(name, handle);
    return handle;
}

void ResourceManager::unloadAll()
{
    for (auto& [_, t]: textures)
    {
        if (t.texture_id)
        {
            glDeleteTextures(1, &t.texture_id);
        }
    }

    textures.clear();
}
