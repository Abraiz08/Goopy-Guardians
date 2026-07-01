#pragma once

#include "miniaudio.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <glm/glm.hpp>
#include <entt/entt.hpp>

// audio configuration constants
constexpr float AUDIO_MAX_DISTANCE          = 1000.0f; // max distance for sound attenuation
constexpr float AUDIO_MIN_DISTANCE          = 100.0f;  // distance at which sound starts to attenuate
constexpr float AUDIO_ROLLOFF               = 1.0f;    // how quickly sound fades with distance
constexpr int   AUDIO_MAX_CONCURRENT_SOUNDS = 64;      // max number of sounds playing at once

// sound effect data structure
struct SoundEffect
{
    ma_decoder decoder;
    ma_sound   sound;
    bool       isLoaded = false;
    bool       is3D     = false;
};

// audio system manages all sound playback
class AudioSystem
{
public:
    AudioSystem();
    ~AudioSystem();

    // singleton access
    static AudioSystem& getInstance();
    static bool         hasInstance();

    // initialize the audio engine
    bool init();

    // shutdown the audio engine
    void shutdown();

    // load a sound effect from file
    bool loadSound(const std::string& name, const std::string& filepath, bool is3D = false);

    // unload a sound effect
    void unloadSound(const std::string& name);

    // play a sound effect (2D, no position)
    void playSound(const std::string& name, float volume = 1.0f, bool loop = false);

    // play a sound effect at a world position (3D with distance attenuation)
    void playSoundAtPosition(
        const std::string& name, const glm::vec2& position, float volume = 1.0f, bool loop = false
    );

    // stop a specific sound
    void stopSound(const std::string& name);

    // stop all sounds
    void stopAllSounds();

    // update the listener position (camera position)
    void updateListenerPosition(const glm::vec2& position);

    // set master volume (0.0 to 1.0)
    void setMasterVolume(float volume);

    // get master volume
    float getMasterVolume() const { return m_masterVolume; }

    // check if audio system is initialized
    bool isInitialized() const { return m_initialized; }

private:
    ma_engine        m_engine;
    ma_engine_config m_engineConfig;

    std::unordered_map<std::string, std::unique_ptr<SoundEffect>> m_sounds;

    glm::vec2 m_listenerPosition;
    float     m_masterVolume;
    bool      m_initialized;

    // singleton instance
    static AudioSystem* s_instance;

    // helper to convert 2D position to 3D for miniaudio
    ma_vec3f to3D(const glm::vec2& pos) const;
};

// convenience namespace for global audio access
namespace Audio
{
inline void playSound(const std::string& name, float volume = 1.0f, bool loop = false)
{
    if (AudioSystem::hasInstance())
    {
        AudioSystem::getInstance().playSound(name, volume, loop);
    }
}

inline void playSoundAt(const std::string& name, const glm::vec2& position, float volume = 1.0f, bool loop = false)
{
    if (AudioSystem::hasInstance())
    {
        AudioSystem::getInstance().playSoundAtPosition(name, position, volume, loop);
    }
}

inline void stopSound(const std::string& name)
{
    if (AudioSystem::hasInstance())
    {
        AudioSystem::getInstance().stopSound(name);
    }
}

inline void stopAll()
{
    if (AudioSystem::hasInstance())
    {
        AudioSystem::getInstance().stopAllSounds();
    }
}

inline void setVolume(float volume)
{
    if (AudioSystem::hasInstance())
    {
        AudioSystem::getInstance().setMasterVolume(volume);
    }
}
} // namespace Audio
