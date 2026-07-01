#define MINIAUDIO_IMPLEMENTATION
#include "audio_system.hpp"
#include <iostream>
#include <cstring>

// initialize singleton instance
AudioSystem* AudioSystem::s_instance = nullptr;

AudioSystem::AudioSystem()
    : m_listenerPosition(0.0f, 0.0f)
    , m_masterVolume(1.0f)
    , m_initialized(false)
{
}

AudioSystem::~AudioSystem()
{
    shutdown();

    // clear singleton instance if this is it
    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

AudioSystem& AudioSystem::getInstance()
{
    if (!s_instance)
    {
        throw std::runtime_error("audio system not initialized");
    }
    return *s_instance;
}

bool AudioSystem::hasInstance()
{
    return s_instance != nullptr;
}

bool AudioSystem::init()
{
    if (m_initialized)
    {
        return true;
    }

    // set singleton instance
    s_instance = this;

    // configure the engine for spatial audio
    m_engineConfig               = ma_engine_config_init();
    m_engineConfig.listenerCount = 1;

    // initialize the audio engine
    ma_result result = ma_engine_init(&m_engineConfig, &m_engine);
    if (result != MA_SUCCESS)
    {
        std::cerr << "failed to initialize audio engine: " << result << std::endl;
        return false;
    }

    // set up the listener (camera) at origin
    ma_engine_listener_set_position(&m_engine, 0, 0.0f, 0.0f, 0.0f);
    ma_engine_listener_set_direction(&m_engine, 0, 0.0f, 0.0f, -1.0f);
    ma_engine_listener_set_world_up(&m_engine, 0, 0.0f, 1.0f, 0.0f);

    m_initialized = true;
    std::cout << "audio system initialized successfully" << std::endl;
    return true;
}

void AudioSystem::shutdown()
{
    if (!m_initialized)
    {
        return;
    }

    // stop all sounds and clean up
    stopAllSounds();

    // properly uninitialize all sounds before clearing
    for (auto& pair: m_sounds)
    {
        if (pair.second->isLoaded)
        {
            ma_sound_uninit(&pair.second->sound);
        }
    }

    // clear the map
    m_sounds.clear();

    // uninitialize the engine
    ma_engine_uninit(&m_engine);

    m_initialized = false;
    std::cout << "audio system shut down" << std::endl;
}

bool AudioSystem::loadSound(const std::string& name, const std::string& filepath, bool is3D)
{
    if (!m_initialized)
    {
        std::cerr << "audio system not initialized" << std::endl;
        return false;
    }

    // check if sound already loaded
    if (m_sounds.find(name) != m_sounds.end())
    {
        std::cerr << "sound '" << name << "' already loaded" << std::endl;
        return false;
    }

    // create new sound effect
    auto sfx  = std::make_unique<SoundEffect>();
    sfx->is3D = is3D;

    // configure sound flags
    ma_uint32 flags = 0;
    if (!is3D)
    {
        // for 2D sounds (music, UI), disable spatialization so they play at full volume
        flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;
    }

    // initialize the sound
    ma_result result = ma_sound_init_from_file(&m_engine, filepath.c_str(), flags, NULL, NULL, &sfx->sound);
    if (result != MA_SUCCESS)
    {
        std::cerr << "failed to load sound '" << name << "' from '" << filepath << "': " << result << std::endl;
        return false;
    }

    // configure attenuation model for 3D sounds
    if (is3D)
    {
        ma_sound_set_positioning(&sfx->sound, ma_positioning_absolute);
        ma_sound_set_attenuation_model(&sfx->sound, ma_attenuation_model_inverse);
        ma_sound_set_min_distance(&sfx->sound, AUDIO_MIN_DISTANCE);
        ma_sound_set_max_distance(&sfx->sound, AUDIO_MAX_DISTANCE);
        ma_sound_set_rolloff(&sfx->sound, AUDIO_ROLLOFF);
    }

    sfx->isLoaded  = true;
    m_sounds[name] = std::move(sfx);

    std::cout << "loaded sound: " << name << " (3D: " << (is3D ? "yes" : "no") << ")" << std::endl;
    return true;
}

void AudioSystem::unloadSound(const std::string& name)
{
    auto it = m_sounds.find(name);
    if (it == m_sounds.end())
    {
        return;
    }

    // stop and uninitialize the sound
    ma_sound_uninit(&it->second->sound);
    m_sounds.erase(it);
}

void AudioSystem::playSound(const std::string& name, float volume, bool loop)
{
    if (!m_initialized)
    {
        return;
    }

    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || !it->second->isLoaded)
    {
        std::cerr << "sound '" << name << "' not found or not loaded" << std::endl;
    }

    SoundEffect* sfx = it->second.get();

    // stop if already playing to restart
    if (ma_sound_is_playing(&sfx->sound))
    {
        ma_sound_stop(&sfx->sound);
    }

    // seek to start
    ma_sound_seek_to_pcm_frame(&sfx->sound, 0);

    // set volume (apply master volume)
    float finalVolume = volume * m_masterVolume;
    ma_sound_set_volume(&sfx->sound, finalVolume);

    // set looping
    ma_sound_set_looping(&sfx->sound, loop ? MA_TRUE : MA_FALSE);

    // start playback
    ma_result result = ma_sound_start(&sfx->sound);
    if (result != MA_SUCCESS)
    {
        std::cerr << "failed to play sound '" << name << "': " << result << std::endl;
    }
}

void AudioSystem::playSoundAtPosition(const std::string& name, const glm::vec2& position, float volume, bool loop)
{
    if (!m_initialized)
    {
        return;
    }

    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || !it->second->isLoaded)
    {
        std::cerr << "sound '" << name << "' not found or not loaded" << std::endl;
        return;
    }

    SoundEffect* sfx = it->second.get();

    // calculate distance-based volume attenuation
    float distance         = glm::distance(position, m_listenerPosition);
    float attenuatedVolume = volume;

    if (distance > AUDIO_MIN_DISTANCE)
    {
        // inverse distance attenuation
        float attenuation = AUDIO_MIN_DISTANCE / (AUDIO_MIN_DISTANCE + AUDIO_ROLLOFF * (distance - AUDIO_MIN_DISTANCE));
        attenuatedVolume *= attenuation;

        // clamp to zero at max distance
        if (distance >= AUDIO_MAX_DISTANCE)
        {
            attenuatedVolume = 0.0f;
        }
    }

    // debug output
    std::cout
        << "playing sound '"
        << name
        << "' at distance "
        << distance
        << ", volume "
        << attenuatedVolume
        << " (listener at "
        << m_listenerPosition.x
        << ", "
        << m_listenerPosition.y
        << ")"
        << std::endl;

    // if sound is too quiet, don't play it (optimization)
    if (attenuatedVolume < 0.01f)
    {
        std::cout << "sound too quiet, skipping" << std::endl;
        return;
    }

    // stop if already playing to restart
    if (ma_sound_is_playing(&sfx->sound))
    {
        ma_sound_stop(&sfx->sound);
    }

    // seek to start
    ma_sound_seek_to_pcm_frame(&sfx->sound, 0);

    // set position if 3D sound
    if (sfx->is3D)
    {
        ma_vec3f pos3d = to3D(position);
        ma_sound_set_position(&sfx->sound, pos3d.x, pos3d.y, pos3d.z);
    }

    // set volume (apply master volume and attenuation)
    ma_sound_set_volume(&sfx->sound, attenuatedVolume * m_masterVolume);

    // set looping
    ma_sound_set_looping(&sfx->sound, loop ? MA_TRUE : MA_FALSE);

    // start playback
    ma_result result = ma_sound_start(&sfx->sound);
    if (result != MA_SUCCESS)
    {
        std::cerr << "failed to play sound '" << name << "' at position: " << result << std::endl;
    }
}

void AudioSystem::stopSound(const std::string& name)
{
    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || !it->second->isLoaded)
    {
        return;
    }

    ma_sound_stop(&it->second->sound);
}

void AudioSystem::stopAllSounds()
{
    for (auto& pair: m_sounds)
    {
        if (pair.second->isLoaded)
        {
            ma_sound_stop(&pair.second->sound);
        }
    }
}

void AudioSystem::updateListenerPosition(const glm::vec2& position)
{
    m_listenerPosition = position;

    if (m_initialized)
    {
        ma_vec3f pos3d = to3D(position);
        ma_engine_listener_set_position(&m_engine, 0, pos3d.x, pos3d.y, pos3d.z);
    }
}

void AudioSystem::setMasterVolume(float volume)
{
    m_masterVolume = glm::clamp(volume, 0.0f, 1.0f);

    if (m_initialized)
    {
        ma_engine_set_volume(&m_engine, m_masterVolume);
    }
}

ma_vec3f AudioSystem::to3D(const glm::vec2& pos) const
{
    // convert 2D world position to 3D audio space
    // x maps to x, y maps to z (depth), y in 3D space is 0 (ground level)
    return ma_vec3f{pos.x, 0.0f, pos.y};
}
