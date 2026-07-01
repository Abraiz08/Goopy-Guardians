#pragma once
#include <map>
#include <string>
#include "glm/glm.hpp"
#include <vector>
#include <chrono>
#include "entt/entt.hpp"
#include "tower_particle_emitter_manager.hpp"

using namespace std::literals::chrono_literals;

// forward decl
class Module;
class Item;
struct CollisionMesh;

// cardinal directions for player facing
enum class Direction
{
    Up,
    Down,
    Left,
    Right,
};

// helper function to convert Direction enum to vec2
inline glm::vec2 directionToVec2(Direction dir)
{
    switch (dir)
    {
        case Direction::Up:
            return glm::vec2(0.0f, 1.0f);
        case Direction::Down:
            return glm::vec2(0.0f, -1.0f);
        case Direction::Left:
            return glm::vec2(-1.0f, 0.0f);
        case Direction::Right:
            return glm::vec2(1.0f, 0.0f);
        default:
            return glm::vec2(0.0f, -1.0f);
    }
}

// named tags useful for organizing things not just by components, but by named groups
// (ie, enemies, or towers, since not all enemies/towers use the same components)
// USAGE:
// registry.emplace<Tag<Tag_Tower>>(myTowerEntity);
//
// now we can create views using the Tag<Tag_Tower>
// so that we narrow down our system scope to just towers
template<unsigned int N>
struct Tag
{
};

enum Tag_ : unsigned int
{
    Tag_FPS = 0,
    Tag_Tower,
    Tag_Enhancer,
    Tag_Item,
    Tag_Enemy,
    // Speed: movement speed; Damage: damage dealt, Health: health - at present, didn't implement any dps mechanic and
    // all are melee enemies. Tag_Enemy_Egg_Melee_Explode, // DEPRECATED - MIGHT IMPLEMENT GIVEN CONSTRAINTS

    Tag_Enemy_Tank,    // Tag_Enemy_Slow_Speed_High_Damage_High_Health,
    Tag_Enemy_Blitz,   // Tag_Enemy_High_Speed_Low_Damage_Low_Health,
    Tag_Enemy_Normal,  // Tag_Enemy_Normal_Speed_Normal_Damage_Normal_Health,
    Tag_Enemy_Swarmer, // Small fast enemies with BOIDS behavior - SUPERANNUATED
    Tag_Swarm, // Enemies with swarm/BOIDS behavior (for optimized queries) - an enemy can have Tag_Enemy + Tag_Type +
    Tag_Enemy_Volitant, // Flying enemy that ignores terrain and beelines to target
    Tag_Enemy_Boss,     // Boss enemy with special decision tree and projectile shooting

    Tag_LinearProjectile,
    Tag_ReroutingProjectile,
    Tag_DirectionalProjectile,
    Tag_HealthModified,

    // DO NOT ADD ANY COMPONENTS AFTER Tag_Count
    Tag_Count,
};

struct ItemHandler
{
    Item* handler = nullptr;
};

struct ModuleHolder
{
    Module* holder = nullptr;
};

struct FreezeToolCooldown
{
    float     timeSinceLastUse = 0.f;
    glm::vec4 originalTint     = {0.0f, 0.0f, 0.0f, 0.0f};
};

struct Frozen
{
    float     duration     = 3.f;                      // remaining freeze duration in seconds
    glm::vec4 originalTint = {0.0f, 0.0f, 0.0f, 0.0f}; // original sprite tint to restore when unfrozen
};

struct CollisionMeshComponent
{
    CollisionMesh* mesh = nullptr; // pointer to collision mesh data
};

struct FreezeCone
{
    float lifetime = 0.5f; // how long the cone exists (for visual feedback)
};

template<unsigned int N>
struct Enhancer
{
};

enum Enhancer_ : unsigned int
{
    Enhancer_Test = 0,

    // DO NOT ADD ANY ENTRIES AFTER Enhancer_Count
    Enhancer_Count,
};

// add to this struct any things we don't *need* for gameplay purposes,
// but is useful to have when debugging our game
// Ideally, we remove this component for our "full release"
struct DebugInfo
{
    std::string name;
};

struct GameInfo
{
    double       tickTime;
    unsigned int mineralCount;
    unsigned int goopCapacity;
    unsigned int goopActive;
};

struct Position
{
    union
    {
        struct
        {
            float x;
            float y;
        };

        glm::vec2 pos;
    };
};

struct Motion
{
    glm::vec2 velocity;
    glm::vec2 scale;
    float     rotation;
};

struct Collider
{
    // TODO: remove magic numbers
    float width  = 16.0;
    float height = 16.0;
};

template<unsigned int N>
struct RenderLayer
{
};

// Ordered from closest to camera to furtheset
enum RenderLayer_ : unsigned int
{
    RenderLayer_UIText = 0,
    RenderLayer_UI,
    RenderLayer_UIBackground,
    RenderLayer_Projectiles,
    RenderLayer_WorldUIText,
    RenderLayer_WorldUI,
    RenderLayer_World,
    RenderLayer_OnGround,
    RenderLayer_Ground,
    RenderLayer_Count,
};

// This is very closely coupled with RenderLayer, but for optimization purposes, must be separate
// Is there some way we can create a helper function like "addSpriteToEntity(entity, spriteData)" or whatever that will
// automatically add the SpriteRenderer and RenderLayer components together?
struct SpriteRenderer
{
    std::string spriteName;
    bool        visible;
    glm::vec3   scale         = {1.0f, 1.0f, 1.0f};
    float       opacity       = 1.0f;
    float       bakeStrength  = 0.0f;
    glm::vec4   tint          = {0.0f, 0.0f, 0.0f, 0.0f};
    bool        defaultNormal = true;
    bool        defaultHeight = true;
};

struct PointLight
{
    float     height;
    glm::vec3 color;
    float     falloff;
    float     radius;
    bool      lightOn = true;
};

// Must be used in conjunction with PointLight
struct CastShadow
{
};

struct InfiniteLight
{
    glm::vec3 direction;
    glm::vec3 color;
    float     rayLength;
    bool      lightOn = true;
};

struct AmbientLight
{
    glm::vec3 color;
};

struct AnimationPlayer
{
    float progressTime;
    bool  playing;
    bool  loop;
};

struct Player
{
    bool moveLeft               = false;
    bool moveRight              = false;
    bool moveUp                 = false;
    bool moveDown               = false;
    bool toggleTower            = false;
    bool pickUpItem             = false;
    bool useItem                = false;
    bool useItemHeld            = false;
    bool dropItem               = false;
    bool placeTower             = false;
    bool inBuildMode            = false;
    bool deconstructingTower    = false;
    bool depositMinerals        = false; // E key to deposit minerals into hive
    bool deconstructingEnhancer = false;
    bool tutorialNextPressed    = false;

    entt::entity heldItem  = entt::null;
    entt::entity lookingAt = entt::null;

    int backpackMineralCount = 0; // minerals in backpack

    // direction the player is facing (locked to 4 cardinal directions)
    Direction facingDir = Direction::Down;

    // track which direction was pressed first (for facing priority)
    // 0 = none, 1 = horizontal, 2 = vertical
    int lastDirectionPressed = 0;

    // bounded area that the player can interact with in front of them
    float interactionRange = 25.0f;

    // footstep audio timing
    float footstepTimer    = 0.0f;
    float footstepInterval = 0.9f; // play footstep every 0.4 seconds while moving
    float interactionWidth = 54.0f;

    // collision radius for circle collision detection
    float CircleCollisionRadius = 6.0f;

    // range that player can pickup materials within
    float MineralPickupRadius = 10.0f;

    // movement tuning
    float acceleration = 5000.0f;
    float maxSpeed     = 200.0f;

    // dash mechanic
    bool      dashPressed               = false;
    bool      isDashing                 = false;
    float     dashCooldownTimer         = 0.0f; // dynamic time since last dash
    float     dashCooldown              = 0.7f; // fixed cooldown time
    float     dashDuration              = 0.12f;
    float     dashTimer                 = 0.0f;
    float     dashSpeed                 = 600.0f;
    glm::vec2 dashDirection             = glm::vec2(0.0f);
    float     dashParticleTimer         = 0.0f;
    float     dashParticleSpawnInterval = 0.02f;
};

enum InteractablePriority : unsigned int
{
    InteractablePriority_Tower = 0,
    InteractablePriority_Hive,
    InteractablePriority_Item,

    // DO NOT ADD ITEMS BELOW Count
    InteractablePriority_Count,
};

enum InteractableText : unsigned int
{
    InteractableText_Default,
    InteractableText_BasicTower,
    InteractableText_Hive,
    InteractableText_Count,
};

// marks an entity as interactable by the player
struct Interactable
{
    // optional: can add interaction type, priority, etc.
    InteractablePriority priority;
    std::string          interactableText = "";
    bool                 canPickup        = false; // false by default
};

struct TrackingProjectile
{
    Position     source; // Where the projectile is spawned
    entt::entity dest;   // May have been destroyed -- must do validity check on entity
    int          damage;
};

struct InterpolatedProjectile
{
    TrackingProjectile p;
    float              elapsedTime;     // The time elapsed of the projectile in flight
    float              expectedEndTime; // The time the projectile should arrive at the dest
};

struct ReroutingProjectile
{
    TrackingProjectile p;
    float              speed; // constant speed of the tracking projectile
};

struct DirectionalProjectile
{
    Position     source;
    entt::entity sourceEntity = entt::null; // Entity that spawned this projectile (to skip in collision)
    int          damage;
    float        speed;
    float        traveled;    // distance traveled so far
    float        maxDistance; // despawn threshold (tower attack range)
};

struct MortarProjectile
{
    glm::vec2 source;
    glm::vec2 target; // snapshot world position
    float     elapsedTime{0.f};
    float     duration;        // time-of-flight
    float     arcHeight{50.f}; // lateral arc offset
    int       damage;
    float     explosionRadius;
};

struct AerialModuleState
{
    int   shotsFired      = 0;
    int   shotsPerBurst   = 3;
    float perShotInterval = 0.20f;
    bool  inBurst         = false;
    float originalFlat    = 0.f;
    float originalPercent = 0.f;
};

struct ExplosionIndicator
{
    float duration;
    float timer;
    float startAlpha;
};

struct Tower
{
    bool  isOn;
    int   goopCost;
    float sinceLastFired;

    Module* currentModule = nullptr;
};

struct TowerStats
{
    struct towerBaseStats
    {
        int   health;
        float fireCooldown;
        float projectileDamage;
        float projectileSpeed;
        float attackRange;
        int   goopCost;
    } baseStats;

    struct towerModifiers
    {
        int   healthFlat;
        float fireCooldownFlat;
        float projectileDamageFlat;
        float projectileSpeedFlat;
        float attackRangeFlat;
        int   goopCostFlat;

        float healthPercent;
        float fireCooldownPercent;
        float projectileDamagePercent;
        float projectileSpeedPercent;
        float attackRangePercent;
        float goopCostPercent;
    } modifiers;

    TowerParticleEmitterManager manager;
};

// Rarity definition
enum class Rarity : int
{
    None = 0,
    Mineral,
    Common,
    Uncommon,
    Rare,
    Epic,
    Legendary,

    Count,
};

// lives on an item entity that can be picked up (go to build mode) and later placed as an enhancer.
struct EnhancerHolder
{
    TowerStats::towerModifiers modifiers{};
    Rarity                     rarity{Rarity::Common};
};

// lives on an enhancer that has been placed on the grid.
struct PlacedEnhancer
{
    glm::ivec2                 gridIndex{}; // The cell this enhancer occupies
    TowerStats::towerModifiers modifiers{}; // Buffs
    Rarity                     rarity{Rarity::Common};
};

// Eldritch color effect - makes towers without sniper modules (add other exclusion criteria as appropriate) shift
// colors periodically Uses shared time-based trigonometric function for all towers (to prevent color shift from being
// too jarring + performance considerations) Note: Happy Halloween!
struct EldritchEffect
{
    float     elapsedTime = 0.0f; // Accumulated time for trigonometric functions
    glm::vec4 originalTint;       // Store original tint (if any) - stored for good form
    glm::vec4 cachedTint;         // Cache computed tint to avoid recalculating every frame - optimisation
    int       frameCounter = 0;   // Frame counter for trig optimization (recalc every 3rd frame)
};

// ----------------------------------- Enemies ---------------------------------------------

// For enemies
struct Health
{
    int current;
    int max;
};

// Damage flash effect - makes enemies briefly turn red when damaged as requested by L & D
// Completely managed inside projectile system (see the file for rationale)
struct DamageFlash
{
    float timer = 0.0f; // Current time remaining for the flash effect
    float duration =
        0.15f; // How long the flash effect lasts - made 0.15 so as to keep the flash perceptible but not glaring
    glm::vec4 originalTint; // Store original tint to restore after flash
};

// Enemy stats component - stores speed, damage, and isattacking state (no mechanism for dps changes) - all enemies have
// this
struct EnemyStats
{
    float speed; // Movement speed in pixels per second (TODO: cleanup enemy movement system to use this)
    // INVARIANT: isAttacking is set to true when enemy has reached target
    bool isAttacking; // True when enemy has reached target and is attacking
    // INVARIANT: set to target IMPLICITLY defined in PathfindingAStar; that is to say PathfindingAStar doesn't have
    // information about the
    //            target entity, only its coordinates.
    entt::entity target;               // The entity that the enemy is ATTACKING;
    float        damage;               // Damage dealt per attack; all have same attack speed
    float        attackCooldownPeriod; // How long the enemy should wait between attacks
    float        attackCooldownTimer;  // when cooldown hits 0, attack
    bool swarm = true; // does the enemy have swarm behaviour; setting default to be true. Is made more explicit in
                       // spawn_system for particular enemy spawning.
};

// "Generic" pathfinding component
struct PathfindingAStar
{
    // This might include: target position, path waypoints, current waypoint index, etc.
    std::vector<glm::vec2> waypoints; // Calculated "path"
    glm::vec2              targetPosition;
    bool                   hasTarget = false;

    // for debugging and coherence; kept for extension
    bool pathValid            = false;
    int  currentWaypointIndex = 0; // Track progress through path

    // Stuck detection -- extend to cause death if enemy is stuck for too long (TODO: M3/M4)
    glm::vec2 lastPosition   = glm::vec2(0.0f, 0.0f);
    float     stuckTimer     = 0.0f;
    float     stuckThreshold = 1.0f; // Time in seconds before considering enemy stuck
};

// Boss decision tree component - controls boss behavior, projectile shooting, enemy spawning.
// The boss has its own decision tree INDEPENDENT of the spawn decision tree
// Was done as wasn't time to script.
struct BossDecisionTree
{
    float shootCooldownPeriod = 4.0f;   // How often the boss evaluates whether to shoot (in secs)
    float shootCooldownTimer  = 0.0f;   // Current timer for shooting cooldown
    int   projectileDamage    = 2;      // Damage dealt by boss projectiles
    float projectileSpeed     = 200.0f; // Speed of projectiles in pixels per second

    // Projectile staggering (when shooting two)
    float projectileInterval      = 0.5f; // Time between individual shots when firing multiples
    float projectileIntervalTimer = 0.0f;
    int   pendingProjectiles      = 0; // How many projectiles still need to be fired this cycle

    // Minion spawning
    float minionSpawnPeriod = 5.0f; // How often the boss spawns minions
    float minionSpawnTimer  = 0.0f;

    // Boundary circling state (0=North, ..., 3=West) - supperannuated
    int currentBoundarySide = 0; // Start at North, circle clockwise

    // Decision tree state - simple health-based logic - TODO: update when finalised:
    // if health > 50%: shoot 1 projectile
    // if health <= 50%: shoot 2 projectiles
    // if health <>= x% spawn xyz
};

struct Minion
{
};

// ---------------------------------- End Enemies ----------------------------------------

struct TextRenderer
{
    std::string text;
    float       fontScale;
    glm::vec4   color;
    glm::vec2   startPos  = glm::vec2(0.0f, 0.0f);
    float       wrapWidth = 0.0f; // if wrapWidth is 0 -- we do not wrap
    bool        visible   = true;
    glm::mat4   transform = glm::mat4(1.0f);
    float       timer     = 0.0f;
};

struct UIElement
{
    std::string spriteName = "";
    bool        visible    = true;
};

struct IsUI
{
};

// OPTIONALLY -- if you want to draw your component in the entity list, then
// override this template with your implementation in /inc/components.inl
// and modify ImGuiEntityListWindow::render() in /src/imgui/imgui_entity_list.cpp
template<typename T>
void imguiDrawComponent(T&);

struct Hive
{
    int level;
};

struct Dimensions
{
    glm::ivec2 size;
};

// mineral component for dropped minerals
struct Mineral
{
    // minerals are simple entities that get picked up by the player
};

// camera component for smooth camera following
struct Camera
{
    glm::vec2 position;       // current camera position
    glm::vec2 targetPosition; // target position (usually player position)
    float     lerpSpeed;      // interpolation speed (higher = faster, typical range: 2.0-10.0)
    float     zoom;           // zoom level: 1.0 = normal, 0.5 = zoomed in 2x, 2.0 = zoomed out 2x

    Camera()
        : position(0.0f, 0.0f)
        , targetPosition(0.0f, 0.0f)
        , lerpSpeed(5.0f)
        , zoom(1.0)
    {
    }
};

struct Tutorial
{
};

enum WaveState
{
    WaveState_Inactive = 0,
    WaveState_NewRound,
    WaveState_Prep,
    WaveState_Combat,
    WaveState_Reward,

    WaveState_Count,
};

const std::chrono::duration<float> DefaultWavePrepTime = 10s;

struct Wave
{
    WaveState                    state;
    unsigned int                 round;
    unsigned int                 spawnAvail;
    unsigned int                 enemiesSpawned;
    unsigned int                 enemiesKilled;
    std::chrono::duration<float> prepTimer;
    std::chrono::duration<float> TEMP_spawnTimer;
};

constexpr const int DEFAULT_WRENCH_HEALTH_REPAIR = 10;
// constexpr const std::chrono::duration<float> DEFAULT_WRENCH_COOLDOWN      = std::chrono::seconds(2.5s);
constexpr const std::chrono::duration<float> DEFAULT_WRENCH_COOLDOWN = 2.5s;

struct Wrench
{
    std::chrono::duration<float> timer;
    std::chrono::duration<float> cooldown     = DEFAULT_WRENCH_COOLDOWN;
    int                          healthRepair = DEFAULT_WRENCH_HEALTH_REPAIR;
    glm::vec4                    originalTint = {0.0f, 0.0f, 0.0f, 0.0f};
};

constexpr const float DEFAULT_MAGNET_RANGE          = 140.0f;
constexpr const float DEFAULT_MAGNET_PULL_SPEED     = 100.0f;
constexpr const float DEFAULT_MAGNET_COLLECT_RADIUS = 10.0f;

struct Magnet
{
    float range         = DEFAULT_MAGNET_RANGE;
    float pullSpeed     = DEFAULT_MAGNET_PULL_SPEED;
    float collectRadius = DEFAULT_MAGNET_COLLECT_RADIUS;
};

struct MagnetAttracted
{
    entt::entity magnetEntity = entt::null;
};

struct DepositingMineral
{
    entt::entity target   = entt::null;
    float        speed    = 150.0f;
    float        maxSpeed = 400.0f;
};

struct MineralDepositAnimation
{
    entt::entity hiveTarget        = entt::null;
    int          mineralsToDeposit = 0;
    float        spawnTimer        = 0.0f;
    float        spawnDelay        = 0.5f;
};

struct PortalGunState
{
    entt::entity portalA    = entt::null;
    entt::entity portalB    = entt::null;
    bool         nextIsBlue = true;
    float        resetTimer = 0.f;
};

struct Portal
{
    entt::entity linkedPortal = entt::null;
    entt::entity ownerGun     = entt::null;
    bool         isBlue       = true;
    float        cooldown     = 0.f;
    bool         playerInside = false;
};

struct GameEnd
{
    std::string text;
    glm::vec4   color;
    bool        triggered = false;
};

struct GamePaused
{
};

struct ReturnToMenu
{
};

struct MeshRenderer
{
    CollisionMesh* mesh;
    bool           visible = true;
    glm::vec3      scale   = {1.0f, 1.0f, 1.0f};
    glm::vec4      color   = {0.0f, 0.0f, 0.0f, 0.0f};
};

struct HighlightBox
{
    float size;
    bool  visible = false;
};

struct Highlight
{
};

/* PARTICLES */

enum class ParticleEmitterShape
{
    Circle = 0,
    Rect,

    Count,
};

// size must be multiple of glm::vec4!
constexpr const unsigned long RenderTargetSize = sizeof(glm::vec4);

struct InternalSimpleTexturedParticle
{
    glm::vec2 pos;
    glm::vec2 texCoord;
    float     lifetime;
    float     maxLifetime;
    float     scale;
    float     rot;
};

// uses 2 RenderTargets to write out the data
static_assert(sizeof(InternalSimpleTexturedParticle) == 2 * RenderTargetSize);

struct SimpleTexturedParticleEmitter
{
    glm::vec2            source;
    ParticleEmitterShape shape;

    union
    {
        float     radius;
        glm::vec2 wh; // width, height
    };

    float       rotationRate;
    std::string spriteName;

    struct
    {
        float min;
        float max;
    } totalLifetime;

    uint32_t maxParticles;
    // packed array of particles
    // IMPORTANT: add an on_construct() callback to allocate maxParticles space for this
    //            and then on_destroy() callback to delete this
    InternalSimpleTexturedParticle* particles;
};

struct InternalSimpleColoredParticleRT1
{
    glm::vec2 pos;
    float     lifetime;
    float     maxLifetime;
};

struct InternalSimpleColoredParticleRT2
{
    float     scale;
    glm::vec3 color; // I'd really hate to draw an extra render target for a single float, assume opacity always 1.f
};

// uses 2 render targets
static_assert(
    sizeof(InternalSimpleColoredParticleRT1) + sizeof(InternalSimpleColoredParticleRT2) == 2 * RenderTargetSize
);

struct SimpleColoredParticleEmitter
{
    glm::vec2            source;
    glm::vec2            emitDir;
    float                randomDirStrength;
    ParticleEmitterShape shape;
    // if shape is circle, the `x` component of wh indicates radius, and `y` is unused
    glm::vec2 wh; // width, height

    // mixed according to lifetime
    struct
    {
        glm::vec4 start;
        glm::vec4 end;
    } color;

    // x is min, y is max
    glm::vec2 totalLifetime;
    // x is min, y is max
    glm::vec2 scaleMinMax;
    // set stopEmitting to true when you want *new* particles to stop
    // ensure that waitToDestroy timer is set to the max of totalLifetime to ensure stragglers will not be spawned
    bool stopEmitting  = false;
    bool destroyOnStop = true; // manually override this to keep the component but not spawn anything
    std::chrono::duration<float> waitToDestroy;
    uint32_t                     maxParticles;

    // this is the input data for our draw stage
    unsigned int vbos[2];
    // this is the actual storage of the data written by the compute stage
    unsigned int texs[2];
    // this is the output data from our compute stage
    unsigned int fbo;
};

/* PARTICLES END */

// forward declaration for menu
enum class MenuSelection;

// button component for menu system
struct Button
{
    MenuSelection action;
    glm::vec2     size      = glm::vec2(1.0f, 1.0f);
    bool          isHovered = false;
    bool          isPressed = false;
};

// marks entity as clickable
struct Clickable
{
};

enum class MenuSelection
{
    None,
    Singleplayer,
    Multiplayer,
    Tutorials,
    Quit,
    Resume,
    MainMenu,
};

struct ProgressBar
{
    entt::entity barBackground;
    entt::entity bar;
};

// should have a `Position` component attached, and optionally a SpriteRenderer
// add any metadata you wish to store with spawn points here
struct SpawnPoint
{
};
