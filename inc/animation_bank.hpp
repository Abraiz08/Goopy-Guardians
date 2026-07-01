#pragma once
#include <glm/glm.hpp>

#include <string>
#include <vector>
#include <unordered_map>

#include <nlohmann/json.hpp>
using json = nlohmann::json;

#include "components.hpp"

struct SpriteFrame
{
    glm::ivec2 atlas_coords;
    glm::ivec2 dimensions;
    float      duration;
};

struct Animation
{
    std::string              name;
    std::vector<SpriteFrame> frames;
    std::vector<float>       frameStarts;
    float                    duration;
};

class AnimationBank
{
public:
    AnimationBank();

    glm::ivec2 getAtlasDimensions() { return atlasDimensions; }

    Animation&   getAnimation(const std::string& name);
    SpriteFrame& getFrame(const std::string& name);
    SpriteFrame& getFrame(const std::string& name, AnimationPlayer ap);

private:
    json                                       data;
    glm::ivec2                                 atlasDimensions; // in pixels
    std::unordered_map<std::string, Animation> animations;

    json loadAtlasJson(const std::string& name);

    void parseAnimations(const json& data);

    std::string getBaseName(const std::string& filename);
    int         getFrameIndex(std::vector<float>& frameStarts, float progressTimer);
};
