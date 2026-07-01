#include <string>
#include <cctype>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <vector>

#include "project_path.hpp"
#include "animation_bank.hpp"

AnimationBank::AnimationBank()
{
    std::string jsonFileName = "master_atlas";
    auto        jsonData     = loadAtlasJson(jsonFileName);
    parseAnimations(jsonData);
}

json AnimationBank::loadAtlasJson(const std::string& name)
{
    std::string path = PROJECT_SOURCE_DIR + std::string("assets/" + name + ".json");

    std::ifstream file(path);
    if (!file.is_open())
    {
        throw std::runtime_error("Could not open JSON file: " + path);
    }
    json data;
    file >> data;

    atlasDimensions =
        glm::ivec2(data.at("meta").at("size").at("w").get<int>(), data.at("meta").at("size").at("h").get<int>());

    return data;
}

void AnimationBank::parseAnimations(const json& data)
{
    std::string activeFileName("");

    float frameTimeAcc = 0.0f;

    for (const auto& element: data["frames"])
    {
        const std::string currFileName = getBaseName(element.at("filename").get<std::string>());

        if (currFileName != activeFileName)
        {
            activeFileName = currFileName;
            frameTimeAcc   = 0.0f;

            animations[activeFileName].name = activeFileName;
        }

        auto& frame = element.at("frame");

        SpriteFrame currFrame;
        currFrame.atlas_coords = glm::ivec2(frame.at("x").get<int>(), frame.at("y").get<int>());
        currFrame.dimensions   = glm::ivec2(frame.at("w").get<int>(), frame.at("h").get<int>());
        currFrame.duration     = element.at("duration").get<float>();

        animations[activeFileName].frames.push_back(currFrame);
        animations[activeFileName].frameStarts.push_back(frameTimeAcc);

        frameTimeAcc += currFrame.duration;

        animations[activeFileName].duration = frameTimeAcc;
    }
}

SpriteFrame& AnimationBank::getFrame(const std::string& name)
{
    Animation& animation = getAnimation(name);

    return animation.frames[0];
}

SpriteFrame& AnimationBank::getFrame(const std::string& name, AnimationPlayer ap)
{
    Animation& animation = getAnimation(name);

    int index = getFrameIndex(animation.frameStarts, ap.progressTime);

    return animation.frames[index];
}

Animation& AnimationBank::getAnimation(const std::string& name)
{
    if (!animations.contains(name))
    {
        std::cerr << "Fatal error: animation with name " << name << " not found!" << std::endl;
        std::exit(EXIT_FAILURE);
    }
    return animations.at(name);
}

int AnimationBank::getFrameIndex(std::vector<float>& frameStarts, float progressTimer)
{
    auto it = std::upper_bound(frameStarts.begin(), frameStarts.end(), progressTimer);
    --it;
    return static_cast<int>(std::distance(frameStarts.begin(), it));
}

// Extract base name: removes trailing " <digits>" and the extension.
std::string AnimationBank::getBaseName(const std::string& filename)
{
    if (filename == "SPACE.aseprite")
    {
        return " ";
    }

    if (filename == "COLON.aseprite")
    {
        return ":";
    }

    if (filename == "ASTERISK.aseprite")
    {
        return "*";
    }

    if (filename == "FORWARD_SLASH.aseprite")
    {
        return "/";
    }

    if (filename == "DOUBLE_QUOTE.aseprite")
    {
        return "\"";
    }

    if (filename == "QUESTION.aseprite")
    {
        return "?";
    }

    if (filename == "PERIOD.aseprite")
    {
        return ".";
    }

    if (filename.substr(0, 7) == "PREFIX_")
    {
        return filename.substr(7, 1);
    }

    // Strip extension (anything after last '.')
    size_t      dotPos = filename.find_last_of('.');
    std::string stem   = (dotPos == std::string::npos) ? filename : filename.substr(0, dotPos);

    // Find last space (potential start of numeric suffix)
    size_t spacePos = stem.find_last_of(' ');
    if (spacePos == std::string::npos)
        return stem; // no spaces, just return whole stem

    // Check if everything after that space is digits (e.g. " 12")
    bool allDigits = true;
    for (size_t i = spacePos + 1; i < stem.size(); ++i)
    {
        if (!std::isdigit(static_cast<unsigned char>(stem[i])))
        {
            allDigits = false;
            break;
        }
    }

    if (allDigits)
        return stem.substr(0, spacePos); // strip " <digits>"
    else
        return stem; // no numeric suffix
}
