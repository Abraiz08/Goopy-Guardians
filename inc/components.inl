#pragma once
#include "components.hpp"
#include "imgui.h"

inline TowerStats::towerModifiers& operator+=(
    TowerStats::towerModifiers& modifiers, TowerStats::towerModifiers const& src
)
{
    // Flat
    modifiers.healthFlat += src.healthFlat;
    modifiers.fireCooldownFlat += src.fireCooldownFlat;
    modifiers.projectileDamageFlat += src.projectileDamageFlat;
    modifiers.projectileSpeedFlat += src.projectileSpeedFlat;
    modifiers.attackRangeFlat += src.attackRangeFlat;
    modifiers.goopCostFlat += src.goopCostFlat;

    // Percent
    modifiers.healthPercent += src.healthPercent;
    modifiers.fireCooldownPercent += src.fireCooldownPercent;
    modifiers.projectileDamagePercent += src.projectileDamagePercent;
    modifiers.projectileSpeedPercent += src.projectileSpeedPercent;
    modifiers.attackRangePercent += src.attackRangePercent;
    modifiers.goopCostPercent += src.goopCostPercent;

    return modifiers;
}

/**
 * IMGUI HELPERS
 **/
template<>
inline void imguiDrawComponent(DebugInfo& di)
{
    ImGui::SeparatorText("DebugInfo");
    ImGui::Text("name: %s", di.name.c_str());
}

template<>
inline void imguiDrawComponent(Position& p)
{
    ImGui::SeparatorText("Position");
    ImGui::InputFloat2("(x, y)", &p.x);
}

inline void imguiDrawComponent(Motion& m)
{
    ImGui::SeparatorText("Motion");
    ImGui::InputFloat2("velocity", &m.velocity.x);
    ImGui::InputFloat2("Scale", &m.scale.x);
    ImGui::InputFloat("Rotation", &m.rotation);
}

template<>
inline void imguiDrawComponent(SpriteRenderer& sr)
{
    ImGui::SeparatorText("SpriteRenderer");
    ImGui::Checkbox("visible?", &sr.visible);
}

template<>
inline void imguiDrawComponent(Collider& c)
{
    ImGui::SeparatorText("Collider");
    ImGui::InputFloat2("(width, height)", &c.width);
}

template<>
inline void imguiDrawComponent(Player& p)
{
    ImGui::SeparatorText("Player");
    ImGui::Checkbox("move left", &p.moveLeft);
    ImGui::Checkbox("move right", &p.moveRight);
    ImGui::Checkbox("move up", &p.moveUp);
    ImGui::Checkbox("move down", &p.moveDown);

    // facing direction
    const char* directionNames[] = {"Up", "Down", "Left", "Right"};
    ImGui::Text("facing: %s", directionNames[(int)p.facingDir]);
    ImGui::Text("direction priority: %d", p.lastDirectionPressed);

    // TODO: Not bothering to log other states for now since most of them should only last one frame

    ImGui::Text("held item: %d", (int)p.heldItem);
    ImGui::Text("looking at: %d", (int)p.lookingAt);
    ImGui::Text("(Note: entity IDs may be invalid if the entity has been destroyed)");

    // interaction settings
    ImGui::Text("interaction range: %.1f", p.interactionRange);
    ImGui::Text("interaction width: %.1f", p.interactionWidth);
}

template<>
inline void imguiDrawComponent(GameInfo& gi)
{
    ImGui::SeparatorText("GameInfo");
    ImGui::Text("%d FPS", (int)(1.f / gi.tickTime));
    ImGui::Text("%.3Fms", gi.tickTime);
}

template<>
inline void imguiDrawComponent(TrackingProjectile& p)
{
    ImGui::SeparatorText("TrackingProjectile");
    imguiDrawComponent(p.source);
    imguiDrawComponent(p.dest);
}

template<>
inline void imguiDrawComponent(InterpolatedProjectile& p)
{
    ImGui::SeparatorText("InterpolatedProjectile");
    imguiDrawComponent(p.p);
    ImGui::Text("Progress: %.3f/%.3f", p.elapsedTime, p.expectedEndTime);
}

template<>
inline void imguiDrawComponent<ReroutingProjectile>(ReroutingProjectile& p)
{
    ImGui::SeparatorText("ReroutingProjectile");
    imguiDrawComponent(p.p);
    ImGui::InputFloat("Speed", &p.speed);
}

template<>
inline void imguiDrawComponent(MortarProjectile& mp)
{
    ImGui::SeparatorText("MortarProjectile");
    ImGui::InputFloat2("Source", &mp.source.x);
    ImGui::InputFloat2("Target", &mp.target.x);
    ImGui::Text("Progress: %.3f/%.3f", mp.elapsedTime, mp.duration);
    ImGui::InputFloat("Arc Height", &mp.arcHeight); // wonderfully done
    ImGui::InputInt("Damage", &mp.damage);
    ImGui::InputFloat("Explosion Radius", &mp.explosionRadius);
}

template<>
inline void imguiDrawComponent(Health& h)
{
    ImGui::SeparatorText("Health");
    ImGui::InputInt("current", &h.current);
    ImGui::InputInt("max", &h.max);
}

template<>
inline void imguiDrawComponent(PathfindingAStar& pf)
{
    ImGui::SeparatorText("PathfindingAStar");
    ImGui::Checkbox("hasTarget", &pf.hasTarget);
    ImGui::InputFloat2("targetPosition", &pf.targetPosition.x);
}

template<>
inline void imguiDrawComponent<TextRenderer>(TextRenderer& tr)
{
    ImGui::SeparatorText("Text Renderer");
    ImGui::Text("Text: %s", tr.text.c_str());
    ImGui::InputFloat("Font Scale", &tr.fontScale);
    ImGui::InputFloat2("Position", &tr.startPos.x);
    ImGui::ColorEdit4("Color", &tr.color.x);
    ImGui::InputFloat("Wrap Width", &tr.wrapWidth);
    ImGui::Checkbox("Visible?", &tr.visible);
}

template<>
inline void imguiDrawComponent<Wave>(Wave& w)
{
    switch (w.state)
    {
        case WaveState_Inactive:
            ImGui::Text("Inactive");
            break;
        case WaveState_NewRound:
            ImGui::Text("New Round");
            break;
        case WaveState_Prep:
            ImGui::Text("Prep");
            break;
        case WaveState_Combat:
            ImGui::Text("Combat");
            break;
        case WaveState_Reward:
            ImGui::Text("Reward");
            break;
        default:
            ImGui::Text("INVALID WAVE STATE");
    }

    ImGui::Text("Round: %d", w.round);
    ImGui::Text("Points Left: %d", w.spawnAvail);
    ImGui::Text("Spawned: %d", w.enemiesSpawned);
    ImGui::Text("Killed: %d", w.enemiesKilled);
    ImGui::Text("Prep Timer: %.3f", w.prepTimer.count());
    ImGui::Text("Spawn Timer: %.3f", w.TEMP_spawnTimer.count());
}

template<>
inline void imguiDrawComponent<SimpleColoredParticleEmitter>(SimpleColoredParticleEmitter& pe)
{
    ImGui::SeparatorText("Simple Colored Particle Emitter");

    ImGui::InputFloat2("Source", &pe.source.x);
    ImGui::InputFloat2("Emit Direction", &pe.emitDir.x);
    ImGui::InputFloat("Random Dir Strength", &pe.randomDirStrength);

    const char* shapeNames[] = {"Circle", "Rect"};
    int         shapeIndex   = static_cast<int>(pe.shape);
    if (ImGui::Combo("Shape", &shapeIndex, shapeNames, IM_ARRAYSIZE(shapeNames)))
        pe.shape = static_cast<ParticleEmitterShape>(shapeIndex);

    ImGui::InputFloat2("Width / Height (Circle uses X as radius)", &pe.wh.x);

    ImGui::SeparatorText("Color");
    ImGui::ColorEdit4("Start Color", &pe.color.start.x);
    ImGui::ColorEdit4("End Color", &pe.color.end.x);

    ImGui::SeparatorText("Lifetime / Scale");
    ImGui::InputFloat2("Total Lifetime (min/max)", &pe.totalLifetime.x);
    ImGui::InputFloat2("Scale (min/max)", &pe.scaleMinMax.x);

    ImGui::Checkbox("Stop Emitting?", &pe.stopEmitting);

    float waitToDestroySeconds = pe.waitToDestroy.count();
    if (ImGui::InputFloat("Wait to Destroy (seconds)", &waitToDestroySeconds))
        pe.waitToDestroy = std::chrono::duration<float>(waitToDestroySeconds);

    ImGui::InputScalar("Max Particles", ImGuiDataType_U32, &pe.maxParticles);
}

// default implementation
template<typename T>
inline void imguiDrawComponent(T& t)
{
}

/**
 * END IMGUI HELPERS
 **/
