#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cfloat>
#include <cstring>
using namespace std;

// At the top of your file, after includes
#define DEBUG_TELEPORT 1
// Add this at the TOP of your file, after includes
#define DEBUG_TELEPORTATION 1  // Set to 1 to enable, 0 to disable


#if DEBUG_TELEPORT
Vector2 lastPlayerPosDebug;
int frameCounter = 0;
#endif

// Virtual resolution (your game's native resolution)
const int VIRTUAL_WIDTH = 1920;  // Your current SCREEN_W
const int VIRTUAL_HEIGHT = 1080;  // Your current SCREEN_H

RenderTexture2D target;  // This will hold everything we draw


class HorrorMap;
// Disable specific warnings
#ifdef __GNUC__
    #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
    #pragma GCC diagnostic ignored "-Wnarrowing"
#endif

#ifdef _MSC_VER
    #pragma warning(disable: 4101) // unused variable
    #pragma warning(disable: 4244) // narrowing conversion
#endif

enum GameState {
    MENU,
    PLAYING,
    PAUSED,
    DEAD,
    EXIT_CONFIRM,
    UPGRADES
};



// Add with other global variables
bool gamePaused = false;
float pauseFlashTimer = 0.0f;

enum GroundVariant {
    GROUND_DIRT = 1,
    GROUND_GRASS,
    GROUND_STONE,
    GROUND_BLOOD,
    GROUND_WATER,
    GROUND_COAL,
    GROUND_GRAVEYARD
};

int currentDay = 1;
int dailyGroundVariant = GROUND_GRASS;

void GenerateDailyGroundVariant(int day)
{
    srand(day * 1337); // deterministic per day
    dailyGroundVariant = (rand() % 7) + 1; // 1–7
}

enum ZoneType {
    ZONE_HOUSE = 0,
    ZONE_YARD = 1,
    ZONE_GRAVEYARD = 2,
    ZONE_FOREST = 3,
    ZONE_COAL = 4,
    ZONE_TRAP = 5
};

// Add these constants after the includes
const int SCREEN_W = 1920;  // Screen width
const int SCREEN_H = 1080;   // Screen height

// ==================== HORROR-FOCUSED WORLD SETTINGS ====================
const int WORLD_W = 6400;  // Large for disorientation
const int WORLD_H = 6400;
const int TILE_SIZE = 64;

// ----------------- CONFIG -----------------
#define SKULL_BASE_SIZE        80.0f
#define SKULL_PULSE_SIZE       12.0f
#define SKULL_Y_OFFSET        -60

#define DEATH_TEXT_SIZE        72
#define STATS_BOX_WIDTH       520
#define STATS_BOX_HEIGHT      200

#define BUTTON_WIDTH          320
#define BUTTON_HEIGHT         52
#define BUTTON_SPACING        90


// ==================== GAMEPLAY CONSTANTS ====================
const float PLAYER_SPEED_BASE = 250.0f;
const float ENEMY_SPEED_BASE = 100.0f;
const float TORCH_DRAIN_RATE = 5.0f;
const float TORCH_CHARGE_RATE = 20.0f;
const float GHOST_SCARE_COOLDOWN = 3.0f;
float DAY_DURATION ;
float NIGHT_DURATION;
int MAX_COAL_DEPOSITS = 30;
const float SAFE_DISTANCE_FROM_WINDOW = 70.0f;

int zoomState = 0;

const float ZOOM_LEVELS[] = {
    1.0f,   // Normal
    1.3f,   // Slight zoom
    1.6f    // Strong zoom
};

const int ZOOM_COUNT = 3;


// ==================== WINDOW SYSTEM CONSTANTS ====================
const int MAX_CONCURRENT_OPEN_WINDOWS = 1;      // Only 1 window can open at a time
const float WINDOW_COOLDOWN_AFTER_CLOSE = 10.0f; // 10 seconds before another can open

float windowCooldownTimer = 0.0f; // Tracks time since last window closed
bool windowCooldownActive = false; // Whether cooldown is active

// ==================== NEW CONSTANTS FOR FIXES ====================
const float PLAYER_RADIUS = 15.0f;
const int MAX_PARTICLES = 500;
const int MAX_CONCURRENT_SOUNDS = 3;


// ==================== GHOST TYPES ====================
enum GhostType {
    GHOST_YARD = 0,          // Big yard ghost
    GHOST_GRAVEYARD = 1,     // Grave ghosts
    GHOST_TRAP = 2,          // NPC trap zone ghost
    GHOST_BASIC = 3,         // Common ghost, appears anywhere
    GHOST_HUNTER = 4,        // Main Hunter - chases player
    GHOST_SHADOW = 5,        // Stealth ghost, harder to see
    GHOST_WRAITH = 6,        // Fast ghost, passes through walls
    GHOST_ENVIRONMENTAL = 7, // Tied to objects (wells, furniture)
    GHOST_BOSS = 8           // Boss ghosts (appear on specific nights)
};




// ==================== FIRE STATE ====================
enum FireState {
    FIRE_EXTINGUISHED = 0,
    FIRE_LIGHTING = 1,
    FIRE_LIT = 2,
    FIRE_REFUELING = 3
};

// HORROR-SPECIFIC ZONES (Psychological Warfare)
enum HorrorZone {
    // ZONE 1: FALSE SAFETY (Early game - builds false confidence)
    ZONE_DILAPIDATED_HOUSE,    // "Safe" but decaying
    ZONE_CLUTTERED_YARD,       // Limited visibility, hiding spots
    ZONE_DARK_PORCH,           // Transition area with jump scare potential
    
    // ZONE 2: DESCENT INTO DARKNESS (Mid game - removes safety)
    ZONE_TWISTING_FOREST,      // Paths that double back
    ZONE_DENSE_THICKET,        // Movement penalty, audio muffled
    ZONE_WHISPERING_TREES,     // Audio triggers for paranoia
    
    // ZONE 3: ACTIVE TERROR (Late game - constant threat)
    ZONE_ACTIVE_GRAVEYARD,     // Graves that open at night
    ZONE_COAL_MINE_SHAFT,      // Claustrophobic, dark, dead ends
    ZONE_DROWNED_LAKE,         // Slowed movement, things under water
    ZONE_TRAP_FIELD,           // Environmental hazards
    
    // ZONE 4: NO ESCAPE (End game - overwhelming)
    ZONE_CIRCULAR_MAZE,        // Players get lost intentionally
    ZONE_BLOOD_GROVE,          // Trees that bleed when touched
    ZONE_WHISPERING_CLEARING,  // Audio hallucinations peak
    
    // SPECIAL: TRANSITION ZONES (Psychological breaks)
    ZONE_FALSE_SAFEHOUSE,      // Looks safe but isn't
    ZONE_MEMORY_LANE,          // Flashback triggers
    ZONE_SOUND_MIRROR          // Echoes player sounds back distorted
};

// HORROR-SPECIFIC TILES
enum HorrorTile {
    // GROUND TILES (Visual horror)
    TILE_BLOOD_STAIN,           // Dried blood patches
    TILE_SCRATCH_MARKS,         // Claw marks on ground
    TILE_WET_BLOOD,             // Fresh, reflective blood
    TILE_BONE_FRAGMENTS,        // Scattered bones
    TILE_HAIR_CLUMPS,           // Clumps of hair
    TILE_DIRT,                  // Normal dirt
    TILE_GRASS,                 // Grass
    TILE_STONE,                 // Stone
    TILE_WATER,                 // Water surface
    TILE_COAL_DUST,             // Coal dust
    TILE_GRAVEYARD,             // Graveyard tiles
    
    // WALL TILES (Claustrophobia)
    TILE_WALL_BLOOD_DRAIN,      // Blood drainage patterns
    TILE_WALL_SCRATCHES,        // Vertical scratch marks
    TILE_WALL_HAND_PRINTS,      // Bloody hand prints
    TILE_WALL_WOOD,             // Normal wood
    TILE_WALL_BRICK,            // Brick
    TILE_WALL_BLOODY            // Bloody wall
};

// HORROR ZONE DATA
struct ZoneData {
    Rectangle bounds;
    HorrorZone type;
    Color fogColor;
    float fogDensity;
    float ghostSpawnRate;
    float movementPenalty;      // 0.5-1.0 (lower = slower)
    float lightAbsorption;      // 0.0-1.0 (higher = darker)
    float sanityDrain;          // Per second in zone
    bool hasResources;
    bool isSafe;                // FALSE FOR MOST ZONES - HORROR PRINCIPLE
    const char* ambientSound;
    const char* name;
};

// Add after other global variables:
bool upgradeButtonPressed = false;
float upgradeButtonCooldown = 0.0f;


// ==================== MINIMALIST UI SYSTEM ====================
struct UIState {
    // Visual timers
    float healthPulse = 0.0f;
    float torchPulse = 0.0f;
    float panicPulse = 0.0f;
    float itemPickupTimer = 0.0f;
    float zoneDisplayTimer = 0.0f;
    float interactionHintTimer = 0.0f;
    
    // Current display values
    std::string currentZoneName = "";
    std::string currentInteractionHint = "";
    Color zoneColor = WHITE;
    
    // Item pickup display
    struct ItemPickup {
        int type;  // 0=wood, 1=coal, 2=money
        int amount;
        float timer;
        Vector2 position;
    };
    std::vector<ItemPickup> itemPickups;
    
    // Screen shake from panic
    float panicShake = 0.0f;
};

static UIState uiState;

// ==================== TRAP AREA SYSTEM ====================



// Trap Area structure (fixed location)
struct TrapArea {
    Rectangle bounds;
    bool unlocked;
    int rescuedNPCCount;
};

// Trapped NPC structure
struct TrappedNPC {
    Vector2 position;
    bool active;
    float respawnTimer;
};

// Trap Key structure  
struct TrapKey {
    Vector2 position;
    bool collected;
    float respawnTimer;
};

// Player Shield structure
struct PlayerShield {
    bool active;
    float timer;
    float pulsePhase;
};

// --------------------------- STRUCTS ---------------------------

// ==================== WELL STRUCT ====================
struct Well {
    Vector2 position;
    float radius;
    float innerRadius;
    bool hasBeenNoticed;
    float playerFearLevel;
    float lastSoundTime;
    float mistTimer;
    Color boundaryColor;
    Vector2 boundarySegments[8];
    
    // Simple constructor
    Well() : position({0,0}), radius(60.0f), innerRadius(40.0f), 
             hasBeenNoticed(false), playerFearLevel(0.0f),
             lastSoundTime(0.0f), mistTimer(0.0f),
             boundaryColor({80, 70, 60, 255}) {}
};

// Add this function:
Vector2 GetVirtualMouse() {
    float screenWidth = GetScreenWidth();
    float screenHeight = GetScreenHeight();
    
    // Calculate scale to fit screen
    float scale = fmin(screenWidth / VIRTUAL_WIDTH, 
                      screenHeight / VIRTUAL_HEIGHT);
    
    // Calculate letterbox offset
    float scaledWidth = VIRTUAL_WIDTH * scale;
    float scaledHeight = VIRTUAL_HEIGHT * scale;
    float offsetX = (screenWidth - scaledWidth) * 0.5f;
    float offsetY = (screenHeight - scaledHeight) * 0.5f;
    
    // Get actual mouse position
    Vector2 mouse = GetMousePosition();
    
    // Convert to virtual coordinates
    mouse.x = (mouse.x - offsetX) / scale;
    mouse.y = (mouse.y - offsetY) / scale;
    
    // Clamp to virtual screen bounds
    mouse.x = Clamp(mouse.x, 0, VIRTUAL_WIDTH);
    mouse.y = Clamp(mouse.y, 0, VIRTUAL_HEIGHT);
    
    return mouse;
}



// Global instances
static TrapArea trapArea;
static TrapKey trapKey;
static PlayerShield playerShield;
static std::vector<TrappedNPC> trappedNPCs;

// Constants
static const float TRAP_GUARD_RESPAWN_TIME = 30.0f;  // 30 seconds
static const float NPC_RESPAWN_TIME = 60.0f;         // 60 seconds
static const float KEY_RESPAWN_TIME = 90.0f;         // 90 seconds
static const float SHIELD_DURATION = 4.0f;           // 4 seconds
static const float TRAP_COLLISION_BUFFER = 5.0f;     // 5 units buffer

// Popup message system
static float popupTimer = 0.0f;
static std::string popupMessage;


// ==================== UTILITY FUNCTIONS ====================
float RandRange(float a, float b) { 
    return a + (float)rand()/RAND_MAX*(b-a); 
}

static inline float Max(float a, float b) { 
    return (a > b) ? a : b; 
}

static inline float Min(float a, float b) { 
    return (a < b) ? a : b; 
}

Vector2 GetRandomWorldPosition() {
    return {RandRange(100, WORLD_W - 100), RandRange(100, WORLD_H - 100)};
}

Vector2 GetRandomPositionInZone(Rectangle zone) {
    return {
        RandRange(zone.x, zone.x + zone.width),
        RandRange(zone.y, zone.y + zone.height)
    };
}

bool IsPositionValid(Vector2 pos, float minDistance, std::vector<Vector2>& existingPositions) {
    for (auto& existing : existingPositions) {
        if (Vector2Distance(pos, existing) < minDistance) {
            return false;
        }
    }
    return true;
}

bool IsPointInTriangle(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    float as_x = p.x - a.x;
    float as_y = p.y - a.y;
    bool s_ab = (b.x - a.x) * as_y - (b.y - a.y) * as_x > 0;
    
    if (((c.x - a.x) * as_y - (c.y - a.y) * as_x > 0) == s_ab) return false;
    if (((c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x) > 0) != s_ab) return false;
    
    return true;
}

// TREE STRUCT
struct Tree {
    Vector2 position;
    bool hasWood;
    bool animated;
    float animationTimer;
    int currentFrame;
    float baseScale;
    float scale;
    Color tint;
};
// ==================== FURNITURE SYSTEM ====================
struct Furniture {
    Vector2 position;
    int type;           // 0=bed, 1=table, 2=chair, 3=cabinet, 4=bookshelf, 5=chest
    float rotation;
    float hauntTimer;
    float teleportTimer;
    bool isHaunted;
    bool teleportQueued;
    Vector2 originalPosition;
    Color tint;

    int storedWood;     // Wood stored in chest (type 5 only)
    bool isOpen;        // Is chest open?
    float openProgress;
};

std::vector<Furniture> furniture;
Texture2D furnitureTexture;  // Atlas texture - 384x64 with 6 frames
// GRAVE STRUCT
struct Grave {
    Vector2 position;
    bool hasMoney;
    float moneyAmount;
    bool haunted;
};

// RESOURCE STRUCT
struct Resource {
    Vector2 position;
    int type; // 0 = wood, 1 = coal, 2 = money
    float amount;
    bool collected;
};

// COAL DEPOSIT STRUCT
struct CoalDeposit {
    Vector2 position;
    bool hasCoal;
    float respawnTimer;
};

// INVENTORY STRUCT
struct Inventory {
    int wood;
    int coal;
    int money;
    bool hasAxe;
    bool hasPickaxe;
    float capacity;
    float currentWeight;
};
// --------------------------- FOREST STRUCTURES ---------------------------

struct TreeCluster {
    Vector2 center;
    int treeCount;
    float radius;
    std::vector<Vector2> treePositions;
};

struct Path {
    Vector2 start;
    Vector2 end;
    float width;
    std::vector<Vector2> waypoints;
};

struct Clearing {
    Rectangle bounds;
    const char* name;
    bool hasResources;
};

struct DayNightCycle {
    int currentDay;
    float cycleTime;
    bool isDaytime;
    float lightLevel; // 0.0 = darkest night, 1.0 = brightest day
    Color ambientColor;
};

struct Campfire {
    Vector2 position;
    float fuel;
    int level;
    float safetyRadius;
    bool isLit;
    float animationTimer;
    int currentFrame;
    FireState state;          
    float stateTimer;        
    float cooldownTimer; 
    bool playerRefueling;  
    float refuelCooldown;  
};

bool IsMusicReady(Music music);
bool IsSoundReady(Sound sound);
void StopSoundMulti();


Font emojiFont;
bool emojiFontLoaded = false;

int totalNotesCollected = 0;
int totalNotesAvailable = 20; 
bool showJournalHint = false;
float journalHintTimer = 0.0f;

struct Player {
    Vector2 pos;
    Vector2 vel;
    float angle;
    float torchCharge;
    float panic;
    float health; 
    float speedMultiplier;
    int currentFrame;
    int direction;
    float animationTimer;
    float breathTimer;
    bool isMoving;
    Resource* holdingResource;
};


struct Torch {
    bool isOn;
    float lightRadius;
    float maxRadius;
    Color lightColor;
    float scareRadius;
};


struct Window {
    Vector2 position;
    int wallSide; 
    bool open;
    float openProgress;
    float openTimer;
    float warningTimer;
    float width;
    float height;
    bool isLocked;
    bool isBroken;
    bool canOpen;           
    float openCooldownTimer;
    bool isCorrectWindow = false; 
};

struct Ghost {
    Vector2 pos;
    Vector2 vel;
    bool active;
    bool visible;
    int type;
    int targetWindow;
    float speed;
    float scareTimer;
    float transparency;
    int currentFrame;
    float animationTimer;
    float whisperTimer;
    float trailTimer;
    Color color;
    Vector2 homePosition;
    bool isWandering;
    bool isTargetingWindow;
    float windowAttackTimer;
    float health;
    int aggressionLevel;
    float radius;
    float decisionTimer;
    float respawnTimer;
    Vector2 patrolPoints[4];
    int currentPatrolPoint;
    bool isReturningToPatrol;
    float attackCooldown;
    
    bool zoneRestricted;
    Rectangle zoneBounds;
    
    bool isPatrolling;
    Vector2 patrolCorners[4];
    int currentPatrolCorner;
    float patrolTimer;

    
    bool canPassWalls;       
    bool isStealth;          
    float stealthLevel;      
    bool isEnvironmental;   
    Vector2 linkedObjectPos; 
    int linkedObjectType;  

    bool isBoss;
    int requiredNight;
    bool hasSpecialAbility;
    float specialAbilityTimer;
    
    // Boss-specific properties
    float bossPhase;
    int bossPhaseType;
    float phaseTimer;
    
    // Constructor
    Ghost() {
        pos = {0, 0};
        vel = {0, 0};
        active = false;
        visible = false;
        type = GHOST_BASIC;
        targetWindow = -1;
        speed = ENEMY_SPEED_BASE;
        scareTimer = 0.0f;
        transparency = 1.0f;
        currentFrame = 0;
        animationTimer = 0.0f;
        whisperTimer = 0.0f;
        trailTimer = 0.0f;
        color = WHITE;
        homePosition = {0, 0};
        isWandering = true;
        isTargetingWindow = false;
        windowAttackTimer = 0.0f;
        health = 1.0f;
        aggressionLevel = 1;
        radius = 20.0f;
        decisionTimer = 0.0f;
        respawnTimer = 0.0f;
        currentPatrolPoint = 0;
        isReturningToPatrol = false;
        attackCooldown = 0.0f;
        zoneRestricted = false;
        zoneBounds = {0, 0, 0, 0};
        
        // Initialize new members
        canPassWalls = false;
        isStealth = false;
        stealthLevel = 1.0f;
        isEnvironmental = false;
        linkedObjectPos = {0, 0};
        linkedObjectType = -1;
        
        isBoss = false;
        requiredNight = 0;
        hasSpecialAbility = false;
        specialAbilityTimer = 0.0f;
        bossPhase = 0.0f;
        bossPhaseType = 0;
        phaseTimer = 0.0f;
        
        patrolPoints[0] = {0, 0};
        patrolPoints[1] = {0, 0};
        patrolPoints[2] = {0, 0};
        patrolPoints[3] = {0, 0};
    }
};


Ghost ghost;

Ghost mainHunter;
bool mainHunterInitialized = false;
float mainHunterWindowAttackTimer = 0.0f;
float mainHunterTrapAlertTimer = 0.0f;
bool mainHunterTrapAlertActive = false;
Vector2 mainHunterTrapAlertTarget = {0, 0};


// ==================== DAILY CHALLENGE SYSTEM ====================
enum DailyChallengeType {
    CHALLENGE_COLLECT_WOOD = 0,
    CHALLENGE_COLLECT_COAL,
    CHALLENGE_COLLECT_MONEY,
    CHALLENGE_CLOSE_WINDOWS,
    CHALLENGE_SCARE_GHOSTS,
    CHALLENGE_SURVIVE_NIGHT,
    CHALLENGE_STAY_IN_HOUSE,
    CHALLENGE_DONT_USE_TORCH,
    CHALLENGE_VISIT_ZONES,
    CHALLENGE_RESCUE_NPCS,
    CHALLENGE_FIND_NOTES,
    CHALLENGE_KEEP_FIRE_HIGH,
    CHALLENGE_NO_DAMAGE,
    CHALLENGE_CUT_TREES,
    CHALLENGE_MINE_COAL,
    CHALLENGE_DIG_GRAVES,
    CHALLENGE_REPAIR_WINDOWS,
    CHALLENGE_AVOID_GHOSTS,
    CHALLENGE_STAY_OUTSIDE,
    CHALLENGE_COLLECT_KEYS,
    CHALLENGE_USE_CHEST,
    CHALLENGE_REFUEL_FIRE,
    CHALLENGE_LOW_PANIC,
    CHALLENGE_DAILY_TRAVEL,
    CHALLENGE_INTERACT_FURNITURE
};

struct DailyChallenge {
    DailyChallengeType type;
    std::string description;
    int target;
    int progress;
    bool completed;
    int reward;
    int dayAssigned;
};

DailyChallenge currentChallenge;
bool challengeActive = false;
float challengeDisplayTimer = 0.0f;
float challengeNotificationTimer = 0.0f;
bool showChallengeNotification = false;

bool rewardPopupActive = false;
float rewardPopupTimer = 0.0f;

std::string rewardPopupText;
Color rewardPopupColor = GOLD;


void ShowRewardPopup(const char* text, Color color) {
    rewardPopupActive = true;
    rewardPopupTimer = 2.5f;
    rewardPopupText = text;
    rewardPopupColor = color;
}


// ADD this NEW FUNCTION anywhere
void ValidateAllGhosts() {
    #ifdef _DEBUG
    static int validationCount = 0;
    validationCount++;
    
    if (validationCount % 60 == 0) { // Run once per second at 60fps
        int totalGhosts = (int)ghosts.size();
        printf("[GHOST VALIDATION] Frame %d: %d total ghosts\n", validationCount, totalGhosts);
        
        for (int i = 0; i < totalGhosts; i++) {
            Ghost& g = ghosts[i];
            printf("  Ghost[%d]: Type=%d, Active=%d, Pos=(%.0f,%.0f), PatrolIndex=%d\n", 
                   i, g.type, g.active, g.pos.x, g.pos.y, g.currentPatrolPoint);
            
            // Check for invalid patrol index
            if (g.currentPatrolPoint < 0 || g.currentPatrolPoint >= 4) {
                printf("  [ERROR] Invalid patrol index %d, resetting to 0\n", g.currentPatrolPoint);
                g.currentPatrolPoint = 0;
            }
        }
    }
    #endif
}




struct Particle {
    Vector2 pos;
    Vector2 vel;
    float life;
    float size;
    Color color;
    float rotation;
};

struct BloodSplatter {
    Vector2 position;
    float size;
    float rotation;
    Color color;
    float fade;
};

struct Upgrade {
    bool unlocked;
    bool purchased;
    const char* name;
    const char* description;
    int cost;
};

struct Upgrades {
    Upgrade longerTorchBattery = {false, false, "Enhanced Battery", "Torch lasts 50% longer", 500};
    Upgrade fasterMovement = {false, false, "Lightfoot", "Move 30% faster", 300};
    Upgrade fireLastsLonger = {false, false, "Slow Burn", "Fire decays 40% slower", 400};
    Upgrade ghostScareCooldownReduced = {false, false, "Quick Recovery", "Ghost scare cooldown reduced by 50%", 600};
    Upgrade autoWindowSensor = {false, false, "Window Sensor", "Windows glow before opening", 800};
    Upgrade torchScareRadius = {false, false, "Wider Beam", "Torch scare radius increased by 50%", 700};
};

// ==================== ADD THESE GLOBAL VARIABLES ====================
static int scrollIndex = 0;  // Tracks which set of upgrades is being displayed
static Texture2D upgradeIcons[8];  // Array to hold upgrade icon textures
static bool iconsLoaded = false;   // Flag to track if icons are loaded

// ==================== LOAD UPGRADE ICONS FUNCTION ====================
void LoadUpgradeIcons() {
    if (!iconsLoaded) {
        // Load your PNG icons here - adjust filenames to match your actual files
        upgradeIcons[0] = LoadTexture("assets/ghost_speed.jpg");      // GHOST SPEED
        upgradeIcons[1] = LoadTexture("assets/torchBattery.jpg");        // ENDURANCE
        upgradeIcons[2] = LoadTexture("assets/cooldown.jpg");    // QUICK RECOVER
        upgradeIcons[3] = LoadTexture("assets/Playerskin.jpg");      // SHADOW FORM
        upgradeIcons[4] = LoadTexture("assets/ghostskin.jpg");      // BLOOD GHOST
        upgradeIcons[5] = LoadTexture("assets/fireplace2.jpg");         // HELLFIRE
        upgradeIcons[6] = LoadTexture("assets/flameradius.jpg");        // WIDE BEAM
        upgradeIcons[7] = LoadTexture("assets/warningsensor.jpg");      // SIXTH SENSE
        
        iconsLoaded = true;
        TraceLog(LOG_INFO, "Upgrade icons loaded successfully");
    }
}

// ==================== TEXTURE ATLAS SYSTEM ====================
struct TextureAtlas {
    Texture2D texture;
    int tileWidth;
    int tileHeight;
    int columns;
    int rows;
    
    Rectangle GetTileRect(int tileX, int tileY) const {
        return {
            (float)(tileX * tileWidth),
            (float)(tileY * tileHeight),
            (float)tileWidth,
            (float)tileHeight
        };
    }
    
    Rectangle GetTileRect(int index) const {
        int tileX = index % columns;
        int tileY = index / columns;
        return GetTileRect(tileX, tileY);
    }
};

// ==================== ANIMATION SYSTEM ====================
struct Animation {
    int startFrame;
    int frameCount;
    float frameDuration; // seconds per frame
    bool loop;
    bool flipHorizontal;
    
    Animation() : startFrame(0), frameCount(1), frameDuration(0.1f), loop(true), flipHorizontal(false) {}
    Animation(int start, int count, float duration = 0.1f, bool shouldLoop = true, bool flip = false) 
        : startFrame(start), frameCount(count), frameDuration(duration), loop(shouldLoop), flipHorizontal(flip) {}
};

class Animator {
private:
    const Animation* currentAnimation;
    float timer;
    int currentFrame;
    bool isPlaying;
    
public:
    Animator() : currentAnimation(nullptr), timer(0.0f), currentFrame(0), isPlaying(false) {}
    
    void Play(const Animation& animation) {
        currentAnimation = &animation;
        timer = 0.0f;
        currentFrame = 0;
        isPlaying = true;
    }
    
    void Stop() {
        isPlaying = false;
    }
    
    void Update(float deltaTime) {
        if (!isPlaying || !currentAnimation) return;
        
        timer += deltaTime;
        if (timer >= currentAnimation->frameDuration) {
            timer = 0.0f;
            currentFrame++;
            
            if (currentFrame >= currentAnimation->frameCount) {
                if (currentAnimation->loop) {
                    currentFrame = 0;
                } else {
                    currentFrame = currentAnimation->frameCount - 1;
                    isPlaying = false;
                }
            }
        }
    }
    
    int GetCurrentFrame() const {
        if (!currentAnimation) return 0;
        return currentAnimation->startFrame + currentFrame;
    }
    
    bool IsFlipped() const {
        return currentAnimation ? currentAnimation->flipHorizontal : false;
    }
    
    bool IsPlaying() const { return isPlaying; }
};

// ==================== PLAYER ANIMATION DEFINITIONS ====================
// Based on your sprite sheet: 750x50, 50x50 frames = 15 frames total
// Layout: Idle(2) | Right(4) | Left(4) | Down(2) | Up(3)
enum PlayerAnimationType {
    PLAYER_IDLE = 0,
    PLAYER_WALK_RIGHT,
    PLAYER_WALK_LEFT,
    PLAYER_WALK_DOWN,
    PLAYER_WALK_UP,
    PLAYER_ANIMATION_COUNT
};

struct PlayerAnimations {
    Animation animations[PLAYER_ANIMATION_COUNT];
    
    PlayerAnimations() {
        // Idle animation (frames 0-1)
        animations[PLAYER_IDLE] = Animation(0, 2, 0.3f, true, false);
        
        // Walk right animation (frames 2-5)
        animations[PLAYER_WALK_RIGHT] = Animation(2, 4, 0.1f, true, false);
        
        // Walk left animation (frames 6-9) - reuse right frames but flipped
        animations[PLAYER_WALK_LEFT] = Animation(2, 4, 0.1f, true, true);
        
        // Walk down animation (frames 10-11)
        animations[PLAYER_WALK_DOWN] = Animation(10, 2, 0.12f, true, false);
        
        // Walk up animation (frames 12-14)
        animations[PLAYER_WALK_UP] = Animation(12, 3, 0.12f, true, false);
    }
    
    const Animation& Get(PlayerAnimationType type) const {
        return animations[type];
    }
};

Sound gameStartSound;

// ==================== TILE SYSTEM ENHANCEMENT ====================
struct TileDefinition {
    int textureIndex;        // Index in texture atlas
    Color baseTint;          // Base color tint
    bool walkable;
    float movementSpeed;     // 1.0 = normal, 0.5 = half speed
    float soundVolume;       // Volume multiplier for step sounds
    bool canSpawnResources;
    bool hasBloodEffect;
    bool isWater;
};

//nighday cycle
DayNightCycle dayNight;
// ==================== SIMPLIFIED TILE SYSTEM ====================
class TileSystem {
private:

    Texture2D dirtTexture;
    Texture2D grassTexture;
    Texture2D stoneTexture;
    Texture2D bloodTexture;
    Texture2D waterTexture;
    Texture2D coalTexture;
    Texture2D graveyardTexture;
    Texture2D woodWallTexture;
    Texture2D brickWallTexture;
    Texture2D bloodyWallTexture;

    Texture2D* GetDailyGroundTexture()
{
    switch (dailyGroundVariant)
    {
        case GROUND_DIRT:      return &dirtTexture;
        case GROUND_GRASS:     return &grassTexture;
        case GROUND_STONE:     return &stoneTexture;
        case GROUND_BLOOD:     return &bloodTexture;
        case GROUND_WATER:     return &waterTexture;
        case GROUND_COAL:      return &coalTexture;
        case GROUND_GRAVEYARD: return &graveyardTexture;
        default:               return &grassTexture;
    }
}

int dailyGroundVariant = GROUND_GRASS;
    
public:
    TileSystem() {
        // Textures will be loaded in LoadTextures()
    }

    
    void LoadTextures() {
        dirtTexture = LoadTexture("assets/tile_dirt.png");
        grassTexture = LoadTexture("assets/tile_grass.png");
        stoneTexture = LoadTexture("assets/tile_stone.png");
        bloodTexture = LoadTexture("assets/tile_blood.png");
        waterTexture = LoadTexture("assets/wall_bloody.png");
        coalTexture = LoadTexture("assets/tile_coal.png");
        graveyardTexture = LoadTexture("assets/tile_graveyard.png");
        woodWallTexture = LoadTexture("assets/wall_wood.png");
        brickWallTexture = LoadTexture("assets/wall_brick.png");
        bloodyWallTexture = LoadTexture("assets/wall_bloody.png");
        
        // Set texture filtering for better quality
        SetTextureFilter(dirtTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(grassTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(stoneTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(bloodTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(waterTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(coalTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(graveyardTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(woodWallTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(brickWallTexture, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(bloodyWallTexture, TEXTURE_FILTER_TRILINEAR);
    }

    
    void UnloadTextures() {
        UnloadTexture(dirtTexture);
        UnloadTexture(grassTexture);
        UnloadTexture(stoneTexture);
        UnloadTexture(bloodTexture);
        UnloadTexture(waterTexture);
        UnloadTexture(coalTexture);
        UnloadTexture(graveyardTexture);
        UnloadTexture(woodWallTexture);
        UnloadTexture(brickWallTexture);
        UnloadTexture(bloodyWallTexture);
    }

    void SetDailyGroundVariant(int variant)
{
    dailyGroundVariant = variant;
}


    
    void DrawGroundTile(int tileType, Vector2 position, float sanityEffect = 0.0f) {
    Texture2D* texture = &dirtTexture; // Default
    Color tint = WHITE;
    
    // LOCKED: Ensure integer grid positioning
    // Convert to integer grid position to prevent floating tiles
    int gridX = (int)(position.x / TILE_SIZE) * TILE_SIZE;
    int gridY = (int)(position.y / TILE_SIZE) * TILE_SIZE;
    Vector2 alignedPos = {(float)gridX, (float)gridY};
    
    switch (tileType)
{
    case TILE_DIRT:
        texture = &dirtTexture;
        tint = (Color){180, 160, 140, 255};
        break;

    case TILE_GRASS:
        texture = GetDailyGroundTexture();
        tint = (Color){120, 170, 110, 255};
        break;

    case TILE_STONE:
        texture = &stoneTexture;
        tint = (Color){150, 150, 150, 255};
        break;

    case TILE_BLOOD_STAIN:
        texture = &bloodTexture;
        tint = (Color){150, 50, 50, 255};
        break;

    case TILE_WET_BLOOD:
        texture = &bloodTexture;
        tint = (Color){200, 30, 30, 255};
        break;

    case TILE_WATER:
        texture = &waterTexture;
        tint = (Color){100, 150, 220, 230};
        break;

    case TILE_COAL_DUST:
        texture = &coalTexture;
        tint = (Color){80, 80, 80, 255};
        break;

    case TILE_GRAVEYARD:
        texture = &graveyardTexture;
        tint = (Color){100, 100, 120, 255};
        break;

    default:
        texture = &dirtTexture;
        tint = (Color){180, 160, 140, 255};
        break;
}

    if (texture) {
        Rectangle destRect = {alignedPos.x, alignedPos.y, TILE_SIZE, TILE_SIZE};
    
        if (sanityEffect > 0.3f) {
            float pulse = 0.8f + sinf(GetTime() * 4.0f + alignedPos.x * 0.01f) * 0.2f * sanityEffect;
            tint.r = (unsigned char)(tint.r * pulse);
            tint.g = (unsigned char)(tint.g * pulse);
            tint.b = (unsigned char)(tint.b * pulse);
        }
        
        // Draw the tile
        DrawTexturePro(*texture, 
                      (Rectangle){0, 0, (float)texture->width, (float)texture->height}, 
                      destRect, 
                      {0, 0}, 
                      0.0f, 
                      tint);
    }
}

    void DrawWallTile(int wallType, Vector2 position, float breathOffset = 0.0f, bool isBreathing = false) {
    Texture2D* texture = nullptr;
    Color tint = WHITE;
    
    // LOCKED: Ensure integer grid positioning
    int gridX = (int)(position.x / TILE_SIZE) * TILE_SIZE;
    int gridY = (int)(position.y / TILE_SIZE) * TILE_SIZE;
    Vector2 alignedPos = {(float)gridX, (float)gridY};
    
    // Select wall texture
    switch(wallType) {
        case TILE_WALL_WOOD:
            texture = &woodWallTexture;
            tint = (Color){160, 130, 100, 255};
            break;
        case TILE_WALL_BRICK:
            texture = &brickWallTexture;
            tint = (Color){150, 120, 100, 255};
            break;
        case TILE_WALL_BLOODY:
            texture = &bloodyWallTexture;
            tint = (Color){180, 100, 100, 255};
            break;
        default:
            texture = &woodWallTexture;
            break;
    }
    
    if (texture) {
        Rectangle destRect = {
            alignedPos.x,
            alignedPos.y,
            TILE_SIZE,
            TILE_SIZE
        };
        
        
        DrawTexturePro(*texture,
                      (Rectangle){0, 0, (float)texture->width, (float)texture->height},
                      destRect,
                      {0, 0},
                      0.0f,
                      tint);
        
        // Add shadow for depth (fixed position)
        DrawRectangle(destRect.x + 4, destRect.y + 4, destRect.width, destRect.height, Fade(BLACK, 0.2f));
    }
}
};
// Add near other struct definitions (around line 100-150)
struct GroundTile {
    Rectangle sourceRect;
    Color tint;
    bool walkable;
    float movementModifier;
    const char* stepSound;
};

struct WallTile {
    Rectangle sourceRect;
    bool collidable;
    bool canBreath;
};

TileSystem tileSystem;

// BLOOD TRAIL SYSTEM
struct BloodTrail {
    std::vector<Vector2> positions;
    float freshness; 
    bool leadsSomewhere;
};

// BREATHING WALL SYSTEM
struct BreathingWall {
    Rectangle bounds;
    float breathPhase;
    float breathSpeed;
    float maxShift;
    bool isActive;
};


struct ImpossiblePath {
    Vector2 start;
    Vector2 end;
    Vector2 visualStart;  
    Vector2 visualEnd;   
    float realityWarp;    // 0.0-1.0
};

// ==================== HORROR MAP CLASS (COMPATIBLE VERSION) ====================
class HorrorMap {
public:
    Vector2 GetRandomPositionInZone(Rectangle zone);
    HorrorMap();
    ~HorrorMap();
    
    // Core functions
    void GenerateHorrorWorld();
    void Update(float dt, Vector2 playerPos, float playerSanity);
    void Draw(Camera2D camera);
    void DrawMinimap(Vector2 playerPos, float playerAngle);
    
    void AddWell(Vector2 pos) {
    Well well;
    well.position = pos;
    wells.push_back(well);
}

const std::vector<Well>& GetWells() const { return wells; }

void DrawWells(Camera2D camera) {
    for (const auto& well : wells) {
        Vector2 screenPos = GetWorldToScreen2D(well.position, camera);
        
        // Only draw if on screen
        if (screenPos.x < -100 || screenPos.x > SCREEN_W + 100 ||
            screenPos.y < -100 || screenPos.y > SCREEN_H + 100) {
            continue;
        }
    
        Rectangle stoneRect = {
            well.position.x - well.radius,
            well.position.y - well.radius,
            well.radius * 2,
            well.radius * 2
        };
        DrawTexturePro(wellStoneTexture,
                      (Rectangle){0, 0, (float)wellStoneTexture.width, (float)wellStoneTexture.height},
                      stoneRect,
                      {well.radius, well.radius},
                      0.0f,
                      WHITE);
        
        DrawCircleV(well.position, well.innerRadius, BLACK);

        DrawCircleLinesV(well.position, well.radius, (Color){40, 30, 20, 255});
        // ========== END REPLACEMENT ==========
        
        Vector2 ropeTop = {well.position.x, well.position.y - well.radius};
        Vector2 ropeBottom = {well.position.x, well.position.y - 10.0f};
        DrawLineEx(ropeTop, ropeBottom, 3.0f, (Color){70, 60, 50, 200});
    }
}


    // Zone functions
    HorrorZone GetZoneAt(Vector2 pos);
    ZoneData GetZoneData(HorrorZone zone);
    bool IsPositionValid(Vector2 pos);
    bool IsPositionWalkable(Vector2 pos);
    bool IsInHouse(Vector2 pos);
    
    Rectangle GetInnerHouseBounds() { return innerHouseBounds; }
float GetWallThickness() { return 64.0f; }  // Fixed wall thickness

    bool IsInHouseInterior(Vector2 pos) {
    return CheckCollisionPointRec(pos, innerHouseBounds);
}

bool IsOnHouseWall(Vector2 pos) {
    // Check if position is on wall (between inner and outer bounds)
    return CheckCollisionPointRec(pos, houseBounds) && 
           !CheckCollisionPointRec(pos, innerHouseBounds);
}

    // Horror effects
    void AddBloodTrail(Vector2 startPos, float length, bool leadsToResource);
    void TriggerWallBreathing(Vector2 nearPos);
    void ShiftPathsBasedOnSanity(float sanity);
    
    // Getters
    Vector2 GetFirePosition() const{ return firePosition; }
    Rectangle GetHouseBounds() const{ return houseBounds; }
    Rectangle GetYardBounds() const{ return yardBounds; }
    Rectangle GetForestBounds() const { return forestBounds; }
    Rectangle GetGraveyardBounds() const { return graveyardBounds; }
    Rectangle GetCoalZone() const { return coalZone; }
    Rectangle GetLakeZone() const { return lakeZoneBounds; }
    Rectangle GetMazeBounds() const { return mazeBounds; }
    const std::vector<Well>& GetWells() { return wells; }

    
    // Zone object getters
    std::vector<Tree>& GetTrees() { return trees; }
    std::vector<Grave>& GetGraves() { return graves; }
    std::vector<Resource>& GetResources() { return resources; }
    std::vector<CoalDeposit>& GetCoalDeposits() { return coalDeposits; }
    
    std::vector<BloodTrail> GetBloodTrails() { return bloodTrails; }

    // Tree interaction function
    void UpdateTreeInteractions(Vector2 playerPos, Inventory& inventory, float& panic);
    
    Color ambientLight;

    // Add the missing zone object generation methods (KEEP THESE)
    void GenerateZoneObjects() {
        GenerateForestTrees(forestBounds);
        GenerateGraves(graveyardBounds);
        GenerateYardResources(yardBounds);
        GenerateCoalDeposits(coalZone);
    }

    Rectangle entireWorld = {0, 0, (float)WORLD_W, (float)WORLD_H};


 void GenerateForestTrees(Rectangle bounds) {
    trees.clear();
    
    Rectangle yardBounds = GetYardBounds();
    Rectangle houseBounds = GetHouseBounds();
    
    const int TREE_COUNT = 2000;
    const float MIN_DISTANCE = 100.0f;
    
    std::vector<Vector2> placedPositions;
    
    for (int i = 0; i < TREE_COUNT; i++) {
        Tree tree;
        bool validSpot = false;
        
        for (int attempt = 0; attempt < 30; attempt++) {
            tree.position = {
                (float)(rand() % WORLD_W),
                (float)(rand() % WORLD_H)
            };
            
            // Skip yard and house
            if (CheckCollisionPointRec(tree.position, yardBounds) ||
                CheckCollisionPointRec(tree.position, houseBounds)) {
                continue;
            }
            
            // Check spacing
            bool tooClose = false;
            for (const auto& pos : placedPositions) {
                if (Vector2Distance(tree.position, pos) < MIN_DISTANCE) {
                    tooClose = true;
                    break;
                }
            }
            
            if (!tooClose) {
                validSpot = true;
                break;
            }
        }
        
        if (!validSpot) continue;
        
        tree.hasWood = true;
        tree.animated = (rand() % 100 < 30);
        tree.animationTimer = 0.0f;
        tree.currentFrame = 0;
        tree.baseScale = 1.0f;
        tree.scale = 1.0f;
        tree.tint = WHITE;
        
        trees.push_back(tree);
        placedPositions.push_back(tree.position);
    }
}

    void GenerateGraves(Rectangle bounds) {
        // Clear old graves in this zone
        std::vector<Grave> newGraves;
        for (auto& grave : graves) {
            if (!CheckCollisionPointRec(grave.position, bounds)) {
                newGraves.push_back(grave);
            }
        }
        graves = newGraves;
        

        int graveCount = 25;
        std::vector<Vector2> placedPositions;
        
        for (int i = 0; i < graveCount; i++) {
            Grave grave;
            int attempts = 0;
            
            do {
                grave.position = GetRandomPositionInZone(bounds);
                attempts++;
                if (attempts > 30) break;
            } while (false);
            
            grave.hasMoney = (rand() % 100 < 70);
            grave.moneyAmount = 10.0f + rand() % 40;
            grave.haunted = (rand() % 100 < 40);
            
            graves.push_back(grave);
            placedPositions.push_back(grave.position);
        }
    }

    void GenerateYardResources(Rectangle bounds) {
        // Clear old resources in yard
        std::vector<Resource> newResources;
        for (auto& resource : resources) {
            if (!CheckCollisionPointRec(resource.position, bounds)) {
                newResources.push_back(resource);
            }
        }
        resources = newResources;
        
        // Generate resources in yard
        int resourceCount = 15;
        for (int i = 0; i < resourceCount; i++) {
            Resource resource;
            resource.position = GetRandomPositionInZone(bounds);
            resource.type = rand() % 3;
            resource.amount = 5.0f + rand() % 20;
            resource.collected = false;
            resources.push_back(resource);
        }
    }

    void GenerateCoalDeposits(Rectangle bounds) {
        // Clear old coal deposits in this zone
        std::vector<CoalDeposit> newDeposits;
        for (auto& coal : coalDeposits) {
            if (!CheckCollisionPointRec(coal.position, bounds)) {
                newDeposits.push_back(coal);
            }
        }
        coalDeposits = newDeposits;
        
        // Generate coal deposits with proper spacing
        int coalCount = MAX_COAL_DEPOSITS;
        std::vector<Vector2> placedPositions;
        
        for (int i = 0; i < coalCount; i++) {
            CoalDeposit coal;
            int attempts = 0;
            
            do {
                coal.position = GetRandomPositionInZone(bounds);
                attempts++;
                if (attempts > 30) break;
            } while (false);
            
            coal.hasCoal = true;
            coal.respawnTimer = 0.0f;
            
            coalDeposits.push_back(coal);
            placedPositions.push_back(coal.position);
        }
    }

// Add public method declaration:
void GenerateWells();
void UpdateWells(float dt, Vector2 playerPos, float& playerPanic);

private:
    Rectangle innerHouseBounds;
    // World data
    std::vector<ZoneData> zones;
    std::vector<std::vector<HorrorTile>> tileGrid;

    std::vector<Well> wells;
    
    // Zone object containers
    std::vector<Tree> trees;
    std::vector<Grave> graves;
    std::vector<Resource> resources;
    std::vector<CoalDeposit> coalDeposits;

Texture2D wellStoneTexture;
Texture2D wellRopeTexture;
Texture2D wellBucketTexture;

    // Horror systems
    std::vector<BloodTrail> bloodTrails;
    std::vector<BreathingWall> breathingWalls;
    std::vector<ImpossiblePath> impossiblePaths;
    std::vector<Vector2> falseLandmarks;
    
    // World positions
    Vector2 firePosition;
    Vector2 houseCenter;
    
    // Zone bounds
    Rectangle graveyardBounds;
    Rectangle coalZone;
    Rectangle lakeZoneBounds;
    Rectangle forestBounds;
    Rectangle mazeBounds;
    Rectangle yardBounds;
    Rectangle houseBounds;
    
    // State
    float globalSanityEffect;
    float timeOfDay;
    bool isNight;
    
    // Generation functions
    void GenerateZones();
    void GenerateTiles();
    void GenerateBloodTrails();
    void GenerateBreathingWalls();
    void GenerateImpossiblePaths();
    void GenerateFalseLandmarks();
    
    // Drawing functions
    void DrawTiles(Camera2D camera);
    void DrawWalls(Camera2D camera);
    void DrawZoneObjects(Camera2D camera);
    void DrawBloodEffects(Camera2D camera);
    void DrawHorrorOverlays(Camera2D camera, float sanity);

    
    // Horror update functions
    void UpdateBloodTrails(float dt);
    void UpdateBreathingWalls(float dt);
    void UpdateSanityEffects(float sanity);
    
    // Helper functions
    void GenerateClearing(Rectangle bounds, const char* name, bool hasResources);
    void GeneratePathsInForest();
    void GenerateTreeClusters();
    void GenerateIrregularShape(std::vector<std::vector<bool>>& mask, int centerX, int centerY, 
                               int width, int height, float fillRatio);
};

// ==================== HORRORMAP IMPLEMENTATION ====================

Vector2 HorrorMap::GetRandomPositionInZone(Rectangle zone) {
    return {
        RandRange(zone.x, zone.x + zone.width),
        RandRange(zone.y, zone.y + zone.height)
    };
}



HorrorMap::HorrorMap() {

    globalSanityEffect = 0.0f;
    timeOfDay = 0.0f;
    isNight = false;
    firePosition = {WORLD_W/2.0f, WORLD_H/2.0f};
    houseCenter = firePosition;
    
    // Initialize tile grid
    int gridWidth = WORLD_W / TILE_SIZE;
    int gridHeight = WORLD_H / TILE_SIZE;
    tileGrid.resize(gridWidth, std::vector<HorrorTile>(gridHeight, TILE_DIRT));
}

HorrorMap::~HorrorMap() {

}

void HorrorMap::GenerateIrregularShape(std::vector<std::vector<bool>>& mask, int centerX, int centerY, 
                                      int width, int height, float fillRatio) {
    // Create irregular shape using cellular automata
    std::vector<std::vector<bool>> tempMask(width, std::vector<bool>(height, false));
    
    // Random initial seed
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float distFromCenter = sqrtf(powf(x - width/2, 2) + powf(y - height/2, 2));
            float maxDist = sqrtf(powf(width/2, 2) + powf(height/2, 2));
            float centerFactor = 1.0f - (distFromCenter / maxDist);
            
            if (rand() % 100 < (int)(fillRatio * 100 * centerFactor)) {
                tempMask[x][y] = true;
            }
        }
    }
    
    // Apply cellular automata to smooth shape
    for (int i = 0; i < 3; i++) {
        std::vector<std::vector<bool>> newMask = tempMask;
        for (int y = 1; y < height-1; y++) {
            for (int x = 1; x < width-1; x++) {
                int neighbors = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx == 0 && dy == 0) continue;
                        if (tempMask[x+dx][y+dy]) neighbors++;
                    }
                }
                if (neighbors >= 4) newMask[x][y] = true;
                else if (neighbors <= 2) newMask[x][y] = false;
            }
        }
        tempMask = newMask;
    }
    
    // Copy to main mask
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (tempMask[x][y] && centerX + x < (int)mask.size() && centerY + y < (int)mask[0].size()) {
                mask[centerX + x][centerY + y] = true;
            }
        }
    }
}
void HorrorMap::GenerateZones() {
    zones.clear();
    
    float centerX = WORLD_W / 2.0f;
    float centerY = WORLD_H / 2.0f;
    
    // ==================== HOUSE ZONE ====================
    // LOCKED: Exactly 640×640 at center
    float houseSize = 640.0f;
    houseBounds = {centerX - houseSize/2, centerY - houseSize/2, houseSize, houseSize};
    
    ZoneData houseZone;
    houseZone.bounds = houseBounds;
    
    // LOCKED: Inner walkable area with 64px walls (1 tile)
    float wallThickness = 64.0f;
    innerHouseBounds = {
        houseBounds.x + wallThickness,
        houseBounds.y + wallThickness,
        houseBounds.width - wallThickness * 2,
        houseBounds.height - wallThickness * 2
    };
    
    houseZone.type = ZONE_DILAPIDATED_HOUSE;
    houseZone.name = "Dilapidated House";
    houseZone.isSafe = true;
    zones.push_back(houseZone);
    
    firePosition = {centerX, centerY};
    houseCenter = firePosition;
    
    // ==================== YARD ZONE ====================
    // LOCKED: 1200×1200 surrounding house
    float yardSize = 1200.0f;
    yardBounds = {centerX - yardSize/2, centerY - yardSize/2, yardSize, yardSize};
    
    ZoneData yardZone;
    yardZone.bounds = yardBounds;
    yardZone.type = ZONE_CLUTTERED_YARD;
    yardZone.name = "Cluttered Yard";
    yardZone.isSafe = false;
    zones.push_back(yardZone);
    
    // ==================== FOREST ZONE ====================
    // Forest surrounds yard
    float forestPadding = 400.0f;
    forestBounds = {
        yardBounds.x - forestPadding,
        yardBounds.y - forestPadding,
        yardBounds.width + forestPadding * 2,
        yardBounds.height + forestPadding * 2
    };
    
    ZoneData forestZone;
    forestZone.bounds = forestBounds;
    forestZone.type = ZONE_TWISTING_FOREST;
    forestZone.name = "Twisting Forest";
    forestZone.isSafe = false;
    zones.push_back(forestZone);
    
    // ==================== GRAVEYARD ZONE ====================
    // LOCKED: Clearly separated region
    float graveSize = 450.0f;
    graveyardBounds = {yardBounds.x + yardBounds.width + 200, 
                      yardBounds.y + 100, 
                      graveSize, graveSize};
    
    ZoneData graveZone;
    graveZone.bounds = graveyardBounds;
    graveZone.type = ZONE_ACTIVE_GRAVEYARD;
    graveZone.name = "Active Graveyard";
    graveZone.isSafe = false;
    zones.push_back(graveZone);
    
    // ==================== COAL ZONE / MINE ====================
    float coalSize = 400.0f;
    coalZone = {yardBounds.x - coalSize - 200, 
               yardBounds.y + yardBounds.height - coalSize, 
               coalSize, coalSize};
    
    ZoneData coalZoneData;
    coalZoneData.bounds = coalZone;
    coalZoneData.type = ZONE_COAL_MINE_SHAFT;
    coalZoneData.name = "Coal Mine Shaft";
    coalZoneData.isSafe = false;
    zones.push_back(coalZoneData);
    
    // Remove unnecessary zones from specification
    // lakeZoneBounds, mazeBounds, darkPorchZone, thicketZone are not needed
    
    ambientLight = WHITE;
}


void HorrorMap::GenerateTiles() {
    int gridWidth = WORLD_W / TILE_SIZE;
    int gridHeight = WORLD_H / TILE_SIZE;
    
    // Initialize all tiles to forest floor (grass)
    tileGrid.resize(gridWidth);
    for (int x = 0; x < gridWidth; x++) {
        tileGrid[x].resize(gridHeight);
        for (int y = 0; y < gridHeight; y++) {
            tileGrid[x][y] = TILE_GRASS;
        }
    }
    
    // ==================== TRAP AREA BLOOD TILES ====================
    Rectangle trapAreaBounds = { 1800.0f, 900.0f, 300.0f, 300.0f };
    int trapStartX = (int)(trapAreaBounds.x / TILE_SIZE);
    int trapStartY = (int)(trapAreaBounds.y / TILE_SIZE);
    int trapEndX = (int)((trapAreaBounds.x + trapAreaBounds.width) / TILE_SIZE);
    int trapEndY = (int)((trapAreaBounds.y + trapAreaBounds.height) / TILE_SIZE);

    // Clamp to grid bounds
    trapStartX = Max(trapStartX, 0);
    trapStartY = Max(trapStartY, 0);
    trapEndX = Min(trapEndX, gridWidth - 1);
    trapEndY = Min(trapEndY, gridHeight - 1);

    for (int y = trapStartY; y <= trapEndY; y++) {
        for (int x = trapStartX; x <= trapEndX; x++) {
            // Make trap zone blood tiles
            if (rand() % 100 < 70) {
                tileGrid[x][y] = TILE_BLOOD_STAIN;
            } else if (rand() % 100 < 30) {
                tileGrid[x][y] = TILE_WET_BLOOD;
            } else {
                tileGrid[x][y] = TILE_DIRT; // Some dirt mixed in
            }
        }
    }

    
    // Create masks for each zone
    std::vector<std::vector<bool>> houseMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> yardMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> graveyardMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> coalMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> lakeMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> trapMask(gridWidth, std::vector<bool>(gridHeight, false));
    std::vector<std::vector<bool>> mazeMask(gridWidth, std::vector<bool>(gridHeight, false));
    

    // Generate irregular shapes
    GenerateIrregularShape(houseMask, 
        (int)(houseBounds.x / TILE_SIZE), 
        (int)(houseBounds.y / TILE_SIZE),
        (int)(houseBounds.width / TILE_SIZE), 
        (int)(houseBounds.height / TILE_SIZE), 0.9f);
    
    GenerateIrregularShape(yardMask, 
        (int)(yardBounds.x / TILE_SIZE), 
        (int)(yardBounds.y / TILE_SIZE),
        (int)(yardBounds.width / TILE_SIZE), 
        (int)(yardBounds.height / TILE_SIZE), 0.8f);
    
    GenerateIrregularShape(graveyardMask, 
        (int)(graveyardBounds.x / TILE_SIZE), 
        (int)(graveyardBounds.y / TILE_SIZE),
        (int)(graveyardBounds.width / TILE_SIZE), 
        (int)(graveyardBounds.height / TILE_SIZE), 0.7f);
    
    GenerateIrregularShape(coalMask, 
        (int)(coalZone.x / TILE_SIZE), 
        (int)(coalZone.y / TILE_SIZE),
        (int)(coalZone.width / TILE_SIZE), 
        (int)(coalZone.height / TILE_SIZE), 0.6f);
    
    GenerateIrregularShape(lakeMask, 
        (int)(lakeZoneBounds.x / TILE_SIZE), 
        (int)(lakeZoneBounds.y / TILE_SIZE),
        (int)(lakeZoneBounds.width / TILE_SIZE), 
        (int)(lakeZoneBounds.height / TILE_SIZE), 0.65f);
    
    GenerateIrregularShape(mazeMask, 
        (int)(mazeBounds.x / TILE_SIZE), 
        (int)(mazeBounds.y / TILE_SIZE),
        (int)(mazeBounds.width / TILE_SIZE), 
        (int)(mazeBounds.height / TILE_SIZE), 0.75f);
    
    // Apply masks with priority (house > trap > maze > graveyard > coal > lake > yard > forest)
    for (int y = 0; y < gridHeight; y++) {
        for (int x = 0; x < gridWidth; x++) {
            if (houseMask[x][y]) {
                tileGrid[x][y] = TILE_DIRT; // House interior
            }
            else if (trapMask[x][y]) {
                tileGrid[x][y] = TILE_BLOOD_STAIN; // Trap zone
                if (rand() % 100 < 20) tileGrid[x][y] = TILE_WET_BLOOD;
            }
            else if (mazeMask[x][y]) {
                tileGrid[x][y] = TILE_STONE; // Maze
            }
            else if (graveyardMask[x][y]) {
                tileGrid[x][y] = TILE_GRAVEYARD; // Graveyard
                if (rand() % 100 < 15) tileGrid[x][y] = TILE_BLOOD_STAIN;
            }
            else if (coalMask[x][y]) {
                tileGrid[x][y] = TILE_COAL_DUST; // Coal zone
            }
            else if (lakeMask[x][y]) {
                tileGrid[x][y] = TILE_WATER; // Lake
            }
            else if (yardMask[x][y]) {
                tileGrid[x][y] = TILE_GRASS; // Yard (mostly grass)
                if (rand() % 100 < 10) tileGrid[x][y] = TILE_DIRT; // Some dirt paths
            }
            // Forest is already TILE_GRASS by default
        }
    }
    
    // Ensure house area is completely dirt (no gaps)
    int houseStartX = (int)(houseBounds.x / TILE_SIZE);
    int houseStartY = (int)(houseBounds.y / TILE_SIZE);
    int houseEndX = (int)((houseBounds.x + houseBounds.width) / TILE_SIZE);
    int houseEndY = (int)((houseBounds.y + houseBounds.height) / TILE_SIZE);
    
    for (int y = houseStartY; y <= houseEndY; y++) {
        for (int x = houseStartX; x <= houseEndX; x++) {
            if (x >= 0 && x < gridWidth && y >= 0 && y < gridHeight) {
                if (CheckCollisionPointRec(Vector2{(float)(x * TILE_SIZE), (float)(y * TILE_SIZE)}, houseBounds)) {
                    tileGrid[x][y] = TILE_DIRT;
                }
            }
        }
    }
}

void HorrorMap::GenerateHorrorWorld() {
    printf("[WORLD] Generating horror world...\n");
    
    firePosition = {WORLD_W/2.0f, WORLD_H/2.0f};  // Perfect center
houseCenter = firePosition;  // House center = fire center



// Verify placement
printf("[HOUSE] Fire at exact center: (%.0f, %.0f)\n", firePosition.x, firePosition.y);
printf("[HOUSE] Outer bounds: (%.0f, %.0f, %.0f, %.0f)\n", 
       houseBounds.x, houseBounds.y, houseBounds.width, houseBounds.height);
printf("[HOUSE] Inner walkable: (%.0f, %.0f, %.0f, %.0f)\n",
       innerHouseBounds.x, innerHouseBounds.y, innerHouseBounds.width, innerHouseBounds.height);


    trees.clear();
    graves.clear();
    resources.clear();
    coalDeposits.clear();
    bloodTrails.clear();
    breathingWalls.clear();
    impossiblePaths.clear();
    falseLandmarks.clear();
    

    GenerateZones();
    GenerateTiles();
    GenerateZoneObjects();


AddWell(Vector2{graveyardBounds.x + graveyardBounds.width + 250.0f, 
                graveyardBounds.y + 150.0f});
AddWell(Vector2{forestBounds.x + forestBounds.width * 0.8f, 
                forestBounds.y + forestBounds.height * 0.2f});
AddWell(Vector2{coalZone.x - 100.0f, coalZone.y + 50.0f});

    GenerateWells();
    GenerateBloodTrails();
    GenerateBreathingWalls();
    GenerateImpossiblePaths();
    GenerateFalseLandmarks();
    


    printf("[WORLD] Generation complete!\n");
    printf("  - House: %.0fx%.0f at center\n", houseBounds.width, houseBounds.height);
    printf("  - Yard: %.0fx%.0f (mostly empty)\n", yardBounds.width, yardBounds.height);
    printf("  - Graveyard: %.0fx%.0f with %zu graves\n", graveyardBounds.width, graveyardBounds.height, graves.size());
    printf("  - Coal Zone: %.0fx%.0f with %zu deposits\n", coalZone.width, coalZone.height, coalDeposits.size());
    printf("  - Lake: %.0fx%.0f\n", lakeZoneBounds.width, lakeZoneBounds.height);
    printf("  - Maze: %.0fx%.0f\n", mazeBounds.width, mazeBounds.height);
    printf("  - Total trees: %zu\n", trees.size());
    printf("  - Total resources: %zu\n", resources.size());
}
// ============ DEBUG TELEPORTATION SYSTEM ====================

void HorrorMap::Update(float dt, Vector2 playerPos, float playerSanity) {
    timeOfDay += dt;
    if (timeOfDay > 24.0f) timeOfDay = 0.0f;
    isNight = (timeOfDay > 18.0f || timeOfDay < 6.0f);
    
    UpdateBloodTrails(dt);
    UpdateBreathingWalls(dt);
    UpdateSanityEffects(playerSanity);
    void UpdateWell(float dt, Vector2 playerPos, float& playerPanic);

}

void HorrorMap::Draw(Camera2D camera) {
    DrawTiles(camera);
    DrawWalls(camera);
    DrawBloodEffects(camera);
    DrawHorrorOverlays(camera, globalSanityEffect);
}

void HorrorMap::DrawTiles(Camera2D camera) {

    int startX = (int)((camera.target.x - camera.offset.x) / TILE_SIZE) - 2;
    int startY = (int)((camera.target.y - camera.offset.y) / TILE_SIZE) - 2;
    int endX = (int)((camera.target.x - camera.offset.x + SCREEN_W) / TILE_SIZE) + 2;
    int endY = (int)((camera.target.y - camera.offset.y + SCREEN_H) / TILE_SIZE) + 2;
    

    startX = Max(startX, 0);
    startY = Max(startY, 0);
    int gridWidth = (int)tileGrid.size();
    int gridHeight = (gridWidth > 0) ? (int)tileGrid[0].size() : 0;
    endX = Min(endX, gridWidth - 1);
    endY = Min(endY, gridHeight - 1);
    

    for (int y = startY; y <= endY; y++) {
        for (int x = startX; x <= endX; x++) {

            Vector2 pos = {(float)(x * TILE_SIZE), (float)(y * TILE_SIZE)};
            tileSystem.DrawGroundTile(tileGrid[x][y], pos, globalSanityEffect);
        }
    }
}

void HorrorMap::DrawWalls(Camera2D camera) {

    DrawRectangleLinesEx(houseBounds, 8.0f, (Color){120, 90, 60, 255});
    
}

void HorrorMap::DrawBloodEffects(Camera2D camera) {
    for (const auto& trail : bloodTrails) {
        if (trail.freshness > 0.1f) {
            for (size_t i = 0; i < trail.positions.size() - 1; i++) {
                Vector2 start = trail.positions[i];
                Vector2 end = trail.positions[i + 1];
                
                if (Vector2Distance(start, camera.target) < 800.0f) {
                    float alpha = trail.freshness * 0.5f;
                    DrawLineEx(start, end, 3.0f, Fade((Color){150, 0, 0, 150}, alpha));
                }
            }
        }
    }
}

void HorrorMap::DrawHorrorOverlays(Camera2D camera, float sanity) {
    // Draw breathing walls if any
    for (const auto& wall : breathingWalls) {
        if (wall.isActive) {
            float breathOffset = sinf(wall.breathPhase + GetTime() * wall.breathSpeed) * wall.maxShift;
            DrawRectangleRec(wall.bounds, Fade((Color){100, 50, 50, 50}, 
                fabs(sinf(GetTime() * wall.breathSpeed)) * 0.3f));
        }
    }

    
}



void HorrorMap::UpdateBloodTrails(float dt) {
    for (auto& trail : bloodTrails) {
        trail.freshness -= dt * 0.05f;
        if (trail.freshness < 0.0f) trail.freshness = 0.0f;
    }
}

void HorrorMap::UpdateBreathingWalls(float dt) {
    for (auto& wall : breathingWalls) {
        wall.breathPhase += dt * wall.breathSpeed;
    }
}

void HorrorMap::UpdateSanityEffects(float sanity) {
    globalSanityEffect = Clamp((sanity - 50.0f) / 50.0f, 0.0f, 1.0f);
}

void HorrorMap::GenerateBloodTrails() {
    bloodTrails.clear();
    
    for (int i = 0; i < 8; i++) {
        Vector2 startPos = GetRandomPositionInZone(houseBounds);
        AddBloodTrail(startPos, 10 + rand() % 10, (rand() % 100) < 30);
    }
    
    for (int i = 0; i < 5; i++) {
        Vector2 startPos = GetRandomPositionInZone(graveyardBounds);
        AddBloodTrail(startPos, 15 + rand() % 15, false);
    }
}

void HorrorMap::GenerateBreathingWalls() {
    breathingWalls.clear();
    
    for (int i = 0; i < 4; i++) {
        Vector2 pos = GetRandomPositionInZone(houseBounds);
        TriggerWallBreathing(pos);
    }
}

void HorrorMap::GenerateImpossiblePaths() {
    impossiblePaths.clear();
    
    for (int i = 0; i < 6; i++) {
        ImpossiblePath path;
        path.start = GetRandomPositionInZone(mazeBounds);
        path.end = GetRandomPositionInZone(mazeBounds);
        
        path.visualStart = {
            path.start.x + RandRange(-50, 50),
            path.start.y + RandRange(-50, 50)
        };
        path.visualEnd = {
            path.end.x + RandRange(-50, 50),
            path.end.y + RandRange(-50, 50)
        };
        
        path.realityWarp = RandRange(0.3f, 0.8f);
        impossiblePaths.push_back(path);
    }
}

void HorrorMap::GenerateFalseLandmarks() {
    falseLandmarks.clear();
    
    for (int i = 0; i < 12; i++) {
        Vector2 landmark;
        
        if (i < 4) {
            landmark = GetRandomPositionInZone(forestBounds);
        } else if (i < 8) {
            landmark = GetRandomPositionInZone(graveyardBounds);
        } else {
            landmark = GetRandomPositionInZone(mazeBounds);
        }
        
        falseLandmarks.push_back(landmark);
    }
}

void HorrorMap::TriggerWallBreathing(Vector2 nearPos) {
    BreathingWall wall;
    wall.bounds = {nearPos.x - 100, nearPos.y - 100, 200, 200};
    wall.breathPhase = RandRange(0, PI * 2);
    wall.breathSpeed = RandRange(0.5f, 2.0f);
    wall.maxShift = RandRange(5.0f, 15.0f);
    wall.isActive = true;
    breathingWalls.push_back(wall);
}


HorrorZone HorrorMap::GetZoneAt(Vector2 pos) {

    if (CheckCollisionPointRec(pos, houseBounds)) return ZONE_DILAPIDATED_HOUSE;
    if (CheckCollisionPointRec(pos, graveyardBounds)) return ZONE_ACTIVE_GRAVEYARD;
    if (CheckCollisionPointRec(pos, coalZone)) return ZONE_COAL_MINE_SHAFT;
    if (CheckCollisionPointRec(pos, lakeZoneBounds)) return ZONE_DROWNED_LAKE;
    if (CheckCollisionPointRec(pos, mazeBounds)) return ZONE_CIRCULAR_MAZE;
    if (CheckCollisionPointRec(pos, yardBounds)) return ZONE_CLUTTERED_YARD;
    return ZONE_TWISTING_FOREST;
}

ZoneData HorrorMap::GetZoneData(HorrorZone zone) {
    for (const auto& z : zones) {
        if (z.type == zone) {
            return z;
        }
    }
    

    ZoneData defaultZone;
    defaultZone.type = ZONE_TWISTING_FOREST;
    defaultZone.bounds = forestBounds;
    defaultZone.name = "Twisting Forest";
    defaultZone.isSafe = false;
    return defaultZone;
}

bool HorrorMap::IsPositionValid(Vector2 pos) {
    return pos.x >= 0 && pos.x < WORLD_W && pos.y >= 0 && pos.y < WORLD_H;
}

bool HorrorMap::IsPositionWalkable(Vector2 pos) {
    if (!IsPositionValid(pos)) return false;
    
    int gridX = (int)(pos.x / TILE_SIZE);
    int gridY = (int)(pos.y / TILE_SIZE);
    
    if (gridX >= 0 && gridX < (int)tileGrid.size() && 
        gridY >= 0 && gridY < (int)tileGrid[0].size()) {
        HorrorTile tile = tileGrid[gridX][gridY];

        return tile != TILE_WATER;
    }
    
    return false;
}

bool HorrorMap::IsInHouse(Vector2 pos) {
    #if DEBUG_TELEPORTATION
    static int callCount = 0;
    callCount++;
    
    Rectangle inner = GetInnerHouseBounds();
    bool result = CheckCollisionPointRec(pos, inner);
    
    if (callCount % 60 == 0) { 
        printf("[IsInHouse] Call %d: pos(%.1f,%.1f), inner(%.0f,%.0f,%.0f,%.0f), result=%s\n",
               callCount, pos.x, pos.y,
               inner.x, inner.y, inner.width, inner.height,
               result ? "YES" : "NO");
    }
    
    return result;
    #else
    return CheckCollisionPointRec(pos, GetInnerHouseBounds());
    #endif
}
void HorrorMap::AddBloodTrail(Vector2 startPos, float length, bool leadsToResource) {
    BloodTrail trail;
    trail.positions.push_back(startPos);
    trail.freshness = 1.0f;
    trail.leadsSomewhere = leadsToResource;
    
    Vector2 currentPos = startPos;
    for (int i = 0; i < (int)length; i++) {
        float angle = RandRange(0, PI * 2);
        float distance = RandRange(20.0f, 60.0f);
        currentPos.x += cosf(angle) * distance;
        currentPos.y += sinf(angle) * distance;
        trail.positions.push_back(currentPos);
    }
    
    bloodTrails.push_back(trail);
}



void HorrorMap::ShiftPathsBasedOnSanity(float sanity) {
    if (sanity < 50.0f) return;
    
    float shiftAmount = (sanity - 50.0f) / 50.0f * 0.3f;
    
    for (auto& path : impossiblePaths) {
        path.visualStart.x += RandRange(-shiftAmount, shiftAmount) * 10.0f;
        path.visualStart.y += RandRange(-shiftAmount, shiftAmount) * 10.0f;
        path.visualEnd.x += RandRange(-shiftAmount, shiftAmount) * 10.0f;
        path.visualEnd.y += RandRange(-shiftAmount, shiftAmount) * 10.0f;
        path.realityWarp = Clamp(path.realityWarp + shiftAmount * 0.1f, 0.0f, 1.0f);
    }
}

void HorrorMap::UpdateTreeInteractions(Vector2 playerPos, Inventory& inventory, float& panic) {

    for (auto& tree : trees) {
        if (tree.hasWood && !tree.animated && Vector2Distance(playerPos, tree.position) < 50.0f) {
          
            float pulse = 0.5f + sinf(GetTime() * 3.0f) * 0.3f;
            tree.tint = ColorAlpha(GREEN, pulse);
        } else {
            tree.tint = WHITE;
        }
    }
}

void HorrorMap::GenerateWells() {
    wells.clear();
    
    std::vector<Vector2> wellPositions = {

        Vector2{graveyardBounds.x + graveyardBounds.width + 300.0f, 
                graveyardBounds.y + 100.0f},
        

        Vector2{forestBounds.x + forestBounds.width * 0.7f, 
                forestBounds.y + forestBounds.height * 0.3f},

        Vector2{coalZone.x - 150.0f, coalZone.y + coalZone.height/2},
        

        Vector2{forestBounds.x + 100.0f, forestBounds.y + forestBounds.height - 100.0f}
    };
    
    for (const auto& pos : wellPositions) {
        Well well;
        well.position = pos;
        well.radius = 60.0f;
        well.innerRadius = 40.0f;
        well.hasBeenNoticed = false;
        well.playerFearLevel = 0.0f;
        well.lastSoundTime = -10.0f;
        well.mistTimer = RandRange(0.0f, 10.0f);
        well.boundaryColor = (Color){80, 70, 60, 255};
        
        for (int i = 0; i < 8; i++) {
            float angle = (float)i * (360.0f / 8.0f) * DEG2RAD;
            well.boundarySegments[i] = {
                well.position.x + cosf(angle) * well.radius,
                well.position.y + sinf(angle) * well.radius
            };
        }
        
        bool validPosition = true;
        for (const auto& tree : trees) {
            if (Vector2Distance(well.position, tree.position) < 80.0f) {
                validPosition = false;
                break;
            }
        }
        
        if (validPosition && 
            !CheckCollisionPointRec(well.position, yardBounds) &&
            !CheckCollisionPointRec(well.position, houseBounds)) {
            wells.push_back(well);
        }
    }
}
extern Player player;
std::vector<Particle> particles;
void CreateParticle(Vector2 pos, Color color, float size = 2.0f, Vector2 vel = {0, 0}, float life = 1.0f) {
    Particle p;
    p.pos = pos;
    p.vel = vel;
    p.life = life;
    p.size = size;
    p.color = color;
    p.rotation = RandRange(0, 360);
    particles.push_back(p);
}

extern Sound ghostWhisper;

void HorrorMap::UpdateWells(float dt, Vector2 playerPos, float& playerPanic) {
    for (auto& well : wells) {
        float distanceToPlayer = Vector2Distance(playerPos, well.position);
        
        if (!well.hasBeenNoticed && distanceToPlayer < 120.0f) {
            well.hasBeenNoticed = true;
            // Subtle audio cue
            if (IsSoundReady(ghostWhisper) && ghostWhisper.frameCount > 0) {
                SetSoundVolume(ghostWhisper, 0.2f);
                SetSoundPitch(ghostWhisper, 0.7f);
                PlaySound(ghostWhisper);
            }
        }
        

        if (distanceToPlayer < 80.0f && well.hasBeenNoticed) {

            Vector2 toWell = Vector2Normalize(Vector2Subtract(well.position, playerPos));
            float dot = Vector2DotProduct(toWell, Vector2Normalize(player.vel));
            
            if (dot > 0.7f) {
                well.playerFearLevel += dt * 0.05f;
                well.playerFearLevel = Clamp(well.playerFearLevel, 0.0f, 1.0f);
                

                if (GetTime() - well.lastSoundTime > RandRange(20.0f, 60.0f)) {
                    well.lastSoundTime = GetTime();
                    
                    // Use ghost whisper sound for stone drop (subtle)
                    if (IsSoundReady(ghostWhisper) && ghostWhisper.frameCount > 0) {

                        SetSoundVolume(ghostWhisper, 0.1f);
                        SetSoundPitch(ghostWhisper, 0.5f);
                        PlaySound(ghostWhisper);
                    }
                }
            } else {

                well.playerFearLevel -= dt * 0.02f;
                if (well.playerFearLevel < 0.0f) well.playerFearLevel = 0.0f;
            }
            

            playerPanic += well.playerFearLevel * dt * 2.0f;

        }
        
        well.mistTimer += dt;
        if (well.mistTimer > 5.0f) {
            well.mistTimer = 0.0f;

            if (!dayNight.isDaytime && rand() % 100 < 30) {
                for (int i = 0; i < 3; i++) {
                    float angle = RandRange(0, PI * 2);
                    float dist = RandRange(well.innerRadius, well.radius);
                    Vector2 mistPos = {
                        well.position.x + cosf(angle) * dist,
                        well.position.y + sinf(angle) * dist
                    };
                    
                    CreateParticle(mistPos,
                                 (Color){200, 220, 240, 80},
                                 RandRange(2, 4),
                                 Vector2{0, -RandRange(2, 5)},
                                 RandRange(2.0f, 4.0f));
                }
            }
        }
    }
}



Camera2D camera = {0};


bool playerWasHurt = false;
float hurtTimer = 0.0f;


void AddScreenShake(float intensity, float duration);
void UpdateScreenShake(float dt);
void UpdateCameraBoundaries();
void DrawDebugOverlay();


bool isMobile = false;
Rectangle moveJoystickArea = {50, SCREEN_H - 150, 100, 100};
Rectangle torchButtonArea = {SCREEN_W - 150, SCREEN_H - 150, 100, 100};
Vector2 joystickInput = {0, 0};
bool torchButtonPressed = false;

float screenScale = 1.0f;
Vector2 screenOffset = {0, 0};



// --------------------------- GLOBALS ---------------------------
Player player;
Vector2 lastValidPosition = {0.0f, 0.0f};
bool lastValidPositionInitialized = false;

Torch torch;
HorrorMap horrorMap;


// ================ PLAYER ANIMATION SYSTEM ====================
PlayerAnimations playerAnims;
Animator playerAnimator;


bool playerInHouse = true;
HorrorZone currentZone = ZONE_DILAPIDATED_HOUSE;


Inventory inventory;
Campfire campfire;

std::vector<Window> windows;
std::vector<Ghost> ghosts;
const int MAX_GHOSTS = 5;


std::vector<BloodSplatter> bloodSplatters;
std::vector<Particle> breathParticles;


GameState gameState = MENU;
int score = 0;
float gameTime = 0.0f;
float difficultyMultiplier = 1.0f;
float screenShakeTimer = 0.0f;
float screenShakeIntensity = 0.0f;
float glitchTimer = 0.0f;
float ghostProximity = 0.0f;
int comboCount = 0;
float comboTimer = 0.0f;
float riskMultiplier = 1.0f;
float efficiencyTimer = 0.0f;
int windowsClosed = 0;
int ghostsScared = 0;

Upgrades upgrades;
int upgradePoints = 0;

// Textures
Texture2D playerTexture;
Texture2D ghostTexture;
Texture2D mainGhostTexture;
Texture2D groundTexture;
Texture2D treeTexture;
Texture2D treeAnimatedTexture;
Texture2D coalTexture;
Texture2D graveTexture;
Texture2D moneyTexture;
Texture2D houseExteriorTexture;
Texture2D houseInteriorTexture;
Texture2D fireplaceTexture;
Texture2D axeTexture;
Texture2D pickaxeTexture;
Texture2D backpackTexture;
Texture2D topWindowTexture;
Texture2D sideWindowTexture;
Texture2D bottomWindowTexture;


Texture2D pskin2Texture;
Texture2D ghost2Texture;
Texture2D fireupTexture;
Texture2D upgradeMenuBackground;


int currentPlayerSkin = 0;        // 0 = default, 1 = alternative
int currentGhostSkin = 0;         // 0 = default, 1 = alternative
int fireplaceLevel = 1;           // 1 = basic, 2 = upgraded
bool fireplaceUpgradePurchased = false;
bool pskin2Purchased = false;
bool ghost2Purchased = false;

// Add after loading other textures:
Texture2D wellStoneTexture;      // Stone texture for well wall
Texture2D wellRopeTexture;       // Hanging rope texture
Texture2D wellBucketTexture;     // Broken bucket texture

// Add after other texture declarations
Texture2D wallTexture;
Texture2D wallShadowTexture;
Texture2D floorTexture;
Texture2D floorNoiseTexture;

// Sounds - keep existing
Sound fireCrackle;
Sound ghostWhisper;
Sound ghostScream;
Sound windowCreak;
Sound torchClick;
Sound heartbeatSound;
Sound windSound;
Sound thunderSound;
Music ambientMusic;

// Map sounds
Sound stepDirtSound;
Sound stepBloodSound;
Sound stepWaterSound;
Sound wallBreathSound;

// NEW SOUNDS
Sound treeChopSound;
Sound coalMineSound;
Sound moneyCollectSound;
Sound axeSwingSound;
Sound dayAmbientSound;
Sound nightAmbientSound;

// --------------------------- UTILS ---------------------------


struct BloodSplat {
    Vector2 pos;
    float size;
    float alpha;
};

std::vector<BloodSplat> bloodSplats;


void DrawBloodSplatters() {
    for (auto& b : bloodSplats) {
        DrawCircleV(b.pos, b.size, Fade(MAROON, b.alpha));
    }
}



static inline float LerpF(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline unsigned char LerpUC(unsigned char a, unsigned char b, float t)
{
    return (unsigned char)(a + (b - a) * t);
}

Color ColorLerpCustom(Color a, Color b, float t)
{
    Color c;
    c.r = LerpUC(a.r, b.r, t);
    c.g = LerpUC(a.g, b.g, t);
    c.b = LerpUC(a.b, b.b, t);
    c.a = LerpUC(a.a, b.a, t);
    t = Clamp(t, 0.0f, 1.0f);

    return c;
}



// Screen shake function declaration
void AddScreenShake(float intensity, float duration);

// Function prototypes for ghost behaviors (add these with other function declarations):


void UpdateGraveyardWarden(Ghost& ghost, float dt);
void UpdateCoalMiner(Ghost& ghost, float dt);
void UpdateTrapGuard(Ghost& ghost, float dt);

// Campfire function that we replaced
void UpdateCampfire(float dt); // Keep for compatibility if still referenced

// ==================== PATHFINDING GRID ====================
const int GRID_SIZE = 32;
const int GRID_W = 6400 / GRID_SIZE;  // Using new WORLD_W from map.h
const int GRID_H = 6400 / GRID_SIZE;  // Using new WORLD_H from map.h
bool pathGrid[GRID_W][GRID_H];



void BuildPathGrid() {
    // Initialize all as walkable
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            pathGrid[x][y] = true;
        }
    }
    
    // Block trees
    std::vector<Tree>& allTrees = horrorMap.GetTrees();
for (auto& tree : allTrees) {
        if (tree.hasWood) {
            int gx = tree.position.x / GRID_SIZE;
            int gy = tree.position.y / GRID_SIZE;
            if (gx >= 0 && gx < GRID_W && gy >= 0 && gy < GRID_H) {
                pathGrid[gx][gy] = false;
            }
        }
    }
    
    // Block house interior
    Rectangle houseGrid = {
        horrorMap.GetHouseBounds().x / GRID_SIZE,
        horrorMap.GetHouseBounds().y / GRID_SIZE,
        horrorMap.GetHouseBounds().width / GRID_SIZE,
        horrorMap.GetHouseBounds().height / GRID_SIZE
    };
    
    for (int y = houseGrid.y; y < houseGrid.y + houseGrid.height; y++) {
        for (int x = houseGrid.x; x < houseGrid.x + houseGrid.width; x++) {
            if (x >= 0 && x < GRID_W && y >= 0 && y < GRID_H) {
                pathGrid[x][y] = false;
            }
        }
    }
}
// Helper to show window closing feedback
void ShowWindowCloseFeedback(Vector2 windowPos) {
    // Text feedback
    const char* closeText = "Window Secured!";
    int textWidth = MeasureText(closeText, 18);
    Vector2 textPos = {windowPos.x - textWidth/2, windowPos.y - 60};
    
    // Draw text with outline for visibility
    DrawText(closeText, textPos.x + 1, textPos.y + 1, 18, BLACK);
    DrawText(closeText, textPos.x, textPos.y, 18, GREEN);
    
    // Add to score display
    score += 25;
    
    // Create celebration particles
    for (int i = 0; i < 15; i++) {
        float angle = (float)i / 15.0f * PI * 2;
        Vector2 particlePos = {
            windowPos.x + cosf(angle) * 20,
            windowPos.y + sinf(angle) * 20
        };
        Vector2 particleVel = {
            cosf(angle) * RandRange(20, 50),
            sinf(angle) * RandRange(20, 50)
        };
        CreateParticle(particlePos, GREEN, 
                     RandRange(2, 4), 
                     particleVel, 
                     1.0f);
    }
}



// Simple A* node
struct PathNode {
    int x, y;
    float g, h;
    PathNode* parent;
    
    float GetF() const { return g + h; }
};

// Heuristic function
float Heuristic(int x1, int y1, int x2, int y2) {
    return abs(x1 - x2) + abs(y1 - y2);
}

// Find path using A*
std::vector<Vector2> FindPath(Vector2 start, Vector2 target) {
    std::vector<Vector2> path;
    
    // Convert world coordinates to grid
    int startX = start.x / GRID_SIZE;
    int startY = start.y / GRID_SIZE;
    int targetX = target.x / GRID_SIZE;
    int targetY = target.y / GRID_SIZE;
    
    // Validate grid positions
    if (startX < 0 || startX >= GRID_W || startY < 0 || startY >= GRID_H ||
        targetX < 0 || targetX >= GRID_W || targetY < 0 || targetY >= GRID_H) {
        return path;
    }
    
    // If target is blocked, find nearest walkable cell
    if (!pathGrid[targetX][targetY]) {
        // Simple fallback: move toward target ignoring obstacles
        path.push_back(target);
        return path;
    }
    
    // A* algorithm implementation
    std::vector<PathNode*> openList;
    std::vector<PathNode*> closedList;
    bool visited[GRID_W][GRID_H] = {false};
    
    PathNode* startNode = new PathNode{startX, startY, 0, Heuristic(startX, startY, targetX, targetY), nullptr};
    openList.push_back(startNode);
    visited[startX][startY] = true;
    
    const int directions[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    
    while (!openList.empty()) {
        // Find node with lowest F cost
        int currentNodeIndex = 0;
        for (size_t i = 1; i < openList.size(); i++) {
            if (openList[i]->GetF() < openList[currentNodeIndex]->GetF()) {
                currentNodeIndex = i;
            }
        }
        
        PathNode* currentNode = openList[currentNodeIndex];
        
        // Check if reached target
        if (currentNode->x == targetX && currentNode->y == targetY) {
            // Reconstruct path
            while (currentNode != nullptr) {
           path.push_back(Vector2{
    (float)(currentNode->x * GRID_SIZE + GRID_SIZE/2),
    (float)(currentNode->y * GRID_SIZE + GRID_SIZE/2)
});

                currentNode = currentNode->parent;
            }
            std::reverse(path.begin(), path.end());
            break;
        }
        
        // Move current node from open to closed
        openList.erase(openList.begin() + currentNodeIndex);
        closedList.push_back(currentNode);
        
        // Check neighbors
        for (auto& dir : directions) {
            int newX = currentNode->x + dir[0];
            int newY = currentNode->y + dir[1];
            
            // Check bounds and walkability
            if (newX < 0 || newX >= GRID_W || newY < 0 || newY >= GRID_H) continue;
            if (!pathGrid[newX][newY]) continue;
            
            // Check if already visited
            if (visited[newX][newY]) continue;
            
            // Calculate costs
            float newG = currentNode->g + 1.0f;
            float newH = Heuristic(newX, newY, targetX, targetY);
            
            PathNode* neighbor = new PathNode{newX, newY, newG, newH, currentNode};
            openList.push_back(neighbor);
            visited[newX][newY] = true;
        }
    }
    
    // Cleanup memory
    for (auto node : openList) delete node;
    for (auto node : closedList) delete node;
    
    return path;
}

void InitializeDailyChallenge() {
    // Only assign a new challenge if we don't have one or completed the previous one
    if (!challengeActive || currentChallenge.completed) {
        // Create simple challenges array
        DailyChallenge challenges[] = {
            {CHALLENGE_COLLECT_WOOD, "Collect 10 wood pieces", 10, 0, false, 100, dayNight.currentDay},
            {CHALLENGE_COLLECT_COAL, "Mine 5 coal pieces", 5, 0, false, 120, dayNight.currentDay},
            {CHALLENGE_CLOSE_WINDOWS, "Close 3 windows", 3, 0, false, 80, dayNight.currentDay},
            {CHALLENGE_SURVIVE_NIGHT, "Survive one night", 1, 0, false, 150, dayNight.currentDay}
        };
        
        // Select a random challenge
        int randomIndex = rand() % 4; // Only 4 challenges for simplicity
        currentChallenge = challenges[randomIndex];
        challengeActive = true;
        challengeDisplayTimer = 5.0f; // Show for 5 seconds
        
        // Show notification
        showChallengeNotification = true;
        challengeNotificationTimer = 3.0f;
        
        printf("[CHALLENGE] New daily challenge assigned: %s\n", currentChallenge.description.c_str());
    }
}


void TogglePlayerSkin() {
    // Only allow switching if SHADOW FORM is purchased
    if (!pskin2Purchased) {
        printf("[SKIN] SHADOW FORM not purchased yet!\n");
        return;
    }
    
    // Toggle between skins (0 = default, 1 = shadow form)
    currentPlayerSkin = (currentPlayerSkin == 0) ? 1 : 0;
    
    // Visual feedback
    const char* skinName = (currentPlayerSkin == 0) ? "DEFAULT" : "SHADOW FORM";
    printf("[SKIN] Switched to: %s\n", skinName);
    
    // Particle effect
    for (int i = 0; i < 20; i++) {
        Vector2 particlePos = {
            player.pos.x + RandRange(-15, 15),
            player.pos.y + RandRange(-15, 15)
        };
        
        Color particleColor = (currentPlayerSkin == 0) ? 
            (Color){200, 200, 255, 200} :  // Blue particles for default
            (Color){100, 100, 150, 200};   // Dark blue for shadow
        
        CreateParticle(particlePos, 
                     particleColor,
                     RandRange(2, 5),
                     (Vector2){RandRange(-15, 15), RandRange(-20, -5)},
                     1.2f);
    }
    
    // Screen shake for effect
    AddScreenShake(0.2f, 0.1f);
}

// ==================== MAIN HUNTER SYSTEM ====================
void InitializeMainHunter() {
    if (mainHunterInitialized) return;
    
    mainHunter.type = GHOST_HUNTER;
    mainHunter.active = true;
    mainHunter.visible = true;
    mainHunter.health = 100.0f;
    mainHunter.pos = GetRandomWorldPosition();
    mainHunter.speed = ENEMY_SPEED_BASE * 1.2f;
    mainHunter.color = (Color){255, 50, 50, 240};
    mainHunter.radius = 25.0f;
    mainHunter.aggressionLevel = 3;
    mainHunter.isTargetingWindow = false;
    mainHunter.targetWindow = -1;
    mainHunter.windowAttackTimer = 0.0f;
    mainHunter.attackCooldown = 0.0f;
    
    mainHunterInitialized = true;
    
    #ifdef _DEBUG
    printf("[MAIN HUNTER] Initialized at (%.0f, %.0f)\n", mainHunter.pos.x, mainHunter.pos.y);
    #endif
}

void RespawnMainHunter() {
    // Main hunter never dies, just respawns

    mainHunter.health = 100.0f;
    mainHunter.active = true;
    mainHunter.visible = true;
    mainHunter.attackCooldown = 0.0f;
    mainHunter.windowAttackTimer = 0.0f;
    mainHunterWindowAttackTimer = 0.0f;
    mainHunter.isTargetingWindow = false;
    mainHunter.targetWindow = -1;
    mainHunter.isPatrolling = false;
    mainHunter.respawnTimer = 0.0f;
    
    if (dayNight.isDaytime) {
        // Daytime - spawn anywhere in world, far from player
        int attempts = 0;
        do {
            mainHunter.pos = GetRandomWorldPosition();
            attempts++;
        } while (Vector2Distance(mainHunter.pos, player.pos) < 300.0f && attempts < 20);
        
        #ifdef _DEBUG
        printf("[MAIN HUNTER] Respawned during day at (%.0f, %.0f)\n", 
               mainHunter.pos.x, mainHunter.pos.y);
        #endif
    } else {
        // Nighttime - spawn in yard
        Rectangle yardBounds = horrorMap.GetYardBounds();
        mainHunter.pos = GetRandomPositionInZone(yardBounds);
        
        #ifdef _DEBUG
        printf("[MAIN HUNTER] Respawned during night in yard at (%.0f, %.0f)\n", 
               mainHunter.pos.x, mainHunter.pos.y);
        #endif
    }
}

void HandleMainHunterDayNightTransition() {
    static bool wasDaytime = dayNight.isDaytime;
    
    // Check if day/night changed
    if (wasDaytime != dayNight.isDaytime) {
        #ifdef _DEBUG
        printf("[MAIN HUNTER] Day/Night transition: %s -> %s\n",
               wasDaytime ? "DAY" : "NIGHT",
               dayNight.isDaytime ? "DAY" : "NIGHT");
        #endif
        
        if (dayNight.isDaytime) {
            // DAYTIME: Free roam world
            // Reset all nighttime restrictions
            mainHunter.isTargetingWindow = false;
            mainHunter.targetWindow = -1;
            mainHunter.windowAttackTimer = 0.0f;
            mainHunterWindowAttackTimer = 0.0f;
            
            // Keep current position or respawn if needed
            if (!mainHunter.active) {
                RespawnMainHunter();
            }
            
            #ifdef _DEBUG
            printf("[MAIN HUNTER] Switched to DAYTIME behavior\n");
            #endif
        } else {
            // NIGHTTIME: Force teleport to yard
            Rectangle yardBounds = horrorMap.GetYardBounds();
            mainHunter.pos = GetRandomPositionInZone(yardBounds);
            
            // Reset targeting
            mainHunter.isTargetingWindow = false;
            mainHunter.targetWindow = -1;
            mainHunter.windowAttackTimer = 0.0f;
            mainHunterWindowAttackTimer = 0.0f;
            
            #ifdef _DEBUG
            printf("[MAIN HUNTER] Switched to NIGHTTIME behavior, teleported to yard\n");
            #endif
        }
        
        wasDaytime = dayNight.isDaytime;
    }
}

void UpdateMainHunterDaytime(float dt) {
    // ==================== WANDER AND CHASE ====================
    float distanceToPlayer = Vector2Distance(mainHunter.pos, player.pos);
    const float ATTACK_RANGE = 150.0f;
    const float CHASE_RANGE = 300.0f;
    
    // Check if player is in attack range
    if (distanceToPlayer < ATTACK_RANGE && mainHunter.attackCooldown <= 0.0f) {
        // Attack player - 30% health loss
        player.health -= player.health * 0.3f;
        player.health = Max(player.health, 0.0f);
        
        // Visual feedback
        AddScreenShake(0.8f, 0.2f);
        
        // Blood effect
        for (int i = 0; i < 10; i++) {
            CreateParticle(player.pos, RED,
                         RandRange(2, 5),
                         (Vector2){RandRange(-20, 20), RandRange(-20, 20)},
                         0.7f);
        }
        
        mainHunter.attackCooldown = 3.0f; // 3 second cooldown between attacks
        
        #ifdef _DEBUG
        printf("[MAIN HUNTER DAY] Attacked player! Health: %.1f\n", player.health);
        #endif
    }
    
    // Move toward player if in chase range
    if (distanceToPlayer < CHASE_RANGE && distanceToPlayer > 50.0f) {
        // Chase player
        Vector2 toPlayer = Vector2Normalize(Vector2Subtract(player.pos, mainHunter.pos));
        mainHunter.vel = toPlayer;
        mainHunter.speed = ENEMY_SPEED_BASE * 1.2f;
        
        mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
        mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
        
        #ifdef _DEBUG
        static int chaseDebug = 0;
        chaseDebug++;
        if (chaseDebug % 60 == 0) {
            printf("[MAIN HUNTER DAY] Chasing player, distance: %.1f\n", distanceToPlayer);
        }
        #endif
    } else {
        // Random wandering
        mainHunter.decisionTimer += dt;
        if (mainHunter.decisionTimer > 3.0f) {
            mainHunter.decisionTimer = 0.0f;
            float angle = RandRange(0, PI * 2);
            mainHunter.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
            mainHunter.speed = ENEMY_SPEED_BASE * 0.8f;
        }
        
        mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
        mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
    }
    
    // ==================== TRAP AREA ALERT ====================
    if (mainHunterTrapAlertActive && mainHunterTrapAlertTimer > 0.0f) {
        mainHunterTrapAlertTimer -= dt;
        
        // Rush to trap area at 2.5x speed
        Vector2 toTrap = Vector2Normalize(Vector2Subtract(mainHunterTrapAlertTarget, mainHunter.pos));
        mainHunter.vel = toTrap;
        mainHunter.speed = ENEMY_SPEED_BASE * 2.5f;
        
        mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
        mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
        
        // Visual rush effect
        if (rand() % 100 < 40) {
            CreateParticle(mainHunter.pos,
                         (Color){255, 50, 50, 200},
                         RandRange(2, 4),
                         Vector2Scale(Vector2Negate(mainHunter.vel), 20.0f),
                         0.5f);
        }
        
        // If reached trap area, patrol there for alert duration
        float distanceToTrap = Vector2Distance(mainHunter.pos, mainHunterTrapAlertTarget);
        if (distanceToTrap < 50.0f) {
            // Patrol around trap area
            mainHunter.decisionTimer += dt;
            if (mainHunter.decisionTimer > 2.0f) {
                mainHunter.decisionTimer = 0.0f;
                // Move to random point around trap area
                Vector2 patrolPoint = {
                    mainHunterTrapAlertTarget.x + RandRange(-100, 100),
                    mainHunterTrapAlertTarget.y + RandRange(-100, 100)
                };
                mainHunter.vel = Vector2Normalize(Vector2Subtract(patrolPoint, mainHunter.pos));
                mainHunter.speed = ENEMY_SPEED_BASE * 0.5f;
            }
            
            mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
            mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
        }
        
        if (mainHunterTrapAlertTimer <= 0.0f) {
            mainHunterTrapAlertActive = false;
            #ifdef _DEBUG
            printf("[MAIN HUNTER] Trap alert ended\n");
            #endif
        }
    }
    
    // Keep in world bounds (with buffer)
    float minDistanceFromEdge = 100.0f;
    mainHunter.pos.x = Clamp(mainHunter.pos.x, minDistanceFromEdge, WORLD_W - minDistanceFromEdge);
    mainHunter.pos.y = Clamp(mainHunter.pos.y, minDistanceFromEdge, WORLD_H - minDistanceFromEdge);
    
    // Update attack cooldown
    if (mainHunter.attackCooldown > 0.0f) {
        mainHunter.attackCooldown -= dt;
    }
}

void InitializeMainHunterPatrol() {

    // Set up square patrol path CLOSER to house boundaries (but not too close)
    Rectangle houseBounds = horrorMap.GetHouseBounds();
    float padding = 70.0f;
    
    // Define 4 corners AROUND THE HOUSE (closer to boundaries)
    mainHunter.patrolCorners[0] = {
        houseBounds.x - padding, houseBounds.y - padding
    };
    
    mainHunter.patrolCorners[1] = {
        houseBounds.x + houseBounds.width + padding, houseBounds.y - padding
    };
    
    mainHunter.patrolCorners[2] = {
        houseBounds.x + houseBounds.width + padding, houseBounds.y + 
        houseBounds.height + padding
    };
    
    mainHunter.patrolCorners[3] = {
        houseBounds.x - padding,
        houseBounds.y + houseBounds.height + padding
    };

    mainHunter.currentPatrolCorner = 0;
    mainHunter.patrolTimer = 0.0f;
    
    mainHunter.isPatrolling = false; // Start not patrolling
    
    #ifdef _DEBUG
    printf("[MAIN HUNTER] Initialized at (%.0f, %.0f)\n", mainHunter.pos.x, mainHunter.pos.y);
    #endif
}

void PatrolHouseBoundaries(float dt) {
    // Make sure patrol is initialized
    if (mainHunter.patrolCorners[0].x == 0 && mainHunter.patrolCorners[0].y == 0) {
        InitializeMainHunterPatrol();
    }
    
    // Move to current patrol corner
    Vector2 targetCorner = mainHunter.patrolCorners[mainHunter.currentPatrolCorner];
    Vector2 toCorner = Vector2Normalize(Vector2Subtract(targetCorner, mainHunter.pos));
    
    mainHunter.vel = toCorner;
    mainHunter.speed = ENEMY_SPEED_BASE * 0.6f; // Slower speed while patrolling
    
    // Move the hunter
    mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
    mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
    
    // Check if reached current corner (with a bit larger tolerance)
    float distanceToCorner = Vector2Distance(mainHunter.pos, targetCorner);
    if (distanceToCorner < 25.0f) {
        // Move to next corner
        mainHunter.currentPatrolCorner = (mainHunter.currentPatrolCorner + 1) % 4;
        mainHunter.patrolTimer = 0.0f;
        
        #ifdef _DEBUG
        static int patrolDebug = 0;
        patrolDebug++;
        if (patrolDebug % 4 == 0) { // Less frequent logging
            printf("[MAIN HUNTER] Reached corner %d, moving to %d\n", 
                   (mainHunter.currentPatrolCorner + 3) % 4, 
                   mainHunter.currentPatrolCorner);
        }
        #endif
    }
    
    mainHunter.patrolTimer += dt;
    
    // Occasionally check for open windows even while patrolling
    if (mainHunter.patrolTimer > 2.0f) {
        mainHunter.patrolTimer = 0.0f;
        
        // Quick scan for open windows
        for (int i = 0; i < (int)windows.size(); i++) {
            if (windows[i].open && windows[i].openProgress > 0.3f) {
                float distance = Vector2Distance(mainHunter.pos, windows[i].position);
                if (distance < 300.0f) { // Detection range while patrolling
                    mainHunter.isPatrolling = false;
                    mainHunter.isTargetingWindow = true;
                    mainHunter.targetWindow = i;
                    
                    #ifdef _DEBUG
                    printf("[MAIN HUNTER] Detected window %d while patrolling (distance: %.1f)\n", 
                           i, distance);
                    #endif
                    break;
                }
            }
        }
    }
}


void UpdateMainHunterNighttime(float dt) {
    // ==================== SETUP PATROL SYSTEM ====================
    if (!mainHunter.isPatrolling) {
        InitializeMainHunterPatrol();
        mainHunter.isPatrolling = true;
    }
    
    // ==================== ENSURE IN YARD ====================
    Rectangle yardBounds = horrorMap.GetYardBounds();
    
    // Force teleport to yard if somehow outside
    if (!CheckCollisionPointRec(mainHunter.pos, yardBounds)) {
        mainHunter.pos = GetRandomPositionInZone(yardBounds);
        mainHunter.isPatrolling = false; // Reset patrol
        #ifdef _DEBUG
        printf("[MAIN HUNTER NIGHT] Forced back to yard at (%.0f, %.0f)\n", 
               mainHunter.pos.x, mainHunter.pos.y);
        #endif
    }
    
// ==================== FIND NEAREST OPEN WINDOW ====================
int nearestWindowIndex = -1;
float nearestDistance = FLT_MAX;

for (int i = 0; i < (int)windows.size(); i++) {
    if (windows[i].open && windows[i].openProgress > 0.3f) {
        float distance = Vector2Distance(mainHunter.pos, windows[i].position);
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearestWindowIndex = i;
        }
    }
}

// ==================== DECISION: PATROL OR ATTACK ====================
if (nearestWindowIndex >= 0 && nearestDistance < 500.0f) { //DIstance for decision to attck any window
        // Found an open window within range - attack it!
        Window& targetWindow = windows[nearestWindowIndex];
        
        if (!mainHunter.isTargetingWindow || mainHunter.targetWindow != nearestWindowIndex) {
            mainHunter.isTargetingWindow = true;
            mainHunter.targetWindow = nearestWindowIndex;
            mainHunter.isPatrolling = false; // Stop patrolling when attacking
            
            #ifdef _DEBUG
            printf("[MAIN HUNTER NIGHT] Targeting window %d at distance %.1f\n",
                   nearestWindowIndex, nearestDistance);
            #endif
        }
        
        Vector2 toWindow = Vector2Normalize(Vector2Subtract(targetWindow.position, mainHunter.pos));
        mainHunter.vel = toWindow;
        mainHunter.speed = ENEMY_SPEED_BASE * 1.3f;
        
        mainHunter.pos.x += mainHunter.vel.x * mainHunter.speed * dt;
        mainHunter.pos.y += mainHunter.vel.y * mainHunter.speed * dt;
        
        // Attack window if close enough (30 units)
        float distanceToWindow = Vector2Distance(mainHunter.pos, targetWindow.position);
        if (distanceToWindow < 30.0f && targetWindow.open && targetWindow.openProgress > 0.8f) {
            mainHunterWindowAttackTimer += dt;
            
            // Attack particles
            if (rand() % 100 < 40) {
                Vector2 attackPos = {
                    targetWindow.position.x + RandRange(-10, 10),
                    targetWindow.position.y + RandRange(-10, 10)
                };
                CreateParticle(attackPos, RED, 
                             RandRange(2, 5), 
                             Vector2{RandRange(-20, 20), RandRange(-20, 20)}, 
                             0.5f);
            }
            
            // Every 2 seconds at window causes 30% health loss
            if (mainHunterWindowAttackTimer > 2.0f) {
                mainHunterWindowAttackTimer = 0.0f;
                
                // 30% health loss
                player.health -= player.health * 0.3f;
                player.health = Max(player.health, 0.0f);
                
                // Visual feedback
                AddScreenShake(1.0f, 0.3f);
                
                // Blood effect
                for (int i = 0; i < 15; i++) {
                    CreateParticle(player.pos, RED,
                                 RandRange(3, 6),
                                 (Vector2){RandRange(-30, 30), RandRange(-30, 30)},
                                 0.8f);
                }
                
                #ifdef _DEBUG
                printf("[MAIN HUNTER NIGHT] Window attack! Player health: %.1f\n", player.health);
                #endif
            }
        } else {
            mainHunterWindowAttackTimer = 0.0f; // Reset if not at window
        }
    } 
    else {
        // No open windows in range - PATROL in square path
        mainHunter.isTargetingWindow = false;
        mainHunter.targetWindow = -1;
        mainHunterWindowAttackTimer = 0.0f;
        mainHunter.isPatrolling = true;
        
        // PATROL THE HOUSE BOUNDARIES (SQUARE PATH) - This is the key change
        PatrolHouseBoundaries(dt);
    }
    
    // Keep hunter within yard bounds at night
    mainHunter.pos.x = Clamp(mainHunter.pos.x, 
                          yardBounds.x + mainHunter.radius, 
                          yardBounds.x + yardBounds.width - mainHunter.radius);
    mainHunter.pos.y = Clamp(mainHunter.pos.y, 
                          yardBounds.y + mainHunter.radius, 
                          yardBounds.y + yardBounds.height - mainHunter.radius);
    }


void UpdateMainHunter(float dt) {
    // Initialize if not done

        // Reset patrol system if needed
    if (dayNight.isDaytime) {
        mainHunter.isPatrolling = false;
    }

    if (!mainHunterInitialized) {
        InitializeMainHunter();
    }

    
    // Check if main hunter was killed by torch
    if (!mainHunter.active) {
        RespawnMainHunter();
        return;
    }
    
    // Handle day/night transitions
    HandleMainHunterDayNightTransition();
    
    // Update based on time of day
    if (dayNight.isDaytime) {
        UpdateMainHunterDaytime(dt);
    } else {
        UpdateMainHunterNighttime(dt);
    }
    
    // Update animation
    mainHunter.animationTimer += dt;
    if (mainHunter.animationTimer > 0.15f) {
        mainHunter.animationTimer = 0.0f;
        mainHunter.currentFrame = (mainHunter.currentFrame + 1) % 3;
    }
    
    // Check for death condition from health
    if (player.health <= 0.0f) {
        gameState = DEAD;
    }
}

void CheckMainHunterTorchInteraction(float dt) {
    // Check if main hunter is hit by torch
    if (torch.isOn && player.torchCharge > 0 && mainHunter.active) {
        float distanceToPlayer = Vector2Distance(mainHunter.pos, player.pos);
        float torchRadius = 100.0f; // Kill radius
        
        if (distanceToPlayer < torchRadius) {
            // INSTANT KILL - No facing requirement
            mainHunter.active = false;
            mainHunter.visible = false;
            
            // Explosion effect
            for (int i = 0; i < 25; i++) {
                float angle = (float)i / 25.0f * PI * 2;
                Vector2 particlePos = {
                    mainHunter.pos.x + cosf(angle) * 20.0f,
                    mainHunter.pos.y + sinf(angle) * 20.0f
                };
                Vector2 particleVel = {
                    cosf(angle) * 50.0f,
                    sinf(angle) * 50.0f
                };
                CreateParticle(particlePos,
                             (Color){255, 200, 100, 200},
                             RandRange(3, 6),
                             particleVel,
                             1.5f);
            }
            
            // Smoke effect
            for (int i = 0; i < 10; i++) {
                CreateParticle(mainHunter.pos,
                             (Color){100, 100, 100, 200},
                             RandRange(4, 8),
                             (Vector2){RandRange(-20, 20), RandRange(-20, 20)},
                             2.0f);
            }
            
            // Screen shake
            AddScreenShake(0.5f, 0.2f);
            
            // Score
            score += 150; // Higher score for killing main hunter
            ghostsScared++;
            
            // Sound
            PlaySound(ghostScream);
            SetSoundVolume(ghostScream, 0.6f);
            
            #ifdef _DEBUG
            printf("[MAIN HUNTER] Instantly killed by torch! Respawning...\n");
            #endif
            
            // Immediate respawn at night, delayed at day
            if (!dayNight.isDaytime) {
                RespawnMainHunter();
            } else {
                // During day, respawn after 5 seconds
                mainHunter.respawnTimer = 5.0f;
            }
        }
    }
    
    // Handle respawn timer
    if (!mainHunter.active && mainHunter.respawnTimer > 0.0f) {
        mainHunter.respawnTimer -= dt;
        if (mainHunter.respawnTimer <= 0.0f) {
            RespawnMainHunter();
        }
    }
}



void TriggerMainHunterTrapAlert() {
    mainHunterTrapAlertActive = true;
    mainHunterTrapAlertTarget = {
        trapArea.bounds.x + trapArea.bounds.width / 2,
        trapArea.bounds.y + trapArea.bounds.height / 2
    };
    mainHunterTrapAlertTimer = 10.0f; // Alert for 10 seconds
    
    #ifdef _DEBUG
    printf("[MAIN HUNTER] Trap alert triggered! Rushing to trap area\n");
    #endif
}

void DrawMainHunter() {
    if (!mainHunter.active || !mainHunter.visible) return;
    
    // Choose texture
    Texture2D* textureToUse = &mainGhostTexture;
    if (textureToUse->width == 0) textureToUse = &ghostTexture; // Fallback
    
    // Size multiplier
    float sizeMultiplier = 1.5f;
    
    // Apply stealth transparency
    Color drawColor = mainHunter.color;
    drawColor.a = (unsigned char)(255 * mainHunter.transparency);
    
    // Draw ghost
    Rectangle srcRect = {(float)mainHunter.currentFrame * 50, 0, 50, 50};
    Rectangle destRect = {
        mainHunter.pos.x - 20 * sizeMultiplier, 
        mainHunter.pos.y - 20 * sizeMultiplier, 
        40 * sizeMultiplier, 
        40 * sizeMultiplier
    };
    
    DrawTexturePro(*textureToUse, srcRect, destRect, 
                  {20 * sizeMultiplier, 20 * sizeMultiplier}, 
                  0, drawColor);
    
    // Debug visualization
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        // Draw hunter info
        const char* state = dayNight.isDaytime ? "DAY" : "NIGHT";
        const char* activity = mainHunter.isTargetingWindow ? "ATTACKING WINDOW" : 
                               mainHunterTrapAlertActive ? "TRAP ALERT" : 
                               "WANDERING";
        
        DrawText(TextFormat("MAIN HUNTER: %s - %s", state, activity),
                (int)mainHunter.pos.x - 100, (int)mainHunter.pos.y - 60,
                16, RED);
        DrawText(TextFormat("Health: %.0f", mainHunter.health),
                (int)mainHunter.pos.x - 40, (int)mainHunter.pos.y - 40,
                14, GREEN);
        
        // Draw attack range
        if (dayNight.isDaytime) {
            DrawCircleLines((int)mainHunter.pos.x, (int)mainHunter.pos.y, 150, ColorAlpha(RED, 0.3f));
            DrawCircleLines((int)mainHunter.pos.x, (int)mainHunter.pos.y, 300, ColorAlpha(YELLOW, 0.2f));
        }
    }

        // Draw patrol path when patrolling
    if (mainHunter.isPatrolling && mainHunter.active) {
        for (int i = 0; i < 4; i++) {
            Vector2 corner = mainHunter.patrolCorners[i];
            Vector2 nextCorner = mainHunter.patrolCorners[(i + 1) % 4];
            
            DrawLineEx(corner, nextCorner, 2.0f, ColorAlpha(BLUE, 0.3f));
            DrawCircleV(corner, 5.0f, ColorAlpha(BLUE, 0.5f));
        }
        
        // Draw current target corner
        DrawCircleV(mainHunter.patrolCorners[mainHunter.currentPatrolCorner], 
                   8.0f, ColorAlpha(GREEN, 0.7f));
    }

    #endif



}




void UpdateDailyChallenge(float dt) {
    if (!challengeActive || currentChallenge.completed) return;
    
    // Update timers
    if (challengeDisplayTimer > 0.0f) {
        challengeDisplayTimer -= dt;
    }
    
    if (challengeNotificationTimer > 0.0f) {
        challengeNotificationTimer -= dt;
        if (challengeNotificationTimer <= 0.0f) {
            showChallengeNotification = false;
        }
    }
    
    // Update challenge progress based on type
    switch(currentChallenge.type) {
        case CHALLENGE_COLLECT_WOOD:
            currentChallenge.progress = inventory.wood;
            break;
        case CHALLENGE_COLLECT_COAL:
            currentChallenge.progress = inventory.coal;
            break;
        case CHALLENGE_COLLECT_MONEY:
            currentChallenge.progress = inventory.money;
            break;
        case CHALLENGE_CLOSE_WINDOWS:
            // Progress is tracked by windowsClosed variable
            currentChallenge.progress = windowsClosed;
            break;
        case CHALLENGE_SCARE_GHOSTS:
            currentChallenge.progress = ghostsScared;
            break;
        case CHALLENGE_RESCUE_NPCS:
            currentChallenge.progress = trapArea.rescuedNPCCount;
            break;
        case CHALLENGE_FIND_NOTES:
            currentChallenge.progress = totalNotesCollected;
            break;
        case CHALLENGE_REPAIR_WINDOWS:
            // You'll need to track repaired windows - add a variable
            static int repairedWindows = 0;
            currentChallenge.progress = repairedWindows;
            break;
        case CHALLENGE_COLLECT_KEYS:
            currentChallenge.progress = trapKey.collected ? 1 : 0;
            break;
        case CHALLENGE_USE_CHEST:
            // Track wood stored in chests
            static int woodStored = 0;
            currentChallenge.progress = woodStored;
            break;
        // Note: Time-based challenges need separate tracking logic
    }
    
    // Check if challenge is completed
    if (currentChallenge.progress >= currentChallenge.target && !currentChallenge.completed) {
        currentChallenge.completed = true;
        inventory.wood += currentChallenge.reward;
        ShowRewardPopup(TextFormat("+%d WOOD", currentChallenge.reward), GREEN);
        
        // Show completion notification
        showChallengeNotification = true;
        challengeNotificationTimer = 4.0f;
        
        // Create reward particles
        for (int i = 0; i < 20; i++) {
            Vector2 particlePos = {
                player.pos.x + RandRange(-20, 20),
                player.pos.y + RandRange(-20, 20)
            };
            CreateParticle(particlePos, GOLD,
                         RandRange(2, 5),
                         (Vector2){RandRange(-30, 30), RandRange(-30, 30)},
                         1.5f);
        }
        
        #ifdef _DEBUG
        printf("[CHALLENGE] Completed! Reward: %d points\n", currentChallenge.reward);
        #endif
    }
}





void DrawEmojiText(const char* text, int x, int y, int fontSize, Color color) {
    if (emojiFontLoaded) {
        DrawTextEx(emojiFont, text, (Vector2){(float)x, (float)y}, (float)fontSize, 1.0f, color);
    } else {
        // Fallback to ASCII
        DrawText(text, x, y, fontSize, color);
    }
}

void DrawChallengeUI() {
    if (!challengeActive) return;
    
    // ==================== NOTIFICATION POPUP ====================
    if (showChallengeNotification && challengeNotificationTimer > 0.0f) {
        float alpha = Clamp(challengeNotificationTimer / 0.5f, 0.0f, 1.0f);
        
        // Background
        DrawRectangle(0, VIRTUAL_HEIGHT - 140, VIRTUAL_WIDTH, 80, 
                     ColorAlpha((Color){0, 20, 40, 200}, alpha * 0.9f));
        
        // Title with different colors based on completion
        const char* title = currentChallenge.completed ? "CHALLENGE COMPLETED!" : "NEW DAILY CHALLENGE!";
        int titleWidth = MeasureText(title, 26);
        DrawText(title, 
                VIRTUAL_WIDTH/2 - titleWidth/2, 
                VIRTUAL_HEIGHT - 130, 
                26, 
                currentChallenge.completed ? ColorAlpha(GOLD, alpha) : ColorAlpha(SKYBLUE, alpha));
        
        // Description
        int descWidth = MeasureText(currentChallenge.description.c_str(), 22);
        DrawText(currentChallenge.description.c_str(), 
                VIRTUAL_WIDTH/2 - descWidth/2, 
                VIRTUAL_HEIGHT - 100, 
                22, 
                ColorAlpha(WHITE, alpha));
        
        // Reward if completed
        if (currentChallenge.completed) {
            const char* rewardText = TextFormat("REWARD: +%d POINTS", currentChallenge.reward);
            int rewardWidth = MeasureText(rewardText, 20);
            DrawText(rewardText, 
                    VIRTUAL_WIDTH/2 - rewardWidth/2, 
                    VIRTUAL_HEIGHT - 75, 
                    20, 
                    ColorAlpha(GOLD, alpha));
        }
    }
    
    // ==================== ALWAYS VISIBLE CHALLENGE HUD ====================
    if (challengeDisplayTimer > 0 || currentChallenge.completed) {
        float alpha = 1.0f;
        if (challengeDisplayTimer > 0 && challengeDisplayTimer < 1.0f) {
            alpha = challengeDisplayTimer; // Fade out
        }
        
        // Position - top right corner
        int panelX = VIRTUAL_WIDTH - 320;
        int panelY = 40;
        int panelWidth = 300;
        int panelHeight = 90;
        
        // Background with border
        DrawRectangleRounded((Rectangle){(float)panelX, (float)panelY, 
                                       (float)panelWidth, (float)panelHeight}, 
                           0.05f, 6, ColorAlpha((Color){0, 10, 20, 180}, alpha * 0.9f));
        DrawRectangleRoundedLinesEx((Rectangle){(float)panelX, (float)panelY, 
                                              (float)panelWidth, (float)panelHeight},
                                  0.05f, 6, 2.0f, ColorAlpha((Color){50, 150, 200, 255}, alpha));
        
        // Challenge icon
        DrawText("⚡", panelX + 10, panelY + 10, 30, ColorAlpha(YELLOW, alpha));
        
        if (!currentChallenge.completed) {
            // Active challenge
            DrawText("Daily Challenge:", panelX + 50, panelY + 10, 18, ColorAlpha(WHITE, alpha));
            
            // Truncate description if too long
            std::string displayDesc = currentChallenge.description;
            if (displayDesc.length() > 30) {
                displayDesc = displayDesc.substr(0, 27) + "...";
            }
            DrawText(displayDesc.c_str(), panelX + 50, panelY + 35, 16, ColorAlpha(LIGHTGRAY, alpha));
            
            // Progress bar
            float progressPercent = (float)currentChallenge.progress / (float)currentChallenge.target;
            progressPercent = Clamp(progressPercent, 0.0f, 1.0f);
            
            int barX = panelX + 50;
            int barY = panelY + 60;
            int barWidth = 200;
            int barHeight = 8;
            
            // Background
            DrawRectangle(barX, barY, barWidth, barHeight, ColorAlpha(DARKGRAY, alpha * 0.5f));
            
            // Fill with gradient based on progress
            if (progressPercent > 0) {
                for (int i = 0; i < barWidth * progressPercent; i++) {
                    float segmentProgress = (float)i / (barWidth * progressPercent);
                    Color segmentColor = ColorLerp(RED, GREEN, segmentProgress);
                    DrawRectangle(barX + i, barY, 1, barHeight, ColorAlpha(segmentColor, alpha));
                }
            }
            
            // Progress text
            DrawText(TextFormat("%d/%d", currentChallenge.progress, currentChallenge.target),
                    panelX + panelWidth - 60, barY - 2, 16, ColorAlpha(WHITE, alpha));
            
            // Day indicator
            DrawText(TextFormat("Day %d", dayNight.currentDay),
                    panelX + 10, panelY + panelHeight - 20, 14, ColorAlpha(LIGHTGRAY, alpha * 0.8f));
            
        } else {
            // Completed challenge
            DrawText("Challenge Completed!", panelX + 50, panelY + 15, 20, ColorAlpha(GOLD, alpha));
            
            float pulse = 0.6f + sinf(GetTime() * 3.0f) * 0.4f;
            DrawText(TextFormat("+%d points earned", currentChallenge.reward),
                    panelX + 50, panelY + 45, 18, ColorAlpha(GOLD, alpha * pulse));
            
            // Celebration particles occasionally
            static float particleTimer = 0.0f;
            particleTimer += GetFrameTime();
            if (particleTimer > 0.3f) {
                particleTimer = 0.0f;
                Vector2 particlePos = {
                    (float)(panelX + panelWidth - 20),
                    (float)(panelY + 20)
                };
                CreateParticle(particlePos, GOLD,
                             RandRange(1, 3),
                             (Vector2){RandRange(-10, 10), RandRange(-20, -5)},
                             0.8f);
            }
        }
    }
}


void UpdateFireSystem(float dt) {
    // ==================== DAY/NIGHT FIRE BEHAVIOR ====================
    if (dayNight.isDaytime) {
        // LOCKED: DAYTIME - Fire is always lit and full
        campfire.isLit = true;
        campfire.fuel = 100.0f;
        campfire.animationTimer += dt * 0.8f;
        
        // Daytime animation (calm)
        if (campfire.animationTimer > 0.2f) {
            campfire.animationTimer = 0.0f;
            campfire.currentFrame = (campfire.currentFrame + 1) % 2;
        }
    } 
    else {

        // LOCKED: NIGHTTIME - Survival mode
        campfire.isLit = true;
        
        // ==================== AUTOMATIC FUEL DRAIN ====================

        campfire.fuel -= 3.0f * dt;
        campfire.fuel = Clamp(campfire.fuel, 0.0f, 100.0f);
        
        // ==================== PLAYER REFUELING ====================
        bool canRefuel = playerInHouse && 
                        Vector2Distance(player.pos, campfire.position) < 80.0f;
        
        bool isRefueling = false;
        
        // PC Input
        if (canRefuel && IsKeyPressed(KEY_E)) {
            isRefueling = true;
        }
        
        // Mobile Input
        if (isMobile && canRefuel && torchButtonPressed) {
            isRefueling = true;
        }
        
        // ==================== APPLY REFUELING ====================
        if (isRefueling) {
            // LOCKED: +30% fuel
            campfire.fuel += 30.0f;
            campfire.fuel = Clamp(campfire.fuel, 0.0f, 100.0f);
            
            // Visual feedback
            for (int i = 0; i < 5; i++) {
                Vector2 particlePos = {
                    campfire.position.x + RandRange(-10, 10),
                    campfire.position.y + RandRange(-10, 10)
                };
                Vector2 particleVel = {RandRange(-5, 5), -RandRange(20, 40)};
                
                Color particleColor = (i % 2 == 0) ? 
                    (Color){139, 69, 19, 200} : // Wood color
                    (Color){50, 50, 50, 180};   // Coal color
                
                CreateParticle(particlePos, particleColor, 
                             RandRange(2, 4), particleVel, 1.0f);
            }
            
            // Small screen shake for feedback
            AddScreenShake(0.3f, 0.05f);
            
            // Play fire sound
            if (!IsSoundPlaying(fireCrackle)) {
                SetSoundVolume(fireCrackle, 0.4f);
                SetSoundPitch(fireCrackle, 1.2f);
                PlaySound(fireCrackle);
            }
        }
        
        // ==================== GAME OVER CHECK ====================
        // LOCKED: If fire reaches zero → GAME OVER
        if (campfire.fuel <= 0.0f) {
            gameState = DEAD;
            return;
        }
        
        // ==================== FIRE ANIMATION (NIGHT) ====================
        float animationSpeed = 0.2f + (campfire.fuel / 100.0f) * 0.5f;
        campfire.animationTimer += dt * animationSpeed;
        
        if (campfire.animationTimer > 0.15f) {
            campfire.animationTimer = 0.0f;
            campfire.currentFrame = (campfire.currentFrame + 1) % 3;
        }
        
        // ==================== FIRE SOUND ====================
        float fireVolume = Clamp(campfire.fuel / 100.0f, 0.1f, 1.0f);
        SetSoundVolume(fireCrackle, fireVolume * 0.3f);
        
        if (!IsSoundPlaying(fireCrackle)) {
            PlaySound(fireCrackle);
            
        }
    }
    
    // ==================== FIRE PARTICLES ====================
    if (campfire.isLit && campfire.fuel > 0) {
        // Smoke particles
        if (rand() % 100 < 10 * dt) {
            Vector2 smokePos = {
                campfire.position.x + RandRange(-10, 10),
                campfire.position.y + RandRange(-5, 5)
            };
            Vector2 smokeVel = {RandRange(-2, 2), -RandRange(15, 30)};
            
            Color smokeColor = campfire.fuel > 50 ? 
                (Color){80, 80, 80, 120} : 
                (Color){60, 50, 40, 150};
                
            CreateParticle(smokePos, smokeColor, RandRange(3, 6), smokeVel, 2.0f);
        }
    }
}
// ==================== SIMPLIFIED PANIC SYSTEM ====================
void UpdatePanicSystem(float dt) {
    // Panic only increases when fire is low at night
    if (!dayNight.isDaytime && campfire.fuel < 30.0f) {
        player.panic += (50.0f - campfire.fuel) * 0.5f * dt;
        player.panic = Clamp(player.panic, 0.0f, 100.0f);
    } else {
        // Recover panic
        player.panic -= 20.0f * dt;
        player.panic = Clamp(player.panic, 0.0f, 100.0f);
    }
    
    // Panic effects
    if (player.panic > 50.0f) {
        player.speedMultiplier = 0.8f;
        
        // Heartbeat sound
        if (!IsSoundPlaying(heartbeatSound)) {
            SetSoundPitch(heartbeatSound, 0.8f + (player.panic / 100.0f) * 0.4f);
            PlaySound(heartbeatSound);
        }
    } else {
        player.speedMultiplier = upgrades.fasterMovement.purchased ? 1.3f : 1.0f;
    }
}


// ==================== SIMPLIFIED DRAW CAMPFIRE ====================
void DrawCampfire(){
    // ==================== FLAME VISUAL SETUP ====================
    float flameScale = 0.5f + (campfire.fuel / 100.0f) * 0.8f;
    float visualYOffset = 12.0f * flameScale;

    // This is the TRUE visual center of the fire
    Vector2 fireCenter = {
        campfire.position.x ,
        campfire.position.y - visualYOffset
    };

    // ==================== FLAMES ====================
if (campfire.isLit){ 
    
    // ==================== FIRE GLOW FROM FIREPLACE OPENING ====================
    Vector2 fireOpening = {
        campfire.position.x,
        campfire.position.y + 20.0f  // Fire comes from bottom of fireplace
    };
    
    float glowIntensity = (campfire.fuel / 100.0f) * 0.8f;
    float pulse = 0.6f + sinf(GetTime() * 3.0f) * 0.2f;
    
    // Inner glow (from fireplace opening)
    DrawCircleV(
        fireOpening,
        30.0f * flameScale,
        Fade(YELLOW, glowIntensity * pulse * 0.8f)
    );
    
    // Outer glow (illuminates room)
    DrawCircleGradient(
        fireOpening.x,
        fireOpening.y,
        120.0f * flameScale,
        Fade(ORANGE, glowIntensity * pulse * 0.3f),
        BLANK
    );
    
    // ==================== CHIMNEY SMOKE ====================
    Vector2 chimneyTop = {
        campfire.position.x,
        campfire.position.y - 100.0f
    };
    
    // Occasional smoke particles
    if (rand() % 100 < 5 * GetFrameTime() * 60.0f) {
        Vector2 smokeStart = {
            campfire.position.x + RandRange(-10, 10),
            campfire.position.y - 60.0f
        };
        Vector2 smokeVel = {RandRange(-2, 2), -RandRange(10, 20)};
        
        CreateParticle(smokeStart, 
                      (Color){80, 80, 80, 150}, 
                      RandRange(4, 8), 
                      smokeVel, 
                      3.0f);
    }
    
    // Draw chimney pipe (simple line)
    DrawLineEx(fireOpening, chimneyTop, 8.0f, (Color){60, 50, 40, 200});
    
    // ==================== FIRE ANIMATION INSIDE FIREPLACE ====================
    // ==================== FIRE ANIMATION INSIDE FIREPLACE ====================
int totalFrames = 6;            // total frames in your new sprite sheet
float animationSpeed = 10.0f;   // frames per second for smooth animation

// Update current frame based on time
campfire.currentFrame = (int)(GetTime() * animationSpeed) % totalFrames;

Rectangle flameSrc = {
    campfire.currentFrame * 128.0f,  // x position of current frame
    0.0f,                           // y = 0 for single row
    64.0f,                          // frame width
    64.0f                           // frame height
};

// Destination rectangle (unchanged)
Rectangle flameDest = {
    fireOpening.x,
    fireOpening.y,
    64.0f * flameScale * 0.8f,
    64.0f * flameScale * 0.8f
};

Vector2 origin = {
    flameDest.width * 0.5f,
    flameDest.height * 0.5f
};

// In DrawCampfire() function, update the texture selection:
Texture2D* fireTexToUse = (fireplaceLevel == 2 && fireplaceUpgradePurchased) ? &fireupTexture : &fireplaceTexture;

// Then use it:
DrawTexturePro(
    *fireTexToUse,  // your 6-frame 384x64 texture
    flameSrc,
    flameDest,
    origin,
    0.0f,
    WHITE
);



    // ==================== FIRE UI ====================
    Vector2 barPos = {
        fireCenter.x - 40,
        fireCenter.y - 70
    };

    // Background
    DrawRectangle(barPos.x, barPos.y, 80, 10, (Color){0, 0, 0, 180});
    DrawRectangleLines(barPos.x, barPos.y, 80, 10, DARKGRAY);

    // Fuel fill
    float fillWidth = (campfire.fuel / 100.0f) * 78.0f;

    Color fuelColor;
    if (campfire.fuel > 70) fuelColor = GREEN;
    else if (campfire.fuel > 40) fuelColor = YELLOW;
    else if (campfire.fuel > 20) fuelColor = ORANGE;
    else fuelColor = RED;

    if (campfire.fuel < 30 && !dayNight.isDaytime)
    {
        float pulse = 0.5f + sinf(GetTime() * 5.0f) * 0.3f;
        fuelColor = ColorAlpha(fuelColor, pulse);
    }

    DrawRectangle(barPos.x + 1, barPos.y + 1, fillWidth, 8, fuelColor);

    // ==================== STATUS TEXT ====================
    const char* statusText = dayNight.isDaytime ? "DAY" : "NIGHT";
    Color statusColor = dayNight.isDaytime ? BLUE : RED;

    DrawText(
        statusText,
        fireCenter.x - MeasureText(statusText, 16) / 2,
        barPos.y - 15,
        16,
        statusColor
    );

    // ==================== INTERACTION HINT ====================
    float distanceToFire = Vector2Distance(player.pos, fireCenter);
    if (distanceToFire < 100.0f && playerInHouse && !dayNight.isDaytime)
    {
        const char* hintText = "HOLD E to refuel fire";
        int textWidth = MeasureText(hintText, 16);

        DrawText(
            hintText,
            fireCenter.x - textWidth / 2,
            barPos.y - 35,
            16,
            (Color){200, 200, 200, 200}
        );
    }
}
}


void CreateBloodSplatter(Vector2 position){
    BloodSplatter splatter;
    splatter.position = position;
    splatter.size = RandRange(10, 30);
    splatter.rotation = RandRange(0, 360);
    splatter.color = (Color){
    static_cast<unsigned char>(150 + rand() % 50),
    static_cast<unsigned char>(0),
    static_cast<unsigned char>(0),
    static_cast<unsigned char>(200)
};
splatter.fade = 1.0f;
    bloodSplatters.push_back(splatter);
}



float GetDistanceToLine(Vector2 point, Vector2 lineStart, Vector2 lineEnd) {
    float A = point.x - lineStart.x;
    float B = point.y - lineStart.y;
    float C = lineEnd.x - lineStart.x;
    float D = lineEnd.y - lineStart.y;

    float dot = A * C + B * D;
    float len_sq = C * C + D * D;
    float param = -1;
    
    if (len_sq != 0) param = dot / len_sq;

    float xx, yy;

    if (param < 0) {
        xx = lineStart.x;
        yy = lineStart.y;
    } else if (param > 1) {
        xx = lineEnd.x;
        yy = lineEnd.y;
    } else {
        xx = lineStart.x + param * C;
        yy = lineStart.y + param * D;
    }

    float dx = point.x - xx;
    float dy = point.y - yy;
    return sqrtf(dx * dx + dy * dy);
}

void UpdateParticles(float dt) {
    // Limit total particles to prevent memory issues
    if (particles.size() > MAX_PARTICLES) {
        particles.erase(particles.begin(), particles.begin() + (particles.size() - MAX_PARTICLES) / 2);
    }
    
    // Update with culling to prevent memory leaks
    Vector2 cameraMin = {camera.target.x - SCREEN_W, camera.target.y - SCREEN_H};
    Vector2 cameraMax = {camera.target.x + SCREEN_W, camera.target.y + SCREEN_H};
    
    // Update regular particles with bounds checking
    for (auto it = particles.begin(); it != particles.end();) {
        it->pos.x += it->vel.x * dt;
        it->pos.y += it->vel.y * dt;
        it->vel.y += 50.0f * dt; // Gravity
        it->life -= dt;
        
        // Cull particles outside view or dead
        bool inView = (it->pos.x > cameraMin.x && it->pos.x < cameraMax.x &&
                      it->pos.y > cameraMin.y && it->pos.y < cameraMax.y);
        
        if (it->life <= 0 || !inView) {
            it = particles.erase(it);
        } else {
            ++it;
        }
    }
    
    // Simple blood splatter fade
    for (auto it = bloodSplatters.begin(); it != bloodSplatters.end();) {
        it->fade -= dt * 0.2f;
        if (it->fade <= 0) {
            it = bloodSplatters.erase(it);
        } else {
            ++it;
        }
    }
    
    // Limit breath particles
    if (breathParticles.size() > 50) {
        breathParticles.erase(breathParticles.begin(), breathParticles.begin() + 25);
    }
}





// ==================== GHOST BEHAVIOR FUNCTIONS ====================



void UpdateGraveyardWarden(Ghost& ghost, float dt) {
    std::vector<Grave>& graves = horrorMap.GetGraves();
    
    // LOCKED: Stay ONLY in graveyard with bounds check
    if (!CheckCollisionPointRec(ghost.pos, horrorMap.GetGraveyardBounds())) {
        // Return to graveyard immediately
        Vector2 toCenter = Vector2Normalize(Vector2Subtract(
            Vector2{horrorMap.GetGraveyardBounds().x + horrorMap.GetGraveyardBounds().width/2,
                   horrorMap.GetGraveyardBounds().y + horrorMap.GetGraveyardBounds().height/2},
            ghost.pos));
        ghost.pos = Vector2Add(ghost.pos, Vector2Scale(toCenter, ghost.speed * dt * 2.0f));
        return;
    }
    
    // Apply difficulty scaling
    float difficultySpeed = ghost.speed * difficultyMultiplier;
    
    // Patrol behavior - move between graves with random decisions
    ghost.decisionTimer += dt;
    if (ghost.isWandering && (ghost.decisionTimer > 4.0f || Vector2Length(ghost.vel) < 0.1f)) {
        ghost.decisionTimer = 0.0f;
        
        if (!graves.empty() && RandRange(0.0f, 1.0f) < 0.7f) {
            // Target a random grave
            int graveIdx = rand() % (int)graves.size();
            ghost.vel = Vector2Normalize(Vector2Subtract(graves[graveIdx].position, ghost.pos));
        } else {
            // Random wandering
            float angle = RandRange(0, PI * 2);
            ghost.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
        }
    }
    
    // Move with velocity
    ghost.pos = Vector2Add(ghost.pos, Vector2Scale(ghost.vel, difficultySpeed * 0.5f * dt));
    
    // LOCKED: Never leave graveyard
    Rectangle graveyard = horrorMap.GetGraveyardBounds();
    ghost.pos.x = Clamp(ghost.pos.x, graveyard.x + ghost.radius, graveyard.x + graveyard.width - ghost.radius);
    ghost.pos.y = Clamp(ghost.pos.y, graveyard.y + ghost.radius, graveyard.y + graveyard.height - ghost.radius);
    
    // GRAVE HAUNTING BEHAVIOR
    for (auto& grave : graves) {
        if (grave.haunted) {
            float distToGrave = Vector2Distance(ghost.pos, grave.position);
            if (distToGrave < 100.0f) {
                // Slow down near haunted grave
                ghost.speed *= 0.7f;
                
                // Occasionally spawn particles
                static float graveParticleTimer = 0.0f;
                graveParticleTimer += dt;
                if (graveParticleTimer > 0.5f) {
                    graveParticleTimer = 0.0f;
                    CreateParticle(grave.position, 
                                  (Color){150, 100, 200, 150}, 
                                  RandRange(2, 4), 
                                  Vector2{RandRange(-10, 10), RandRange(-10, 10)}, 
                                  1.0f);
                }
            }
        }
    }
}







// ==================== FIXED UPDATE TRAP GUARD ====================

void UpdateTrapGuard(Ghost& ghost, float dt) {
    if (!ghost.active) {
        #ifdef _DEBUG
        printf("[MAINHUNTER] Ghost not active, activating\n");
        #endif
        ghost.active = true;
        ghost.visible = true;
    }
    // Update attack cooldown
    if (ghost.attackCooldown > 0.0f) {
        ghost.attackCooldown -= dt;
    }

    if (ghost.currentPatrolPoint < 0 || ghost.currentPatrolPoint >= 4) {
        ghost.currentPatrolPoint = 0;
    }

    
    // Simple patrol within trap area

// REPLACE that SINGLE LINE with:
#ifdef _DEBUG
if (ghost.currentPatrolPoint < 0 || ghost.currentPatrolPoint >= 4) {
    printf("[GHOST ERROR] Invalid patrol point index: %d, resetting to 0\n", ghost.currentPatrolPoint);
    ghost.currentPatrolPoint = 0;
}
#endif
Vector2 targetPoint = ghost.patrolPoints[ghost.currentPatrolPoint];


    Vector2 toPoint = Vector2Subtract(targetPoint, ghost.pos);
    float distanceToPoint = Vector2Length(toPoint);
    
    if (distanceToPoint < 20.0f) {
        // Reached point, move to next
        ghost.currentPatrolPoint = (ghost.currentPatrolPoint + 1) % 4;
    }
    
    // Move toward patrol point
    if (Vector2Length(toPoint) > 0.1f) {
        Vector2 dir = Vector2Normalize(toPoint);
        ghost.pos.x += dir.x * ghost.speed * dt;
        ghost.pos.y += dir.y * ghost.speed * dt;
    }
    
    // ==================== PLAYER ATTACK LOGIC ====================
    // Check if player is in trap area without key
    if (CheckCollisionPointRec(player.pos, trapArea.bounds) && !trapArea.unlocked) {
        float distanceToPlayer = Vector2Distance(player.pos, ghost.pos);
        
        // Attack player if close enough and cooldown is ready
        if (distanceToPlayer < 50.0f && ghost.attackCooldown <= 0.0f) {
           // Deal 10 damage to health (was only affecting panic/torch)
player.health = Max(player.health - 10.0f, 0.0f);
player.panic = Min(player.panic + 5.0f, 100.0f);
player.torchCharge = Max(player.torchCharge - 5.0f, 0.0f);

            // Check if player died
            if (player.health <= 0.0f) {
             gameState = DEAD;
             #ifdef _DEBUG
             printf("[TRAPGUARD] Player killed! Health: %.1f\n", player.health);
             #endif
             return;
             }

            // Visual feedback
            AddScreenShake(0.5f, 0.1f);
            
            // Damage particles
            for (int i = 0; i < 8; i++) {
                Vector2 particlePos = {
                    player.pos.x + RandRange(-10, 10),
                    player.pos.y + RandRange(-10, 10)
                };
                CreateParticle(particlePos, RED, 
                             RandRange(2, 5), 
                             (Vector2){RandRange(-20, 20), RandRange(-20, 20)}, 
                             0.7f);
            }
            
            // Set attack cooldown
            ghost.attackCooldown = 1.5f; // 1.5 seconds between attacks
            
            // Play sound
            PlaySound(ghostScream);
            SetSoundVolume(ghostScream, 0.4f);
            
            printf("[TRAPGUARD] Attacked player! Panic: %.1f, Torch: %.1f\n", 
                   player.panic, player.torchCharge);
        }
        
        // If player is in trap area but not close enough, move toward player
        else if (distanceToPlayer > 50.0f && distanceToPlayer < 200.0f) {
            Vector2 toPlayer = Vector2Normalize(Vector2Subtract(player.pos, ghost.pos));
            ghost.pos.x += toPlayer.x * ghost.speed * 1.2f * dt;
            ghost.pos.y += toPlayer.y * ghost.speed * 1.2f * dt;
        }
    }
    
    // ==================== MAIN HUNTER ALERT ====================
    // If player rescued NPC or tried to enter without key, alert Main Hunter
    static bool mainHunterAlerted = false;
    if ((popupTimer > 0.0f && (popupMessage.find("RESCUED") != std::string::npos || 
                               popupMessage.find("LOCKED") != std::string::npos)) && 
        !mainHunterAlerted) {
        
        // Find Main Hunter
        for (auto& otherGhost : ghosts) {
            if (otherGhost.type == GHOST_YARD && otherGhost.active) {
                // Make Main Hunter come to trap area
                Vector2 trapCenter = {
    trapArea.bounds.x + trapArea.bounds.width / 2,
    trapArea.bounds.y + trapArea.bounds.height / 2
};
float distanceToTrap = Vector2Distance(otherGhost.pos, trapCenter);

                
                if (distanceToTrap > 100.0f) {
                    // Move Main Hunter toward trap area
                    Vector2 trapCenter = {
                        trapArea.bounds.x + trapArea.bounds.width / 2,
                        trapArea.bounds.y + trapArea.bounds.height / 2
                    };
                    Vector2 toTrap = Vector2Normalize(Vector2Subtract(trapCenter, otherGhost.pos));
                    
                    otherGhost.pos.x += toTrap.x * otherGhost.speed * 2.0f * dt;
                    otherGhost.pos.y += toTrap.y * otherGhost.speed * 2.0f * dt;
                    otherGhost.isReturningToPatrol = true;
                    
                    printf("[TRAPGUARD] Alerted Main Hunter to come to trap area\n");
                }
                
                mainHunterAlerted = true;
                break;
            }
        }
    }
    
    // Reset alert after some time
    static float alertResetTimer = 0.0f;
    if (mainHunterAlerted) {
        alertResetTimer += dt;
        if (alertResetTimer > 10.0f) {
            mainHunterAlerted = false;
            alertResetTimer = 0.0f;
        }
    }
    
    // Update animation
    ghost.animationTimer += dt;
    if (ghost.animationTimer > 0.2f) {
        ghost.animationTimer = 0.0f;
        ghost.currentFrame = (ghost.currentFrame + 1) % 3;
    }
}


















void SpawnNewGhost(HorrorZone zone, int nightNumber = 1) {
    // Limit total ghosts (excluding main hunter)
    if (ghosts.size() >= MAX_GHOSTS) return;
    
    // ==================== PROGRESSIVE SPAWNING ====================
    GhostType ghostType = GHOST_BASIC; // Default
    
    // Night progression logic
    if (nightNumber >= 7 && rand() % 100 < 15) {
        // Night 7+: Boss chance
        ghostType = GHOST_BOSS;
    } else if (nightNumber >= 5) {
        // Night 5+: Special ghosts
        int roll = rand() % 100;
        if (roll < 30) ghostType = GHOST_SHADOW;
        else if (roll < 50) ghostType = GHOST_WRAITH;
        else if (roll < 60) ghostType = GHOST_ENVIRONMENTAL;
    } else if (nightNumber >= 3) {
        // Night 3+: Zone-specific ghosts
        if (zone == ZONE_ACTIVE_GRAVEYARD && rand() % 100 < 40) {
            ghostType = GHOST_GRAVEYARD;
        } else if (zone == ZONE_TRAP_FIELD && rand() % 100 < 40) {
            ghostType = GHOST_TRAP;
        }
    }
    
    // ==================== CREATE GHOST ====================
    Ghost newGhost;
    newGhost.type = ghostType;
    newGhost.active = true;
    newGhost.visible = true;
    
    // Position based on zone and type
    if (ghostType == GHOST_GRAVEYARD) {
        newGhost.pos = GetRandomPositionInZone(horrorMap.GetGraveyardBounds());
        newGhost.zoneRestricted = true;
        newGhost.zoneBounds = horrorMap.GetGraveyardBounds();
        newGhost.color = (Color){150, 100, 200, 220};
        newGhost.speed = ENEMY_SPEED_BASE * 0.8f;
        
        // Set patrol points in graveyard
        for (int i = 0; i < 4; i++) {
            newGhost.patrolPoints[i] = GetRandomPositionInZone(horrorMap.GetGraveyardBounds());
        }
        
    } else if (ghostType == GHOST_TRAP) {
        Rectangle trapRect = trapArea.bounds;
        trapRect.x -= 50; trapRect.y -= 50;
        trapRect.width += 100; trapRect.height += 100;
        newGhost.pos = GetRandomPositionInZone(trapRect);
        newGhost.zoneRestricted = true;
        newGhost.zoneBounds = trapRect;
        newGhost.color = (Color){200, 100, 100, 220};
        newGhost.speed = ENEMY_SPEED_BASE * 0.9f;
        
    } else if (ghostType == GHOST_BOSS) {
        newGhost.pos = GetRandomWorldPosition();
        newGhost.zoneRestricted = false;
        newGhost.color = (Color){255, 30, 30, 250};
        newGhost.speed = ENEMY_SPEED_BASE * 0.7f;
        newGhost.health = 5.0f;
        newGhost.radius = 40.0f;
        newGhost.isBoss = true;
        newGhost.requiredNight = nightNumber;
        newGhost.hasSpecialAbility = true;
        
    } else if (ghostType == GHOST_SHADOW) {
        newGhost.pos = GetRandomWorldPosition();
        newGhost.zoneRestricted = false;
        newGhost.color = (Color){80, 80, 80, 150};
        newGhost.speed = ENEMY_SPEED_BASE * 0.9f;
        newGhost.isStealth = true;
        newGhost.stealthLevel = 0.3f;
        
    } else if (ghostType == GHOST_WRAITH) {
        newGhost.pos = GetRandomWorldPosition();
        newGhost.zoneRestricted = false;
        newGhost.color = (Color){100, 100, 200, 180};
        newGhost.speed = ENEMY_SPEED_BASE * 1.5f;
        newGhost.canPassWalls = true;
        
    } else if (ghostType == GHOST_ENVIRONMENTAL) {
        newGhost.pos = GetRandomWorldPosition();
        newGhost.zoneRestricted = false;
        newGhost.color = (Color){100, 200, 100, 220};
        newGhost.speed = ENEMY_SPEED_BASE * 0.6f;
        newGhost.isEnvironmental = true;
        
        // Link to nearest well if available
        const auto& wells = horrorMap.GetWells();
        if (!wells.empty()) {
            int wellIndex = rand() % wells.size();
            newGhost.linkedObjectPos = wells[wellIndex].position;
            newGhost.linkedObjectType = 0;
        }
        
    } else {
        // Basic ghost
        newGhost.pos = GetRandomWorldPosition();
        newGhost.zoneRestricted = false;
        newGhost.color = (Color){150, 150, 150, 200};
        newGhost.speed = ENEMY_SPEED_BASE * 1.0f;
    }
    
    // Ensure not too close to player
    int attempts = 0;
    while (Vector2Distance(newGhost.pos, player.pos) < 200.0f && attempts < 10) {
        newGhost.pos = GetRandomWorldPosition();
        attempts++;
    }
    
    // Ensure not too close to world edges
    float minEdgeDist = 150.0f;
    newGhost.pos.x = Clamp(newGhost.pos.x, minEdgeDist, WORLD_W - minEdgeDist);
    newGhost.pos.y = Clamp(newGhost.pos.y, minEdgeDist, WORLD_H - minEdgeDist);
    
    // Initial velocity
    float angle = RandRange(0, PI * 2);
    newGhost.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
    
    ghosts.push_back(newGhost);
    
    #ifdef _DEBUG
    const char* typeNames[] = {"YARD", "GRAVEYARD", "TRAP", "BASIC", "HUNTER", "SHADOW", "WRAITH", "ENVIRONMENTAL", "BOSS"};
    printf("[GHOST SPAWN] Type: %s, Night: %d, Zone: %d\n", 
           typeNames[ghostType], nightNumber, zone);
    #endif
}




// --------------------------- INIT ---------------------------
void LoadResources() {

    target = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);




    // Load player and ghost textures
    playerTexture = LoadTexture("assets/PLAYER.png");
    ghostTexture = LoadTexture("assets/ghost.png");


emojiFont = LoadFontEx("emoji.ttf", 36, 0, 0);
if (emojiFont.texture.id != 0) {
    emojiFontLoaded = true;
    printf("[FONT] Emoji font loaded successfully\n");
} else {
    printf("[FONT] Warning: emoji.ttf not found, using fallback\n");
    // Create fallback font
    emojiFont = GetFontDefault();
}



    // Add in LoadResources() function
pskin2Texture = LoadTexture("assets/PSKIN2.png");
ghost2Texture = LoadTexture("assets/ghost2.png");
fireupTexture = LoadTexture("assets/fireup.png");  // 384x64 sprite sheet (same as fireplaceTexture)

// Fallback if textures don't exist
if (pskin2Texture.width == 0) {
    // Create simple alternative player skin (darker version)
    Image pskin2Img = GenImageColor(750, 50, (Color){150, 150, 150, 255});
    pskin2Texture = LoadTextureFromImage(pskin2Img);
    UnloadImage(pskin2Img);
}

if (ghost2Texture.width == 0) {
    // Create simple alternative ghost (red tinted)
    Image ghost2Img = GenImageColor(150, 50, (Color){200, 100, 100, 255});
    ghost2Texture = LoadTextureFromImage(ghost2Img);
    UnloadImage(ghost2Img);
}

if (fireupTexture.width == 0) {
    // Create upgraded fireplace texture
    Image fireupImg = GenImageColor(384, 64, (Color){180, 100, 50, 255});
    // Add some visual difference
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 384; x++) {
            if ((x/64 + y/8) % 2 == 0) {
                ImageDrawPixel(&fireupImg, x, y, (Color){220, 140, 80, 255});
            }
        }
    }
    fireupTexture = LoadTextureFromImage(fireupImg);
    UnloadImage(fireupImg);
}

    // Add with other texture loading:
wellStoneTexture = LoadTexture("assets/well_stone.png");
wellRopeTexture = LoadTexture("assets/well_rope.png");
wellBucketTexture = LoadTexture("assets/well_bucket.png");

// Debug check
if (wellStoneTexture.width == 0) {
    printf("[ERROR] well_stone.png not found!\n");
    // Optional: Create a simple colored texture as fallback
    Image stoneImg = GenImageColor(64, 64, (Color){60, 50, 40, 255});
    wellStoneTexture = LoadTextureFromImage(stoneImg);
    UnloadImage(stoneImg);
} else {
    printf("[OK] Loaded well_stone.png: %dx%d\n", 
           wellStoneTexture.width, wellStoneTexture.height);
}
    mainGhostTexture = LoadTexture("assets/main_ghost.png"); // Make sure this file exists

    if (mainGhostTexture.id == 0) {
        mainGhostTexture = ghostTexture;
        printf("[WARNING] main_ghost.png not found, using default ghost texture\n");
    }

    //ICONS
Texture2D iconHealth = LoadTexture("assets/icon_health.png");        // Blood vial icon
Texture2D iconTorch = LoadTexture("assets/icon_torch.png");          // Flame icon
Texture2D iconFire = LoadTexture("assets/icon_fireplace.png");       // Campfire icon
Texture2D iconUpgrade = LoadTexture("assets/icon_upgrade.png");      // Gear/skull icon
Texture2D iconWood = LoadTexture("assets/icon_wood.png");            // Wood pile icon
Texture2D iconCoal = LoadTexture("assets/icon_coal.png");            // Coal lump icon
Texture2D iconCoin = LoadTexture("assets/icon_coin.png");            // Blood coin icon

// Set texture filtering
SetTextureFilter(iconHealth, TEXTURE_FILTER_TRILINEAR);
SetTextureFilter(iconTorch, TEXTURE_FILTER_TRILINEAR);
SetTextureFilter(iconFire, TEXTURE_FILTER_TRILINEAR);
SetTextureFilter(iconUpgrade, TEXTURE_FILTER_TRILINEAR);

        // ==================== LOAD FURNITURE TEXTURE ====================
    furnitureTexture = LoadTexture("assets/furniture.png");  // Your 384x64 sprite sheet
    
    #ifdef _DEBUG
    if (furnitureTexture.width == 384 && furnitureTexture.height == 64) {
        printf("[FURNITURE] Loaded sprite sheet: %dx%d (6 frames)\n", 
               furnitureTexture.width, furnitureTexture.height);
    } else if (furnitureTexture.width > 0) {
        printf("[FURNITURE WARNING] Texture size: %dx%d (expected 384x64)\n",
               furnitureTexture.width, furnitureTexture.height);
    } else {
        printf("[FURNITURE ERROR] Failed to load furniture.png - using fallback\n");
    }
    #endif
    
    // Fallback if texture missing
    if (furnitureTexture.width == 0) {
        // Create simple fallback atlas
        Image furnImg = GenImageColor(384, 64, (Color){120, 100, 80, 255});
        
        // Bed (frame 0)
        for (int y = 12; y < 52; y++) {
            for (int x = 5; x < 55; x++) {
                if (y < 22 || y > 42) {
                    ImageDrawPixel(&furnImg, x, y, (Color){100, 80, 60, 255});
                }
            }
        }
        
        // Table (frame 1)
        for (int y = 17; y < 47; y++) {
            for (int x = 69; x < 119; x++) {
                if (y < 22) {
                    ImageDrawPixel(&furnImg, x, y, (Color){110, 90, 70, 255});
                } else if (y < 42 && (x < 74 || x > 114)) {
                    ImageDrawPixel(&furnImg, x, y, (Color){90, 70, 50, 255});
                }
            }
        }
        
        // Chair (frame 2)
        for (int y = 12; y < 52; y++) {
            for (int x = 140; x < 176; x++) {
                if ((y < 22) || (y >= 22 && y < 52 && (x == 140 || x == 175))) {
                    ImageDrawPixel(&furnImg, x, y, (Color){100, 80, 60, 255});
                }
            }
        }
        
        // Cabinet (frame 3)
        for (int y = 7; y < 57; y++) {
            for (int x = 196; x < 252; x++) {
                if ((x < 201 || x > 247) || (y < 12 || y > 52)) {
                    ImageDrawPixel(&furnImg, x, y, (Color){130, 110, 90, 255});
                }
            }
        }
        
        // Bookshelf (frame 4)
        for (int y = 2; y < 62; y++) {
            for (int x = 260; x < 316; x++) {
                if ((x < 265 || x > 311) || (y % 15 < 3)) {
                    ImageDrawPixel(&furnImg, x, y, (Color){140, 120, 100, 255});
                }
            }
        }
        
        // Chest (frame 5)
        for (int y = 17; y < 47; y++) {
            for (int x = 324; x < 380; x++) {
                if ((x < 329 || x > 375) || (y < 20 || y > 44)) {
                    ImageDrawPixel(&furnImg, x, y, (Color){150, 130, 110, 255});
                }
            }
        }
        
        furnitureTexture = LoadTextureFromImage(furnImg);
        UnloadImage(furnImg);
        
        #ifdef _DEBUG
        printf("[FURNITURE] Created fallback texture\n");
        #endif
    }
    
    // Set texture filtering for better quality
    SetTextureFilter(furnitureTexture, TEXTURE_FILTER_TRILINEAR);

    // Add after loading other textures
wallTexture = LoadTexture("assets/wall.png"); // 64x64 wood panel texture
wallShadowTexture = LoadTexture("assets/wall_shadow.png"); // 64x64 gradient shadow
floorTexture = LoadTexture("assets/floor_texture.png"); // 256x256 wood floor
floorNoiseTexture = LoadTexture("assets/floor_noise.png"); // 256x256 noise overlay

// If texture files don't exist, create fallback
if (wallTexture.width == 0) {
    // Create simple fallback texture programmatically
    Image wallImg = GenImageColor(64, 64, (Color){60, 50, 40, 255});
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            if ((x/8 + y/8) % 2 == 0) {
                Color c = GetImageColor(wallImg, x, y);
                c.r = Clamp(c.r + 10, 0, 255);
                c.g = Clamp(c.g + 5, 0, 255);
                c.b = Clamp(c.b + 5, 0, 255);
                ImageDrawPixel(&wallImg, x, y, c);
            }
        }
    }
    wallTexture = LoadTextureFromImage(wallImg);
    UnloadImage(wallImg);
    
    // Create shadow texture
    Image shadowImg = GenImageColor(64, 64, BLANK);
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            int alpha = (int)((64 - y) * 2.5f); // Darker at bottom
            alpha = Clamp(alpha, 0, 100);
            ImageDrawPixel(&shadowImg, x, y, (Color){0, 0, 0, (unsigned char)alpha});
        }
    }
    wallShadowTexture = LoadTextureFromImage(shadowImg);
    UnloadImage(shadowImg);
    
    // Create floor texture
    Image floorImg = GenImageColor(256, 256, (Color){70, 60, 50, 255});
    for (int y = 0; y < 256; y++) {
        for (int x = 0; x < 256; x++) {
            // Wood grain pattern
            int grain = (x + y * 3) % 50;
            if (grain < 30) {
                Color c = GetImageColor(floorImg, x, y);
                c.r = Clamp(c.r + 15, 0, 255);
                c.g = Clamp(c.g + 10, 0, 255);
                c.b = Clamp(c.b + 5, 0, 255);
                ImageDrawPixel(&floorImg, x, y, c);
            }
        }
    }
    floorTexture = LoadTextureFromImage(floorImg);
    UnloadImage(floorImg);
    
    // Create noise texture
    Image noiseImg = GenImageColor(256, 256, BLANK);
    for (int y = 0; y < 256; y++) {
        for (int x = 0; x < 256; x++) {
            int noise = rand() % 20;
            ImageDrawPixel(&noiseImg, x, y, (Color){noise, noise, noise, 50});
        }
    }
    floorNoiseTexture = LoadTextureFromImage(noiseImg);
    UnloadImage(noiseImg);
}


    // Load object textures
    treeTexture = LoadTexture("assets/wood.png");
    treeAnimatedTexture = LoadTexture("assets/tree_animated4.png");
    coalTexture = LoadTexture("assets/coal_pile.png");
    graveTexture = LoadTexture("assets/grave.png");
    moneyTexture = LoadTexture("assets/money_coin.png");
    houseExteriorTexture = LoadTexture("assets/house_exterior.png");
    houseInteriorTexture = LoadTexture("assets/house_interior.png");
    fireplaceTexture = LoadTexture("assets/fireplace.png");
if (fireplaceTexture.width == 0) {
    // Create fallback fireplace texture
    Image fpImg = GenImageColor(128, 160, (Color){80, 60, 40, 255});
    
    // Draw brick pattern
    for (int y = 0; y < 160; y++) {
        for (int x = 0; x < 128; x++) {
            if ((x/16 + y/16) % 2 == 0) {
                Color c = (Color){100, 80, 60, 255};
                ImageDrawPixel(&fpImg, x, y, c);
            }
        }
    }
    
    // Draw fire opening (black rectangle in middle)
    for (int y = 80; y < 140; y++) {
        for (int x = 40; x < 88; x++) {
            ImageDrawPixel(&fpImg, x, y, BLACK);
        }
    }
    
    fireplaceTexture = LoadTextureFromImage(fpImg);
    UnloadImage(fpImg);
}
    axeTexture = LoadTexture("assets/axe.png");
    pickaxeTexture = LoadTexture("assets/pickaxe.png");
    backpackTexture = LoadTexture("assets/backpack.png");
    
    // Window textures
    topWindowTexture = LoadTexture("assets/topw.png");
    sideWindowTexture = LoadTexture("assets/rlwin.png");
    bottomWindowTexture = LoadTexture("assets/downw.png");


    // FIX: Only load tile textures through TileSystem
    tileSystem.LoadTextures();  // This loads ALL your tile textures
    
    // Initialize audio device
    InitAudioDevice();

    // ==================== CORE GAMEPLAY SOUNDS ====================
    fireCrackle = LoadSound("sounds/fire_crackle.mp3");
    ghostWhisper = LoadSound("sounds/ghost_whisper.mp3");
    ghostScream = LoadSound("sounds/ghost_whisper.mp3");

#ifdef _DEBUG
if (!IsSoundReady(ghostScream)) {
    printf("[SOUND WARNING] ghost_scream.mp3 not found\n");
}
#endif


    windowCreak = LoadSound("sounds/window_creak.mp3");
    torchClick = LoadSound("sounds/torch_click.mp3");
    heartbeatSound = LoadSound("sounds/heartbeat_sound.mp3");
    windSound = LoadSound("sounds/wind_sound.mp3");
    thunderSound = LoadSound("sounds/thunder_sound.mp3");

    // ==================== MAP/ENVIRONMENT SOUNDS ====================
    stepDirtSound = LoadSound("sounds/step_dirt_sound.mp3");
    stepBloodSound = LoadSound("sounds/step_blood_sound.mp3");
    stepWaterSound = LoadSound("sounds/step_water_sound.mp3");
    wallBreathSound = LoadSound("sounds/wall_breath_sound.mp3");

    // ==================== FOREST/RESOURCE SOUNDS ====================
    treeChopSound = LoadSound("sounds/hit.mp3");
    coalMineSound = LoadSound("sounds/sounds/coalMineSound.mp3");
    moneyCollectSound = LoadSound("sounds/moneyCollectSound.mp3");
    axeSwingSound = LoadSound("sounds/axeSwingSound.mp3");
    
    // ==================== AMBIENT MUSIC ====================
    dayAmbientSound = LoadSound("sounds/dayAmbientSound.mp3");
    nightAmbientSound = LoadSound("sounds/nightAmbientSound.mp3");
    ambientMusic = LoadMusicStream("sounds/fire_crackle.mp3");
    
    gameStartSound = LoadSound("sounds/game_start.mp3");
SetSoundVolume(gameStartSound, 0.6f); // Adjust volume as needed


    // Set initial volumes for balance
    SetSoundVolume(fireCrackle, 0.3f);
    SetSoundVolume(ghostWhisper, 0.4f);
    SetSoundVolume(ghostScream, 0.6f);
    SetSoundVolume(windowCreak, 0.4f);
    SetSoundVolume(torchClick, 0.5f);
    SetSoundVolume(heartbeatSound, 0.5f);
    SetSoundVolume(windSound, 0.3f);
    SetSoundVolume(thunderSound, 0.4f);
    
    SetSoundVolume(stepDirtSound, 0.4f);
    SetSoundVolume(stepBloodSound, 0.4f);
    SetSoundVolume(stepWaterSound, 0.4f);
    SetSoundVolume(wallBreathSound, 0.3f);
    
    SetSoundVolume(treeChopSound, 0.5f);
    SetSoundVolume(coalMineSound, 0.6f);
    SetSoundVolume(moneyCollectSound, 0.5f);
    SetSoundVolume(axeSwingSound, 0.5f);
    
    SetSoundVolume(dayAmbientSound, 0.2f);
    SetSoundVolume(nightAmbientSound, 0.3f);
    SetMusicVolume(ambientMusic, 0.2f);
    
    // Start ambient music
    PlayMusicStream(ambientMusic);


    
    
    // Rest of sound loading stays the same...
}


void DrawPauseOverlay() {
    if (gameState != PAUSED) return;
    
    // Use VIRTUAL_WIDTH and VIRTUAL_HEIGHT for consistent positioning
    int screenWidth = VIRTUAL_WIDTH;
    int screenHeight = VIRTUAL_HEIGHT;
    int centerX = screenWidth / 2;
    int centerY = screenHeight / 2;
    
    // ==================== DARKENED BACKGROUND ====================
    DrawRectangle(0, 0, screenWidth, screenHeight, ColorAlpha((Color){0, 0, 0, 180}, 0.85f));
    
    // ==================== MAIN CONTAINER ====================
    int containerWidth = 800;  // Slightly wider for better spacing
    int containerHeight = 550; // Slightly taller for better spacing
    int containerX = centerX - containerWidth / 2;
    int containerY = centerY - containerHeight / 2;
    
    // Container background with border
    DrawRectangle(containerX, containerY, containerWidth, containerHeight, 
                 ColorAlpha((Color){20, 15, 25, 230}, 0.95f));
    DrawRectangleLinesEx((Rectangle){(float)containerX, (float)containerY, 
                                    (float)containerWidth, (float)containerHeight}, 
                        3, ColorAlpha((Color){100, 60, 60, 200}, 0.8f));
    
    // ==================== TITLE ====================
    float flash = 0.5f + sinf(pauseFlashTimer * 6.0f) * 0.5f;
    const char* pausedText = "GAME PAUSED";
    int titleSize = 52;
    int titleWidth = MeasureText(pausedText, titleSize);
    
    // Title with glow effect
    for (int i = 3; i > 0; i--) {
        DrawText(pausedText, 
                containerX + (containerWidth - titleWidth) / 2 + i, 
                containerY + 30 + i, 
                titleSize, 
                ColorAlpha((Color){30, 0, 0, 100}, 0.5f - i * 0.15f));
    }
    
    DrawText(pausedText, 
            containerX + (containerWidth - titleWidth) / 2, 
            containerY + 30, 
            titleSize, 
            ColorAlpha((Color){255, 100, 100, 255}, flash));
    
    // ==================== STATS SECTION - TWO CLEAN COLUMNS ====================
    int statsY = containerY + 100;
    int columnWidth = 350;
    int leftColumnX = containerX + 40;
    int rightColumnX = containerX + containerWidth - columnWidth - 40;

    DrawText("PLAYER STATS", leftColumnX, statsY, 26, ColorAlpha(WHITE, 0.95f));
    DrawRectangleLines(leftColumnX, statsY + 30, columnWidth, 1, ColorAlpha((Color){100, 60, 60, 150}, 0.7f));

    DrawText(TextFormat("Health: %.0f/100", player.health), leftColumnX, statsY + 50, 22, 
            player.health > 70 ? GREEN : player.health > 40 ? YELLOW : ORANGE);
    DrawText(TextFormat("Panic: %.0f/100", player.panic), leftColumnX, statsY + 85, 22, 
            player.panic < 30 ? GREEN : player.panic < 70 ? YELLOW : RED);
    DrawText(TextFormat("Torch: %.0f%%", player.torchCharge), leftColumnX, statsY + 120, 22, 
            player.torchCharge > 70 ? GREEN : player.torchCharge > 30 ? YELLOW : RED);

    DrawText("RESOURCES", rightColumnX, statsY, 26, ColorAlpha(WHITE, 0.95f));
    DrawRectangleLines(rightColumnX, statsY + 30, columnWidth, 1, ColorAlpha((Color){100, 60, 60, 150}, 0.7f));
    
    DrawText(TextFormat("Wood: %d", inventory.wood), rightColumnX, statsY + 50, 22, 
            ColorAlpha((Color){220, 180, 100, 255}, 0.95f));
    DrawText(TextFormat("Coal: %d", inventory.coal), rightColumnX, statsY + 85, 22, 
            ColorAlpha((Color){100, 100, 100, 255}, 0.95f));
    DrawText(TextFormat("Money: %d", inventory.money), rightColumnX, statsY + 120, 22, 
            ColorAlpha(GOLD, 0.95f));
    
    // ==================== GAME STATS - SECOND ROW ====================
    int gameStatsY = statsY + 170;
    
    // Left Column - GAME PROGRESS
    DrawText("GAME PROGRESS", leftColumnX, gameStatsY, 26, ColorAlpha(WHITE, 0.95f));
    DrawRectangleLines(leftColumnX, gameStatsY + 30, columnWidth, 1, ColorAlpha((Color){100, 60, 60, 150}, 0.7f));
    
    DrawText(TextFormat("Day: %d", dayNight.currentDay), leftColumnX, gameStatsY + 50, 22, 
            ColorAlpha(SKYBLUE, 0.95f));
    DrawText(TextFormat("Score: %d", score), leftColumnX, gameStatsY + 85, 22, 
            ColorAlpha(GOLD, 0.95f));
    DrawText(TextFormat("Time: %.1f seconds", gameTime), leftColumnX, gameStatsY + 120, 22, 
            ColorAlpha(LIGHTGRAY, 0.95f));
    
    // Right Column - COMBAT STATS
    DrawText("COMBAT", rightColumnX, gameStatsY, 26, ColorAlpha(WHITE, 0.95f));
    DrawRectangleLines(rightColumnX, gameStatsY + 30, columnWidth, 1, ColorAlpha((Color){100, 60, 60, 150}, 0.7f));
    
    DrawText(TextFormat("Windows: %d", windowsClosed), rightColumnX, gameStatsY + 50, 22, 
            ColorAlpha(BLUE, 0.95f));
    DrawText(TextFormat("Ghosts: %d", ghostsScared), rightColumnX, gameStatsY + 85, 22, 
            ColorAlpha(PURPLE, 0.95f));
    DrawText(TextFormat("Notes: %d/%d", totalNotesCollected, totalNotesAvailable), 
            rightColumnX, gameStatsY + 120, 22, 
            ColorAlpha(GREEN, 0.95f));
    
   
    // ==================== CLEAN BUTTON LAYOUT ====================
    int controlsY = containerY + containerHeight - 100;
    int buttonWidth = 180;
    int buttonHeight = 42;
    int buttonSpacing = 15;
    
    // Calculate button positions for a clean grid
    int totalButtonWidth = (buttonWidth * 2) + buttonSpacing;
    int buttonStartX = containerX + (containerWidth - totalButtonWidth) / 2;
    
    // Row 1: Resume and Upgrades buttons
    int buttonRow1Y = controlsY;
    
    // Resume Button
    Rectangle resumeBtn = {(float)buttonStartX, (float)buttonRow1Y, (float)buttonWidth, (float)buttonHeight};
    DrawRectangleRounded(resumeBtn, 0.1f, 6, ColorAlpha((Color){40, 40, 60, 220}, 0.9f));
    DrawRectangleRoundedLinesEx(resumeBtn, 0.1f, 6, 2.0f, ColorAlpha((Color){100, 100, 150, 200}, 0.8f));
    
    DrawText("RESUME", 
            (int)(resumeBtn.x + buttonWidth/2 - MeasureText("RESUME", 18)/2), 
            (int)resumeBtn.y + 12, 
            18, WHITE);
    DrawText("P / ESC", 
            (int)(resumeBtn.x + buttonWidth/2 - MeasureText("P / ESC", 12)/2), 
            (int)resumeBtn.y + 35, 
            12, ColorAlpha(LIGHTGRAY, 0.8f));
    
    // Upgrades Button
    Rectangle upgradesBtn = {(float)(buttonStartX + buttonWidth + buttonSpacing), (float)buttonRow1Y, (float)buttonWidth, (float)buttonHeight};
    DrawRectangleRounded(upgradesBtn, 0.1f, 6, ColorAlpha((Color){60, 40, 20, 220}, 0.9f));
    DrawRectangleRoundedLinesEx(upgradesBtn, 0.1f, 6, 2.0f, ColorAlpha((Color){160, 120, 80, 200}, 0.8f));
    
    DrawText("UPGRADES", 
            (int)(upgradesBtn.x + buttonWidth/2 - MeasureText("UPGRADES", 18)/2), 
            (int)upgradesBtn.y + 12, 
            18, WHITE);
    DrawText("U KEY", 
            (int)(upgradesBtn.x + buttonWidth/2 - MeasureText("U KEY", 12)/2), 
            (int)upgradesBtn.y + 35, 
            12, ColorAlpha(LIGHTGRAY, 0.8f));
    
    // Row 2: Challenge and Restart buttons
    int buttonRow2Y = buttonRow1Y + buttonHeight + buttonSpacing;
    
    // Challenge Button (only if challenge active)
    if (challengeActive) {
        Rectangle challengeBtn = {(float)buttonStartX, (float)buttonRow2Y, (float)buttonWidth, (float)buttonHeight};
        DrawRectangleRounded(challengeBtn, 0.1f, 6, ColorAlpha((Color){40, 20, 40, 220}, 0.9f));
        DrawRectangleRoundedLinesEx(challengeBtn, 0.1f, 6, 2.0f, ColorAlpha((Color){150, 80, 150, 200}, 0.8f));
        
        DrawText("CHALLENGE", 
                (int)(challengeBtn.x + buttonWidth/2 - MeasureText("CHALLENGE", 18)/2), 
                (int)challengeBtn.y + 12, 
                18, WHITE);
        DrawText("C KEY", 
                (int)(challengeBtn.x + buttonWidth/2 - MeasureText("C KEY", 12)/2), 
                (int)challengeBtn.y + 35, 
                12, ColorAlpha(LIGHTGRAY, 0.8f));
    }
    
    // Restart Button
    int restartX = challengeActive ? (buttonStartX + buttonWidth + buttonSpacing) : buttonStartX + (buttonWidth + buttonSpacing)/2;
    Rectangle restartBtn = {(float)restartX, (float)buttonRow2Y, (float)buttonWidth, (float)buttonHeight};
    DrawRectangleRounded(restartBtn, 0.1f, 6, ColorAlpha((Color){20, 40, 20, 220}, 0.9f));
    DrawRectangleRoundedLinesEx(restartBtn, 0.1f, 6, 2.0f, ColorAlpha((Color){80, 160, 80, 200}, 0.8f));
    
    DrawText("RESTART", 
            (int)(restartBtn.x + buttonWidth/2 - MeasureText("RESTART", 18)/2), 
            (int)restartBtn.y + 12, 
            18, WHITE);
    DrawText("R KEY", 
            (int)(restartBtn.x + buttonWidth/2 - MeasureText("R KEY", 12)/2), 
            (int)restartBtn.y + 35, 
            12, ColorAlpha(LIGHTGRAY, 0.8f));
    
    // ==================== TIME INDICATOR ====================
    const char* timeText = dayNight.isDaytime ? "DAYTIME" : "NIGHTTIME";
    Color timeColor = dayNight.isDaytime ? SKYBLUE : DARKBLUE;
    
    DrawText(timeText, 
            containerX + containerWidth - MeasureText(timeText, 18) - 20, 
            containerY + 20, 
            18, ColorAlpha(timeColor, flash));
}

// Draw collected notes counter
void DrawNoteCounter() {
    int collected = totalNotesCollected;
    
    if (totalNotesAvailable > 0) {
        // Draw counter in top-right with narrative context
        int counterX = 20;
        int counterY = 40;
        
        // Background with progress indication
        float progress = (float)collected / (float)totalNotesAvailable;
        Color bgColor = ColorLerp((Color){40, 20, 20, 120}, 
                                 (Color){20, 40, 20, 120}, progress);
        
        DrawRectangle(counterX - 5, counterY - 5, 110, 25, bgColor);
        
        // Text with different colors based on progress
        Color textColor;
        if (progress < 0.33f) textColor = (Color){200, 180, 100, 220};
        else if (progress < 0.66f) textColor = (Color){180, 200, 120, 220};
        else textColor = (Color){100, 200, 100, 220};
        
        DrawText(TextFormat("LORE: %d/%d", collected, totalNotesAvailable), 
                counterX, counterY, 18, textColor);
        
        // Progress bar with narrative milestone indicators
        if (totalNotesAvailable > 0) {
            float progress = (float)collected / (float)totalNotesAvailable;
            int barWidth = 100;
            
            // Base bar
            DrawRectangle(counterX, counterY + 20, barWidth, 4, (Color){50, 50, 50, 150});
            
            // Progress fill
            DrawRectangle(counterX, counterY + 20, (int)(barWidth * progress), 4, 
                         ColorLerp(RED, GREEN, progress));
            
            // Milestone markers (every 5 notes)
            for (int i = 1; i <= 4; i++) {
                int markerX = counterX + (barWidth / 5) * i;
                DrawLine(markerX, counterY + 18, markerX, counterY + 26, 
                        (Color){200, 200, 200, 100});
            }
        }
        
        // Journal hint when appropriate
        if (showJournalHint && journalHintTimer > 0.0f) {
            float alpha = Clamp(journalHintTimer / 0.5f, 0.0f, 1.0f);
            DrawText("Story unfolding...",
                    counterX, counterY + 30, 12,
                    ColorAlpha((Color){220, 200, 100, 255}, alpha));
        }
        
        // Achievement notification for complete collection
        if (collected >= totalNotesAvailable && collected > 0) {
            float pulse = 0.7f + sinf(GetTime() * 3.0f) * 0.3f;
            DrawText("LORE MASTER",
                    counterX - 10, counterY + 35, 14,
                    ColorAlpha(GOLD, pulse));
        }
    }
}
    // Add to UnloadResources() function (around line 1550):
void CleanupUIResources() {
    // Clear UI state vectors
    uiState.itemPickups.clear();
    
    #ifdef _DEBUG
    printf("[UI] Cleaned up UI resources\n");
    printf("[MEMORY] Item pickups cleared: %zu\n", uiState.itemPickups.size());
    #endif
}


// ==================== UNLOAD UPGRADE ICONS FUNCTION ====================
void UnloadUpgradeIcons() {
    if (iconsLoaded) {
        for (int i = 0; i < 8; i++) {
            UnloadTexture(upgradeIcons[i]);
        }
        iconsLoaded = false;
        TraceLog(LOG_INFO, "Upgrade icons unloaded");
    }
}




void UnloadResources() {
    // Player and ghost textures
    UnloadTexture(playerTexture);
    UnloadTexture(ghostTexture);
    UnloadTexture(mainGhostTexture);

    UnloadRenderTexture(target);

    // Add with other texture unloading:
UnloadTexture(wellStoneTexture);
UnloadTexture(wellRopeTexture);
UnloadTexture(wellBucketTexture);

// Call this in UnloadResources():
CleanupUIResources();

    // ==================== UNLOAD FURNITURE TEXTURE ====================
    if (furnitureTexture.id > 0) {
        UnloadTexture(furnitureTexture);
        #ifdef _DEBUG
        printf("[FURNITURE] Texture unloaded\n");
        #endif
    }


    // Object textures
    UnloadTexture(treeTexture);
    UnloadTexture(treeAnimatedTexture);
    UnloadTexture(coalTexture);

    UnloadTexture(graveTexture);
    UnloadTexture(moneyTexture);
    UnloadTexture(houseExteriorTexture);
    UnloadTexture(houseInteriorTexture);
    UnloadTexture(fireplaceTexture);
    UnloadTexture(axeTexture);
    UnloadTexture(pickaxeTexture);
    UnloadTexture(backpackTexture);
    
    // Window textures
    UnloadTexture(topWindowTexture);
    UnloadTexture(sideWindowTexture);
    UnloadTexture(bottomWindowTexture);
    
    // Unload sounds
    UnloadSound(fireCrackle);
    UnloadSound(ghostWhisper);
    UnloadSound(ghostScream);
    UnloadSound(windowCreak);
    UnloadSound(torchClick);
    UnloadSound(heartbeatSound);
    UnloadSound(windSound);
    UnloadSound(thunderSound);
    
    // Map sounds
    UnloadSound(stepDirtSound);
    UnloadSound(stepBloodSound);
    UnloadSound(stepWaterSound);
    UnloadSound(wallBreathSound);
    
    // Forest sounds
    UnloadSound(treeChopSound);
    UnloadSound(coalMineSound);
    UnloadSound(moneyCollectSound);
    UnloadSound(axeSwingSound);
    UnloadSound(dayAmbientSound);
    UnloadSound(nightAmbientSound);
    UnloadSound(gameStartSound);

    
    // Music
    StopMusicStream(ambientMusic);
    UnloadMusicStream(ambientMusic);
    
    CloseAudioDevice();
}



void SetupMobileControls() {
    #if defined(PLATFORM_ANDROID) || defined(PLATFORM_IOS) || defined(PLATFORM_WEB)
    isMobile = true;
    
    // Get actual screen size
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    
    // Calculate scale factor
    screenScale = fminf((float)screenWidth / BASE_SCREEN_W, 
                       (float)screenHeight / BASE_SCREEN_H);
    
    // Set window size
    SetWindowSize((int)(BASE_SCREEN_W * screenScale), 
                 (int)(BASE_SCREEN_H * screenScale));
    
    // Center window on screen
    SetWindowPosition((screenWidth - (int)(BASE_SCREEN_W * screenScale)) / 2,
                     (screenHeight - (int)(BASE_SCREEN_H * screenScale)) / 2);
    
    // Initialize control areas
    UpdateScreenScaling();
    #endif
}

void DrawMobileControls() {
    if (!isMobile) return;
    
    // Update input handling
    joystickInput = {0, 0};
    torchButtonPressed = false;
    
    // Get all touch points
    int touchCount = GetTouchPointCount();
    
    // Process each touch point
    for (int i = 0; i < touchCount; i++) {
        Vector2 touchPos = GetTouchPosition(i);
        Vector2 adjustedPos = {
            (touchPos.x - screenOffset.x) / screenScale,
            (touchPos.y - screenOffset.y) / screenScale
        };
        
        // Pause button (top-left corner)
Rectangle pauseArea = {20 * screenScale + screenOffset.x, 
                       20 * screenScale + screenOffset.y, 
                       40 * screenScale, 40 * screenScale};
                       
if (CheckCollisionPointRec(adjustedPos, pauseArea)) {
    if (gameState == PLAYING) gameState = PAUSED;
    else if (gameState == PAUSED) gameState = PLAYING;
}
        // Check joystick area
        if (CheckCollisionPointRec(adjustedPos, moveJoystickArea)) {
            Vector2 center = {
                moveJoystickArea.x + moveJoystickArea.width / 2,
                moveJoystickArea.y + moveJoystickArea.height / 2
            };
            
            joystickInput.x = (adjustedPos.x - center.x) / (moveJoystickArea.width / 2);
            joystickInput.y = (adjustedPos.y - center.y) / (moveJoystickArea.height / 2);
            
            // Clamp to unit circle
            float length = sqrtf(joystickInput.x * joystickInput.x + joystickInput.y * joystickInput.y);
            if (length > 1.0f) {
                joystickInput.x /= length;
                joystickInput.y /= length;
            }
        }
        
        // Check torch button area
        if (CheckCollisionPointRec(adjustedPos, torchButtonArea)) {
            torchButtonPressed = true;
        }
        
        // Check upgrade button (top-right corner)
        Rectangle upgradeArea = {SCREEN_W - 60, 20, 40, 40};
        if (CheckCollisionPointRec(adjustedPos, upgradeArea)) {
            gameState = UPGRADES;
        }
    }
    
    // Only draw controls if in PLAYING state
    if (gameState != PLAYING) return;
    
    // Draw joystick background
    Vector2 joystickCenter = {
        (moveJoystickArea.x + moveJoystickArea.width / 2) * screenScale + screenOffset.x,
        (moveJoystickArea.y + moveJoystickArea.height / 2) * screenScale + screenOffset.y
    };
    float joystickRadius = (moveJoystickArea.width / 2) * screenScale;
    
    DrawCircleV(joystickCenter, joystickRadius, (Color){40, 40, 50, 120});
    DrawCircleLinesV(joystickCenter, joystickRadius, (Color){100, 100, 120, 180});
    
    // Draw joystick handle
    if (Vector2Length(joystickInput) > 0.1f) {
        Vector2 handlePos = {
            joystickCenter.x + joystickInput.x * joystickRadius * 0.7f,
            joystickCenter.y + joystickInput.y * joystickRadius * 0.7f
        };
        DrawCircleV(handlePos, joystickRadius * 0.4f, (Color){200, 200, 200, 180});
    }

    // Draw pause button
if (gameState == PLAYING || gameState == PAUSED) {
    float pauseX = 30 * screenScale + screenOffset.x;
    float pauseY = 30 * screenScale + screenOffset.y;
    float pauseSize = 30 * screenScale;
    
    Color pauseColor = (gameState == PAUSED) ? RED : (Color){100, 100, 120, 180};
    DrawCircleV((Vector2){pauseX, pauseY}, pauseSize/2, pauseColor);
    
    if (gameState == PLAYING) {
        // Draw pause symbol (two bars)
        DrawRectangle(pauseX - pauseSize/4 - 2, pauseY - pauseSize/3, 
                     pauseSize/6, pauseSize/1.5, WHITE);
        DrawRectangle(pauseX + pauseSize/4 - 2, pauseY - pauseSize/3, 
                     pauseSize/6, pauseSize/1.5, WHITE);
    } else {
        // Draw play symbol (triangle)
        Vector2 p1 = {pauseX - pauseSize/4, pauseY - pauseSize/3};
        Vector2 p2 = {pauseX - pauseSize/4, pauseY + pauseSize/3};
        Vector2 p3 = {pauseX + pauseSize/3, pauseY};
        DrawTriangle(p1, p2, p3, WHITE);
    }
}
    
    // Draw torch button
    Vector2 torchCenter = {
        (torchButtonArea.x + torchButtonArea.width / 2) * screenScale + screenOffset.x,
        (torchButtonArea.y + torchButtonArea.height / 2) * screenScale + screenOffset.y
    };
    float torchRadius = (torchButtonArea.width / 2) * screenScale;
    
    Color torchColor = torchButtonPressed ? 
        (Color){255, 150, 50, 200} : (Color){80, 80, 100, 150};
    
    DrawCircleV(torchCenter, torchRadius, torchColor);
    DrawCircleLinesV(torchCenter, torchRadius, (Color){200, 200, 200, 200});
    
    // Draw torch icon
    DrawText("🔥", 
            (int)(torchCenter.x - 12 * screenScale), 
            (int)(torchCenter.y - 15 * screenScale), 
            (int)(24 * screenScale), WHITE);
    
    // Draw upgrade button in top-right
    if (upgradePoints > 0) {
        float upgradeX = (SCREEN_W - 50) * screenScale + screenOffset.x;
        float upgradeY = 30 * screenScale + screenOffset.y;
        float upgradeSize = 40 * screenScale;
        
        // Pulsing effect when upgrade points available
        float pulse = 0.6f + sinf(GetTime() * 3.0f) * 0.4f;
        DrawCircleV((Vector2){upgradeX, upgradeY}, upgradeSize/2, 
                   ColorAlpha((Color){255, 200, 50, 220}, pulse));
        
        DrawText("⚙", 
                (int)(upgradeX - 12 * screenScale), 
                (int)(upgradeY - 15 * screenScale), 
                (int)(24 * screenScale), BLACK);
        
        //wood count instead
    DrawCircleV((Vector2){upgradeX + upgradeSize/3, upgradeY - upgradeSize/3}, 
               10 * screenScale, (Color){160, 120, 60, 230}); // Brown color for wood
    
    DrawText(TextFormat("%d", inventory.wood),  // Show wood count
            (int)(upgradeX + upgradeSize/3 - 4 * screenScale), 
            (int)(upgradeY - upgradeSize/3 - 8 * screenScale), 
            (int)(12 * screenScale), WHITE);    // White text for visibility
    }
}

void UpdateScreenScaling() {
    if (!isMobile) return;
    
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    
    // Calculate scale to fit screen
    float scaleX = (float)screenWidth / SCREEN_W;
    float scaleY = (float)screenHeight / SCREEN_H;
    screenScale = (scaleX < scaleY) ? scaleX : scaleY;
    
    // Calculate offset for letterboxing
    screenOffset.x = (screenWidth - (SCREEN_W * screenScale)) * 0.5f;
    screenOffset.y = (screenHeight - (SCREEN_H * screenScale)) * 0.5f;
    
    // Update control areas for scaled screen
    float scaledSize = 100.0f * screenScale;
    float padding = 50.0f * screenScale;
    
    // Left joystick area
    moveJoystickArea.x = screenOffset.x + padding;
    moveJoystickArea.y = screenHeight - screenOffset.y - padding - scaledSize;
    moveJoystickArea.width = scaledSize;
    moveJoystickArea.height = scaledSize;
    
    // Right torch button area
    torchButtonArea.x = screenWidth - screenOffset.x - padding - scaledSize;
    torchButtonArea.y = screenHeight - screenOffset.y - padding - scaledSize;
    torchButtonArea.width = scaledSize;
    torchButtonArea.height = scaledSize;
}
void CheckMobileAppearance() {
    if (!isMobile) return;
    
    #ifdef _DEBUG
    static int checkCount = 0;
    if (checkCount % 300 == 0) { // Every 5 seconds at 60fps
        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();
        
        printf("[MOBILE CHECK] Screen: %dx%d | Scale: %.2f | Offset: (%.0f,%.0f)\n",
               screenWidth, screenHeight, screenScale, screenOffset.x, screenOffset.y);
        printf("[MOBILE CHECK] Joystick: (%.0f,%.0f,%.0f,%.0f) | Torch: (%.0f,%.0f,%.0f,%.0f)\n",
               moveJoystickArea.x, moveJoystickArea.y, moveJoystickArea.width, moveJoystickArea.height,
               torchButtonArea.x, torchButtonArea.y, torchButtonArea.width, torchButtonArea.height);
        printf("[MOBILE CHECK] Input: (%.2f,%.2f) | TorchPressed: %s\n",
               joystickInput.x, joystickInput.y, torchButtonPressed ? "YES" : "NO");
    }
    checkCount++;
    #endif
}
void UpdateCameraBoundaries() {
    // Camera bounds to keep player visible but prevent seeing outside world
    float visibleMinX = SCREEN_W/2.0f;
    float visibleMaxX = WORLD_W - SCREEN_W/2.0f;
    float visibleMinY = SCREEN_H/2.0f;
    float visibleMaxY = WORLD_H - SCREEN_H/2.0f;

    // Special handling when player is in house - camera focuses on whole house
    if (playerInHouse) {
        Rectangle houseBounds = horrorMap.GetHouseBounds();
        
        // Calculate visible area based on house bounds and screen size
        float houseCenterX = houseBounds.x + houseBounds.width/2;
        float houseCenterY = houseBounds.y + houseBounds.height/2;
        
        // Determine maximum zoom level that shows entire house
        float zoomForFullHouseX = SCREEN_W / (houseBounds.width * 1.3f); // 20% margin
        float zoomForFullHouseY = SCREEN_H / (houseBounds.height * 1.3f);
        float maxZoomForHouse = Min(zoomForFullHouseX, zoomForFullHouseY);
        
        // Use calculated zoom or minimum zoom
        float targetZoom = ZOOM_LEVELS[zoomState];
camera.zoom = Lerp(camera.zoom, targetZoom, 0.8f);

        
        // Set camera bounds to keep house centered
        visibleMinX = houseCenterX - (SCREEN_W / (2.0f * camera.zoom)) + 50.0f;
        visibleMaxX = houseCenterX + (SCREEN_W / (2.0f * camera.zoom)) - 50.0f;
        visibleMinY = houseCenterY - (SCREEN_H / (2.0f * camera.zoom)) + 50.0f;
        visibleMaxY = houseCenterY + (SCREEN_H / (2.0f * camera.zoom)) - 50.0f;
        
        // Ensure we don't see outside house walls
        visibleMinX = Max(visibleMinX, houseBounds.x + 100.0f);
        visibleMaxX = Min(visibleMaxX, houseBounds.x + houseBounds.width - 100.0f);
        visibleMinY = Max(visibleMinY, houseBounds.y + 100.0f);
        visibleMaxY = Min(visibleMaxY, houseBounds.y + houseBounds.height - 100.0f);
    }
    else {
float targetZoom = ZOOM_LEVELS[zoomState];
camera.zoom = Lerp(camera.zoom, targetZoom, 0.8f);
        
        // Standard bounds with margin
        float margin = 100.0f;
        visibleMinX = SCREEN_W/2.0f + margin;
        visibleMaxX = WORLD_W - SCREEN_W/2.0f - margin;
        visibleMinY = SCREEN_H/2.0f + margin;
        visibleMaxY = WORLD_H - SCREEN_H/2.0f - margin;
    }
    
    // Clamp camera to calculated bounds
    camera.target.x = Clamp(camera.target.x, visibleMinX, visibleMaxX);
    camera.target.y = Clamp(camera.target.y, visibleMinY, visibleMaxY);
}

void AddScreenShake(float intensity, float duration) {
    // Only add shake if not already shaking heavily
    if (screenShakeTimer <= 0 || intensity > screenShakeIntensity * 1.5f) {
        screenShakeIntensity = intensity;
        screenShakeTimer = duration;
    }
}

void UpdateScreenShake(float dt) {
    if (screenShakeTimer > 0) {
        screenShakeTimer -= dt;
        
        // Apply shake to camera
        float shakeX = sinf(GetTime() * 50.0f) * screenShakeIntensity;
        float shakeY = cosf(GetTime() * 43.0f) * screenShakeIntensity;
        
        camera.target.x += shakeX;
        camera.target.y += shakeY;
        
        // Decay intensity
        screenShakeIntensity *= 0.95f;
        if (screenShakeIntensity < 0.1f) {
            screenShakeTimer = 0;
        }
    }
}

// ==================== AUDIO HELPER FUNCTIONS ====================
bool IsMusicReady(Music music) {
    return music.ctxData != nullptr;
}

bool IsSoundReady(Sound sound) {
    return sound.stream.buffer != nullptr;
}

void StopSoundMulti() {
    // Stop all multi-channel sound instances
    // This is a simplified implementation - in a full implementation
    // you would track all playing sound instances
    StopSound(fireCrackle);
    StopSound(ghostWhisper);
    StopSound(ghostScream);
    StopSound(windowCreak);
    StopSound(torchClick);
    StopSound(heartbeatSound);
    StopSound(windSound);
    StopSound(thunderSound);
    StopSound(treeChopSound);
    StopSound(coalMineSound);
    StopSound(moneyCollectSound);
    StopSound(axeSwingSound);
}

Rectangle worldHouseBounds = horrorMap.GetHouseBounds(); // Changed variable name
void SpawnTrapKey() {
    // Find a valid position away from house and trap area
    int attempts = 0;
    Vector2 newPos;
    bool validPosition = false;
    
    // Try multiple positions
    while (attempts < 100 && !validPosition) {
        newPos = GetRandomWorldPosition();
        attempts++;
        
        // Check if far enough from house, trap area, and player
        float minDistanceFromHouse = 200.0f;
        float minDistanceFromTrap = 150.0f;
        float minDistanceFromPlayer = 300.0f;
        
        Rectangle house = horrorMap.GetHouseBounds();
        bool farFromHouse = Vector2Distance(newPos, 
            Vector2{house.x + house.width/2, house.y + house.height/2}) > minDistanceFromHouse;
        
        bool farFromTrap = !CheckCollisionPointRec(newPos, trapArea.bounds) &&
                          Vector2Distance(newPos, 
                              Vector2{trapArea.bounds.x + trapArea.bounds.width/2,
                                     trapArea.bounds.y + trapArea.bounds.height/2}) > minDistanceFromTrap;
        
        bool farFromPlayer = Vector2Distance(newPos, player.pos) > minDistanceFromPlayer;
        
        validPosition = farFromHouse && farFromTrap && farFromPlayer;
    }
    
    if (!validPosition) {
        // Fallback position - near graveyard
        Rectangle graveyard = horrorMap.GetGraveyardBounds();
        newPos = {
            graveyard.x + graveyard.width + 100.0f,
            graveyard.y + graveyard.height / 2
        };
    }
    
    trapKey.position = newPos;
    trapKey.collected = false;
    trapKey.respawnTimer = 0.0f;
    
    #ifdef _DEBUG
    printf("[TRAP] Key spawned at (%.0f, %.0f)\n", newPos.x, newPos.y);
    printf("[TRAP] Player at (%.0f, %.0f)\n", player.pos.x, player.pos.y);
    #endif
}
  
void ResetGame() {

    // Play startup sound when game resets (starts)
if (IsSoundReady(gameStartSound)) {
    PlaySound(gameStartSound);
}


    // ==================== SECTION 1: PRE-RESET VALIDATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Game Reset Initiated - Validating Resources\n");
    #endif
    
    // Validate critical resources exist before proceeding
    if (!IsWindowReady()) {
        TraceLog(LOG_WARNING, "Window not ready - postponing reset");
        return;
    }
    
        // ==================== SECTION 11: GHOST SYSTEM ====================
    #ifdef _DEBUG
    printf("[DEBUG] Clearing Ghosts\n");
    #endif


    totalNotesCollected = 0;
    showJournalHint = false;
    journalHintTimer = 0.0f;
//mh
    mainHunterInitialized = false;
    InitializeMainHunter();
// ==================== INITIAL GHOST SPAWNING ====================
ghosts.clear();

// Spawn initial ghosts (mix of types)
for (int i = 0; i < 3; i++) {
    HorrorZone zone;
    switch (i) {
        case 0: zone = ZONE_CLUTTERED_YARD; break;
        case 1: zone = ZONE_TWISTING_FOREST; break;
        case 2: zone = ZONE_ACTIVE_GRAVEYARD; break;
        default: zone = ZONE_CLUTTERED_YARD;
    }
    SpawnNewGhost(zone, 1);
}

#ifdef _DEBUG
printf("[RESET] Spawned %zu initial ghosts\n", ghosts.size());
#endif

    // ==================== SECTION 2: STATE RESET (PHASE 1) ====================
    // Complete wipe of all game state - start from absolute zero
    gameState = PLAYING;
    gameTime = 0.0f;
    score = 0;
    upgradePoints = 0;
    difficultyMultiplier = 1.0f;
    screenShakeTimer = 0.0f;
    screenShakeIntensity = 0.0f;
    glitchTimer = 0.0f;
    ghostProximity = 0.0f;
    comboCount = 0;
    comboTimer = 0.0f;
    riskMultiplier = 1.0f;
    efficiencyTimer = 0.0f;
    windowsClosed = 0;
    ghostsScared = 0;
    playerWasHurt = false;
    hurtTimer = 0.0f;
    
    // ==================== SECTION 3: WORLD GENERATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Generating Horror World\n");
    #endif
    
    // Force complete world regeneration with validation
    horrorMap.GenerateHorrorWorld();
    
    // Verify world generation succeeded
    Vector2 firePos = horrorMap.GetFirePosition();
    if (firePos.x <= 0 || firePos.y <= 0 || firePos.x >= WORLD_W || firePos.y >= WORLD_H) {
        TraceLog(LOG_ERROR, "World generation failed - invalid fire position");
        firePos = {(WORLD_W/2.0f), (WORLD_H/2.0f)}; // Fallback
    }
    
    // ==================== SECTION 4: PLAYER INITIALIZATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Initializing Player\n");
    #endif
    
    // Reset player to guaranteed valid starting position
    player.pos = firePos; // Start at campfire
    player.vel = {0.0f, 0.0f};
    player.angle = 0.0f;
    player.torchCharge = 100.0f;
    player.panic = 0.0f;

    player.health = 100.0f;  // ADD THIS LINE - start with full health
    player.speedMultiplier = upgrades.fasterMovement.purchased ? 1.3f : 1.0f;

    player.speedMultiplier = upgrades.fasterMovement.purchased ? 1.3f : 1.0f;
    player.currentFrame = 0;
    player.direction = 0; // Down
    player.animationTimer = 0.0f;
    player.breathTimer = 0.0f;
    player.isMoving = false;
    player.holdingResource = nullptr;
    
    // Validate player position
    player.pos.x = Clamp(player.pos.x, 50.0f, WORLD_W - 50.0f);
    player.pos.y = Clamp(player.pos.y, 50.0f, WORLD_H - 50.0f);
    
    playerInHouse = true; // Start inside for safety
    currentZone = ZONE_DILAPIDATED_HOUSE;
    
    // ==================== SECTION 5: CAMERA SETUP ====================
    #ifdef _DEBUG
    printf("[DEBUG] Configuring Camera\n");
    #endif
    
    // Professional-grade camera initialization
    camera.target = player.pos;
    camera.offset = { SCREEN_W/2.0f, SCREEN_H/2.0f };
    camera.rotation = 0.0f;   
    // Validate camera bounds
    UpdateCameraBoundaries();
    
    // ==================== SECTION 6: TORCH & EQUIPMENT ====================
    #ifdef _DEBUG
    printf("[DEBUG] Setting Up Equipment\n");
    #endif
    
    // Torch initialization with upgrade consideration
    torch.isOn = true;
    torch.maxRadius = upgrades.torchScareRadius.purchased ? 200.0f : 150.0f;
    torch.lightRadius = torch.maxRadius;
    torch.lightColor = {255, 200, 100, 100};
    torch.scareRadius = upgrades.torchScareRadius.purchased ? 120.0f : 80.0f;
    
    // ==================== SECTION 7: DAY/NIGHT CYCLE ====================
    #ifdef _DEBUG
    printf("[DEBUG] Setting Up Day/Night Cycle\n");
    #endif
    
    // Start at dawn for optimal gameplay pacing
    dayNight.currentDay = 1;

    if(dayNight.currentDay >=2){
   InitializeDailyChallenge();
    
    #ifdef _DEBUG
    printf("[CHALLENGE] Game reset - Challenge initialized for day %d\n", dayNight.currentDay);
    #endif
    }
    dayNight.cycleTime = 0.0f;
    dayNight.isDaytime = true;
    dayNight.lightLevel = 0.6f; // Early morning light
    dayNight.ambientColor = ColorLerp(
        (Color){150, 180, 220, 255},
        (Color){255, 255, 255, 255},
        dayNight.lightLevel
    );
    
    // ==================== SECTION 8: INVENTORY SYSTEM ====================
    #ifdef _DEBUG
    printf("[DEBUG] Initializing Inventory\n");
    #endif
    
    // Balanced starting resources for fair gameplay
    inventory.wood = 5;        // Enough for early game
    inventory.coal = 3;        // Emergency fuel
    inventory.money = 0;       // Start poor
    inventory.hasAxe = true;  // Must earn tools
    inventory.hasPickaxe = true;
    inventory.capacity = 20.0f; // Reasonable starting capacity
    inventory.currentWeight = 0.0f;
    
    // ==================== SECTION 9: CAMPFIRE SETUP ====================
    #ifdef _DEBUG
    printf("[DEBUG] Configuring Campfire\n");
    #endif
    
    // Campfire at world center for balanced gameplay
    campfire.position = {firePos.x, firePos.y-170.0f};
    campfire.fuel = 100.0f;          // Full fuel for safety buffer
    campfire.level = 1;              // Base level
    campfire.safetyRadius = 150.0f;  // Balanced safety zone
    campfire.isLit = true;           // Always start lit
    campfire.animationTimer = 0.0f;
    campfire.currentFrame = 0;
    campfire.state = FIRE_LIT;       // Direct state for clarity
    campfire.stateTimer = 0.0f;
    campfire.cooldownTimer = 0.0f;
    campfire.playerRefueling = false;
    campfire.refuelCooldown = 0.0f;
    
    // ==================== SECTION 10: WINDOW SYSTEM ====================
#ifdef _DEBUG
printf("[DEBUG] Generating Windows\n");
#endif

// Clear and regenerate windows with proper spacing
windows.clear();

int windowsPerWall = 3;
float minDistance = 120.0f;
Rectangle houseBounds = horrorMap.GetHouseBounds();

// Window placement rules: Only on walls, not corners
float minDistanceFromCorner = 100.0f;

for (int wall = 0; wall < 4; wall++) {
    for (int i = 0; i < windowsPerWall; i++) {
        Window w;
        Vector2 pos;
        int attempts = 0;
        bool positionValid = false;
        
        while (attempts < 25 && !positionValid) {
            float offset;
            switch(wall) {
                case 0: // Top wall
                    offset = RandRange(minDistanceFromCorner, houseBounds.width - minDistanceFromCorner);
                    pos.x = houseBounds.x + offset;
                    pos.y = houseBounds.y + 32;
                    break;
                case 1: // Right wall  
                    offset = RandRange(minDistanceFromCorner, houseBounds.height - minDistanceFromCorner);
                    pos.x = houseBounds.x + houseBounds.width - 32;
                    pos.y = houseBounds.y + offset;
                    break;
                case 2: // Bottom wall
                    offset = RandRange(minDistanceFromCorner, houseBounds.width - minDistanceFromCorner);
                    pos.x = houseBounds.x + offset;
                    pos.y = houseBounds.y + houseBounds.height - 32;
                    break;
                case 3: // Left wall
                    offset = RandRange(minDistanceFromCorner, houseBounds.height - minDistanceFromCorner);
                    pos.x = houseBounds.x + 32;
                    pos.y = houseBounds.y + offset;
                    break;
            }
            
            // Additional validation: Not too close to other windows
            positionValid = true;
            for (const auto& existing : windows) {
                if (Vector2Distance(pos, existing.position) < 150.0f) {
                    positionValid = false;
                    break;
                }
            }
            
            attempts++;
        }
        
        if (positionValid) {
            w.position = pos;
            w.wallSide = wall;
            w.open = false;
            w.openProgress = 0.0f;
            w.openTimer = RandRange(0.0f, 3.0f); // Stagger initial opening times
            w.warningTimer = 0.0f;
            w.width = 40.0f;
            w.height = 40.0f;
            w.isLocked = (rand() % 100 < 20); // 20% chance to start locked
            w.isBroken = false;
            w.canOpen = true;                 // All windows can open initially
            w.openCooldownTimer = 10.0f;       // No cooldown at start
            
            windows.push_back(w);
        }
    }
}

// ==================== INITIALIZE FURNITURE ====================
    #ifdef _DEBUG
    printf("[DEBUG] Initializing Furniture System\n");
    #endif
    
    furniture.clear();
    Rectangle inner = horrorMap.GetInnerHouseBounds();
    
    // Create furniture layout (10-15 pieces for good coverage)
    const int FURNITURE_COUNT = 7;  // Balanced amount
    
    for (int i = 0; i < FURNITURE_COUNT; i++) {
        Furniture furn;
        
        // Try to find valid position (not too close to other furniture)
        int attempts = 0;
        bool validPosition = false;
        
        while (attempts < 20 && !validPosition) {
            furn.position = {
                inner.x + RandRange(60, inner.width - 60),
                inner.y + RandRange(60, inner.height - 60)
            };
            
            // Check distance from campfire (don't block it)
            if (Vector2Distance(furn.position, campfire.position) < 80.0f) {
                attempts++;
                continue;
            }
            
            // Check distance from other furniture
            validPosition = true;
            for (const auto& existing : furniture) {
                if (Vector2Distance(furn.position, existing.position) < 100.0f) {
                    validPosition = false;
                    break;
                }
            }
            
            attempts++;
        }
        
        if (!validPosition) {
            // Fallback position
            furn.position = {
                inner.x + 100 + (i % 3) * 150,
                inner.y + 100 + (i / 3) * 120
            };
        }
        
        furn.type = i % 6;  // 0=bed, 1=table, 2=chair, 3=cabinet, 4=bookshelf, 5=chest
        furn.rotation = RandRange(-5.0f, 5.0f) * DEG2RAD;  // Slight random rotation in degrees
        furn.hauntTimer = RandRange(0, 15.0f);  // Stagger haunt start times
        furn.teleportTimer = RandRange(45.0f, 120.0f);  // 45-120 seconds between teleports
        furn.isHaunted = false;
        furn.teleportQueued = false;
        furn.originalPosition = furn.position;
        furn.tint = WHITE;
       furn.storedWood = 0;            // Start empty
furn.isOpen = false;
furn.openProgress = 0.0f;
 
        furniture.push_back(furn);
    }
    
    #ifdef _DEBUG
    printf("[FURNITURE] Created %zu furniture pieces\n", furniture.size());
    for (size_t i = 0; i < furniture.size(); i++) {
        printf("  Piece %zu: type=%d at (%.0f,%.0f)\n", 
               i, furniture[i].type, furniture[i].position.x, furniture[i].position.y);
    }
    #endif




    // ==================== SECTION 11: GHOST SYSTEM ====================
    #ifdef _DEBUG
    printf("[DEBUG] Clearing Ghosts\n");
    #endif
    
    // Complete ghost purge
    ghosts.clear();
    
    // Spawn initial ghost (distant, non-threatening)
    if (false && ghosts.size() < MAX_GHOSTS) {  // DISABLED - Only MainHunter targets windows
        Ghost initialGhost;
        initialGhost.pos = {WORLD_W - 500.0f, WORLD_H - 500.0f}; // Far from start
        initialGhost.vel = Vector2Normalize((Vector2){RandRange(-1, 1), RandRange(-1, 1)});
        initialGhost.active = true;
        initialGhost.visible = true; // Hidden initially
        initialGhost.type = GHOST_GRAVEYARD;
        initialGhost.targetWindow = -1;
        initialGhost.speed = ENEMY_SPEED_BASE * 0.5f; // Slow starter
        initialGhost.scareTimer = 0.0f;
        initialGhost.transparency = 0.3f;
        initialGhost.currentFrame = 0;
        initialGhost.animationTimer = 0.0f;
        initialGhost.whisperTimer = 5.0f; // Long delay before whispers
        initialGhost.trailTimer = 0.0f;
        initialGhost.color = (Color){150, 150, 150, 150}; // Faint color
        initialGhost.homePosition = initialGhost.pos;
        initialGhost.isWandering = true;
        initialGhost.isTargetingWindow = false;
        initialGhost.windowAttackTimer = 0.0f;
        initialGhost.health = 1.0f;
        initialGhost.aggressionLevel = 1; // Low aggression
        
        ghosts.push_back(initialGhost);
    }
    
    // ==================== SECTION 12: PARTICLE SYSTEMS ====================
    #ifdef _DEBUG
    printf("[DEBUG] Resetting Particle Systems\n");
    #endif
    
    // Clean all particle systems
    particles.clear();
    bloodSplatters.clear();
    breathParticles.clear();
    bloodSplats.clear();
    
    // Add welcoming fire particles
    for (int i = 0; i < 15; i++) {
        Vector2 particlePos = {
            campfire.position.x + RandRange(-20, 20),
            campfire.position.y + RandRange(-20, 20)
        };
        Vector2 particleVel = {
            RandRange(-10, 10),
            -RandRange(30, 50)
        };
        CreateParticle(particlePos, (Color){255, 150, 50, 200}, 
                      RandRange(2, 5), particleVel, 1.5f);
    }
    
    //=====================SECTION 12 PART 2============================
   // In ResetGame() function, add this in a new section:
// ==================== TRAP AREA SYSTEM INIT ====================
#ifdef _DEBUG
printf("[DEBUG] Initializing Trap Area System\n");
#endif

// Initialize trap area (fixed location)
trapArea.bounds = { 1800.0f, 900.0f, 320.0f, 320.0f }; // Fixed position
trapArea.unlocked = false;

// Initialize trap key
trapKey.position = GetRandomWorldPosition();
trapKey.collected = false;
trapKey.respawnTimer = 0.0f;

// Initialize player shield
playerShield.active = false;
playerShield.timer = 0.0f;
playerShield.pulsePhase = 0.0f;

// Clear and initialize trapped NPCs

trappedNPCs.clear();
for (int i = 0; i < 3; i++) {
    TrappedNPC npc;
    // Position NPCs inside trap area
    npc.position = {
        trapArea.bounds.x + 80.0f + (i * 80.0f),
        trapArea.bounds.y + trapArea.bounds.height / 2.0f
    };
    npc.active = true;
    npc.respawnTimer = 0.0f;
    trappedNPCs.push_back(npc);
}

// Reset popup
popupTimer = 0.0f;
popupMessage = "";

// Initialize trap area system
    trapArea.bounds = { 1800.0f, 900.0f, 320.0f, 320.0f };
    trapArea.unlocked = false;
    
    // SPAWN THE KEY - THIS IS CRITICAL
    SpawnTrapKey();

    // ==================== SECTION 13: PATHFINDING GRID ====================
    #ifdef _DEBUG
    printf("[DEBUG] Building Pathfinding Grid\n");
    #endif
    
    // Rebuild navigation for AI
    BuildPathGrid();
    
    // ==================== SECTION 14: AUDIO RESET ====================
    #ifdef _DEBUG
    printf("[DEBUG] Resetting Audio\n");
    #endif
    
    // Stop all sounds
    StopSoundMulti();
    
    // Reset fire sound with balanced volume
    if (IsSoundReady(fireCrackle)) {
        StopSound(fireCrackle);
        SetSoundVolume(fireCrackle, 0.25f); // Balanced volume
        SetSoundPitch(fireCrackle, 1.0f);
        PlaySound(fireCrackle);
    }
    
    // Reset ambient music
    if (IsMusicReady(ambientMusic)) {
        StopMusicStream(ambientMusic);
        PlayMusicStream(ambientMusic);
        SetMusicVolume(ambientMusic, 0.2f); // Subtle background
    }
    
    // ==================== SECTION 15: UPGRADES VALIDATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Validating Upgrades\n");
    #endif
    
    // Ensure upgrades are properly applied
    if (upgrades.fasterMovement.purchased) {
        player.speedMultiplier = 1.3f;
    }
    
    if (upgrades.torchScareRadius.purchased) {
        torch.maxRadius = 200.0f;
        torch.scareRadius = 120.0f;
    }
    
    // ==================== SECTION 16: ANIMATION SYSTEM ====================
    #ifdef _DEBUG
    printf("[DEBUG] Resetting Animation System\n");
    #endif
    
    // Reset player animation to idle
    playerAnimator.Play(playerAnims.Get(PLAYER_IDLE));
    player.currentFrame = 0;
    
    // ==================== SECTION 17: MOBILE CONTROLS ====================
    #ifdef _DEBUG
    printf("[DEBUG] Resetting Mobile Controls\n");
    #endif
    
    // Reset mobile input states
    joystickInput = {0, 0};
    torchButtonPressed = false;
    
    // Update control positioning
    if (isMobile) {
        UpdateScreenScaling();
    }
    
    // ==================== SECTION 18: FINAL VALIDATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Performing Final Validation\n");
    #endif
    
    // Verify critical systems are ready
    bool validationPassed = true;
    
    if (player.pos.x <= 0 || player.pos.y <= 0) {
        TraceLog(LOG_ERROR, "Player position invalid");
        validationPassed = false;
    }
    
    if (campfire.fuel <= 0) {
        TraceLog(LOG_ERROR, "Campfire fuel invalid");
        validationPassed = false;
    }
    
    if (torch.maxRadius <= 0) {
        TraceLog(LOG_ERROR, "Torch radius invalid");
        validationPassed = false;
    }
    
    // Fallback fixes for critical failures
    if (!validationPassed) {
        TraceLog(LOG_WARNING, "Validation failed - applying emergency fixes");
        
        // Emergency position fix
        if (player.pos.x <= 0 || player.pos.y <= 0) {
            player.pos = {SCREEN_W/2.0f, SCREEN_H/2.0f};
        }
        
        // Emergency campfire fix
        if (campfire.fuel <= 0) {
            campfire.fuel = 50.0f;
            campfire.isLit = true;
        }
    }
    
    // ==================== SECTION 19: PERFORMANCE OPTIMIZATION ====================
    #ifdef _DEBUG
    printf("[DEBUG] Applying Performance Optimizations\n");
    #endif
    
    // Clear any residual CPU/GPU buffers
    ClearBackground(BLACK);
    
    // ==================== SECTION 20: POST-RESET HOOK ====================
    #ifdef _DEBUG
    printf("[DEBUG] Game Reset Complete - Ready for Play\n");
    #endif
    
    // Optional: Add visual confirmation of reset
    CreateParticle(player.pos, GOLD, 10.0f, {0, -50}, 2.0f);
    
    // Reset internal timers
    static float resetTime = GetTime();
    resetTime = GetTime();

    // Reset challenge system
challengeActive = false;
currentChallenge.completed = false;
challengeDisplayTimer = 0.0f;
showChallengeNotification = false;
}




// --------------------------- UPDATE ---------------------------
void UpdatePanicEffects(float dt) {
    float panicLevel = player.panic / 100.0f;
    
    // Reset camera rotation
    camera.rotation = Lerp(camera.rotation, 0.0f, dt * 5.0f);
    
    // Heartbeat sound only when panic is high
    if (panicLevel > 0.7f) {
        if (!IsSoundPlaying(heartbeatSound)) {
            SetSoundPitch(heartbeatSound, 0.8f + panicLevel * 0.4f);
            PlaySound(heartbeatSound);
        }
    }
    
    // Control impairment at high panic
    if (panicLevel > 0.8f) {
        player.speedMultiplier = Lerp(player.speedMultiplier, 0.7f, dt * 2.0f);
    } else {
        player.speedMultiplier = Lerp(player.speedMultiplier, 
                                     upgrades.fasterMovement.purchased ? 1.3f : 1.0f, 
                                     dt * 2.0f);
    }
    
    // Breath effect when fire is low
    if (campfire.fuel < 30 && player.panic > 50) {
        player.breathTimer += dt;
        if (player.breathTimer > 0.5f) {
            player.breathTimer = 0;
            Vector2 breathPos = {player.pos.x, player.pos.y - 10};
            Vector2 breathVel = {RandRange(-10, 10), RandRange(-30, -50)};
            CreateParticle(breathPos, (Color){200, 220, 255, 150}, RandRange(3, 6), breathVel, 1.0f);
        }
    }
}

// REPLACE the UpdateDayNightCycle() function with this corrected version:
void UpdateDayNightCycle(float dt) {
    dayNight.cycleTime += dt;

    // Checking here for new daily challenge at day start
// Force initialize challenge on day 2+
if(dayNight.currentDay >=2){
   InitializeDailyChallenge();
    }
    #ifdef _DEBUG
    printf("[CHALLENGE] Day %d started - Challenge initialized\n", dayNight.currentDay);
    #endif

    
    float cycleDuration = dayNight.isDaytime ? DAY_DURATION : NIGHT_DURATION;
    
    if (dayNight.cycleTime >= cycleDuration) {
        dayNight.isDaytime = !dayNight.isDaytime;
        dayNight.cycleTime = 0.0f;
        
        if (!dayNight.isDaytime) {



            // Night begins - FIXED: DO NOT reset player position!
            dayNight.currentDay++;

            // Set daily ground variant for this day
            srand(dayNight.currentDay * 1337);      // Seed with day
            int variant = (rand() % 9) + 1;        // Random 1-7
            tileSystem.SetDailyGroundVariant(variant);



            if (dayNight.currentDay >= 2) {
                InitializeDailyChallenge();
                printf("[CHALLENGE] Day %d started - Challenge initialized\n", dayNight.currentDay);
            }

            campfire.isLit = true; // Auto-light campfire at night

            // Spawn additional ghosts at night (away from player)
            if (ghosts.size() < MAX_GHOSTS) {
                Ghost newGhost;
                // Spawn outside house, away from player
                int attempts = 0;
                do {
                    newGhost.pos = GetRandomWorldPosition();
                    attempts++;
                    // Keep ghosts at least 300 units away from player
                } while ((CheckCollisionPointRec(newGhost.pos, horrorMap.GetHouseBounds()) || 
                         Vector2Distance(newGhost.pos, player.pos) < 300.0f) && 
                        attempts < 50);
                
                newGhost.vel = {RandRange(-1, 1), RandRange(-1, 1)};
                if (Vector2Length(newGhost.vel) > 0) {
                    newGhost.vel = Vector2Normalize(newGhost.vel);
                }
                newGhost.active = true;
                newGhost.visible = true;
                newGhost.type = rand() % 3;
                newGhost.targetWindow = -1;
                newGhost.speed = ENEMY_SPEED_BASE * difficultyMultiplier * (0.8f + RandRange(0, 0.4f));
                newGhost.scareTimer = 0.0f;
                newGhost.transparency = 0.7f + RandRange(0, 0.3f);
                newGhost.currentFrame = 0;
                newGhost.animationTimer = 0;
                newGhost.whisperTimer = RandRange(1, 3);
                newGhost.trailTimer = 0.0f;
                newGhost.color = (Color){
                    (unsigned char)(100 + rand() % 155),
                    (unsigned char)(100 + rand() % 155),
                    (unsigned char)(100 + rand() % 155),
                    180
                };
                newGhost.homePosition = newGhost.pos;
                newGhost.isWandering = true;
                
                ghosts.push_back(newGhost);
            }
            
            // Switch to night ambient sound
            if (IsSoundPlaying(dayAmbientSound)) {
                StopSound(dayAmbientSound);
            }
            PlaySound(nightAmbientSound);
            SetSoundVolume(nightAmbientSound, 0.3f);
            
        } else {
            // Day begins
            // Reduce ghost activity during day (but don't remove all)
           campfire.isLit = false;
    
    // Switch to day ambient sound
    if (IsSoundPlaying(nightAmbientSound)) {
        StopSound(nightAmbientSound);
    }
    PlaySound(dayAmbientSound);
    SetSoundVolume(dayAmbientSound, 0.2f);
        }
    }
    
    // Calculate light level (0.0 = dark, 1.0 = light)
    float timeRatio = dayNight.cycleTime / cycleDuration;
    
    if (dayNight.isDaytime) {
        // Day: bright at noon, dim at dawn/dusk
        dayNight.lightLevel = 0.3f + 0.7f * sinf(timeRatio * PI);
    } else {
        // Night: darkest at midnight
        dayNight.lightLevel = 0.1f + 0.2f * (1.0f - fabs(timeRatio - 0.5f) * 2.0f);
    }
    
    // Update ambient color
    if (dayNight.isDaytime) {
        dayNight.ambientColor = ColorLerp(
            (Color){150, 180, 220, 255},
            (Color){255, 255, 255, 255},
            dayNight.lightLevel
        );
    } else {
        dayNight.ambientColor = ColorLerp(
            (Color){30, 30, 60, 255},
            (Color){80, 80, 120, 255},
            dayNight.lightLevel
        );
    }
}







void UpdatePlayerInteraction(float dt) {
    // Check if player is near a tree with wood
    if (IsKeyPressed(KEY_E)) {
        std::vector<Tree>& trees = horrorMap.GetTrees();
        for (auto& tree : trees) {
            if (tree.hasWood && Vector2Distance(player.pos, tree.position) < 50.0f) {
                if (inventory.hasAxe) {
                    // Chop tree with axe
                    inventory.wood += 2 + rand() % 4;
                    PlaySound(treeChopSound);
                } else {
                    // Bare hands (inefficient)
                    inventory.wood += 1;
                    player.panic += 10.0f; // Stress from hard work
                    PlaySound(axeSwingSound);
                }
                
                tree.hasWood = false;
                // Particle effects
                for (int i = 0; i < 5; i++) {
                    Vector2 particlePos = {tree.position.x + RandRange(-10, 10), tree.position.y + RandRange(-10, 10)};
                    CreateParticle(particlePos, (Color){139, 69, 19, 200}, RandRange(2, 4), 
                                 (Vector2){RandRange(-20, 20), RandRange(-30, -10)}, 1.0f);
                }
                break;
            }
        }
        
       std::vector<CoalDeposit>& coalDeposits = horrorMap.GetCoalDeposits();
        for (auto& coal : coalDeposits) {
            if (coal.hasCoal && Vector2Distance(player.pos, coal.position) < 50.0f) {
                if (inventory.hasPickaxe) {
                    // Mine coal
                    inventory.coal += 1 + rand() % 2;
                    coal.hasCoal = false;
                    coal.respawnTimer = 60.0f; // Respawn in 60 seconds
                    
                    PlaySound(coalMineSound);
                    
                    // Create coal dust particles
                    for (int i = 0; i < 8; i++) {
                        Vector2 offset = {RandRange(-15, 15), RandRange(-15, 15)};
                        CreateParticle(coal.position, (Color){50, 50, 50, 255}, 
                                     RandRange(2, 4), offset, 1.0f);
                    }
                    
                    AddScreenShake(0.8f, 0.08f);
                    break;
                }
            }
        }
    }
    
    // Check if player is near grave with money
    if (IsKeyPressed(KEY_E)) {
        for (auto& grave : horrorMap.GetGraves()) {
            if (grave.hasMoney && Vector2Distance(player.pos, grave.position) < 40.0f) {
                // Collect money
                inventory.money += (int)grave.moneyAmount;
                score += (int)grave.moneyAmount * 10;
                grave.hasMoney = false;
                
                PlaySound(moneyCollectSound);
                
                // Create sparkle particles
                for (int i = 0; i < 15; i++) {
                    Vector2 offset = {RandRange(-10, 10), RandRange(-10, 10)};
                    CreateParticle(grave.position, GOLD, 
                                 RandRange(1, 3), {offset.x, -RandRange(20, 50)}, 0.7f);
                }
                break;
            }
        }
    }
    
    // Check if player is near campfire to add fuel
    if (IsKeyPressed(KEY_E) && Vector2Distance(player.pos, campfire.position) < 60.0f) {
        if (inventory.wood > 0 && campfire.fuel < 100.0f) {
            // Add wood to fire
            inventory.wood--;
            campfire.fuel = Clamp(campfire.fuel + 20.0f, 0.0f, 100.0f);
            
            // Chance to level up fire
            if (campfire.fuel > 80.0f && campfire.level < 3) {
                campfire.level++;
                AddScreenShake(2.0f, 0.2f);
                
                // Level up effect
                for (int i = 0; i < 20; i++) {
                    float angle = RandRange(0, PI * 2);
                    Vector2 vel = {cosf(angle) * 80, sinf(angle) * -60};
                    CreateParticle(campfire.position, YELLOW, 
                                 RandRange(2, 5), vel, 1.0f);
                }
            }
        }
        
        if (inventory.coal > 0 && campfire.fuel < 100.0f) {
            // Add coal to fire (more efficient)
            inventory.coal--;
            campfire.fuel = Clamp(campfire.fuel + 30.0f, 0.0f, 100.0f);
            campfire.level = 3; // Coal makes fire strongest
            
            AddScreenShake(1.5f, 0.15f);
        }
    }
}

void UpdateHouseEntryExitClean(float dt) {
    static bool entryKeyPressed = false;
    
    // Use G key for house entry/exit (F is already used for torch)
    if (IsKeyPressed(KEY_G)) {
        if (!entryKeyPressed) {
            entryKeyPressed = true;
            
            float doorDistance = Vector2Distance(player.pos, horrorMap.GetFirePosition());
            
            if (playerInHouse) {
                // Exit house - place at doorway
                player.pos = Vector2{horrorMap.GetHouseBounds().x + horrorMap.GetHouseBounds().width/2, 
                             horrorMap.GetHouseBounds().y + horrorMap.GetHouseBounds().height + 30};
                playerInHouse = false;
            } 
            else if (doorDistance < 100.0f) {
                // Enter house - only if close to center/fire
                player.pos = horrorMap.GetFirePosition();
                playerInHouse = true;
            }
        }
    } else {
        entryKeyPressed = false;
    }
    
    // Keep player inside house bounds when inside
    if (playerInHouse) {
        player.pos.x = Clamp(player.pos.x, 
                           horrorMap.GetHouseBounds().x + 50, 
                           horrorMap.GetHouseBounds().x + horrorMap.GetHouseBounds().width - 50);
        player.pos.y = Clamp(player.pos.y, 
                           horrorMap.GetHouseBounds().y + 50, 
                           horrorMap.GetHouseBounds().y + horrorMap.GetHouseBounds().height - 50);
    }
}


// ==================== UI HELPER FUNCTIONS ====================

void ShowItemPickup(int type, int amount) {
    UIState::ItemPickup pickup;
    pickup.type = type;
    pickup.amount = amount;
    pickup.timer = 3.0f; // Show for 3 seconds
    pickup.position = {SCREEN_W/2.0f, SCREEN_H - 100.0f + (uiState.itemPickups.size() * 30.0f)};
    uiState.itemPickups.push_back(pickup);
    
    #ifdef _DEBUG
    printf("[UI] Showing pickup: type=%d, amount=%d\n", type, amount);
    #endif
}

void ShowZoneName(const std::string& name, Color color) {
    uiState.currentZoneName = name;
    uiState.zoneColor = color;
    uiState.zoneDisplayTimer = 3.0f; // Show for 3 seconds
    
    #ifdef _DEBUG
    printf("[UI] Showing zone: %s\n", name.c_str());
    #endif
}

void ShowInteractionHint(const std::string& hint) {
    uiState.currentInteractionHint = hint;
    uiState.interactionHintTimer = 2.0f; // Show for 2 seconds
}

void UpdateUIState(float dt) {
    // Update pulses
    uiState.healthPulse += dt * 2.0f;
    uiState.torchPulse += dt * 3.0f;
    uiState.panicPulse += dt * 4.0f;
    
    // Update zone display timer
    if (uiState.zoneDisplayTimer > 0.0f) {
        uiState.zoneDisplayTimer -= dt;
        if (uiState.zoneDisplayTimer < 0.0f) {
            uiState.zoneDisplayTimer = 0.0f;
            uiState.currentZoneName = "";
        }
    }
    
    // Update interaction hint timer
    if (uiState.interactionHintTimer > 0.0f) {
        uiState.interactionHintTimer -= dt;
        if (uiState.interactionHintTimer < 0.0f) {
            uiState.interactionHintTimer = 0.0f;
            uiState.currentInteractionHint = "";
        }
    }
    
    // Update item pickups
    for (auto it = uiState.itemPickups.begin(); it != uiState.itemPickups.end();) {
        it->timer -= dt;
        if (it->timer <= 0.0f) {
            it = uiState.itemPickups.erase(it);
        } else {
            // Float upward
            it->position.y -= 20.0f * dt;
            ++it;
        }
    }
    
    // Update panic screen shake
    if (player.panic > 50.0f) {
        float panicLevel = (player.panic - 50.0f) / 50.0f;
        uiState.panicShake = sinf(GetTime() * 8.0f) * 3.0f * panicLevel;
    } else {
        uiState.panicShake *= 0.9f; // Dampen
    }
}


void UpdatePlayer(float dt) {
    static float lastMoveTime = 0.0f;
    static Vector2 lastValidPosition = player.pos;


    // ==================== SAFETY CHECK ====================
    // Validate player position before any updates
    if (player.pos.x < 0 || player.pos.x > WORLD_W || 
        player.pos.y < 0 || player.pos.y > WORLD_H) {
        printf("[WARNING] Player position invalid: (%.1f, %.1f). Resetting to last valid position.\n", 
               player.pos.x, player.pos.y);
        player.pos = lastValidPosition;
    }
    // ==================== STEP 1: INPUT PROCESSING ====================
    Vector2 movementInput = {0, 0};
    
    // Keyboard input
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) movementInput.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) movementInput.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) movementInput.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) movementInput.x += 1.0f;
    
    // Mobile input
    if (isMobile && Vector2Length(joystickInput) > 0.1f) {
        movementInput = joystickInput;
    }
    
    // ==================== STEP 2: NORMALIZE INPUT ====================
    bool hasInput = (Vector2Length(movementInput) > 0.1f);
    
    if (hasInput) {
        // Normalize diagonal movement
        if (Vector2Length(movementInput) > 1.0f) {
            movementInput = Vector2Normalize(movementInput);
        }
        player.isMoving = true;
        lastMoveTime = GetTime();
    } else {
        player.isMoving = false;


    }
        if (IsKeyPressed(KEY_TAB)) {
        TogglePlayerSkin();
    }
    
    // ==================== STEP 3: SPEED CALCULATION ====================
    float baseSpeed = PLAYER_SPEED_BASE * player.speedMultiplier;
    
    // Panic reduces speed
    if (player.panic > 50.0f) {
        float panicEffect = 1.0f - ((player.panic - 50.0f) / 100.0f);
        baseSpeed *= Clamp(panicEffect, 0.5f, 1.0f);
    }
    
    // Terrain modifiers based on current horror zone
    float terrainModifier = 1.0f;
    
    // Use HorrorZone enum values for comparison
    if (currentZone == ZONE_TWISTING_FOREST || 
        currentZone == ZONE_DENSE_THICKET || 
        currentZone == ZONE_BLOOD_GROVE) {
        terrainModifier = 0.8f;
    }
    else if (currentZone == ZONE_ACTIVE_GRAVEYARD || 
             currentZone == ZONE_TRAP_FIELD) {
        terrainModifier = 0.7f;
    }
    else if (currentZone == ZONE_DROWNED_LAKE) {
        terrainModifier = 0.4f;
    }
    else if (currentZone == ZONE_COAL_MINE_SHAFT) {
        terrainModifier = 0.9f;
    }
    else if (playerInHouse) {
        terrainModifier = 1.2f; // Faster in house
    }
    
    float finalSpeed = baseSpeed * terrainModifier;
    
    // ==================== STEP 4: MOVEMENT CALCULATION ====================
    Vector2 desiredVelocity = {
        movementInput.x * finalSpeed,
        movementInput.y * finalSpeed
    };
    
    Vector2 targetPosition = {
        player.pos.x + desiredVelocity.x * dt,
        player.pos.y + desiredVelocity.y * dt
    };
    
    // ==================== STEP 5: COLLISION SYSTEM ====================
    Vector2 finalPosition = targetPosition;
    // Around line 1046 - in UpdatePlayer()
float playerRadius = PLAYER_RADIUS;  // Use constant
    
    // 1. WORLD BOUNDS (always first)
    if (targetPosition.x < playerRadius) finalPosition.x = playerRadius;
    if (targetPosition.x > WORLD_W - playerRadius) finalPosition.x = WORLD_W - playerRadius;
    if (targetPosition.y < playerRadius) finalPosition.y = playerRadius;
    if (targetPosition.y > WORLD_H - playerRadius) finalPosition.y = WORLD_H - playerRadius;
    #if DEBUG_TELEPORTATION
static int collisionDebugFrame = 0;
collisionDebugFrame++;

if (collisionDebugFrame < 10) { // First 10 frames
    printf("[COLLISION DEBUG] Frame %d:\n", collisionDebugFrame);
    printf("  playerInHouse: %s\n", playerInHouse ? "YES" : "NO");
    printf("  player.pos: (%.1f, %.1f)\n", player.pos.x, player.pos.y);
    printf("  finalPosition: (%.1f, %.1f)\n", finalPosition.x, finalPosition.y);
    printf("  IsPositionWalkable: %s\n", 
           horrorMap.IsPositionWalkable(finalPosition) ? "YES" : "NO");
    printf("  lastValidPosition: (%.1f, %.1f)\n", 
           lastValidPosition.x, lastValidPosition.y);
}
#endif
    // 2. HOUSE WALLS (if inside house)
    // 2. HOUSE WALL COLLISION (ABSOLUTE BOUNDARY)
// 2. HOUSE WALL COLLISION WITH EXIT POINTS
if (playerInHouse) {
    Rectangle innerBounds = horrorMap.GetInnerHouseBounds();
    
    // Check if player is trying to exit through a valid exit point
    bool tryingToExit = false;
    
    // Check if player is near an exit (door/window) and moving toward it
    for (auto& window : windows) {
        float distanceToWindow = Vector2Distance(player.pos, window.position);
        if (distanceToWindow < 80.0f) {
            // Player is near a window - could be an exit point
            tryingToExit = true;
            break;
        }
    }
    
    // Also check center of each wall as potential door
    Vector2 centerTop = {innerBounds.x + innerBounds.width/2, innerBounds.y};
    Vector2 centerBottom = {innerBounds.x + innerBounds.width/2, innerBounds.y + innerBounds.height};
    Vector2 centerLeft = {innerBounds.x, innerBounds.y + innerBounds.height/2};
    Vector2 centerRight = {innerBounds.x + innerBounds.width, innerBounds.y + innerBounds.height/2};
    
    float doorDistance = 50.0f;
    if (Vector2Distance(player.pos, centerTop) < doorDistance ||
        Vector2Distance(player.pos, centerBottom) < doorDistance ||
        Vector2Distance(player.pos, centerLeft) < doorDistance ||
        Vector2Distance(player.pos, centerRight) < doorDistance) {
        tryingToExit = true;
    }
    
    if (!tryingToExit) {
        // Normal boundary clamping - can't cross walls
        const float BOUNDARY_BUFFER = 5.0f;
        
        if (finalPosition.x < innerBounds.x + BOUNDARY_BUFFER) 
            finalPosition.x = innerBounds.x + BOUNDARY_BUFFER;
        if (finalPosition.x > innerBounds.x + innerBounds.width - BOUNDARY_BUFFER) 
            finalPosition.x = innerBounds.x + innerBounds.width - BOUNDARY_BUFFER;
        if (finalPosition.y < innerBounds.y + BOUNDARY_BUFFER) 
            finalPosition.y = innerBounds.y + BOUNDARY_BUFFER;
        if (finalPosition.y > innerBounds.y + innerBounds.height - BOUNDARY_BUFFER) 
            finalPosition.y = innerBounds.y + innerBounds.height - BOUNDARY_BUFFER;
    }
    // If tryingToExit is true, allow movement through boundary
    // (playerInHouse will become false when player crosses boundary)
}
    
if (!horrorMap.IsPositionWalkable(finalPosition)) {
    Vector2 delta = Vector2Subtract(finalPosition, lastValidPosition);
    float len = Vector2Length(delta);

    // 🚨 CRITICAL GUARD: prevent zero-length normalization
    if (len > 0.001f) {
        delta = Vector2Scale(delta, 1.0f / len); // manual normalize
        finalPosition = Vector2Add(lastValidPosition, Vector2Scale(delta, 5.0f));
    } else {
        // No movement → stay where you are
        finalPosition = lastValidPosition;
    }
} else {
    lastValidPosition = finalPosition;
}


    
    // 4. TREE COLLISIONS
    for (auto& tree : horrorMap.GetTrees()) {
        if (tree.hasWood) {
            float treeRadius = 25.0f;
            float minDistance = playerRadius + treeRadius;
            float actualDistance = Vector2Distance(finalPosition, tree.position);
            
            if (actualDistance < minDistance) {
                // Calculate push vector
                Vector2 pushDir = Vector2Normalize(Vector2Subtract(finalPosition, tree.position));
                float overlap = minDistance - actualDistance;
                
                // Smooth push away
                finalPosition.x += pushDir.x * overlap * 1.1f;
                finalPosition.y += pushDir.y * overlap * 1.1f;
            }
        }
    }




for (const auto& well : horrorMap.GetWells()) {
    float distanceToWell = Vector2Distance(finalPosition, well.position);
    if (distanceToWell < well.radius + PLAYER_RADIUS) {
        // Push player away from well
        Vector2 pushDir = Vector2Normalize(Vector2Subtract(finalPosition, well.position));
        finalPosition.x += pushDir.x * 5.0f;
        finalPosition.y += pushDir.y * 5.0f;
    }
}



        // 6. FURNITURE COLLISIONS
    for (auto& furn : furniture) {
        float furnitureRadius = 25.0f * 0.75f; // Match visual scale
        float minDistance = playerRadius + furnitureRadius;
        float actualDistance = Vector2Distance(finalPosition, furn.position);
        
        if (actualDistance < minDistance) {
            // Calculate push vector
            Vector2 pushDir = Vector2Normalize(Vector2Subtract(finalPosition, furn.position));
            float overlap = minDistance - actualDistance;
            
            // Gentle push away (furniture is movable)
            finalPosition.x += pushDir.x * overlap * 0.8f;
            finalPosition.y += pushDir.y * overlap * 0.8f;
            
            // Slight furniture movement (realistic)
            furn.position.x -= pushDir.x * overlap * 0.2f;
            furn.position.y -= pushDir.y * overlap * 0.2f;
            
            // If furniture is haunted, increase panic
            if (furn.isHaunted && actualDistance < 30.0f) {
                player.panic = Min(player.panic + 5.0f * dt * 60.0f, 100.0f);
                
                // Visual effect
                if (rand() % 100 < 20 * dt * 60.0f) {
                    CreateParticle(furn.position,
                                 (Color){255, 100, 100, 200},
                                 RandRange(2, 4),
                                 pushDir,
                                 0.5f);
                }
            }
        }
    }


// ==================== COAL DEPOSIT INTERACTION ====================
    
    if ((IsKeyPressed(KEY_E) || (isMobile && torchButtonPressed))) {
        // Check for coal deposits
        std::vector<CoalDeposit>& coalDeposits = horrorMap.GetCoalDeposits();
        for (auto& coal : coalDeposits) {
            if (coal.hasCoal && Vector2Distance(player.pos, coal.position) < 50.0f) {
                if (inventory.hasPickaxe) {
                    // Mine coal
                    int coalGained = 1 + rand() % 2;
                    inventory.coal += coalGained;
                    ShowItemPickup(1, coalGained);
                    coal.hasCoal = false;
                    coal.respawnTimer = 60.0f;
                    
                    PlaySound(coalMineSound);
                    
                    // Create coal dust particles
                    for (int i = 0; i < 8; i++) {
                        Vector2 offset = {RandRange(-15, 15), RandRange(-15, 15)};
                        CreateParticle(coal.position, (Color){50, 50, 50, 255}, 
                                     RandRange(2, 4), offset, 1.0f);
                    }
                    
                    AddScreenShake(0.8f, 0.08f);
                    
                    // Reset interaction timer to prevent rapid mining
                   float interactionTimer = 0.0f;
                    break;
                } else {
                    // Player doesn't have pickaxe - show message
                    if (popupTimer <= 0.0f) {
                        popupMessage = "NEED PICKAXE TO MINE";
                        popupTimer = 2.0f;
                    }
                }
            }
        }
    }
    
    // 5. GRAVE COLLISIONS
    for (auto& grave : horrorMap.GetGraves()) {
        if (grave.hasMoney) {
            float graveRadius = 20.0f;
            float minDistance = playerRadius + graveRadius;
            float actualDistance = Vector2Distance(finalPosition, grave.position);
            
            if (actualDistance < minDistance) {
                Vector2 pushDir = Vector2Normalize(Vector2Subtract(finalPosition, grave.position));
                float overlap = minDistance - actualDistance;
                finalPosition.x += pushDir.x * overlap * 1.1f;
                finalPosition.y += pushDir.y * overlap * 1.1f;
            }
        }
    }
    
    // ==================== STEP 6: APPLY MOVEMENT ====================
    player.pos = finalPosition;
    
    // ==================== STEP 7: ANIMATION & DIRECTION ====================
    if (hasInput) {
        // Determine facing direction and animation
        float deadzone = 0.1f;
        
        if (fabs(movementInput.x) > deadzone || fabs(movementInput.y) > deadzone) {
            if (fabs(movementInput.x) > fabs(movementInput.y)) {
                // Horizontal movement
                if (movementInput.x > 0) {
                    playerAnimator.Play(playerAnims.Get(PLAYER_WALK_RIGHT));
                    player.direction = 2; // Right
                } else {
                    playerAnimator.Play(playerAnims.Get(PLAYER_WALK_LEFT));
                    player.direction = 1; // Left
                }
            } else {
                // Vertical movement
                if (movementInput.y > 0) {
                    playerAnimator.Play(playerAnims.Get(PLAYER_WALK_DOWN));
                    player.direction = 0; // Down
                } else {
                    playerAnimator.Play(playerAnims.Get(PLAYER_WALK_UP));
                    player.direction = 3; // Up
                }
            }
        }
        
        // Update animator
        playerAnimator.Update(dt);
        
        // Get current frame from animator
        int frameIndex = playerAnimator.GetCurrentFrame();
        player.currentFrame = frameIndex % 15; // 15 total frames in 750x50 sheet
        
        // Footstep particles and sound
        static float footstepTimer = 0.0f;
        footstepTimer += dt;
        
        if (footstepTimer > 0.3f / terrainModifier) {
            footstepTimer = 0.0f;
            
            // Create footstep particles
            Color particleColor;
            if (playerInHouse) {
                particleColor = (Color){120, 100, 80, 180}; // Indoor dust
            } else if (currentZone == ZONE_ACTIVE_GRAVEYARD) {
                particleColor = (Color){80, 60, 40, 150}; // Grave dirt
            } else if (currentZone == ZONE_DROWNED_LAKE) {
                particleColor = (Color){100, 150, 200, 120}; // Water splash
            } else {
                particleColor = (Color){100, 100, 100, 150}; // Regular dust
            }
            
            Vector2 particlePos = {
                player.pos.x + RandRange(-8, 8),
                player.pos.y + RandRange(-8, 8)
            };
            
            Vector2 particleVel = Vector2Scale(Vector2Normalize(movementInput), -30.0f);
            particleVel.x += RandRange(-5, 5);
            particleVel.y += RandRange(-5, 5);
            
            CreateParticle(particlePos, particleColor, RandRange(2, 4), particleVel, 0.6f);
        }
    } else {
        // Idle animation
        playerAnimator.Play(playerAnims.Get(PLAYER_IDLE));
        playerAnimator.Update(dt);
        int frameIndex = playerAnimator.GetCurrentFrame();
        player.currentFrame = frameIndex % 15;
    }
    
    // ==================== STEP 8: TORCH DIRECTION ====================
    if (!isMobile) {
        Vector2 mouseWorldPos = GetScreenToWorld2D(GetMousePosition(), camera);
        Vector2 direction = Vector2Subtract(mouseWorldPos, player.pos);
        if (Vector2Length(direction) > 10.0f) {
            player.angle = atan2f(direction.y, direction.x);
        }
    } else if (hasInput) {
        player.angle = atan2f(movementInput.y, movementInput.x);
    }
    
    // ==================== STEP 9: TORCH BATTERY ====================
    if (torch.isOn) {
        float drainRate = TORCH_DRAIN_RATE / (upgrades.longerTorchBattery.purchased ? 1.5f : 1.0f);
        player.torchCharge -= drainRate * dt;
        
        if (player.torchCharge <= 0.0f) {
            player.torchCharge = 0.0f;
            torch.isOn = false;
        }
        
        // Dynamic torch radius
        float chargeRatio = player.torchCharge / 100.0f;
        torch.lightRadius = torch.maxRadius * chargeRatio;
        
        // Flicker at low charge
        if (player.torchCharge < 30.0f) {
            float flicker = 0.7f + sinf(GetTime() * 10.0f) * 0.3f;
            torch.lightRadius *= flicker;
        }
    }
    
    // In UpdatePlayer() function, near the torch charging section (after line 2575):
// Add health regeneration when near campfire:

// Health regeneration near fire (only when player is safe)
float distanceToFire = Vector2Distance(player.pos, campfire.position);
if (distanceToFire < 120.0f && playerInHouse && campfire.isLit && player.health < 100.0f) {
    float healRate = 15.0f * dt; // 15 health per second
    player.health += healRate;
    player.health = Clamp(player.health, 0.0f, 100.0f);
    
    // Visual healing effect occasionally
    if (rand() % 100 < 5 && player.health < 90.0f) {
        Vector2 healPos = {
            player.pos.x + RandRange(-10, 10),
            player.pos.y + RandRange(-10, 10)
        };
        CreateParticle(healPos, GREEN, 
                     RandRange(3, 6), 
                     (Vector2){0, -RandRange(20, 40)}, 
                     0.7f);
    }
}

    // Torch charging near fire
    if (distanceToFire < 120.0f && player.torchCharge < 100.0f && campfire.isLit) {
        float chargeRate = TORCH_CHARGE_RATE * (1.0f - (distanceToFire / 120.0f));
        player.torchCharge += chargeRate * dt;
        player.torchCharge = Clamp(player.torchCharge, 0.0f, 100.0f);
        
        // Visual feedback
        if (rand() % 100 < 10) {
            Vector2 particlePos = {
                campfire.position.x + RandRange(-10, 10),
                campfire.position.y + RandRange(-10, 10)
            };
            CreateParticle(particlePos, YELLOW, 8.0f, 
                          Vector2Subtract(player.pos, campfire.position), 
                          0.5f);
        }
    }
    
    // ==================== STEP 10: PANIC SYSTEM ====================
    float panicRecovery = 15.0f * dt;
    
    if (playerInHouse) {
        panicRecovery *= 3.0f; // 3x faster in house
    } else if (distanceToFire < campfire.safetyRadius) {
        panicRecovery *= 2.0f; // 2x faster near fire
    }
    
    player.panic = Clamp(player.panic - panicRecovery, 0.0f, 100.0f);
    
    // Panic increase from being in dangerous zones
    if (!playerInHouse) {
        float zonePanicMultiplier = 1.0f;
        
        switch(currentZone) {
            case ZONE_ACTIVE_GRAVEYARD:
                zonePanicMultiplier = 2.0f;
                break;
            case ZONE_TRAP_FIELD:
            case ZONE_CIRCULAR_MAZE:
                zonePanicMultiplier = 1.8f;
                break;
            case ZONE_BLOOD_GROVE:
            case ZONE_DROWNED_LAKE:
                zonePanicMultiplier = 1.5f;
                break;
            case ZONE_TWISTING_FOREST:
            case ZONE_DENSE_THICKET:
                zonePanicMultiplier = 1.2f;
                break;
            default:
                zonePanicMultiplier = 1.0f;
        }
        
        if (!dayNight.isDaytime) {
            zonePanicMultiplier *= 1.5f;
        }
        
        player.panic += 0.5f * dt * zonePanicMultiplier;
    }
    
    // Panic increase from ghosts
    if (!dayNight.isDaytime && !playerInHouse) {
        float distanceToNearestGhost = FLT_MAX;
        for (auto& ghost : ghosts) {
            if (ghost.active && ghost.visible) {
                float dist = Vector2Distance(player.pos, ghost.pos);
                if (dist < distanceToNearestGhost) {
                    distanceToNearestGhost = dist;
                }
            }
        }
        
        if (distanceToNearestGhost < 200.0f) {
            float panicIncrease = (200.0f - distanceToNearestGhost) / 200.0f * 20.0f * dt;
            player.panic = Clamp(player.panic + panicIncrease, 0.0f, 100.0f);
        }
    }
    
    // ==================== STEP 11: HORROR EFFECTS ====================
    if (player.panic > 70.0f) {
        // Camera shake at high panic
        float shakeIntensity = (player.panic - 70.0f) / 30.0f;
        camera.target.x += sinf(GetTime() * 30.0f) * shakeIntensity * 2.0f;
        camera.target.y += cosf(GetTime() * 25.0f) * shakeIntensity * 2.0f;
        
        // Breathing effect
        player.breathTimer += dt;
        if (player.breathTimer > 0.5f) {
            player.breathTimer = 0.0f;
            
            // Create breath particles
            Vector2 breathPos = {
                player.pos.x + RandRange(-5, 5),
                player.pos.y - 10
            };
            Vector2 breathVel = {
                RandRange(-10, 10),
                -RandRange(30, 50)
            };
            
            CreateParticle(breathPos, 
                          (Color){200, 220, 255, 150}, 
                          RandRange(3, 6), 
                          breathVel, 
                          1.0f);
        }
    }
    



    // ==================== STEP 12: RESOURCE INTERACTION ====================
static float interactionTimer = 0.0f;
interactionTimer += dt;

if ((IsKeyPressed(KEY_E) || (isMobile && torchButtonPressed)) && interactionTimer > 0.3f) {
    interactionTimer = 0.0f;
    
    bool interacted = false;
    
    // Check for nearby trees (WOOD)
    for (auto& tree : horrorMap.GetTrees()) {
        if (tree.hasWood && !tree.animated && Vector2Distance(player.pos, tree.position) < 50.0f) {
            int woodGained = 0;
            if (inventory.hasAxe) {
                woodGained = 2 + rand() % 4;
                inventory.wood += woodGained;
                ShowItemPickup(0, woodGained);
                PlaySound(treeChopSound);
            } else {
                woodGained = 1;
                inventory.wood += woodGained;
                player.panic += 10.0f;
                ShowItemPickup(0, woodGained);
                PlaySound(treeChopSound);
            }



            
            tree.hasWood = false;
            
            // Particle effects
            for (int i = 0; i < 5; i++) {
                Vector2 particlePos = {
                    tree.position.x + RandRange(-10, 10), 
                    tree.position.y + RandRange(-10, 10)
                };
                CreateParticle(particlePos, 
                              (Color){139, 69, 19, 200}, 
                              RandRange(2, 4), 
                              (Vector2){RandRange(-20, 20), RandRange(-30, -10)}, 
                              1.0f);
            }
            
            interacted = true;
            break;
        }

    }
    
    // Check for grave money
    if (!interacted) {
        for (auto& grave : horrorMap.GetGraves()) {
            if (grave.hasMoney && Vector2Distance(player.pos, grave.position) < 40.0f) {
                int moneyGained = (int)grave.moneyAmount;
                inventory.money += moneyGained;
                score += moneyGained * 10;
                ShowItemPickup(2, moneyGained);
                grave.hasMoney = false;
                
                PlaySound(moneyCollectSound);
                
                // Create sparkle particles
                for (int i = 0; i < 15; i++) {
                    Vector2 offset = {RandRange(-10, 10), RandRange(-10, 10)};
                    CreateParticle(grave.position, GOLD, 
                                 RandRange(1, 3), {offset.x, -RandRange(20, 50)}, 0.7f);
                }
                
                interacted = true;
                break;
            }
        }
    }
    
    // Check for regular resources
    if (!interacted) {
        for (auto& resource : horrorMap.GetResources()) {
            if (!resource.collected && Vector2Distance(player.pos, resource.position) < 40.0f) {
                int amount = (int)resource.amount;
                
                switch(resource.type) {
                    case 0: // Wood
                        inventory.wood += amount;
                        ShowItemPickup(0, amount);
                        break;
                    case 1: // Coal
                        inventory.coal += amount;
                        ShowItemPickup(1, amount);
                        break;
                    case 2: // Money
                        inventory.money += amount;
                        ShowItemPickup(2, amount);
                        break;
                }
                
                resource.collected = true;
                PlaySound(moneyCollectSound);
                interacted = true;
                break;
            }
        }
    }
}








// ==================== CHEST INTERACTION ====================
// Find where you have other E key interactions, and ADD this:

// Check for nearby chests (type 5)
for (auto& furn : furniture) {
    if (furn.type == 5) {  // Only chests
        float distance = Vector2Distance(player.pos, furn.position);
        
        if (distance < 50.0f && playerInHouse) {
            // Show interaction hint
            if (IsKeyPressed(KEY_E)) {
                if (!furn.isOpen) {
                    // Open chest
                    furn.isOpen = true;
                    
                    #ifdef _DEBUG
                    printf("[CHEST] Opened at (%.0f, %.0f)\n", 
                           furn.position.x, furn.position.y);
                    #endif
                    
                    // Deposit wood if player has any
                    if (inventory.wood > 0 && furn.storedWood < 20) {  // Max 20 wood per chest
                        int woodToStore = Min(inventory.wood, 5);  // Store up to 5 at once
                        furn.storedWood += woodToStore;
                        inventory.wood -= woodToStore;
                        
                        #ifdef _DEBUG
                        printf("[CHEST] Stored %d wood (total: %d)\n", 
                               woodToStore, furn.storedWood);
                        #endif
                        
                        // Visual feedback
                        for (int i = 0; i < woodToStore * 2; i++) {
                            CreateParticle(furn.position,
                                         (Color){139, 69, 19, 200},
                                         RandRange(2, 4),
                                         (Vector2){RandRange(-10, 10), RandRange(-20, -5)},
                                         0.8f);
                        }
                        
                        // Sound effect (use tree chop sound for now)
                        PlaySound(treeChopSound);
                        SetSoundVolume(treeChopSound, 0.3f);
                    }
                    
                    // Withdraw wood if E is held with Shift
                    if (IsKeyDown(KEY_LEFT_SHIFT) && furn.storedWood > 0) {
                        int woodToTake = Min(furn.storedWood, 5);  // Take up to 5
                        furn.storedWood -= woodToTake;
                        inventory.wood += woodToTake;
                        
                        #ifdef _DEBUG
                        printf("[CHEST] Withdrew %d wood (remaining: %d)\n", 
                               woodToTake, furn.storedWood);
                        #endif
                        
                        // Visual feedback
                        for (int i = 0; i < woodToTake * 2; i++) {
                            CreateParticle(furn.position,
                                         (Color){220, 180, 100, 200},
                                         RandRange(2, 4),
                                         (Vector2){RandRange(-10, 10), RandRange(5, 20)},
                                         0.8f);
                        }
                    }
                } else {
                    // Close chest
                    furn.isOpen = false;
                }
            }
            
            // Update chest animation
            if (furn.isOpen && furn.openProgress < 1.0f) {
                furn.openProgress += dt * 4.0f;
                if (furn.openProgress > 1.0f) furn.openProgress = 1.0f;
            } else if (!furn.isOpen && furn.openProgress > 0.0f) {
                furn.openProgress -= dt * 4.0f;
                if (furn.openProgress < 0.0f) furn.openProgress = 0.0f;
            }
        }
    }
}












    
    // ==================== STEP 13: UPDATE PLAYER STATE ====================
    player.vel = Vector2Scale(Vector2Subtract(finalPosition, player.pos), 1.0f/dt);
    
    // Clamp panic
    player.panic = Clamp(player.panic, 0.0f, 100.0f);
    
    // Update camera target for smooth following
    camera.target.x = Lerp(camera.target.x, player.pos.x, 5.0f * dt);
    camera.target.y = Lerp(camera.target.y, player.pos.y, 5.0f * dt);


    // ==================== WINDOW CLOSING CHECK (IN PLAYER UPDATE) ====================
// This ensures windows close reliably when player is near
if (playerInHouse && !dayNight.isDaytime) {
    const float WINDOW_CLOSE_RADIUS = 80.0f; // Increased radius
    
    for (int i = 0; i < (int)windows.size(); i++) {
        Window &w = windows[i];
        
        // Only close normal windows that are open enough
        if (w.open && !w.isBroken && w.openProgress > 0.3f) {
            float distance = Vector2Distance(player.pos, w.position);
            
            if (distance < WINDOW_CLOSE_RADIUS) {
                // Close the window immediately
                w.open = false;
                
                // Simple particle feedback
                CreateParticle(w.position, 
                             (Color){100, 150, 255, 200}, 
                             5.0f, 
                             (Vector2){0, 0}, 
                             0.7f);
                
                // Update stats (but avoid double counting)
                static int lastClosedWindowIndex = -1;
                if (lastClosedWindowIndex != i) {
                    windowsClosed++;
                    score += 25;
                    lastClosedWindowIndex = i;
                }
                
                #ifdef _DEBUG
                static int closeDebugCount = 0;
                closeDebugCount++;
                if (closeDebugCount % 20 == 0) {
                    printf("[PLAYER-WINDOW] Player closed window %d (distance: %.1f)\n", 
                           i, distance);
                }
                #endif
                
                break; // Close only one window per frame
            }
        }
    }
}

}

void UpdateTrapAreaSystem(float dt) {
    // ==================== UPDATE PLAYER SHIELD ====================
    if (playerShield.active) {
        playerShield.timer -= dt;
        playerShield.pulsePhase += dt * 5.0f;
        
        if (playerShield.timer <= 0.0f) {
            playerShield.active = false;
            playerShield.timer = 0.0f;
        }
    }
    
    // ==================== UPDATE TRAP KEY ====================
    if (!trapKey.collected) {
        // Key collection check
        float distanceToKey = Vector2Distance(player.pos, trapKey.position);
        const float KEY_COLLECT_RADIUS = 25.0f;
        
        if (distanceToKey < KEY_COLLECT_RADIUS) {
            trapKey.collected = true;
            trapArea.unlocked = true;
            trapArea.rescuedNPCCount = 0;

            
            // Score bonus
            score += 50;
            
            // Visual effect
            for (int i = 0; i < 20; i++) {
                float angle = (float)i / 20.0f * PI * 2;
                Vector2 particlePos = {
                    trapKey.position.x + cosf(angle) * 15,
                    trapKey.position.y + sinf(angle) * 15
                };
                Vector2 particleVel = {
                    cosf(angle) * 40.0f,
                    sinf(angle) * 40.0f
                };
                CreateParticle(particlePos, GOLD, 
                             RandRange(2, 4), particleVel, 1.0f);
            }
            
            // Sound effect (use money sound for now)
            if (IsSoundReady(moneyCollectSound)) {
                PlaySound(moneyCollectSound);
                SetSoundVolume(moneyCollectSound, 0.5f);
            }
            
            // Screen shake
            AddScreenShake(0.3f, 0.05f);
            
            #ifdef _DEBUG
            printf("[TRAP] Key collected! Trap area unlocked.\n");
            #endif
        }
    } else {
        // Key respawn timer
        trapKey.respawnTimer += dt;
        if (trapKey.respawnTimer >= KEY_RESPAWN_TIME) {
            SpawnTrapKey();
        }
    }
    
    // ==================== UPDATE TRAPPED NPCS ====================

// NOTE:
// trapArea.unlocked and trapArea.rescuedNPCCount
// MUST be initialized elsewhere (e.g. on key pickup or game start)
// DO NOT reset them here

for (auto& npc : trappedNPCs)
{
    // ---------------- NPC RESPAWN ----------------
    if (!npc.active)
    {
        npc.respawnTimer += dt;

        if (npc.respawnTimer >= NPC_RESPAWN_TIME)
        {
            npc.active = true;
            npc.respawnTimer = 0.0f;
        }

        continue; // Skip rescue logic for inactive NPC
    }

    // ---------------- RESCUE CHECK ----------------
    if (!trapArea.unlocked)
        continue;

    if (trapArea.rescuedNPCCount >= 3)
        continue;

    float distanceToNPC = Vector2Distance(player.pos, npc.position);
    const float NPC_RESCUE_RADIUS = 30.0f;

    if (distanceToNPC >= NPC_RESCUE_RADIUS)
        continue;

    // ================== RESCUE NPC ==================

    trapArea.rescuedNPCCount++;

    npc.active = false;
    npc.respawnTimer = 0.0f;

    // Lock trap after 3 rescues
    if (trapArea.rescuedNPCCount >= 3)
    {
        trapArea.unlocked = false;
    }

    // ---------------- UI FEEDBACK ----------------
    popupMessage = "NPC RESCUED!";
    popupTimer  = 2.5f;

    // ---------------- REWARDS ----------------
    score += 100;
    upgradePoints += 1;

    // ---------------- SHIELD ----------------
    playerShield.active = true;
    playerShield.timer = SHIELD_DURATION;
    playerShield.pulsePhase = 0.0f;

    // ---------------- MAIN HUNTER ANGER ----------------
    for (auto& ghost : ghosts)
    {
        if (ghost.type == GHOST_YARD)
        {
            ghost.aggressionLevel++;
            ghost.aggressionLevel = Min(ghost.aggressionLevel, 5);
            ghost.speed *= 1.1f;

            #ifdef _DEBUG
            printf("[TRAP] MainHunter anger increased to level %d\n",
                   ghost.aggressionLevel);
            #endif

            for (int i = 0; i < 10; i++)
            {
                CreateParticle(
                    ghost.pos,
                    (Color){255, 50, 50, 200},
                    RandRange(2, 4),
                    (Vector2){RandRange(-20, 20), RandRange(-20, 20)},
                    1.0f
                );
            }
        }
    }

    // ---------------- RESCUE PARTICLES ----------------
    for (int i = 0; i < 40; i++)
    {
        float angle = ((float)i / 40.0f) * PI * 2.0f;

        Vector2 particlePos = {
            npc.position.x + cosf(angle) * 20.0f,
            npc.position.y + sinf(angle) * 20.0f
        };

        Vector2 particleVel = {
            cosf(angle) * 50.0f,
            sinf(angle) * 50.0f
        };

        CreateParticle(
            particlePos,
            (Color){150, 150, 150, 200},
            RandRange(2, 4),
            particleVel,
            1.5f
        );
    }

    // ---------------- SMOKE EFFECT ----------------
    for (int i = 0; i < 15; i++)
    {
        Vector2 smokePos = {
            npc.position.x + RandRange(-10, 10),
            npc.position.y + RandRange(-10, 10)
        };

        Vector2 smokeVel = {
            RandRange(-5, 5),
            -RandRange(20, 40)
        };

        CreateParticle(
            smokePos,
            (Color){100, 100, 100, 180},
            RandRange(3, 6),
            smokeVel,
            2.0f
        );
    }

    // ---------------- SCREEN SHAKE ----------------
    AddScreenShake(0.5f, 0.1f);

    // ---------------- SOUND ----------------
    if (IsSoundReady(moneyCollectSound))
    {
        PlaySound(moneyCollectSound);
        SetSoundVolume(moneyCollectSound, 0.6f);
        SetSoundPitch(moneyCollectSound, 1.2f);
    }

    break; // Only ONE NPC rescue per frame
}

    
    // ==================== UPDATE POPUP TIMER ====================
    if (popupTimer > 0.0f) {
        popupTimer -= dt;
        if (popupTimer < 0.0f) popupTimer = 0.0f;
    }
}

// Add this function for trap area collision blocking
void UpdateTrapAreaCollision() {
    // Prevent player from entering trap area without key
    if (!trapArea.unlocked && CheckCollisionPointRec(player.pos, trapArea.bounds)) {
        // Push player out of trap area more forcefully
        Vector2 trapCenter = {
            trapArea.bounds.x + trapArea.bounds.width / 2,
            trapArea.bounds.y + trapArea.bounds.height / 2
        };
        
        Vector2 pushDir = Vector2Normalize(Vector2Subtract(player.pos, trapCenter));
        float pushDistance = 25.0f; 
        
        player.pos.x += pushDir.x * pushDistance;
        player.pos.y += pushDir.y * pushDistance;
        

        if (popupTimer <= 0.0f) {
            popupMessage = "TRAP AREA LOCKED! Find the key first.";
            popupTimer = 2.0f;
        }
    }
}

void DrawRewardPopup() {
    if (!rewardPopupActive) return;

    float alpha = Clamp(rewardPopupTimer / 0.5f, 0, 1);
    float scale = 1.0f + sinf(GetTime() * 6.0f) * 0.05f;

    Rectangle box = {
        VIRTUAL_WIDTH/2 - 180 * scale,
        VIRTUAL_HEIGHT/2 - 70 * scale,
        360 * scale,
        140 * scale
    };

    DrawRectangleRounded(
        box, 0.2f, 8,
        ColorAlpha((Color){20, 10, 30, 230}, alpha)
    );

    DrawText(
        "REWARD RECEIVED!",
        VIRTUAL_WIDTH/2 - MeasureText("REWARD RECEIVED!", 26) / 2,
        box.y + 20,
        26,
        ColorAlpha(GOLD, alpha)
    );

    DrawText(
        rewardPopupText.c_str(),
        VIRTUAL_WIDTH/2 - MeasureText(rewardPopupText.c_str(), 22) / 2,
        box.y + 70,
        22,
        ColorAlpha(rewardPopupColor, alpha)
    );
}


void DrawTrapAreaSystem() {
    // ==================== DRAW TRAP AREA BOUNDS ====================
    // Draw trap area with red outline
    Rectangle trapAreaBounds = { 1800, 900, 300, 300 };
    DrawRectangleLinesEx(trapAreaBounds, 3.0f, 
                        trapArea.unlocked ? ColorAlpha(GREEN, 0.5f) : ColorAlpha(RED, 0.7f));
    
    // Draw "TRAP AREA" text
    const char* areaText = trapArea.unlocked ? "TRAP AREA [UNLOCKED]" : "TRAP AREA [LOCKED]";
    int textWidth = MeasureText(areaText, 16);
    Vector2 textPos = {
        trapArea.bounds.x + trapArea.bounds.width/2 - textWidth/2,
        trapArea.bounds.y - 25
    };
    DrawText(areaText, (int)textPos.x, (int)textPos.y, 16, 
             trapArea.unlocked ? GREEN : RED);
    
    // ==================== DRAW TRAP KEY ====================
    if (!trapKey.collected) {
        Vector2 screenPos = GetWorldToScreen2D(trapKey.position, camera);
        
        // Only draw if on screen
        if (screenPos.x > -50 && screenPos.x < SCREEN_W + 50 &&
            screenPos.y > -50 && screenPos.y < SCREEN_H + 50) {
            
            // Pulsing glow effect
            float pulse = 0.6f + sinf(GetTime() * 3.0f) * 0.4f;
            
            // Outer glow
            DrawCircleV(screenPos, 20, ColorAlpha(GOLD, pulse * 0.3f));
            
            // Key icon
            DrawCircleV(screenPos, 12, ColorAlpha(GOLD, pulse * 0.8f));
            
            // Key symbol
            DrawText("K", (int)screenPos.x - 4, (int)screenPos.y - 8, 16, WHITE);
            
            // Floating text
            const char* keyText = "TRAP KEY";
            int keyTextWidth = MeasureText(keyText, 12);
            DrawText(keyText, (int)screenPos.x - keyTextWidth/2, 
                    (int)screenPos.y - 30, 12, ColorAlpha(GOLD, pulse));
        }
    }
    
    // ==================== DRAW TRAPPED NPCS ====================
for (const auto& npc : trappedNPCs) {
    if (!npc.active) continue;
    
    Vector2 screenPos = GetWorldToScreen2D(npc.position, camera);
    
    // Only draw if on screen
    bool isOnScreen = (
        screenPos.x > -50 && screenPos.x < VIRTUAL_WIDTH + 50 &&
        screenPos.y > -50 && screenPos.y < VIRTUAL_HEIGHT + 50
    );
    
    if (!isOnScreen) continue;
    
    // Visual effects for NPCs
    float pulse = 0.7f + sinf(GetTime() * 3.0f) * 0.3f;
    
    // Outer glow effect
    DrawCircleV(screenPos, 25, ColorAlpha(SKYBLUE, 0.4f * pulse));
    
    // NPC body
    DrawCircleV(screenPos, 20, ColorAlpha(BLUE, 0.8f * pulse));
    
    // NPC face icon
    DrawText("👤", (int)screenPos.x - 10, (int)screenPos.y - 15, 24, WHITE);
    
    // Chains/binding effect (when area is locked)
    if (!trapArea.unlocked) {
        for (int j = 0; j < 4; j++) {
            float angle = (float)j * 90.0f + GetTime() * 45.0f;
            
            Vector2 chainStart = {
                screenPos.x + cosf(DEG2RAD * angle) * 15,
                screenPos.y + sinf(DEG2RAD * angle) * 15
            };
            
            Vector2 chainEnd = {
                screenPos.x + cosf(DEG2RAD * angle) * 25,
                screenPos.y + sinf(DEG2RAD * angle) * 25
            };
            
            DrawLineEx(chainStart, chainEnd, 2.0f, ColorAlpha(DARKGRAY, 0.7f));
        }
        
        // "TRAPPED" text above NPC
        const char* trappedText = "TRAPPED";
        int textWidth = MeasureText(trappedText, 14);
        DrawText(
            trappedText,
            (int)screenPos.x - textWidth / 2,
            (int)screenPos.y - 40,
            14,
            ColorAlpha(RED, pulse)
        );
    }
    
    // Debug position (F3 to show)
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        DrawText(
            TextFormat("(%.0f,%.0f)", npc.position.x, npc.position.y),
            (int)screenPos.x - 30,
            (int)screenPos.y + 25,
            10,
            YELLOW
        );
    }
    #endif
}

// ==================== DRAW PLAYER SHIELD ====================
if (playerShield.active) {
    Vector2 screenPos = GetWorldToScreen2D(player.pos, camera);
    
    // Shield visual effects
    float pulse = 0.5f + sinf(playerShield.pulsePhase) * 0.3f;
    float shieldAlpha = (playerShield.timer / SHIELD_DURATION) * 0.6f;
    
    // Outer shield ring
    DrawRing(
        screenPos,           // Center position
        35,                 // Inner radius
        40,                 // Outer radius
        0,                  // Start angle
        360,                // End angle
        32,                 // Segments
        ColorAlpha(BLUE, shieldAlpha * pulse)
    );
    
    // Inner shield glow
    DrawCircleV(
        screenPos,
        32,
        ColorAlpha(SKYBLUE, shieldAlpha * pulse * 0.2f)
    );
    
    // Shield timer text
    int timeLeft = (int)ceilf(playerShield.timer);
    const char* shieldText = TextFormat("SHIELD: %d", timeLeft);
    
    DrawText(
        shieldText,
        (int)screenPos.x - 30,
        (int)screenPos.y - 55,
        12,
        ColorAlpha(SKYBLUE, pulse)
    );
}
    // ==================== DRAW POPUP MESSAGE ====================
    if (popupTimer > 0.0f) {
        float alpha = Clamp(popupTimer / 0.5f, 0.0f, 1.0f); // Fade in/out
        
        int textWidth = MeasureText(popupMessage.c_str(), 32);
        int textHeight = 40;
        
        // Background
        DrawRectangle(SCREEN_W/2 - textWidth/2 - 20, 100, 
                     textWidth + 40, textHeight, 
                     ColorAlpha((Color){0, 0, 0, 180}, alpha * 0.8f));
        
        // Text with outline
        DrawText(popupMessage.c_str(), SCREEN_W/2 - textWidth/2 + 1, 101 + 1, 
                32, ColorAlpha(BLACK, alpha * 0.5f));
        DrawText(popupMessage.c_str(), SCREEN_W/2 - textWidth/2, 100, 
                32, ColorAlpha(GOLD, alpha));
        
        // Score bonus text
        const char* bonusText = "+100 SCORE | +1 UPGRADE";
        int bonusWidth = MeasureText(bonusText, 18);
        DrawText(bonusText, SCREEN_W/2 - bonusWidth/2, 140, 
                18, ColorAlpha(GREEN, alpha));
    }
}

    




void UpdateGhost(float dt) {
    static float ghostUpdateTimer = 0.0f;
    ghostUpdateTimer += dt;
    if (ghostUpdateTimer < 0.1f) return; // Update every 0.1 seconds for performance
    float fixedDt = 0.1f;
    ghostUpdateTimer = 0.0f;
    
    // ==================== REMOVE ANY GHOST_HUNTER FROM VECTOR ====================
    // Main hunter is handled separately, remove any GHOST_HUNTER from the vector
    for (auto& ghost : ghosts) {
        if (ghost.type == GHOST_HUNTER) {
            ghost.active = false; // Mark for removal
        }
    }
    
    for (auto& ghost : ghosts) {
        if (!ghost.active) continue;
        
        // ==================== ZONE RESTRICTION ====================
        if (ghost.zoneRestricted) {
            if (!CheckCollisionPointRec(ghost.pos, ghost.zoneBounds)) {
                // Return to zone
                Vector2 zoneCenter = {
                    ghost.zoneBounds.x + ghost.zoneBounds.width/2,
                    ghost.zoneBounds.y + ghost.zoneBounds.height/2
                };
                Vector2 toZone = Vector2Normalize(Vector2Subtract(zoneCenter, ghost.pos));
                ghost.vel = toZone;
                ghost.pos.x += ghost.vel.x * ghost.speed * 1.5f * fixedDt;
                ghost.pos.y += ghost.vel.y * ghost.speed * 1.5f * fixedDt;
                continue; // Skip normal behavior when returning to zone
            }
        }
        
        // ==================== GHOST TYPE BEHAVIOR ====================
        ghost.decisionTimer += fixedDt;
        
        switch(ghost.type) {
            case GHOST_BASIC: {
                // Random wandering
                if (ghost.decisionTimer > 4.0f) {
                    ghost.decisionTimer = 0.0f;
                    float angle = RandRange(0, PI * 2);
                    ghost.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
                }
                ghost.pos.x += ghost.vel.x * ghost.speed * fixedDt;
                ghost.pos.y += ghost.vel.y * ghost.speed * fixedDt;
            } break;
            
            case GHOST_GRAVEYARD: {
                // Stay in graveyard, patrol between graves
                UpdateGraveyardWarden(ghost, fixedDt);
            } break;
            
            case GHOST_TRAP: {
                // Protect trap area
                UpdateTrapGuard(ghost, fixedDt);
            } break;
            
            case GHOST_BOSS: {
                // Boss appears only on specific nights
                if (dayNight.currentDay < ghost.requiredNight) {
                    ghost.active = false;
                    continue;
                }
                
                // Chase player with increased speed
                Vector2 toPlayer = Vector2Normalize(Vector2Subtract(player.pos, ghost.pos));
                ghost.vel = toPlayer;
                ghost.pos.x += ghost.vel.x * ghost.speed * 0.8f * fixedDt;
                ghost.pos.y += ghost.vel.y * ghost.speed * 0.8f * fixedDt;
                
                // Special ability - spawn minions
                ghost.specialAbilityTimer += fixedDt;
                if (ghost.specialAbilityTimer > 10.0f && ghosts.size() < MAX_GHOSTS * 2) {
                    ghost.specialAbilityTimer = 0.0f;
                    
                    // Spawn 2-3 basic ghosts
                    for (int i = 0; i < 2 + rand() % 2; i++) {
                        Ghost minion;
                        minion.type = GHOST_BASIC;
                        minion.pos = {
                            ghost.pos.x + RandRange(-50, 50),
                            ghost.pos.y + RandRange(-50, 50)
                        };
                        minion.active = true;
                        minion.visible = true;
                        minion.speed = ENEMY_SPEED_BASE * 0.8f;
                        minion.color = (Color){150, 150, 150, 200};
                        ghosts.push_back(minion);
                    }
                }
            } break;
            
            case GHOST_SHADOW: {
                // Stealth ghost - harder to see
                ghost.transparency = 0.3f + sinf(GetTime() * 2.0f) * 0.2f;
                
                // Move toward player but keep distance
                float distanceToPlayer = Vector2Distance(ghost.pos, player.pos);
                if (distanceToPlayer > 100.0f && distanceToPlayer < 400.0f) {
                    Vector2 toPlayer = Vector2Normalize(Vector2Subtract(player.pos, ghost.pos));
                    ghost.vel = toPlayer;
                    ghost.pos.x += ghost.vel.x * ghost.speed * 0.9f * fixedDt;
                    ghost.pos.y += ghost.vel.y * ghost.speed * 0.9f * fixedDt;
                } else {
                    // Random wandering
                    if (ghost.decisionTimer > 5.0f) {
                        ghost.decisionTimer = 0.0f;
                        float angle = RandRange(0, PI * 2);
                        ghost.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
                    }
                    ghost.pos.x += ghost.vel.x * ghost.speed * fixedDt;
                    ghost.pos.y += ghost.vel.y * ghost.speed * fixedDt;
                }
            } break;
            
            case GHOST_WRAITH: {
                // Fast ghost that can pass through obstacles
                // Chase player directly
                Vector2 toPlayer = Vector2Normalize(Vector2Subtract(player.pos, ghost.pos));
                ghost.vel = toPlayer;
                ghost.pos.x += ghost.vel.x * ghost.speed * 1.5f * fixedDt;
                ghost.pos.y += ghost.vel.y * ghost.speed * 1.5f * fixedDt;
            } break;
            
            case GHOST_ENVIRONMENTAL: {
                // Stay near linked object (well, furniture, etc.)
                if (ghost.linkedObjectType >= 0) {
                    float distanceToObject = Vector2Distance(ghost.pos, ghost.linkedObjectPos);
                    if (distanceToObject > 100.0f) {
                        // Return to object
                        Vector2 toObject = Vector2Normalize(Vector2Subtract(ghost.linkedObjectPos, ghost.pos));
                        ghost.vel = toObject;
                        ghost.pos.x += ghost.vel.x * ghost.speed * 1.2f * fixedDt;
                        ghost.pos.y += ghost.vel.y * ghost.speed * 1.2f * fixedDt;
                    } else {
                        // Orbit around object
                        ghost.decisionTimer += fixedDt * 2.0f;
                        float angle = ghost.decisionTimer;
                        ghost.pos.x = ghost.linkedObjectPos.x + cosf(angle) * 80.0f;
                        ghost.pos.y = ghost.linkedObjectPos.y + sinf(angle) * 80.0f;
                    }
                }
            } break;
            
            default: {
                // Default behavior for other types
                if (ghost.decisionTimer > 3.0f) {
                    ghost.decisionTimer = 0.0f;
                    float angle = RandRange(0, PI * 2);
                    ghost.vel = Vector2Normalize((Vector2){cosf(angle), sinf(angle)});
                }
                ghost.pos.x += ghost.vel.x * ghost.speed * fixedDt;
                ghost.pos.y += ghost.vel.y * ghost.speed * fixedDt;
            } break;
        }
        
        // ==================== TORCH INTERACTION ====================
        if (torch.isOn && player.torchCharge > 0) {
            float distanceToPlayer = Vector2Distance(ghost.pos, player.pos);
            float torchRadius = 100.0f; // Kill radius
            
            if (distanceToPlayer < torchRadius) {
                // Check if ghost is facing torch (simple front cone)
                Vector2 toGhost = Vector2Normalize(Vector2Subtract(ghost.pos, player.pos));
                float dot = Vector2DotProduct(toGhost, Vector2Normalize(player.vel));
                
                // 120 degree cone in front of player
                if (dot > -0.5f) { // -0.5 = ~120 degrees
                    // Kill ghost with visual effects
                    ghost.health -= 1.0f;
                    
                    if (ghost.health <= 0.0f) {
                        ghost.active = false;
                        
                        // Smoke effect
                        for (int i = 0; i < 15; i++) {
                            CreateParticle(ghost.pos,
                                         (Color){100, 100, 100, 200},
                                         RandRange(3, 6),
                                         (Vector2){RandRange(-30, 30), RandRange(-30, 30)},
                                         1.5f);
                        }
                        
                        // Screen shake
                        AddScreenShake(0.3f, 0.15f);
                        
                        // Score
                        score += 50;
                        ghostsScared++;
                        
                        // Sound
                        PlaySound(ghostScream);
                        SetSoundVolume(ghostScream, 0.4f);
                        
                        continue; // Skip to next ghost
                    }
                }
            }
        }
        
        // ==================== GHOST DAMAGES PLAYER ====================
        if (!torch.isOn || player.torchCharge <= 0) {
            float distanceToPlayer = Vector2Distance(ghost.pos, player.pos);
            float damageRadius = ghost.radius + PLAYER_RADIUS;
            
            if (distanceToPlayer < damageRadius && ghost.attackCooldown <= 0.0f) {
                // Damage player
                player.health -= 10.0f;
                player.health = Max(player.health, 0.0f);
                
                // Visual feedback
                AddScreenShake(0.8f, 0.2f);
                
                // Blood effect
                for (int i = 0; i < 10; i++) {
                    CreateParticle(player.pos, RED,
                                 RandRange(2, 5),
                                 (Vector2){RandRange(-20, 20), RandRange(-20, 20)},
                                 0.7f);
                }
                
                ghost.attackCooldown = 2.0f;
                
                // Check for death
                if (player.health <= 0.0f) {
                    gameState = DEAD;
                    return;
                }
            }
        }
        
        if (ghost.attackCooldown > 0.0f) {
            ghost.attackCooldown -= fixedDt;
        }
        
        // ==================== KEEP IN WORLD BOUNDS ====================
        float minDistanceFromEdge = 100.0f;
        ghost.pos.x = Clamp(ghost.pos.x, minDistanceFromEdge, WORLD_W - minDistanceFromEdge);
        ghost.pos.y = Clamp(ghost.pos.y, minDistanceFromEdge, WORLD_H - minDistanceFromEdge);
        
        // Update animation
        ghost.animationTimer += fixedDt;
        if (ghost.animationTimer > 0.15f) {
            ghost.animationTimer = 0.0f;
            ghost.currentFrame = (ghost.currentFrame + 1) % 3;
        }
    }
    
    // Clean up dead ghosts
    for (auto it = ghosts.begin(); it != ghosts.end(); ) {
        if (!it->active) {
            it = ghosts.erase(it);
        } else {
            ++it;
        }
    }
}


void EnsureBasicGhostsExist() {
    #ifdef _DEBUG
    static int checkCount = 0;
    checkCount++;
    
    // Check every 5 seconds
    if (checkCount % 300 == 0) {
        bool hasMainHunter = false;
        bool hasTrapGuard = false;
        bool hasGraveyard = false;
        
        for (auto& ghost : ghosts) {
            if (ghost.type == GHOST_YARD) hasMainHunter = true;
            else if (ghost.type == GHOST_TRAP) hasTrapGuard = true;
            else if (ghost.type == GHOST_GRAVEYARD) hasGraveyard = true;
        }
        
        printf("[GHOST CHECK] MainHunter: %s, TrapGuard: %s, Graveyard: %s\n",
               hasMainHunter ? "YES" : "NO",
               hasTrapGuard ? "YES" : "NO", 
               hasGraveyard ? "YES" : "NO");
        
        // Emergency spawn if missing
        if (!hasMainHunter) {
            printf("[EMERGENCY] Spawning missing Main Hunter\n");
            SpawnNewGhost(ZONE_CLUTTERED_YARD);
        }
        if (!hasTrapGuard) {
            printf("[EMERGENCY] Spawning missing Trap Guard\n");
            SpawnNewGhost(ZONE_TRAP_FIELD);
        }
    }
    #endif
}

// Add this function to track open windows
int CountCurrentlyOpenWindows() {
    int count = 0;
    for (const auto& w : windows) {
        if (w.open && w.openProgress > 0.3f && !w.isBroken) {
            count++;
        }
    }
    return count;
}

// Add this function to close all windows except one
void CloseAllWindowsExcept(int keepOpenIndex) {
    for (int i = 0; i < (int)windows.size(); i++) {
        if (i != keepOpenIndex && windows[i].open && !windows[i].isBroken) {
            windows[i].open = false;
            windows[i].openProgress = 0.0f;
            windows[i].openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
        }
    }
}

void UpdateWindows(float dt) {
    // Auto-close all windows at daybreak
    if (dayNight.isDaytime) {
        for (auto &w : windows) {
            if (w.open) {
                w.open = false;
                w.openProgress = 0.0f;
                w.openTimer = 0.0f;
                w.warningTimer = 0.0f;
                w.openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE; // Add cooldown
                w.isCorrectWindow = false; // Reset correct window flag
                
                // Daytime closing effect
                for (int i = 0; i < 8; i++) {
                    Vector2 particlePos = {
                        w.position.x + RandRange(-15, 15),
                        w.position.y + RandRange(-15, 15)
                    };
                    CreateParticle(particlePos, (Color){100, 150, 255, 180}, 
                                 RandRange(1, 3), 
                                 Vector2{0, -RandRange(10, 30)}, 
                                 0.5f);
                }
            }
        }
        return;
    }
    
    // NIGHTTIME LOGIC
    
    // ==================== MAIN HUNTER TELEPORTATION ====================
    // Find the main hunter ghost (GHOST_HUNTER type)
    for (auto& ghost : ghosts) {
        if (ghost.type == GHOST_HUNTER && ghost.active) {
            // Main hunter vanishes from anywhere and respawns around yard at night
            if (!dayNight.isDaytime) {
                // Calculate yard perimeter positions (positions just outside yard bounds)
                Rectangle yardBounds = horrorMap.GetYardBounds();
                std::vector<Vector2> yardSpawnPositions;
                
                // Top side of yard
                yardSpawnPositions.push_back({
                    yardBounds.x + yardBounds.width/2,
                    yardBounds.y - 50.0f
                });
                // Right side of yard
                yardSpawnPositions.push_back({
                    yardBounds.x + yardBounds.width + 50.0f,
                    yardBounds.y + yardBounds.height/2
                });
                // Bottom side of yard
                yardSpawnPositions.push_back({
                    yardBounds.x + yardBounds.width/2,
                    yardBounds.y + yardBounds.height + 50.0f
                });
                // Left side of yard
                yardSpawnPositions.push_back({
                    yardBounds.x - 50.0f,
                    yardBounds.y + yardBounds.height/2
                });
                
                // Teleport hunter to a random yard perimeter position
                if (!yardSpawnPositions.empty()) {
                    int spawnIndex = rand() % yardSpawnPositions.size();
                    ghost.pos = yardSpawnPositions[spawnIndex];
                    
                    #ifdef _DEBUG
                    printf("[MAIN HUNTER] Teleported to yard position %d at (%.0f, %.0f)\n",
                           spawnIndex, ghost.pos.x, ghost.pos.y);
                    #endif
                    
                    // Find the nearest window to attack
                    float nearestDistance = FLT_MAX;
                    int nearestWindowIndex = -1;
                    
                    for (int i = 0; i < (int)windows.size(); i++) {
                        float distance = Vector2Distance(ghost.pos, windows[i].position);
                        if (distance < nearestDistance) {
                            nearestDistance = distance;
                            nearestWindowIndex = i;
                        }
                    }
                    
                    // Target the nearest window
                    if (nearestWindowIndex >= 0) {
                        ghost.isTargetingWindow = true;
                        ghost.targetWindow = nearestWindowIndex;
                        
                        #ifdef _DEBUG
                        printf("[MAIN HUNTER] Targeting window %d at distance %.1f\n",
                               nearestWindowIndex, nearestDistance);
                        #endif
                    }
                }
            }
            break; // Only process the main hunter
        }
    }
    // ==================== END MAIN HUNTER TELEPORTATION ====================
    
    // FIRST PASS: Count currently open windows and find if there's a correct window
    int currentlyOpenWindows = 0;
    int correctWindowIndex = -1;
    bool hasFullyOpenWindow = false;
    
    for (int i = 0; i < (int)windows.size(); i++) {
        Window &w = windows[i];
        
        if (w.open && w.openProgress > 0.3f && !w.isBroken) {
            currentlyOpenWindows++;
            if (w.openProgress > 0.9f) {
                hasFullyOpenWindow = true;
            }
            if (w.isCorrectWindow) {
                correctWindowIndex = i;
            }
        }
    }
    
    // SECOND PASS: Process each window
    for (int wIndex = 0; wIndex < (int)windows.size(); wIndex++) {
        Window &w = windows[wIndex];
        
        // Update cooldown timer
        if (w.openCooldownTimer > 0.0f) {
            w.openCooldownTimer -= dt;
            if (w.openCooldownTimer < 0.0f) w.openCooldownTimer = 0.0f;
        }
        
        // Handle broken windows
        if (w.isBroken) {
            // Broken windows are always open and cannot be closed
            w.open = true;
            w.openProgress = 1.0f;
            w.warningTimer = 0.0f;
            w.isCorrectWindow = false; // Broken windows are never correct
            
            // Broken windows have a chance to attract Main Hunter at night
            if (!dayNight.isDaytime && rand() % 100 < 5 * dt * 60.0f && mainHunter.active) {
                if (!mainHunter.isTargetingWindow) {
                    mainHunter.isTargetingWindow = true;
                    mainHunter.targetWindow = wIndex;
                    
                    #ifdef _DEBUG
                    printf("[WINDOW] Broken window attracted Main Hunter\n");
                    #endif
                }
            }
            continue;
        }
        
        // Skip windows on cooldown or that cannot open
        if (!w.canOpen || w.openCooldownTimer > 0.0f) {
            w.openTimer = 0.0f; // Reset timer
            continue;
        }
        
        // Update warning timer
        if (w.warningTimer > 0.0f) {
            w.warningTimer -= dt;
        }
        
        // ========== WINDOW OPENING LOGIC ==========
        // Only allow a new window to open if no other window is fully open
        if (!w.open && !hasFullyOpenWindow) {
            w.openTimer += dt;
            
            // Check if it's time to try opening
            if (w.openTimer > (5.0f + RandRange(0.0f, 10.0f))) {
                w.openTimer = 0.0f;
                
                // ENFORCE SINGLE WINDOW RULE
                if (currentlyOpenWindows >= 1) {
                    w.openTimer = -RandRange(2.0f, 4.0f); // Try again later
                    continue;
                }
                
                // Opening chance
                float openChance = 0.25f + (difficultyMultiplier * 0.1f);
                openChance = Min(openChance, 0.6f);
                
                if (w.isLocked) {
                    openChance *= 0.5f;
                }
                
                // Random chance to open
                if (RandRange(0.0f, 1.0f) < openChance) {
                    w.open = true;
                    w.openProgress = 0.0f;
                    w.warningTimer = 2.5f;
                    
                    // Mark this as the correct window
                    w.isCorrectWindow = true;
                    
                    // Clear correct window flag from all other windows
                    for (int i = 0; i < (int)windows.size(); i++) {
                        if (i != wIndex) {
                            windows[i].isCorrectWindow = false;
                        }
                    }
                    
                    // Play opening sound
                    PlaySound(windowCreak);
                    SetSoundVolume(windowCreak, 0.2f);
                    SetSoundPitch(windowCreak, 0.7f);
                    
                    // Make Main Hunter target this window
                    if (!dayNight.isDaytime && mainHunter.active) {
                        mainHunter.isTargetingWindow = true;
                        mainHunter.targetWindow = wIndex;
                        
                        // Ensure Main Hunter is in yard to target windows
                        if (!CheckCollisionPointRec(mainHunter.pos, horrorMap.GetYardBounds())) {
                            Rectangle yard = horrorMap.GetYardBounds();
                            Vector2 windowPos = w.position;
                            
                            // Position outside house based on wall side
                            switch(w.wallSide) {
                                case 0: // Top wall
                                    mainHunter.pos = {windowPos.x, yard.y + 50};
                                    break;
                                case 1: // Right wall
                                    mainHunter.pos = {yard.x + yard.width - 50, windowPos.y};
                                    break;
                                case 2: // Bottom wall
                                    mainHunter.pos = {windowPos.x, yard.y + yard.height - 50};
                                    break;
                                case 3: // Left wall
                                    mainHunter.pos = {yard.x + 50, windowPos.y};
                                    break;
                            }
                        }
                        
                        #ifdef _DEBUG
                        printf("[WINDOW] Main Hunter targeting window %d (CORRECT WINDOW)\n", wIndex);
                        #endif
                    }
                    
                    currentlyOpenWindows++;
                    hasFullyOpenWindow = false; // Not fully open yet
                    
                    #ifdef _DEBUG
                    printf("[WINDOW] Window %d started opening (CORRECT WINDOW)\n", wIndex);
                    #endif
                }
            }
        }
        
        // ========== SMOOTH WINDOW ANIMATION ==========
        if (w.open) {
            // Opening animation - smooth easing
            if (w.openProgress < 1.0f) {
                float openSpeed = 1.5f; // Base opening speed
                
                // Faster opening if not locked
                if (!w.isLocked) {
                    openSpeed = 2.0f;
                }
                
                w.openProgress += dt * openSpeed;
                if (w.openProgress > 1.0f) {
                    w.openProgress = 1.0f;
                    hasFullyOpenWindow = true; // Now we have a fully open window
                    
                    // Play fully open sound
                    PlaySound(windowCreak);
                    SetSoundVolume(windowCreak, 0.5f);
                    SetSoundPitch(windowCreak, 1.0f);
                    
                    #ifdef _DEBUG
                    if (w.isCorrectWindow) {
                        printf("[WINDOW] Window %d is fully open (CORRECT WINDOW)\n", wIndex);
                    }
                    #endif
                }
                
                // Opening particles
                static float openingParticleTimer = 0.0f;
                openingParticleTimer += dt;
                if (openingParticleTimer > 0.1f && w.openProgress < 0.9f) {
                    openingParticleTimer = 0.0f;
                    
                    Vector2 particlePos = {
                        w.position.x + RandRange(-10, 10),
                        w.position.y + RandRange(-10, 10)
                    };
                    CreateParticle(particlePos, (Color){255, 100, 100, 150}, 
                                 RandRange(1, 3), 
                                 Vector2{RandRange(-5, 5), RandRange(-5, 5)}, 
                                 0.4f);
                }
            }
        } else if (w.openProgress > 0.0f) {
            // Closing animation - smooth easing
            float closeSpeed = 3.0f; // Faster closing
            
            // Slower closing if locked
            if (w.isLocked) {
                closeSpeed = 2.0f;
            }
            
            w.openProgress -= dt * closeSpeed;
            if (w.openProgress < 0.0f) {
                w.openProgress = 0.0f;
                // When fully closed, add cooldown
                w.openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
                w.isCorrectWindow = false; // Reset correct window flag
                
                // If this was the correct window, no windows are correct now
                if (w.isCorrectWindow) {
                    #ifdef _DEBUG
                    printf("[WINDOW] Correct window %d was closed\n", wIndex);
                    #endif
                }
            }
        }
        
        // ========== AUTOMATIC WINDOW CLOSING ==========
        if (w.open && w.openProgress > 0.3f) {
            float distanceToWindow = Vector2Distance(player.pos, w.position);
            const float CLOSE_RADIUS = 70.0f;
            const float WARNING_RADIUS = 100.0f;
            
            // Auto-close when player is within the radius
            if (distanceToWindow < CLOSE_RADIUS && playerInHouse) {
                bool wasCorrectWindow = w.isCorrectWindow;
                
                w.open = false;
                w.openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
                
                // Update stats
                windowsClosed++;
                score += 25;
                
                // Extra bonus for closing the correct window
                if (wasCorrectWindow) {
                    score += 50;
                    #ifdef _DEBUG
                    printf("[WINDOW] Player closed CORRECT window %d! +50 bonus\n", wIndex);
                    #endif
                }
                
                // Visual feedback
                for (int i = 0; i < 15; i++) {
                    Vector2 offset = {RandRange(-20, 20), RandRange(-20, 20)};
                    CreateParticle(w.position, 
                                 (Color){100, 150, 255, 200}, 
                                 RandRange(2, 5), 
                                 Vector2Scale(Vector2Normalize(offset), 30.0f), 
                                 0.7f);
                }
                
                // Sound
                PlaySound(windowCreak);
                SetSoundVolume(windowCreak, 0.3f);
                SetSoundPitch(windowCreak, 0.8f);
                
                // Clear ghost targeting
                for (auto& ghost : ghosts) {
                    if (ghost.active && ghost.isTargetingWindow && 
                        ghost.targetWindow == wIndex) {
                        ghost.isTargetingWindow = false;
                        ghost.targetWindow = -1;
                        ghost.scareTimer = 1.0f;
                        ghost.isWandering = true;
                        
                        // Flee effect
                        Vector2 fleeDir = Vector2Normalize(Vector2Subtract(ghost.pos, w.position));
                        ghost.vel = fleeDir;
                        
                        for (int i = 0; i < 8; i++) {
                            CreateParticle(ghost.pos, 
                                         (Color){100, 100, 255, 150}, 
                                         RandRange(2, 4), 
                                         Vector2Scale(fleeDir, RandRange(15, 30)), 
                                         0.7f);
                        }
                    }
                }
                
                // Clear Main Hunter targeting
                if (mainHunter.active && mainHunter.isTargetingWindow && 
                    mainHunter.targetWindow == wIndex) {
                    mainHunter.isTargetingWindow = false;
                    mainHunter.targetWindow = -1;
                    
                    #ifdef _DEBUG
                    printf("[WINDOW] Main Hunter targeting cleared for window %d\n", wIndex);
                    #endif
                }
                
                // Screen shake feedback
                AddScreenShake(0.2f, 0.05f);
                
                #ifdef _DEBUG
                printf("[WINDOW] Auto-closed window %d (distance: %.1f)\n", wIndex, distanceToWindow);
                #endif
                
                // Update counts
                currentlyOpenWindows--;
                if (wasCorrectWindow) {
                    hasFullyOpenWindow = false;
                }
            }
            
            // Visual feedback when player is approaching window
            else if (distanceToWindow < WARNING_RADIUS && playerInHouse) {
                // Pulsing visual indicator
                float proximity = 1.0f - (distanceToWindow / WARNING_RADIUS);
                float pulse = 0.5f + sinf(GetTime() * 5.0f) * 0.3f;
                
                // Draw a subtle ring around window
                DrawRing(w.position, 25, 28, 0, 360, 12, Fade(BLUE, pulse * proximity * 0.3f));
            }
        }
        
        // ========== WINDOW INTERACTION FOR PLAYER ==========
        float distanceToWindow = Vector2Distance(player.pos, w.position);
        const float INTERACT_RADIUS = 50.0f;
        
        if (distanceToWindow < INTERACT_RADIUS && playerInHouse) {
            // Boarding broken windows
            if (w.isBroken) {
                // Player can board up broken windows with wood
                if (IsKeyPressed(KEY_E) && inventory.wood >= 3) {
                    // Board up the window
                    inventory.wood -= 3;
                    w.isBroken = false;
                    w.open = false;
                    w.openProgress = 0.0f;
                    w.canOpen = true; // Can open again
                    w.openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
                    w.isCorrectWindow = false;
                    score += 100; // Bonus for repairing
                    
                    // Repair effect
                    for (int i = 0; i < 25; i++) {
                        Vector2 offset = {RandRange(-20, 20), RandRange(-20, 20)};
                        CreateParticle(w.position, 
                                     (Color){220, 180, 100, 220}, 
                                     RandRange(2, 4), 
                                     Vector2Scale(Vector2Normalize(offset), 40.0f), 
                                     1.0f);
                    }
                    
                    // Repair sound
                    PlaySound(treeChopSound);
                    SetSoundVolume(treeChopSound, 0.5f);
                    
                    AddScreenShake(0.4f, 0.1f);
                    
                    #ifdef _DEBUG
                    printf("[WINDOW] Repaired broken window %d\n", wIndex);
                    #endif
                }
            }
            // Locking/unlocking windows
            else if (!w.isBroken) {
                // Player can lock/unlock windows with resources
                if (IsKeyPressed(KEY_R) && inventory.wood >= 1 && inventory.money >= 10) {
                    if (!w.isLocked) {
                        // Lock the window
                        inventory.wood -= 1;
                        inventory.money -= 10;
                        w.isLocked = true;
                        w.canOpen = false; // Locked windows cannot open
                        w.isCorrectWindow = false; // Can't be correct if locked
                        score += 50;
                        
                        // If this window was open, close it
                        if (w.open) {
                            w.open = false;
                            currentlyOpenWindows--;
                            hasFullyOpenWindow = false;
                        }
                        
                        // Lock effect
                        for (int i = 0; i < 15; i++) {
                            Vector2 offset = {RandRange(-15, 15), RandRange(-15, 15)};
                            CreateParticle(w.position, 
                                         (Color){100, 100, 200, 200}, 
                                         RandRange(1, 3), 
                                         Vector2Scale(Vector2Normalize(offset), 30.0f), 
                                         0.8f);
                        }
                        
                        PlaySound(moneyCollectSound);
                        SetSoundVolume(moneyCollectSound, 0.3f);
                    } else {
                        // Unlock the window
                        w.isLocked = false;
                        w.canOpen = true; // Can open again
                    }
                }
            }
        }
        
        // ========== MAIN HUNTER ATTACK CHECK ==========
        if (mainHunter.active && mainHunter.isTargetingWindow && 
            mainHunter.targetWindow == wIndex) {
            
            float distanceToWindow = Vector2Distance(mainHunter.pos, w.position);
            if (distanceToWindow < 25.0f && w.open && w.openProgress > 0.3f) {
                // INSTANT DEATH when Main Hunter attacks window
                player.health = 0.0f;
                gameState = DEAD;
                
                // Death effects
                AddScreenShake(2.0f, 1.0f);
                
                for (int i = 0; i < 30; i++) {
                    Vector2 deathPos = {
                        player.pos.x + RandRange(-25, 25),
                        player.pos.y + RandRange(-25, 25)
                    };
                    CreateParticle(deathPos, RED,
                                 RandRange(4, 8),
                                 (Vector2){RandRange(-50, 50), RandRange(-50, 50)},
                                 2.0f);
                }
                
                // Window attack particles
                for (int i = 0; i < 10; i++) {
                    Vector2 attackPos = {
                        w.position.x + RandRange(-15, 15),
                        w.position.y + RandRange(-15, 15)
                    };
                    CreateParticle(attackPos, RED, 
                                 RandRange(3, 6), 
                                 Vector2{RandRange(-30, 30), RandRange(-30, 30)}, 
                                 1.0f);
                }
                
                PlaySound(ghostScream);
                SetSoundVolume(ghostScream, 0.8f);
                
                #ifdef _DEBUG
                printf("[INSTANT DEATH] Main Hunter killed player through window %d!\n", wIndex);
                #endif
                
                return; // Exit immediately
            }
        }
    }
}


// Additional window closing check that runs more frequently
void UpdateWindowClosingCheck(float dt) {
    // This runs every frame to ensure reliable window closing
    if (!playerInHouse || dayNight.isDaytime) return;
    
    for (int i = 0; i < (int)windows.size(); i++) {
        Window &w = windows[i];
        
        // Skip if window is already closed, broken, or not open enough
        if (!w.open || w.isBroken || w.openProgress < 0.3f) continue;
        
        // Calculate distance to player
        float distanceToWindow = Vector2Distance(player.pos, w.position);
        const float CLOSE_RADIUS = 60.0f;
        
        // EXTRA SAFETY CHECK: Close window if player is very close
        if (distanceToWindow < CLOSE_RADIUS) {
            // Additional check to prevent rapid opening/closing
            static float lastCloseTime = 0.0f;
            float currentTime = GetTime();
            
            if (currentTime - lastCloseTime > 0.5f) { // 0.5 second cooldown
                w.open = false;
                w.openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
                lastCloseTime = currentTime;
                
                // Quick visual feedback
                for (int j = 0; j < 5; j++) {
                    Vector2 offset = {RandRange(-10, 10), RandRange(-10, 10)};
                    CreateParticle(w.position, 
                                 (Color){100, 150, 255, 180}, 
                                 RandRange(1, 3), 
                                 Vector2Scale(Vector2Normalize(offset), 20.0f), 
                                 0.5f);
                }
                
                #ifdef _DEBUG
                if (IsKeyDown(KEY_F4)) {
                    printf("[WINDOW CLOSE CHECK] Closed window %d at distance %.1f\n", i, distanceToWindow);
                }
                #endif
            }
        }
    }
}

#if DEBUG_TELEPORTATION

// Debug structure to track teleportation
struct TeleportDebug {
    Vector2 lastPosition;
    int frameCounter;
    float timeSinceLastTeleport;
    bool teleportDetected;
    Vector2 teleportFrom;
    Vector2 teleportTo;
    int teleportFrame;
    float teleportTime;
};

static TeleportDebug teleportDebug = {0};

// Function to check for teleportation and log details
void CheckForTeleportation() {
    static bool initialized = false;
    static Vector2 initialPosition = player.pos;
    
    if (!initialized) {
        teleportDebug.lastPosition = player.pos;
        teleportDebug.frameCounter = 0;
        teleportDebug.timeSinceLastTeleport = 0.0f;
        initialized = true;
        return;
    }
    
    teleportDebug.frameCounter++;
    teleportDebug.timeSinceLastTeleport += GetFrameTime();
    
    float distanceMoved = Vector2Distance(player.pos, teleportDebug.lastPosition);
    float maxAllowedDistance = 150.0f * GetFrameTime(); // 150 units per second max
    
    // Detect teleportation
    if (distanceMoved > maxAllowedDistance && distanceMoved > 50.0f) {
        teleportDebug.teleportDetected = true;
        teleportDebug.teleportFrom = teleportDebug.lastPosition;
        teleportDebug.teleportTo = player.pos;
        teleportDebug.teleportFrame = teleportDebug.frameCounter;
        teleportDebug.teleportTime = GetTime();
        
        // ==================== COMPREHENSIVE DEBUG LOG ====================
        printf("\n\n");
        printf("╔════════════════════════════════════════════════════════════╗\n");
        printf("║                  TELEPORTATION DETECTED!                   ║\n");
        printf("╚════════════════════════════════════════════════════════════╝\n");
        
        printf("\n[TELEPORT DETAILS]\n");
        printf("  Frame: %d\n", teleportDebug.frameCounter);
        printf("  Game Time: %.2f seconds\n", GetTime());
        printf("  Distance: %.1f units (max allowed: %.1f)\n", distanceMoved, maxAllowedDistance);
        printf("  From: (%.1f, %.1f)\n", teleportDebug.teleportFrom.x, teleportDebug.teleportFrom.y);
        printf("  To: (%.1f, %.1f)\n", teleportDebug.teleportTo.x, teleportDebug.teleportTo.y);
        
        printf("\n[PLAYER STATE]\n");
        printf("  Game State: %d (0=MENU,1=PLAYING,2=DEAD,3=UPGRADES)\n", gameState);
        printf("  Day/Night: %s (Day %d)\n", 
               dayNight.isDaytime ? "DAY" : "NIGHT", 
               dayNight.currentDay);
        printf("  In House: %s\n", playerInHouse ? "YES" : "NO");
        printf("  Current Zone: %d\n", currentZone);
        printf("  Torch Charge: %.1f%%\n", player.torchCharge);
        printf("  Panic Level: %.1f%%\n", player.panic);
        printf("  Fire Fuel: %.1f%%\n", campfire.fuel);
        
        printf("\n[WORLD STATE]\n");
        Rectangle house = horrorMap.GetHouseBounds();
        printf("  House Bounds: (%.0f, %.0f, %.0f, %.0f) %s\n",
               house.x, house.y, house.width, house.height,
               (house.width == 0 && house.height == 0) ? "⚠️ INVALID!" : "");
        
        Rectangle inner = horrorMap.GetInnerHouseBounds();
        printf("  Inner Bounds: (%.0f, %.0f, %.0f, %.0f) %s\n",
               inner.x, inner.y, inner.width, inner.height,
               (inner.width == 0 && inner.height == 0) ? "⚠️ INVALID!" : "");
        
        printf("  Fire Position: (%.0f, %.0f)\n", 
               horrorMap.GetFirePosition().x, horrorMap.GetFirePosition().y);
        
        printf("\n[SYSTEM STATE]\n");
        printf("  Ghost Count: %zu/%d active\n", 
               std::count_if(ghosts.begin(), ghosts.end(), 
                            [](const Ghost& g) { return g.active; }),
               MAX_GHOSTS);
        printf("  Windows: %zu total, %zu open\n", 
               windows.size(),
               std::count_if(windows.begin(), windows.end(),
                            [](const Window& w) { return w.open; }));
        printf("  Difficulty Multiplier: %.2f\n", difficultyMultiplier);
        
        printf("\n[INPUT STATE]\n");
        printf("  Player Moving: %s\n", player.isMoving ? "YES" : "NO");
        printf("  Player Velocity: (%.1f, %.1f)\n", player.vel.x, player.vel.y);
        printf("  Player Speed Multiplier: %.1f\n", player.speedMultiplier);
        
        printf("\n[POSSIBLE CAUSES]\n");
        
        // Check for specific conditions that might cause teleportation
        if (player.pos.x == 0 && player.pos.y == 0) {
            printf("  ⚠️ Player at (0,0) - Likely uninitialized or reset bug\n");
        }
        
        if (house.width == 0 && house.height == 0) {
            printf("  ⚠️ House bounds are zero - IsInHouse() will return false\n");
        }
        
        if (!dayNight.isDaytime && !playerInHouse) {
            printf("  ⚠️ Night time and player outside house - check night spawn logic\n");
        }
        
        if (gameState == DEAD) {
            printf("  ⚠️ Game is in DEAD state - check ResetGame() calls\n");
        }
        
        // Check camera bounds
        Vector2 cameraMin = {SCREEN_W/2.0f, SCREEN_H/2.0f};
        Vector2 cameraMax = {WORLD_W - SCREEN_W/2.0f, WORLD_H - SCREEN_H/2.0f};
        if (player.pos.x < cameraMin.x || player.pos.x > cameraMax.x ||
            player.pos.y < cameraMin.y || player.pos.y > cameraMax.y) {
            printf("  ⚠️ Player outside camera bounds - check UpdateCameraBoundaries()\n");
        }
        
        printf("\n[STACK TRACE HINT]\n");
        printf("  Look for these patterns in your code:\n");
        printf("  1. player.pos = Vector2{0, 0} or similar\n");
        printf("  2. player.pos = someFunctionThatReturnsZero()\n");
        printf("  3. if (!playerInHouse && !dayNight.isDaytime) { teleport code }\n");
        printf("  4. Check UpdateDayNightCycle() for position resets\n");
        printf("  5. Check ResetGame() for partial resets\n");
        
        printf("\n[RECOMMENDED FIXES]\n");
        printf("  1. Add validation in UpdatePlayer(): if pos is (0,0), set to fire position\n");
        printf("  2. Check house bounds initialization in GenerateZones()\n");
        printf("  3. Add debug prints in IsInHouse() function\n");
        printf("  4. Check all assignments to player.pos\n");
        
        printf("\n╔════════════════════════════════════════════════════════════╗\n");
        printf("║                 END TELEPORTATION REPORT                   ║\n");
        printf("╚════════════════════════════════════════════════════════════╝\n\n");
        
        // Optional: Pause the game or slow it down for debugging
        // SetTargetFPS(1); // Slow to 1 FPS to read logs
    }
    
    teleportDebug.lastPosition = player.pos;
}

// Add this to track ALL player position changes
void TrackPlayerPositionChanges() {
    static std::vector<Vector2> positionHistory;
    static int maxHistory = 100;
    
    positionHistory.push_back(player.pos);
    if (positionHistory.size() > maxHistory) {
        positionHistory.erase(positionHistory.begin());
    }
    
    // Log sudden position changes
    if (positionHistory.size() >= 2u) {
        Vector2 current = positionHistory.back();
        Vector2 previous = positionHistory[positionHistory.size() - 2];
        
        if (Vector2Distance(current, previous) > 10.0f) {
            printf("[POSITION CHANGE] Frame %d: (%.1f,%.1f) -> (%.1f,%.1f) = %.1f units\n",
                   teleportDebug.frameCounter,
                   previous.x, previous.y,
                   current.x, current.y,
                   Vector2Distance(current, previous));
        }
    }
}

// Add this to monitor house bounds changes
void MonitorHouseBounds() {
    static Rectangle lastHouseBounds = {0};
    static Rectangle lastInnerBounds = {0};
    
    Rectangle currentHouse = horrorMap.GetHouseBounds();
    Rectangle currentInner = horrorMap.GetInnerHouseBounds();
    
    if (Vector2Distance({currentHouse.x, currentHouse.y}, 
                       {lastHouseBounds.x, lastHouseBounds.y}) > 0.1f ||
        currentHouse.width != lastHouseBounds.width ||
        currentHouse.height != lastHouseBounds.height) {
        
        printf("[HOUSE BOUNDS CHANGED] Frame %d: (%.0f,%.0f,%.0f,%.0f) -> (%.0f,%.0f,%.0f,%.0f)\n",
               teleportDebug.frameCounter,
               lastHouseBounds.x, lastHouseBounds.y, lastHouseBounds.width, lastHouseBounds.height,
               currentHouse.x, currentHouse.y, currentHouse.width, currentHouse.height);
    }
    
    lastHouseBounds = currentHouse;
    lastInnerBounds = currentInner;
}

// Add this to check day/night transitions
void MonitorDayNightTransitions() {
    static bool wasDaytime = dayNight.isDaytime;
    
    if (wasDaytime != dayNight.isDaytime) {
        printf("[DAY/NIGHT TRANSITION] Frame %d: %s -> %s (Day %d)\n",
               teleportDebug.frameCounter,
               wasDaytime ? "DAY" : "NIGHT",
               dayNight.isDaytime ? "DAY" : "NIGHT",
               dayNight.currentDay);
        
        // Log player state at transition
        printf("  Player at transition: (%.1f, %.1f), InHouse: %s\n",
               player.pos.x, player.pos.y,
               playerInHouse ? "YES" : "NO");
        
        wasDaytime = dayNight.isDaytime;
    }
}

#endif // DEBUG_TELEPORTATION






// ==================== UPDATE FURNITURE SYSTEM ====================
void UpdateFurniture(float dt) {
    static float globalHauntTimer = 0.0f;
    globalHauntTimer += dt;
    
    // Only haunt furniture at night when player is in house
    if (!dayNight.isDaytime && playerInHouse) {
        for (auto& furn : furniture) {
            // Update haunt timer
            furn.hauntTimer += dt;
            
            // Random haunting (3% chance per second when timer > 20s)
            if (furn.hauntTimer > 20.0f && rand() % 100 < 3 * dt * 60.0f) {
                furn.isHaunted = true;
                furn.hauntTimer = 0.0f;
                
                #ifdef _DEBUG
                static int hauntDebugCount = 0;
                hauntDebugCount++;
                if (hauntDebugCount % 5 == 0) {
                    printf("[FURNITURE] Piece %d haunted (timer: %.1f)\n", 
                           furn.type, furn.hauntTimer);
                }
                #endif
            }
            
            // Update teleport timer
            furn.teleportTimer -= dt;
            
            // Teleport haunted furniture when timer reaches zero
            if (furn.isHaunted && furn.teleportTimer <= 0.0f) {
                // DON'T teleport if chest is open or has stored items
    if (furn.type == 5 && (furn.isOpen || furn.storedWood > 0)) {
        furn.isHaunted = false;  // Reset haunting
        furn.teleportTimer = RandRange(30.0f, 60.0f);  // Shorter cooldown
        continue;
    }
    furn.teleportQueued = true;
                furn.teleportTimer = RandRange(60.0f, 180.0f);  // Reset timer (60-180 seconds)
                
                #ifdef _DEBUG
                printf("[FURNITURE] Piece %d queued for teleport\n", furn.type);
                #endif
            }
            
            // Process queued teleport (with delay for effect)
            if (furn.teleportQueued) {
                // Create smoke effect at old position
                for (int i = 0; i < 8; i++) {
                    CreateParticle(furn.position,
                                 (Color){100, 100, 100, 180},
                                 RandRange(3, 6),
                                 (Vector2){RandRange(-15, 15), RandRange(-15, 15)},
                                 1.2f);
                }
                
                // Teleport to new position (within house, away from player)
                Rectangle inner = horrorMap.GetInnerHouseBounds();
                Vector2 newPos;
                int attempts = 0;
                
                do {
                    newPos = {
                        inner.x + RandRange(60, inner.width - 60),
                        inner.y + RandRange(60, inner.height - 60)
                    };
                    attempts++;
                } while (Vector2Distance(newPos, player.pos) < 120.0f && attempts < 10);
                
                furn.position = newPos;
                furn.teleportQueued = false;
                furn.isHaunted = false;  // Reset after teleport
                
                // Create smoke effect at new position
                for (int i = 0; i < 8; i++) {
                    CreateParticle(furn.position,
                                 (Color){150, 150, 150, 200},
                                 RandRange(2, 5),
                                 (Vector2){RandRange(-10, 10), RandRange(-10, 10)},
                                 0.8f);
                }
                
                #ifdef _DEBUG
                printf("[FURNITURE] Piece %d teleported to (%.0f, %.0f)\n", 
                       furn.type, furn.position.x, furn.position.y);
                #endif
                
                // Increase player panic if nearby
                if (Vector2Distance(player.pos, furn.position) < 120.0f) {
                    player.panic = Min(player.panic + 20.0f, 100.0f);
                    AddScreenShake(0.4f, 0.3f);
                    
                    // Visual feedback
                    for (int i = 0; i < 5; i++) {
                        float angle = (float)i / 5.0f * PI * 2;
                        CreateParticle(furn.position,
                                     (Color){255, 100, 100, 200},
                                     RandRange(2, 4),
                                     (Vector2){cosf(angle) * 40, sinf(angle) * 40},
                                     0.7f);
                    }
                }
            }
            
            // Slight wobble rotation for haunted furniture
            if (furn.isHaunted) {
                furn.rotation += sinf(globalHauntTimer * 3.0f) * 0.02f * dt;
            }
        }
    } else {
        // Reset haunting during day or when player leaves house
        for (auto& furn : furniture) {
            if (furn.isHaunted) {
                furn.isHaunted = false;
                furn.hauntTimer = 0.0f;
            }
            // Smoothly return to original rotation
            furn.rotation = Lerp(furn.rotation, 0.0f, dt * 2.0f);
        }
    }
}




void UpdateGame(float dt) {
    if (gameState != PLAYING) return;

    if (rewardPopupActive) {
    rewardPopupTimer -= GetFrameTime();
    if (rewardPopupTimer <= 0.0f) {
        rewardPopupActive = false;
    }
}

    if (IsKeyPressed(KEY_Z)) {
    zoomState++;
    if (zoomState >= ZOOM_COUNT) zoomState = 0;
}


    UpdateDailyChallenge(dt);
    // Update tutorial

// Press C to force a challenge (debug only)
#ifdef _DEBUG
if (IsKeyPressed(KEY_C)) {
    InitializeDailyChallenge();
    printf("[DEBUG] Force-initialized challenge\n");
}
#endif

#ifdef _DEBUG
static int challengeDebugCounter = 0;
challengeDebugCounter++;
if (challengeDebugCounter % 120 == 0 && challengeActive) { // Every 2 seconds at 60fps
    printf("[CHALLENGE DEBUG] Active: %s\n", currentChallenge.description.c_str());
    printf("  Progress: %d/%d, Completed: %s\n", 
           currentChallenge.progress, currentChallenge.target,
           currentChallenge.completed ? "YES" : "NO");
}
#endif

    UpdateMainHunter(dt);
    CheckMainHunterTorchInteraction(dt);
    
    // Check for trap area NPC rescue to trigger alert
    static bool lastTrapAlertState = false;
    if (popupTimer > 0.0f && popupMessage.find("RESCUED") != std::string::npos && !lastTrapAlertState) {
        TriggerMainHunterTrapAlert();
        lastTrapAlertState = true;
    } else if (popupTimer <= 0.0f) {
        lastTrapAlertState = false;
    }


    ValidateAllGhosts();  

    EnsureBasicGhostsExist();  // Emergency ghost check

    #if DEBUG_TELEPORTATION
    // Run all debug checks
    CheckForTeleportation();
    TrackPlayerPositionChanges();
    MonitorHouseBounds();
    MonitorDayNightTransitions();
    #endif

    // Update game time
    gameTime += dt;

    UpdateMusicStream(ambientMusic);
    
    // ==================== ZONE DETECTION ====================
    playerInHouse = horrorMap.IsInHouse(player.pos);
    currentZone = horrorMap.GetZoneAt(player.pos);
    
    // Update horror map effects
    horrorMap.Update(dt, player.pos, player.panic);
    
    // Zone-based ghost spawn multiplier
    float zoneSpawnMultiplier = 1.0f;
    switch(currentZone) {
        case ZONE_DILAPIDATED_HOUSE:  zoneSpawnMultiplier = 0.1f; break;
        case ZONE_CLUTTERED_YARD:     zoneSpawnMultiplier = 0.3f; break;
        case ZONE_TWISTING_FOREST:    zoneSpawnMultiplier = 0.8f; break;
        case ZONE_ACTIVE_GRAVEYARD:   zoneSpawnMultiplier = 1.5f; break;
        case ZONE_DROWNED_LAKE:       zoneSpawnMultiplier = 0.6f; break;
        case ZONE_CIRCULAR_MAZE:      zoneSpawnMultiplier = 1.2f; break;
        default:                      zoneSpawnMultiplier = 0.5f; break;
    }
    
    // ==================== REST OF THE FUNCTION ====================
    // Check if player was hurt by ghost
    playerWasHurt = false;
    for (auto& ghost : ghosts) {
        if (ghost.active && Vector2Distance(player.pos, ghost.pos) < 30.0f) {
            playerWasHurt = true;
            break;
        }
    }
    
    // Add blood trail if player was hurt
    if (playerWasHurt && hurtTimer <= 0) {
        horrorMap.AddBloodTrail(player.pos, 8.0 + rand() % 5, false);
        hurtTimer = 5.0f; // Cooldown
    }
    
    if (hurtTimer > 0) hurtTimer -= dt;
    
    // Horror effects based on panic
    if (player.panic > 70.0f) {
        horrorMap.ShiftPathsBasedOnSanity(player.panic);
    }
    
    // Progressive difficulty
    difficultyMultiplier = 1.0f + (dayNight.currentDay * 0.15f) + (gameTime / 600.0f);
    difficultyMultiplier = Clamp(difficultyMultiplier, 1.0f, 5.0f);



    // ==================== HEALTH SYSTEM ====================
    if (player.health <= 0.0f && gameState == PLAYING) {
        gameState = DEAD;
        #ifdef _DEBUG
        printf("[GAME] Player died from health loss. Health: %.1f\n", player.health);
        #endif
        
        // Death effect
        for (int i = 0; i < 30; i++) {
            Vector2 bloodPos = {
                player.pos.x + RandRange(-20, 20),
                player.pos.y + RandRange(-20, 20)
            };
            CreateParticle(bloodPos, RED, 
                         RandRange(3, 8), 
                         (Vector2){RandRange(-40, 40), RandRange(-40, 40)}, 
                         2.0f);
        }
        
        AddScreenShake(2.0f, 1.0f);
        PlaySound(ghostScream);
        SetSoundVolume(ghostScream, 0.8f);
        return;
    }
    
    // Visual feedback when health is low
    if (player.health < 30.0f) {
        // Red screen overlay pulse
        float pulse = 0.3f + sinf(GetTime() * 6.0f) * 0.2f;
        // This will be drawn in DrawNightOverlay()
        
        // Occasional pain particles
        static float painParticleTimer = 0.0f;
        painParticleTimer += dt;
        if (painParticleTimer > 0.5f) {
            painParticleTimer = 0.0f;
            Vector2 painPos = {
                player.pos.x + RandRange(-15, 15),
                player.pos.y + RandRange(-15, 15)
            };
            CreateParticle(painPos, RED, 
                         RandRange(2, 4), 
                         (Vector2){RandRange(-10, 10), RandRange(-10, 10)}, 
                         0.8f);
        }
    }

    if (playerWasHurt) {
        // Flash red effect
        static float hurtFlashTimer = 0.0f;
        hurtFlashTimer = 0.3f; // 0.3 seconds of red flash
        
        // This will be drawn in DrawNightOverlay()
    }
    
    // ==================== CORE SYSTEMS UPDATE ====================
    UpdateMusicStream(ambientMusic);
    UpdateDayNightCycle(dt);
    UpdateHouseEntryExitClean(dt);

    // ==================== TRAP AREA SYSTEM UPDATE ====================
    UpdateTrapAreaSystem(dt);
    UpdateFurniture(dt);
    
    // Always update player and interactions
    UpdatePlayer(dt);

    UpdateTrapAreaCollision(); // Call this after UpdatePlayer



    UpdateParticles(dt);
    UpdateFireSystem(dt);
    UpdateWindows(dt);
    
    // ==================== DAY/NIGHT SPECIFIC LOGIC ====================
    // Ghosts work BOTH day and night, but panic/window/fire systems only at night
    
    if (!dayNight.isDaytime) {  // NIGHTTIME
        // ==================== NIGHTTIME ONLY SYSTEMS ====================
        // These ONLY happen at night:
        
        // 1. Panic effects
        UpdatePanicEffects(dt);
        
        // 2. Windows can open/close (already handled in UpdateWindows)
        
        // 3. Panic increases when away from fire
        if (!playerInHouse) {
            float distanceToFire = Vector2Distance(player.pos, campfire.position);
            if (distanceToFire > campfire.safetyRadius) {
                player.panic += (20.0f * dt) * (distanceToFire / 500.0f);
            }
        }

        // After updating playerInHouse and currentZone:
        static HorrorZone lastZone = currentZone;
        if (lastZone != currentZone) {
            lastZone = currentZone;
            
            // Determine zone name and color
            std::string zoneName = "";
            Color zoneColor = WHITE;
            
            if (playerInHouse) {
                zoneName = "SAFE HOUSE";
                zoneColor = GREEN;
            } else {
                switch(currentZone) {
                    case ZONE_CLUTTERED_YARD: 
                        zoneName = "HAUNTED YARD"; 
                        zoneColor = YELLOW;
                        break;
                    case ZONE_TWISTING_FOREST: 
                        zoneName = "TWISTING FOREST"; 
                        zoneColor = DARKGREEN;
                        break;
                    case ZONE_ACTIVE_GRAVEYARD: 
                        zoneName = "ACTIVE GRAVEYARD"; 
                        zoneColor = PURPLE;
                        break;
                    case ZONE_COAL_MINE_SHAFT: 
                        zoneName = "COAL MINE"; 
                        zoneColor = DARKGRAY;
                        break;
                    case ZONE_TRAP_FIELD: 
                        zoneName = "TRAP FIELD"; 
                        zoneColor = RED;
                        break;
                    default: 
                        zoneName = "UNKNOWN"; 
                        zoneColor = GRAY;
                }
            }
            
            ShowZoneName(zoneName, zoneColor);
        }
        
        // Update UI state
        UpdateUIState(dt);
        
        // 4. Fire drains at night
        if (campfire.fuel > 0) {
            campfire.fuel -= 3.0f * dt;  // Fuel drains at night
            campfire.fuel = Max(campfire.fuel, 0.0f);
        }
        
        #ifdef _DEBUG
        static int nightDebugCounter = 0;
        nightDebugCounter++;
        if (nightDebugCounter % 120 == 0) {
            printf("[NIGHT] Nighttime systems active | Panic: %.1f | Fire: %.1f%%\n",
                   player.panic, campfire.fuel);
        }
        #endif
        
    } else {  // DAYTIME: Only stat regeneration
        // ==================== DAYTIME ONLY ====================
        // Regenerate player stats during day
        if (currentZone == ZONE_DILAPIDATED_HOUSE) {
            player.torchCharge = Min(player.torchCharge + (20.0f * dt), 100.0f);
            player.panic = Max(player.panic - (30.0f * dt), 0.0f);
        }
        
        // Fire is always full during day
        campfire.fuel = 100.0f;
        campfire.isLit = true;
        
        #ifdef _DEBUG
        static int dayDebugCounter = 0;
        dayDebugCounter++;
        if (dayDebugCounter % 120 == 0) {
            printf("[DAY] Daytime - Stats regenerating | Torch: %.1f%%\n",
                   player.torchCharge);
        }
        #endif
    }

    // ==================== GHOST SYSTEMS (ALWAYS ACTIVE) ====================
    // Ghosts work BOTH day and night, but with different behavior
    
    for (auto& ghost : ghosts) {
        if (!ghost.active) {
            ghost.active = true;  // Ensure ghosts are always active
            ghost.visible = true;
        }
        
        // Different speed based on day/night
        if (dayNight.isDaytime) {
            // Daytime: 40% slower, less aggressive
            ghost.speed = ENEMY_SPEED_BASE * 0.6f;
        } else {
            // Nighttime: Full speed + difficulty bonus
            ghost.speed = ENEMY_SPEED_BASE * (0.8f + RandRange(0.0f, 0.4f)) * difficultyMultiplier;
        }
    }

// ==================== PROGRESSIVE GHOST SPAWNING ====================
// Ghosts spawn both day and night, with progression
static float ghostSpawnTimer = 0.0f;
ghostSpawnTimer += dt;

// Spawn rate increases with nights
float spawnInterval = 10.0f - (dayNight.currentDay * 0.5f);
spawnInterval = Max(spawnInterval, 3.0f);

if (ghostSpawnTimer > spawnInterval) {
    ghostSpawnTimer = 0.0f;
    
    // Determine spawn zone
    HorrorZone spawnZone = currentZone;
    
    // Spawn ghosts based on current zone
    if (spawnZone == ZONE_ACTIVE_GRAVEYARD && rand() % 100 < 60) {
        // Graveyard ghosts in graveyard
        SpawnNewGhost(ZONE_ACTIVE_GRAVEYARD, dayNight.currentDay);
    } else if (spawnZone == ZONE_TRAP_FIELD && rand() % 100 < 60) {
        // Trap ghosts near trap area
        SpawnNewGhost(ZONE_TRAP_FIELD, dayNight.currentDay);
    } else if (spawnZone == ZONE_CLUTTERED_YARD && ghosts.size() < MAX_GHOSTS/2) {
        // Hunter and basic ghosts in yard
        if (rand() % 100 < 30) {
            SpawnNewGhost(ZONE_CLUTTERED_YARD, dayNight.currentDay);
        }
    } else if (spawnZone == ZONE_TWISTING_FOREST && rand() % 100 < 40) {
        // Forest ghosts
        SpawnNewGhost(ZONE_TWISTING_FOREST, dayNight.currentDay);
    }
}

    // Update ghost behaviors (ALWAYS - day and night)
    UpdateGhost(dt);
    
    // ==================== DEATH CONDITIONS ====================
    // Fire extinguished
    if (campfire.fuel <= 0 && !dayNight.isDaytime) {
        gameState = DEAD;
        return;
    }
    
    // Ghost reaches open window while player is in house
    if (playerInHouse) {
        for (auto& ghost : ghosts) {
            if (ghost.active) {
                for (auto& window : windows) {
                    if (window.open && window.openProgress > 0.8f) {
                        float distance = Vector2Distance(ghost.pos, window.position);
                        if (distance < 20.0f) {
                            // Ghost enters house
                            gameState = DEAD;
                            return;
                        }
                    }
                }
            }
        }
    }
    
    // ==================== CAMERA UPDATE ====================
    // Smooth camera follow with panic-based effects
    float cameraSmoothSpeed = 5.0f * dt;
    if (player.panic > 50.0f) {
        cameraSmoothSpeed = 3.0f * dt; // Slower camera when panicked
    }
    
    camera.target.x = Lerp(camera.target.x, player.pos.x, cameraSmoothSpeed);
    camera.target.y = Lerp(camera.target.y, player.pos.y, cameraSmoothSpeed);
    
    UpdateCameraBoundaries();
    UpdateScreenShake(dt);
    
    // Add camera shake based on panic
    if (player.panic > 70.0f) {
        float shakeIntensity = (player.panic - 70.0f) / 30.0f;
        camera.target.x += sinf(GetTime() * 30.0f) * shakeIntensity * 3.0f;
        camera.target.y += cosf(GetTime() * 25.0f) * shakeIntensity * 3.0f;
    }
    
    // ==================== ACHIEVEMENTS & SCORING ====================
    // Survival bonus
    if (!dayNight.isDaytime) {
        static float survivalTimer = 0.0f;
        survivalTimer += dt;
        if (survivalTimer > 30.0f) { // Every 30 seconds at night
            survivalTimer = 0.0f;
            score += 100 * dayNight.currentDay;
            // Show "+100 Survival" popup
            CreateParticle(player.pos, GOLD, 12.0f, (Vector2){0, -40}, 1.5f);
        }
    }
    
    // Tree interactions
    horrorMap.UpdateTreeInteractions(player.pos, inventory, player.panic);
    
    // Add horror effects based on sanity/panic
    if (player.panic > 70.0f) {
        horrorMap.ShiftPathsBasedOnSanity(player.panic);
    }
    
    // Efficiency bonus for keeping fire above 75%
    if (campfire.fuel > 75.0f && campfire.isLit) {
        efficiencyTimer += dt;
        if (efficiencyTimer > 10.0f) {
            efficiencyTimer = 0.0f;
            score += 50;
            riskMultiplier += 0.1f;
        }
    }



    // ========== FIX: SAFETY CHECK - ENSURE ONLY ONE WINDOW IS OPEN ==========
static int lastSafetyCheck = 0;
lastSafetyCheck++;
if (lastSafetyCheck > 60) { // Run every second
    lastSafetyCheck = 0;
    
    int openCount = 0;
    int lastOpenIndex = -1;
    
    for (int i = 0; i < (int)windows.size(); i++) {
        if (windows[i].open && windows[i].openProgress > 0.3f && !windows[i].isBroken) {
            openCount++;
            lastOpenIndex = i;
        }
    }
    
    // If more than one window is open, close extras
    if (openCount > MAX_CONCURRENT_OPEN_WINDOWS) {
        #ifdef _DEBUG
        printf("[WINDOW SAFETY] Found %d open windows, closing extras\n", openCount);
        #endif
        
        // Keep only the first open window, close all others
        bool keptOne = false;
        for (int i = 0; i < (int)windows.size(); i++) {
            if (windows[i].open && windows[i].openProgress > 0.3f && !windows[i].isBroken) {
                if (!keptOne) {
                    keptOne = true; // Keep this one
                } else {
                    windows[i].open = false;
                    windows[i].openProgress = 0.0f;
                    windows[i].openCooldownTimer = WINDOW_COOLDOWN_AFTER_CLOSE;
                }
            }
        }
    }
}

}














// --------------------------- DRAW ---------------------------


void DrawWindows() {
    // Static variables for visual feedback
    static int lastClosedWindowIndex = -1;
    static Vector2 lastClosedWindowPos = {0, 0};
    static float closeFeedbackTimer = 0.0f;
    static int lastRepairedWindowIndex = -1;
    static Vector2 lastRepairedWindowPos = {0, 0};
    static float repairFeedbackTimer = 0.0f;
    
    // Update timers
    closeFeedbackTimer += GetFrameTime();
    repairFeedbackTimer += GetFrameTime();
    
    for (int i = 0; i < (int)windows.size(); i++) {
        Window &w = windows[i];
        
        Texture2D* windowTex = nullptr;
        float rotation = 0;
        
        // Select appropriate texture based on wall side
        switch (w.wallSide) {
            case 0: windowTex = &topWindowTexture; rotation = 0; break;
            case 1: windowTex = &sideWindowTexture; rotation = 90; break;
            case 2: windowTex = &bottomWindowTexture; rotation = 180; break;
            case 3: windowTex = &sideWindowTexture; rotation = -90; break;
        }
        
        if (!windowTex) continue;
        
        // Determine frame based on open progress with smooth transitions
        int frame = 0;
        if (w.openProgress > 0.3f && w.openProgress < 0.7f) {
            frame = 1;
        } else if (w.openProgress >= 0.7f) {
            frame = 2;
        }
        
        Rectangle srcRect = {(float)frame * 40, 0, 40, 40};
        Rectangle destRect = {w.position.x - 20, w.position.y - 20, 40, 40};
        
        // Apply tint based on window state
        Color windowTint = WHITE;
        if (w.isBroken) {
            windowTint = GRAY;
        } else if (w.isLocked) {
            windowTint = BLUE;
        } else if (!w.open) {
            windowTint = (Color){200, 200, 255, 255}; // Slightly blue when closed
        }
        
        // Draw window with rotation
        DrawTexturePro(*windowTex, srcRect, destRect, {20, 20}, rotation, windowTint);
        
        // WARNING GLOW - Shows before window opens
        if (upgrades.autoWindowSensor.purchased && w.warningTimer > 0.0f) {
            float pulse = 0.5f + sinf(GetTime() * 6.0f) * 0.4f;
            float glowAlpha = (w.warningTimer / 2.5f) * pulse * 0.4f;
            
            // Glow effect
            DrawCircleV(w.position, 30, Fade(ORANGE, glowAlpha));
            
            // Countdown ring
            float progress = 1.0f - (w.warningTimer / 2.5f);
            DrawRing(w.position, 28, 32, -90, -90 + (360 * progress), 16, Fade(RED, pulse * 0.6f));
            
            // Warning text
            if (playerInHouse) {
                const char* warningText = "WINDOW OPENING!";
                int textWidth = MeasureText(warningText, 14);
                DrawText(warningText, w.position.x - textWidth/2, w.position.y - 45, 
                        14, Fade(RED, pulse));
            }
        }
        
        // OPEN WINDOW GLOW
        if (w.open && w.openProgress > 0.3f) {
            float glowIntensity = w.openProgress;
            float pulse = 0.6f + sinf(GetTime() * 5.0f) * 0.2f;
            
            // Different glow colors based on state
            Color glowColor = RED;
            if (w.isBroken) {
                glowColor = (Color){150, 50, 50, 255}; // Dark red for broken
                pulse = 0.8f + sinf(GetTime() * 3.0f) * 0.2f; // Slower pulse
            } else if (w.isLocked) {
                glowColor = (Color){100, 100, 255, 255}; // Blue for locked
            }
            
            // Red danger glow
            DrawCircleV(w.position, 25 + (10.0f * glowIntensity), 
                      Fade(glowColor, glowIntensity * pulse * 0.3f));
            
            // Pulsing ring
            DrawRing(w.position, 25, 30, 0, 360, 16, 
                    Fade(glowColor, glowIntensity * pulse * 0.5f));
            
            // Danger text when fully open
            if (w.openProgress >= 1.0f && playerInHouse) {
                const char* dangerText = "DANGER!";
                if (w.isBroken) dangerText = "BROKEN!";
                else if (w.isLocked) dangerText = "LOCKED";
                
                int textWidth = MeasureText(dangerText, 16);
                DrawText(dangerText, w.position.x - textWidth/2, w.position.y - 60, 
                        16, Fade(glowColor, pulse));
            }
        }
        
        // BROKEN WINDOW INDICATOR
        if (w.isBroken) {
            // Cracked overlay effect
            for (int j = 0; j < 3; j++) {
                float crackAngle = (float)j * 120.0f;
                Vector2 start = {
                    w.position.x + cosf(DEG2RAD * crackAngle) * 10,
                    w.position.y + sinf(DEG2RAD * crackAngle) * 10
                };
                Vector2 end = {
                    w.position.x + cosf(DEG2RAD * (crackAngle + 180)) * 10,
                    w.position.y + sinf(DEG2RAD * (crackAngle + 180)) * 10
                };
                DrawLineEx(start, end, 2.0f, Fade(RED, 0.7f));
            }
            
            // "X" mark
            DrawLineEx((Vector2){w.position.x - 15, w.position.y - 15},
                      (Vector2){w.position.x + 15, w.position.y + 15},
                      3.0f, Fade(RED, 0.7f));
            DrawLineEx((Vector2){w.position.x + 15, w.position.y - 15},
                      (Vector2){w.position.x - 15, w.position.y + 15},
                      3.0f, Fade(RED, 0.7f));
            
            // Broken text
            const char* brokenText = "BROKEN";
            int textWidth = MeasureText(brokenText, 12);
            DrawText(brokenText, w.position.x - textWidth/2, w.position.y + 25, 
                    12, Fade(RED, 0.8f));
            
            // Repair hint when player is near
            float distanceToPlayer = Vector2Distance(player.pos, w.position);
            if (distanceToPlayer < 60.0f && playerInHouse) {
                const char* repairHint = "Press E to repair (3 wood)";
                int hintWidth = MeasureText(repairHint, 12);
                DrawText(repairHint, w.position.x - hintWidth/2, w.position.y - 80, 
                        12, (Color){220, 180, 100, 220});
            }
        }
        
        // LOCKED WINDOW INDICATOR
        if (w.isLocked && !w.isBroken) {
            // Lock icon effect
            DrawCircleV(w.position, 18, Fade((Color){100, 100, 200, 80}, 0.3f));
            
            // Small lock symbol
            DrawCircleV(w.position, 8, Fade(BLUE, 0.6f));
            DrawRectangle(w.position.x - 3, w.position.y - 15, 6, 10, Fade(BLUE, 0.8f));
            
            // Lock/unlock hint
            float distanceToPlayer = Vector2Distance(player.pos, w.position);
            if (distanceToPlayer < 60.0f && playerInHouse) {
                const char* lockHint = "Press R to unlock (1 wood + 10 coins)";
                int hintWidth = MeasureText(lockHint, 10);
                DrawText(lockHint, w.position.x - hintWidth/2, w.position.y - 75, 
                        10, (Color){150, 150, 255, 200});
            }
        }
        
        // NORMAL WINDOW PROXIMITY HINT
        if (!w.isBroken && !w.isLocked && w.open && playerInHouse) {
            float distanceToPlayer = Vector2Distance(player.pos, w.position);
            if (distanceToPlayer < 100.0f) {
                // Distance indicator
                const char* distanceText = TextFormat("%.0f", distanceToPlayer);
                int textWidth = MeasureText(distanceText, 12);
                DrawText(distanceText, w.position.x - textWidth/2, w.position.y - 40, 
                        12, distanceToPlayer < 70.0f ? GREEN : YELLOW);
                
                // Auto-close hint
                if (distanceToPlayer < 70.0f) {
                    const char* closeHint = "AUTO-CLOSE";
                    int hintWidth = MeasureText(closeHint, 10);
                    DrawText(closeHint, w.position.x - hintWidth/2, w.position.y - 55, 
                            10, Fade(GREEN, 0.8f));
                }
            }
        }
    }
    
    // ========== VISUAL FEEDBACK FOR RECENTLY CLOSED WINDOWS ==========
    
    // Closed window feedback
    if (lastClosedWindowIndex >= 0 && lastClosedWindowIndex < (int)windows.size() && 
        closeFeedbackTimer < 1.5f) {
        
        float alpha = 1.0f - (closeFeedbackTimer / 1.5f);
        float pulse = 0.7f + sinf(GetTime() * 10.0f) * 0.3f;
        
        // "SECURED!" text
        const char* securedText = "SECURED!";
        int textWidth = MeasureText(securedText, 18);
        Vector2 textPos = {lastClosedWindowPos.x - textWidth/2, lastClosedWindowPos.y - 50};
        
        // Text with outline
        DrawText(securedText, textPos.x + 1, textPos.y + 1, 18, Fade(BLACK, alpha * 0.5f));
        DrawText(securedText, textPos.x, textPos.y, 18, Fade(GREEN, alpha * pulse));
        
        // Plus points
        const char* pointsText = "+25";
        int pointsWidth = MeasureText(pointsText, 16);
        Vector2 pointsPos = {lastClosedWindowPos.x - pointsWidth/2, lastClosedWindowPos.y - 70};
        DrawText(pointsText, pointsPos.x, pointsPos.y, 16, Fade(GOLD, alpha));
        
        // Occasional celebration particles
        if (rand() % 100 < 15 * GetFrameTime() * 60.0f) {
            Vector2 particlePos = {
                lastClosedWindowPos.x + RandRange(-15, 15),
                lastClosedWindowPos.y + RandRange(-15, 15)
            };
            CreateParticle(particlePos, GREEN, 
                         RandRange(2, 4), 
                         (Vector2){RandRange(-10, 10), -RandRange(20, 40)}, 
                         0.8f);
        }
    } else if (closeFeedbackTimer >= 1.5f) {
        // Reset after feedback duration
        lastClosedWindowIndex = -1;
        closeFeedbackTimer = 0.0f;
    }
    
    // Repaired window feedback
    if (lastRepairedWindowIndex >= 0 && lastRepairedWindowIndex < (int)windows.size() && 
        repairFeedbackTimer < 2.0f) {
        
        float alpha = 1.0f - (repairFeedbackTimer / 2.0f);
        float pulse = 0.7f + sinf(GetTime() * 8.0f) * 0.3f;
        
        // "REPAIRED!" text
        const char* repairedText = "REPAIRED!";
        int textWidth = MeasureText(repairedText, 20);
        Vector2 textPos = {lastRepairedWindowPos.x - textWidth/2, lastRepairedWindowPos.y - 60};
        
        // Text with outline
        DrawText(repairedText, textPos.x + 1, textPos.y + 1, 20, Fade(BLACK, alpha * 0.5f));
        DrawText(repairedText, textPos.x, textPos.y, 20, Fade(GOLD, alpha * pulse));
        
        // Bonus points
        const char* bonusText = "+100 BONUS";
        int bonusWidth = MeasureText(bonusText, 16);
        Vector2 bonusPos = {lastRepairedWindowPos.x - bonusWidth/2, lastRepairedWindowPos.y - 85};
        DrawText(bonusText, bonusPos.x, bonusPos.y, 16, Fade(GOLD, alpha));
    } else if (repairFeedbackTimer >= 2.0f) {
        // Reset after feedback duration
        lastRepairedWindowIndex = -1;
        repairFeedbackTimer = 0.0f;
    }
    
    // DEBUG: Draw closing radii
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3) && playerInHouse) {
        for (int i = 0; i < (int)windows.size(); i++) {
            Window &w = windows[i];
            if (w.open && !w.isBroken) {
                // Closing radius (green)
                DrawCircleLines(w.position.x, w.position.y, 70.0f, 
                              Fade(GREEN, 0.3f));
                // Warning radius (yellow)
                DrawCircleLines(w.position.x, w.position.y, 100.0f, 
                              Fade(YELLOW, 0.2f));
                
                // Distance text
                float dist = Vector2Distance(player.pos, w.position);
                const char* distText = TextFormat("%.0f", dist);
                DrawText(distText, w.position.x - 15, w.position.y - 40, 14, 
                        dist < 70.0f ? GREEN : YELLOW);
            }
        }
        
        // Current window status
        int openWindows = 0;
        int brokenWindows = 0;
        int lockedWindows = 0;
        
        for (const auto& w : windows) {
            if (w.open) openWindows++;
            if (w.isBroken) brokenWindows++;
            if (w.isLocked) lockedWindows++;
        }
        
        DrawText(TextFormat("Open: %d, Broken: %d, Locked: %d", 
                openWindows, brokenWindows, lockedWindows), 
                SCREEN_W - 250, 100, 16, WHITE);
    }
    #endif
}




void DrawPlayer() {
    // ==================== SPRITE SHEET CONSTANTS ====================
    const int FRAME_WIDTH = 50;
    const int FRAME_HEIGHT = 50;
    const int TOTAL_FRAMES = 15; // 750px width / 50px per frame
    
    // ==================== ANIMATION DEFINITIONS ====================
    // Frame ranges based on your sprite sheet:
    // Frames 0-1: Idle
    // Frames 2-5: Move Right (4 frames)
    // Frames 6-9: Move Left (4 frames)  
    // Frames 10-11: Move Down (2 frames)
    // Frames 12-14: Move Up (3 frames)
    
    // Animation speed (seconds per frame)
    const float ANIMATION_SPEED = 0.1f;
    
    // ==================== DETERMINE ANIMATION ====================
    int startFrame = 0;
    int frameCount = 2; // Default to idle (2 frames)
    bool shouldFlip = false;
    bool isMoving = player.isMoving;
    
    // Determine animation based on player state
    if (!isMoving) {
        // Idle animation
        startFrame = 0;
        frameCount = 2;
        
        // Face the direction we were last moving
        switch(player.direction) {
            case 0: // Down (idle down uses frame 0)
                startFrame = 0;
                break;
            case 1: // Left (idle left uses frame 1, flipped)
                startFrame = 1;
                shouldFlip = true;
                break;
            case 2: // Right (idle right uses frame 1)
                startFrame = 1;
                break;
            case 3: // Up (idle up uses frame 0)
                startFrame = 0;
                break;
        }
    } else {
        // Moving animations
        switch(player.direction) {
            case 0: // Moving Down
                startFrame = 10;
                frameCount = 2;
                break;
            case 1: // Moving Left
                startFrame = 6;
                frameCount = 4;
                shouldFlip = false; // Left frames are already facing left
                break;
            case 2: // Moving Right  
                startFrame = 2;
                frameCount = 4;
                shouldFlip = false;
                break;
            case 3: // Moving Up
                startFrame = 12;
                frameCount = 3;
                break;
            default:
                startFrame = 0;
                frameCount = 2;
                break;
        }
    }
    
    // ==================== UPDATE ANIMATION TIMER ====================
    static float animationTimer = 0.0f;
    static int currentAnimationFrame = 0;
    
    if (isMoving) {
        animationTimer += GetFrameTime();
        
        if (animationTimer >= ANIMATION_SPEED) {
            animationTimer = 0.0f;
            currentAnimationFrame++;
            
            // Loop animation
            if (currentAnimationFrame >= frameCount) {
                currentAnimationFrame = 0;
            }
        }
    } else {
        // Reset to first frame when idle
        currentAnimationFrame = 0;
        animationTimer = 0.0f;
    }
    
    // ==================== CALCULATE FINAL FRAME INDEX ====================
    int finalFrameIndex = startFrame + currentAnimationFrame;
    
    // Ensure frame index is within bounds
    if (finalFrameIndex < 0) finalFrameIndex = 0;
    if (finalFrameIndex >= TOTAL_FRAMES) finalFrameIndex = TOTAL_FRAMES - 1;
    
    // ==================== DRAW PLAYER SHADOW ====================
    DrawCircleV(player.pos, 14.0f, Fade(BLACK, 0.3f));
    
    // ==================== CALCULATE SOURCE RECTANGLE ====================
    Rectangle sourceRect = {
        (float)(finalFrameIndex * FRAME_WIDTH),  // X position
        0.0f,                                     // Y position (always 0)
        (float)FRAME_WIDTH,                       // Width
        (float)FRAME_HEIGHT                       // Height
    };
    
    // Handle horizontal flipping
    if (shouldFlip) {
        sourceRect.width = -(float)FRAME_WIDTH;    // Negative width flips horizontally
        sourceRect.x = (float)(finalFrameIndex * FRAME_WIDTH) + (float)FRAME_WIDTH;
    }
    
    // ==================== CALCULATE DESTINATION RECTANGLE ====================
    Rectangle destRect = {
        player.pos.x - (float)(FRAME_WIDTH / 2),   // Center horizontally
        player.pos.y - (float)(FRAME_HEIGHT / 2),  // Center vertically
        (float)FRAME_WIDTH,                        // Destination width
        (float)FRAME_HEIGHT                        // Destination height
    };
    
    // ==================== DETERMINE VISUAL EFFECTS ====================
    Color tintColor = WHITE;
    
    // Hurt effect (red tint)
    if (playerWasHurt && hurtTimer > 0) {
        float pulse = 0.6f + sinf(GetTime() * 10.0f) * 0.4f;
        tintColor = ColorLerp((Color){255, 150, 150, 255}, (Color){255, 100, 100, 255}, pulse);
    }
    // Panic effect (desaturated)
    else if (player.panic > 70.0f) {
        float pulse = 0.7f + sinf(GetTime() * 5.0f) * 0.3f;
        tintColor = ColorAlpha(tintColor, pulse);
    }
    // Night time effect (blue tint)
    else if (!dayNight.isDaytime && !playerInHouse) {
        tintColor = (Color){200, 220, 255, 255};
    }
    
    // ==================== DRAW PLAYER SPRITE ====================
    Texture2D* playerTexToUse = (currentPlayerSkin == 1 
    && pskin2Purchased) ? &pskin2Texture : &playerTexture;

    DrawTexturePro(
        *playerTexToUse,          // Your 750x50 sprite sheet
        sourceRect,             // Which frame to draw
        destRect,               // Where to draw it
        {                       // Origin point (center)
            (float)(FRAME_WIDTH / 2),
            (float)(FRAME_HEIGHT / 2)
        },
        0.0f,                   // Rotation
        tintColor               // Color tint
    );
    // Simple circular torch glow
// Flame-like torch glow (subtle, grounded)
if (torch.isOn && player.torchCharge > 0) {

    float chargeRatio = player.torchCharge / 100.0f;

    // Very subtle flame flicker (not sinusoidal)
    float flicker = 0.95f + (GetRandomValue(0, 10) / 100.0f);

    float glowRadius = 40.0f * chargeRatio * flicker;
    float glowAlpha  = 0.16f * chargeRatio;

    Vector2 glowPos = { player.pos.x, player.pos.y + 4 };

// Outer ember (deep orange, very soft)
DrawCircleV(
    glowPos,
    glowRadius,
    ColorAlpha((Color){255, 145, 60, 255}, glowAlpha * 0.6f)
);

// Mid flame body (warm orange)
DrawCircleV(
    glowPos,
    glowRadius * 0.65f,
    ColorAlpha((Color){255, 175, 90, 255}, glowAlpha)
);

// Inner heat core (golden, not white)
DrawCircleV(
    glowPos,
    glowRadius * 0.35f,
    ColorAlpha((Color){255, 210, 140, 255}, glowAlpha * 0.75f)
);



    // Debug visualization (F3 to show kill radius)
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        DrawCircleLines((int)player.pos.x, (int)player.pos.y, 100, ColorAlpha(GREEN, 0.3f));
        DrawText(TextFormat("Torch: %.0f%%", player.torchCharge), 
                (int)player.pos.x - 30, (int)player.pos.y - 120, 16, YELLOW);
    }
    #endif
}
    
    // ==================== DRAW RESOURCE INDICATOR (IF CARRYING) ====================
    if (player.holdingResource != nullptr) {
        Vector2 indicatorPos = {player.pos.x, player.pos.y - 40.0f};
        
        // Draw background circle
        DrawCircleV(indicatorPos, 10.0f, (Color){50, 50, 50, 200});
        DrawCircleLinesV(indicatorPos, 10.0f, (Color){200, 200, 200, 150});
        
        // Draw resource icon
        if (player.holdingResource->type == 0) { // Wood
            DrawText("W", (int)(indicatorPos.x - 5.0f), (int)(indicatorPos.y - 8.0f), 16, (Color){220, 180, 100, 255});
        } else if (player.holdingResource->type == 1) { // Coal
            DrawText("C", (int)(indicatorPos.x - 5.0f), (int)(indicatorPos.y - 8.0f), 16, (Color){80, 80, 80, 255});
        } else if (player.holdingResource->type == 2) { // Money
            DrawText("$", (int)(indicatorPos.x - 5.0f), (int)(indicatorPos.y - 8.0f), 16, GOLD);
        }
    }
    
    // ==================== DEBUG VISUALIZATION (OPTIONAL) ====================
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        // Show animation info
        DrawText(TextFormat("Frame: %d/%d", finalFrameIndex, TOTAL_FRAMES-1), 
                (int)player.pos.x - 50, (int)player.pos.y - 80, 16, GREEN);
        DrawText(TextFormat("Dir: %d", player.direction), 
                (int)player.pos.x - 30, (int)player.pos.y - 60, 16, YELLOW);
        DrawText(TextFormat("Moving: %s", isMoving ? "YES" : "NO"), 
                (int)player.pos.x - 40, (int)player.pos.y - 40, 16, isMoving ? GREEN : GRAY);
    }
    #endif
}



// ==================== FIXED DRAW GHOST ====================
void DrawGhost() {
    for (auto& ghost : ghosts) {
        if (!ghost.active || !ghost.visible) continue;
        
        // Skip invalid positions
        if (ghost.pos.x < -10000 || ghost.pos.x > 10000 || 
            ghost.pos.y < -10000 || ghost.pos.y > 10000) {
            continue;
        }
        
        // Choose texture
        Texture2D* textureToUse = &ghostTexture;
if (ghost.type == GHOST_HUNTER || ghost.type == GHOST_BOSS) {
    textureToUse = &mainGhostTexture;
}
if (currentGhostSkin == 1 && ghost2Purchased) {
    textureToUse = &ghost2Texture;
}

        
        // Size based on type
        float sizeMultiplier = 1.0f;
        if (ghost.type == GHOST_HUNTER) sizeMultiplier = 1.5f;
        if (ghost.type == GHOST_BOSS) sizeMultiplier = 2.0f;
        if (ghost.type == GHOST_SHADOW) sizeMultiplier = 0.8f;
        
        // Apply stealth transparency
        Color drawColor = ghost.color;
        drawColor.a = (unsigned char)(255 * ghost.transparency);
        
        // Draw ghost
        Rectangle srcRect = {(float)ghost.currentFrame * 50, 0, 50, 50};
        Rectangle destRect = {
            ghost.pos.x - 20 * sizeMultiplier, 
            ghost.pos.y - 20 * sizeMultiplier, 
            40 * sizeMultiplier, 
            40 * sizeMultiplier
        };
        
        DrawTexturePro(*textureToUse, srcRect, destRect, 
                      {20 * sizeMultiplier, 20 * sizeMultiplier}, 
                      0, drawColor);
        
        // Boss health bar
        if (ghost.isBoss && ghost.health > 0) {
            Vector2 barPos = {ghost.pos.x - 30, ghost.pos.y - 50};
            DrawRectangle(barPos.x, barPos.y, 60, 6, DARKGRAY);
            DrawRectangle(barPos.x, barPos.y, 60 * (ghost.health / 5.0f), 6, RED);
        }
    }
}


void DrawParticles() {
    for (auto &p : particles) {
        DrawCircleV(p.pos, p.size, Fade(p.color, p.life));
    }
    
    for (auto &b : bloodSplatters) {
        DrawCircleV(b.position, b.size, Fade(b.color, b.fade));
        DrawRing(b.position, b.size - 2, b.size, 0, 360, 8, Fade((Color){100, 0, 0, 100}, b.fade));
    }
    
    for (auto &b : breathParticles) {
        DrawCircleV(b.pos, b.size, Fade(b.color, b.life));
    }
}



void DrawTorchHealthBar(){
    // Small horizontal bar above player - using screen coordinates
    Vector2 screenPos = GetWorldToScreen2D(player.pos, camera);
    Vector2 barPos = {screenPos.x - 25, screenPos.y - 40};
    
    // Background
    DrawRectangle(barPos.x, barPos.y, 50, 6, DARKGRAY);
    
    // Fill based on torch charge
    float fillWidth = (player.torchCharge / 100.0f) * 50;
    DrawRectangle(barPos.x, barPos.y, fillWidth, 6, 
                 ColorLerp(RED, YELLOW, player.torchCharge / 100.0f));
}

void DrawFireHealthBar(){
    if (!campfire.isLit) return;
    
    // Small horizontal bar above campfire
    Vector2 barPos = {campfire.position.x - 30, campfire.position.y - 95};
    
    // Background
    DrawRectangle(barPos.x, barPos.y, 60, 8, DARKGRAY);
    
    // Fill based on campfire fuel
    float fillWidth = (campfire.fuel / 100.0f) * 60;

    DrawRectangle(barPos.x, barPos.y, fillWidth, 8, 
                 ColorLerp(RED, ORANGE, campfire.fuel / 100.0f));

    
    // Windows closed / ghosts scared
    DrawText(TextFormat("WINDOWS: %d", windowsClosed), SCREEN_W - 200, SCREEN_H - 50, 20, LIGHTGRAY);
    DrawText(TextFormat("GHOSTS: %d", ghostsScared), SCREEN_W - 200, SCREEN_H - 80, 20, LIGHTGRAY);
    
    // Upgrade points
    DrawText(TextFormat("WOOD: %d", inventory.wood), 20, SCREEN_H - 40, 20, GOLD);
    
}

void DrawGlitchEffect() {
    if (glitchTimer > 0) {
        // Draw random lines for glitch effect
        for (int i = 0; i < 20; i++) {
            int x = rand() % SCREEN_W;
            int width = rand() % 10 + 1;
            Color glitchColor = (rand() % 2) ? RED : BLUE;
            DrawRectangle(x, rand() % SCREEN_H, width, rand() % 20 + 1, 
                         Fade(glitchColor, glitchTimer * 0.5f));
        }
    }
}


static void DrawCenteredText(const char* text, int y, int fontSize, Color color)
{
    int w = MeasureText(text, fontSize);
    DrawText(text, (SCREEN_W - w) / 2, y, fontSize, color);
}

static bool DrawButton(Rectangle rect, const char* label, Color base, Color hover)
{
    bool hoverState = CheckCollisionPointRec(GetMousePosition(), rect);
    Color c = hoverState ? hover : base;

    DrawRectangleRec(rect, Fade((Color){20, 20, 30, 255}, 0.9f));
    DrawRectangleLinesEx(rect, 2, c);

    int textW = MeasureText(label, 28);
    DrawText(label,
        rect.x + rect.width / 2 - textW / 2,
        rect.y + 12,
        28,
        c);

    return hoverState;
}


void DrawGameOver() {
    static float deathAnimTime = 0.0f;
    static float flickerTimer = 0.0f;
    static bool showStats = false;
    deathAnimTime += GetFrameTime();
    flickerTimer += GetFrameTime();
    
    int centerX = VIRTUAL_WIDTH / 2;
    int centerY = VIRTUAL_HEIGHT / 2;
    
    // ==================== HORROR BACKGROUND EFFECTS ====================
    // Dark red overlay with pulse
    float pulse = 0.4f + sinf(deathAnimTime * 2.5f) * 0.3f;
    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, ColorAlpha((Color){40, 0, 0, 180}, pulse));
    
    // Random screen blood splatters
    if (flickerTimer > 0.08f) {
        flickerTimer = 0.0f;
        for (int i = 0; i < 2; i++) {
            Vector2 splatPos = {
                RandRange(0, VIRTUAL_WIDTH),
                RandRange(0, VIRTUAL_HEIGHT)
            };
            float splatSize = RandRange(10, 40);
            DrawCircleV(splatPos, splatSize, ColorAlpha((Color){120, 20, 20, 80}, RandRange(0.1f, 0.3f)));
            
            // Blood drip effect
            DrawLineEx(splatPos,
                     (Vector2){splatPos.x, splatPos.y + RandRange(20, 60)},
                     RandRange(1, 3),
                     ColorAlpha((Color){100, 10, 10, 120}, 0.5f));
        }
    }
    
    // Distortion lines (like TV static)
    for (int i = 0; i < 5; i++) {
        float yPos = sinf(deathAnimTime * 0.5f + i) * 50 + centerY;
        DrawLine(0, (int)yPos, VIRTUAL_WIDTH, (int)yPos, ColorAlpha((Color){30, 0, 0, 30}, 0.3f));
    }
    
    // ==================== MAIN TITLE WITH HORROR EFFECT ====================
    const char* title = "YOU DIED";
    int titleSize = 84;
    int titleWidth = MeasureText(title, titleSize);
    int titleY = centerY - 180;
    
    // Ghostly echo effect
    for (int echo = 4; echo > 0; echo--) {
        float echoAlpha = 0.05f * echo;
        float echoOffset = echo * 2.0f;
        DrawText(title,
                centerX - titleWidth/2 + sinf(deathAnimTime * 1.5f) * echoOffset,
                titleY + cosf(deathAnimTime * 1.2f) * echoOffset,
                titleSize,
                ColorAlpha((Color){150, 50, 50, 255}, echoAlpha));
    }
    
    // Main title with blood drip
    float titlePulse = 0.6f + sinf(deathAnimTime * 3.0f) * 0.4f;
    DrawText(title,
            centerX - titleWidth/2,
            titleY,
            titleSize,
            ColorAlpha((Color){220, 40, 40, 255}, titlePulse));
    
    // Subtitle
    const char* subtitle = "Consumed by the Night";
    int subtitleSize = 28;
    int subtitleWidth = MeasureText(subtitle, subtitleSize);
    DrawText(subtitle,
            centerX - subtitleWidth/2,
            titleY + 90,
            subtitleSize,
            ColorAlpha((Color){180, 100, 100, 180}, 0.8f));
    
    // ==================== STATS CONTAINER ====================
    if (deathAnimTime > 1.5f) {
        showStats = true;
    }
    
    if (showStats) {
        int statsWidth = 520;
        int statsHeight = 240;
        int statsX = centerX - statsWidth/2;
        int statsY = centerY - 80;
        
        // Animated reveal
        float revealProgress = Clamp((deathAnimTime - 1.5f) / 0.5f, 0.0f, 1.0f);
        statsY -= (int)(50 * (1.0f - revealProgress));
        
        // Container with blood edges
        DrawRectangle(statsX, statsY, statsWidth, statsHeight, ColorAlpha((Color){20, 10, 10, 220}, 0.95f));
        
        // Bloody border
        for (int i = 0; i < 3; i++) {
            DrawRectangleLinesEx((Rectangle){(float)statsX - i, (float)statsY - i,
                                           (float)statsWidth + i*2, (float)statsHeight + i*2},
                              1.0f, ColorAlpha((Color){100 + i*20, 20 + i*10, 20 + i*10, 150}, 0.7f));
        }
        
        // Container title
        const char* statsTitle = "FINAL STATISTICS";
        DrawText(statsTitle,
                centerX - MeasureText(statsTitle, 30)/2,
                statsY + 15,
                30,
                ColorAlpha(GOLD, revealProgress));
        
        // Stats content
        int statStartY = statsY + 70;
        int lineHeight = 32;
        int column1X = statsX + 40;
        int column2X = statsX + statsWidth - 200;
        
        // Column 1
int labelFontSize = 22;
int valuePadding  = 12;

// Final Score
const char* scoreLabel = "Final Score:";
int scoreValueX = column1X + MeasureText(scoreLabel, labelFontSize) + valuePadding;

DrawText(scoreLabel, column1X, statStartY, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("%d", score), scoreValueX, statStartY, labelFontSize,
         ColorAlpha(GOLD, revealProgress));

// Time Survived
const char* timeLabel = "Time Survived:";
int timeValueX = column1X + MeasureText(timeLabel, labelFontSize) + valuePadding;

DrawText(timeLabel, column1X, statStartY + lineHeight, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("%.1f", gameTime), timeValueX, statStartY + lineHeight,
         labelFontSize, ColorAlpha(SKYBLUE, revealProgress));

// Day Reached
const char* dayLabel = "Day Reached:";
int dayValueX = column1X + MeasureText(dayLabel, labelFontSize) + valuePadding;

DrawText(dayLabel, column1X, statStartY + lineHeight * 2, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("Day %d", dayNight.currentDay), dayValueX,
         statStartY + lineHeight * 2, labelFontSize,
         ColorAlpha(ORANGE, revealProgress));

int col2X = column1X + 250;

// Windows Closed
const char* windowsLabel = "Windows Closed:";
int windowsValueX = col2X + MeasureText(windowsLabel, labelFontSize) + valuePadding;

DrawText(windowsLabel, col2X, statStartY, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("%d", windowsClosed), windowsValueX, statStartY,
         labelFontSize, ColorAlpha(BLUE, revealProgress));

// Ghosts Scared
const char* ghostsLabel = "Ghosts Scared:";
int ghostsValueX = col2X + MeasureText(ghostsLabel, labelFontSize) + valuePadding;

DrawText(ghostsLabel, col2X, statStartY + lineHeight, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("%d", ghostsScared), ghostsValueX,
         statStartY + lineHeight, labelFontSize,
         ColorAlpha(PURPLE, revealProgress));

// Notes Found
const char* notesLabel = "Notes Found:";
int notesValueX = col2X + MeasureText(notesLabel, labelFontSize) + valuePadding;

DrawText(notesLabel, col2X, statStartY + lineHeight * 2, labelFontSize,
         ColorAlpha(LIGHTGRAY, revealProgress));
DrawText(TextFormat("%d/%d", totalNotesCollected, totalNotesAvailable),
         notesValueX, statStartY + lineHeight * 2,
         labelFontSize, ColorAlpha(GREEN, revealProgress));

        // ==================== BUTTONS ====================
        if (deathAnimTime > 2.5f) {
            int buttonWidth = 220;
            int buttonHeight = 55;
            int buttonY = statsY + statsHeight + 30;
            int buttonSpacing = 25;
            
            // Restart Button
            Rectangle restartBtn = {
                (float)(centerX - buttonWidth - buttonSpacing/2),
                (float)buttonY,
                (float)buttonWidth,
                (float)buttonHeight
            };
            
            bool restartHover = CheckCollisionPointRec(GetVirtualMouse(), restartBtn);
            Color restartColor = restartHover ? 
                ColorAlpha((Color){60, 180, 60, 255}, 0.9f) : 
                ColorAlpha((Color){40, 140, 40, 255}, 0.8f);
            
            // Button with blood effect
            DrawRectangleRounded(restartBtn, 0.1f, 8, restartColor);
            DrawRectangleRoundedLinesEx(restartBtn, 0.1f, 8, 2.0f, ColorAlpha((Color){100, 255, 100, 255}, 0.9f));
            
            const char* restartText = "TRY AGAIN";
            int restartTextWidth = MeasureText(restartText, 26);
            DrawText(restartText,
                    centerX - buttonWidth - buttonSpacing/2 + buttonWidth/2 - restartTextWidth/2,
                    buttonY + 15,
                    26, WHITE);
            
            // Upgrades Button
            Rectangle upgradesBtn = {
                (float)(centerX + buttonSpacing/2),
                (float)buttonY,
                (float)buttonWidth,
                (float)buttonHeight
            };
            
            bool upgradesHover = CheckCollisionPointRec(GetVirtualMouse(), upgradesBtn);
            Color upgradesColor = upgradesHover ? 
                ColorAlpha((Color){180, 120, 60, 255}, 0.9f) : 
                ColorAlpha((Color){140, 90, 40, 255}, 0.8f);
            
            DrawRectangleRounded(upgradesBtn, 0.1f, 8, upgradesColor);
            DrawRectangleRoundedLinesEx(upgradesBtn, 0.1f, 8, 2.0f, ColorAlpha((Color){255, 200, 100, 255}, 0.9f));
            
            const char* upgradesText = "UPGRADES";
            int upgradesTextWidth = MeasureText(upgradesText, 26);
            DrawText(upgradesText,
                    centerX + buttonSpacing/2 + buttonWidth/2 - upgradesTextWidth/2,
                    buttonY + 15,
                    26, WHITE);
            
            // Click handling
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (restartHover) {
                    ResetGame();
                    gameState = PLAYING;
                } else if (upgradesHover) {
                    gameState = UPGRADES;
                }
            }
            
            // Keyboard shortcuts
            if (IsKeyPressed(KEY_ENTER)) {
                ResetGame();
                gameState = PLAYING;
            }
            if (IsKeyPressed(KEY_U)) {
                gameState = UPGRADES;
            }
        }
    }
    
    // ==================== RANDOM SCREEN FLICKER ====================
    static float lastFlickerTime = 0.0f;
    static float flickerIntensity = 0.0f;
    
    if (deathAnimTime - lastFlickerTime > RandRange(0.8f, 2.5f)) {
        lastFlickerTime = deathAnimTime;
        flickerIntensity = RandRange(0.1f, 0.5f);
    }
    
    if (flickerIntensity > 0.0f) {
        flickerIntensity -= GetFrameTime() * 2.0f;
        DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, 
                     ColorAlpha((Color){255, 50, 50, 255}, flickerIntensity * 0.7f));
    }
    
    // ==================== RANDOM GHOSTLY MESSAGES ====================
    if (deathAnimTime > 4.0f) {
        const char* ghostMessages[] = {
            "The fire has gone out...",
            "They were waiting for you...",
            "Darkness claims another...",
            "Your story ends here...",
            "The house is hungry...",
            "Join the others in the dark...",
            "No escape from the night...",
            "The whispers were real..."
        };
        
        float msgTimer = fmodf(deathAnimTime - 4.0f, 6.0f);
        if (msgTimer < 3.0f) {
            int msgIndex = ((int)(deathAnimTime - 4.0f) / 3) % 8;
            float msgAlpha = sinf(msgTimer * PI) * 0.7f;
            
            const char* message = ghostMessages[msgIndex];
            int msgWidth = MeasureText(message, 22);
            
            DrawText(message,
                    centerX - msgWidth/2,
                    VIRTUAL_HEIGHT - 100,
                    22,
                    ColorAlpha((Color){200, 150, 150, 220}, msgAlpha));
        }
    }
}
// ==================== SIMPLE UI FUNCTION ====================

void DrawSimpleUI()
{
    float t = GetTime();

    // ==================== TOP FADE STRIP ====================
    // subtle dark fade for readability (not a container)
    DrawRectangleGradientV(
        0, 0, SCREEN_W, 42,
        Fade(BLACK, 0.65f),
        Fade(BLACK, 0.0f)
    );

    // ==================== SCORE ====================
// ==================== PLAYER HEALTH (TOP LEFT) ====================
{
    float healthPct = player.health / 100.0f;
    float t = GetTime();

    int barX = 40;
    int barY = 14;
    int barW = 130;
    int barH = 8;

    // Subtle background strip (NOT a container)
    DrawRectangle(
        barX - 4,
        barY - 6,
        barW + 8,
        barH + 12,
        Fade(BLACK, 0.35f)
    );

    // Background bar
    DrawRectangle(
        barX,
        barY,
        barW,
        barH,
        Fade((Color){40, 10, 10, 255}, 0.9f)
    );

    // Health color logic
    Color healthColor;
    if (healthPct > 0.65f)
        healthColor = ColorLerp(GREEN, YELLOW, 1.0f - healthPct);
    else if (healthPct > 0.30f)
        healthColor = ColorLerp(YELLOW, ORANGE, 1.0f - (healthPct / 0.65f));
    else {
        float pulse = 0.6f + sinf(t * 6.0f) * 0.4f;
        healthColor = ColorAlpha(RED, pulse);
    }

    // Health fill
    DrawRectangle(
        barX,
        barY,
        (int)(barW * healthPct),
        barH,
        healthColor
    );

    // Thin highlight (glass feel)
    DrawRectangle(
        barX,
        barY,
        (int)(barW * healthPct),
        2,
        Fade(WHITE, 0.25f)
    );

    // Text label
    DrawText(
        "HP",
        barX - 25,
        barY - 4,
        14,
        Fade(LIGHTGRAY, 0.8f)
    );

    // Numeric health (only shows when low → psychological pressure)
    if (healthPct < 0.35f)
    {
        DrawText(
            TextFormat("%d", (int)player.health),
            barX + barW + 6,
            barY - 6,
            14,
            healthColor
        );
    }
}


    // ==================== DAY / NIGHT ====================
    Color timeColor = dayNight.isDaytime
        ? LIGHTGRAY
        : ColorAlpha((Color){160, 160, 255, 255}, 0.8f + sinf(t * 2.0f) * 0.2f);

    DrawText(
        TextFormat("DAY %d", dayNight.currentDay),
        SCREEN_W / 2 - 42,
        8,
        20,
        timeColor
    );

    // ==================== ZONE STATUS (SAFE / EXPOSED) ====================
    Color dangerPulse = ColorAlpha(
        RED,
        0.6f + sinf(t * 3.0f) * 0.3f
    );

    DrawText(
        playerInHouse ? "SAFE" : "EXPOSED",
        SCREEN_W - 80,
        10,
        18,
        playerInHouse ? GREEN : dangerPulse
    );

    // ==================== ZONE ICON ====================
    const char* zoneIcons[] = { "🏠", "🌳", "⚰️", "🌲", "⭕", "🛣️" };
    if (currentZone >= 0 && currentZone < 6)
    {
        DrawText(
            zoneIcons[currentZone],
            SCREEN_W - 115,
            7,
            22,
            WHITE
        );
    }

    // ==================== FIRE STATUS (TOP RIGHT) ====================
    if (campfire.isLit)
    {
        float barWidth = 120;
        float barX = SCREEN_W - barWidth - 18;
        float barY = 42;

        float fuelPct = campfire.fuel / 100.0f;

        // background
        DrawRectangle(
            barX,
            barY,
            barWidth,
            10,
            Fade(BLACK, 0.6f)
        );

        // flicker effect when low
        float flicker =
            fuelPct < 0.25f
            ? 0.7f + sinf(t * 14.0f) * 0.3f
            : 1.0f;

        Color fireColor = ColorLerp(RED, ORANGE, fuelPct);
        fireColor = ColorAlpha(fireColor, flicker);

        DrawRectangle(
            barX,
            barY,
            barWidth * fuelPct,
            10,
            fireColor
        );

        // label
        DrawText(
            "FIRE",
            barX,
            barY - 14,
            14,
            ColorAlpha(ORANGE, 0.9f)
        );
    }
}



void DrawUpgradeBox(int x, int y, const char* name, const char* desc, int cost, bool purchased, bool available, const char* key) {
    // Box background
    Color boxColor = purchased ? (Color){40, 80, 40, 220} : 
                    available ? (Color){60, 40, 20, 220} : 
                    (Color){30, 25, 20, 180};
    
    DrawRectangle(x, y, 250, 80, boxColor);
    DrawRectangleLinesEx((Rectangle){(float)x, (float)y, 250, 80}, 2, 
                        purchased ? (Color){80, 160, 80, 200} : 
                        available ? (Color){160, 120, 80, 200} : 
                        (Color){80, 70, 60, 150});
    
    // Upgrade name
    DrawText(name, x + 10, y + 10, 20, purchased ? GREEN : WHITE);
    
    // Description
    DrawText(desc, x + 10, y + 35, 14, (Color){180, 180, 150, 220});
    
    // Cost or status
    if (purchased) {
        DrawText("PURCHASED", x + 160, y + 10, 16, GREEN);
    } else if (available) {
        DrawText(TextFormat("%d WOOD", cost), x + 160, y + 10, 16, GOLD);
    } else {
        DrawText("LOCKED", x + 180, y + 10, 16, DARKGRAY);
    }
    
    // Key indicator
    DrawCircle(x + 235, y + 40, 15, (Color){40, 40, 50, 200});
    DrawText(key, x + 230, y + 32, 20, (Color){200, 200, 200, 255});
}

bool DrawButton(int x, int y, int width, int height, const char* text, Color color) {
    bool clicked = false;
    Vector2 mousePos = GetMousePosition();
    
    // Check if mouse is over button
    bool mouseOver = CheckCollisionPointRec(mousePos, (Rectangle){(float)x, (float)y, (float)width, (float)height});
    
    // Draw button
    Color buttonColor = mouseOver ? Fade(color, 0.9f) : Fade(color, 0.7f);
    DrawRectangle(x, y, width, height, buttonColor);
    DrawRectangleLines(x, y, width, height, mouseOver ? WHITE : (Color){200, 200, 200, 150});
    
    // Draw text
    int textWidth = MeasureText(text, 12);
    DrawText(text, x + width/2 - textWidth/2, y + height/2 - 6, 12, WHITE);
    
    // Check for click
    if (mouseOver && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        clicked = true;
    }
    
    return clicked;
}


// ==================== KEYBOARD SCROLLING ====================
// Add this to your existing input handling or create a new function
void HandleUpgradesMenuInput() {
    // Keyboard scrolling
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        if (scrollIndex > 0) {
            scrollIndex--;
            // PlaySound(scrollSound);
        }
    }
    
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        // Calculate total pages
        int totalCards = 9; // Your total cards count
        int totalPages = (totalCards + 2) / 3; // 3 cards per page
        
        if ((scrollIndex + 1) < totalPages) {
            scrollIndex++;
            // PlaySound(scrollSound);
        }
    }
    
    // Handle number key purchases (1-9)
    for (int i = 0; i < 9; i++) {
        if (IsKeyPressed(KEY_ONE + i)) {
            int cardIndex = scrollIndex * 3 + (i % 3); // Adjust based on visible cards
            if (cardIndex < 9) { // totalCards
                // Simulate click on that card
                // You could call a purchase function directly here
                TraceLog(LOG_INFO, "Keyboard purchase attempt for card %d", cardIndex + 1);
            }
        }
    }
}



// ==================== MOUSE CLICK HANDLER ====================
void HandleUpgradesMenuClick() {
    // Only handle clicks if mouse button is pressed
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) return;
    
    Vector2 mousePos = GetMousePosition();
    int centerX = VIRTUAL_WIDTH / 2;
    int currencyY = 60 + 90; // titleY + 90
    
    // ========== SCROLL BUTTONS ==========
    int scrollButtonWidth = 60;
    int scrollButtonHeight = 120;
    int scrollButtonY = currencyY + 150;
    
    // Left scroll button
    Rectangle leftScrollBtn = {30, (float)scrollButtonY, (float)scrollButtonWidth, (float)scrollButtonHeight};
    if (CheckCollisionPointRec(mousePos, leftScrollBtn) && scrollIndex > 0) {
        scrollIndex--;
        // PlaySound(clickSound);
        return;
    }
    
    // Right scroll button
    Rectangle rightScrollBtn = {VIRTUAL_WIDTH - 30 - scrollButtonWidth, (float)scrollButtonY, 
                               (float)scrollButtonWidth, (float)scrollButtonHeight};
    
    // Define cards for total calculation
    struct UpgradeCard {
        const char* name;
        const char* description;
        int cost;
        bool* purchased;
        bool available;
        int index;
        const char* fallbackIcon;
    };
    
    UpgradeCard cards[] = {
        {"GHOST SPEED", "Move 30% faster", 300, &upgrades.fasterMovement.purchased, true, 1, "👻"},
        {"ENDURANCE", "Torch lasts 50% longer", 500, &upgrades.longerTorchBattery.purchased, true, 2, "⏳"},
        {"QUICK RECOVER", "Ghost scare cooldown -50%", 600, &upgrades.ghostScareCooldownReduced.purchased, true, 3, "⚡"},
        {"SHADOW FORM", "Alternative player skin", 10, &pskin2Purchased, pskin2Purchased || inventory.wood >= 8, 4, "🌑"},
        {"BLOOD GHOST", "Alternative ghost texture", 600, &ghost2Purchased, ghost2Purchased || inventory.wood >= 600, 5, "🩸"},
        {"HELLFIRE", "Upgraded fireplace", 1000, &fireplaceUpgradePurchased, fireplaceUpgradePurchased || inventory.wood >= 1000, 6, "🔥"},
        {"WIDE BEAM", "Torch radius +50%", 700, &upgrades.torchScareRadius.purchased, true, 7, "🔦"},
        {"SIXTH SENSE", "Windows glow warning", 800, &upgrades.autoWindowSensor.purchased, true, 8, "👁"},
    };
    
    int totalCards = sizeof(cards) / sizeof(cards[0]);
    int totalPages = (totalCards + 2) / 3;
    
    if (CheckCollisionPointRec(mousePos, rightScrollBtn) && (scrollIndex + 1) < totalPages) {
        scrollIndex++;
        // PlaySound(clickSound);
        return;
    }
    
    // ========== UPGRADE CARD CLICKS ==========
int gridStartY = currencyY + 70;  // Match DrawUpgradesMenu
int cardWidth = 340;              // Match DrawUpgradesMenu  
int cardHeight = 280;             // Match DrawUpgradesMenu
int cardSpacing = 32;             // Match DrawUpgradesMenu
    int cardsPerRow = 3;
    
    int gridWidth = cardsPerRow * cardWidth + (cardsPerRow - 1) * cardSpacing;
    int gridStartX = centerX - gridWidth / 2;
    
    // Check clicks on visible upgrade cards
    for (int i = 0; i < 3; i++) {
        int cardIndex = scrollIndex * 3 + i;
        if (cardIndex >= totalCards) break;
        
        int col = i % cardsPerRow;
        int x = gridStartX + col * (cardWidth + cardSpacing);
        int y = gridStartY;
        
        Rectangle cardRect = {(float)x, (float)y, (float)cardWidth, (float)cardHeight};
        
        if (CheckCollisionPointRec(mousePos, cardRect)) {
            if (!*cards[cardIndex].purchased && cards[cardIndex].available) {
                if (inventory.wood >= cards[cardIndex].cost) {
                    inventory.wood -= cards[cardIndex].cost;
                    *cards[cardIndex].purchased = true;
                    
                    switch(cardIndex) {
                        case 0: upgrades.fasterMovement.purchased = true; break;
                        case 1: upgrades.longerTorchBattery.purchased = true; break;
                        case 2: upgrades.ghostScareCooldownReduced.purchased = true; break;
                        case 3: pskin2Purchased = true; currentPlayerSkin = 1; break;
                        case 4: ghost2Purchased = true; currentGhostSkin = 1; break;
                        case 5: fireplaceUpgradePurchased = true; fireplaceLevel = 2; break;
                        case 6: upgrades.torchScareRadius.purchased = true; break;
                        case 7: upgrades.autoWindowSensor.purchased = true; break;
                    }
                    
                    // PlaySound(purchaseSound);
                    TraceLog(LOG_INFO, "Purchased: %s", cards[cardIndex].name);
                } else {
                    // PlaySound(errorSound);
                    TraceLog(LOG_WARNING, "Not enough wood for: %s", cards[cardIndex].name);
                }
            } else if (*cards[cardIndex].purchased) {
                // PlaySound(alreadyPurchasedSound);
                TraceLog(LOG_INFO, "Already purchased: %s", cards[cardIndex].name);
            }
            break;
        }
    }
}

void DrawUpgradesMenu() {
    if (!iconsLoaded) {
        LoadUpgradeIcons();
    }
    
    // ==================== BACKGROUND ====================
    ClearBackground((Color){8, 4, 12, 255}); // Darker for better contrast
    
    // Subtle animated background effect
    for (int i = 0; i < 5; i++) {
        float dripY = sinf(GetTime() * 2 + i) * 5 + i * 60;
        DrawRectangle(VIRTUAL_WIDTH/2 - 2 + i * 80, 100 + (int)dripY, 4, 40, 
                     ColorAlpha((Color){180, 20, 20, 80}, 0.3f)); // Less intense
    }
    
    // ==================== TITLE ====================
    const char* title = "FORBIDDEN UPGRADES";
    int titleSize = 54;
    int titleWidth = MeasureText(title, titleSize);
    int centerX = VIRTUAL_WIDTH / 2;
    int titleY = 40;
    
    // Stronger glowing title
    float pulse = 0.6f + sinf(GetTime() * 2) * 0.4f;
    Color pulseColor = ColorAlpha((Color){220, 40, 40, 255}, pulse); // Brighter red
    
    // Glow effect
    for (int offset = 4; offset >= 0; offset--) {
        DrawText(title, centerX - titleWidth/2 + offset, titleY + offset, titleSize, 
                ColorAlpha(pulseColor, 0.3f - offset * 0.07f));
    }
    
    DrawText(title, centerX - titleWidth/2, titleY, titleSize, pulseColor);
    
    // Stronger title underline
    float underlinePulse = sinf(GetTime() * 3) * 0.5f + 0.5f;
    int underlineY = titleY + 60;
    DrawLineEx((Vector2){centerX - titleWidth/2 - 15, (float)underlineY}, 
               (Vector2){centerX + titleWidth/2 + 15, (float)underlineY}, 
               3.5f, ColorAlpha((Color){240, 60, 60, 220}, underlinePulse));
    
    // ==================== CURRENCY ====================
    int currencyY = titleY + 80;
    int currencyWidth = 300;
    int currencyHeight = 50;
    
    // Wood display - STRONGER CONTRAST
    DrawRectangleRounded((Rectangle){(float)centerX - currencyWidth/2, (float)currencyY, 
                                     (float)currencyWidth, (float)currencyHeight}, 0.3f, 8, 
                         (Color){15, 10, 20, 250}); // Darker background
    DrawRectangleRoundedLinesEx((Rectangle){(float)centerX - currencyWidth/2, (float)currencyY, 
                                            (float)currencyWidth, (float)currencyHeight}, 
                                0.3f, 8, 2, (Color){180, 120, 40, 220}); // Brighter border
    
    // Wood amount with "WOOD" text instead of emoji
    const char* woodText = TextFormat("%d", inventory.wood);
    int woodTextWidth = MeasureText(woodText, 32);
    
    // Changed from emoji to "WOOD" text
    const char* woodLabel = "WOOD:";
    int labelWidth = MeasureText(woodLabel, 26);
    DrawText(woodLabel, centerX - woodTextWidth/2 - labelWidth - 15, currencyY + 12, 26, 
            (Color){200, 180, 100, 255}); // Gold color for label
    
    DrawText(woodText, centerX - woodTextWidth/2 + 5, currencyY + 10, 32, 
            (Color){255, 215, 0, 255}); // Pure gold for amount
    
    // ==================== UPGRADE GRID ====================
    struct UpgradeCard {
        const char* name;
        const char* description;
        int cost;
        bool* purchased;
        bool available;
        int index;
        const char* fallbackIcon;
    };
    
    UpgradeCard cards[] = {
        {"GHOST SPEED", "Move 30% faster", 300, &upgrades.fasterMovement.purchased, true, 1, "👻"},
        {"ENDURANCE", "Torch lasts 50% longer", 500, &upgrades.longerTorchBattery.purchased, true, 2, "⏳"},
        {"QUICK RECOVER", "Ghost scare cooldown -50%", 600, &upgrades.ghostScareCooldownReduced.purchased, true, 3, "⚡"},
        {"SHADOW FORM", "Alternative player skin", 10, &pskin2Purchased, pskin2Purchased || inventory.wood >= 8, 4, "🌑"},
        {"BLOOD GHOST", "Alternative ghost texture", 600, &ghost2Purchased, ghost2Purchased || inventory.wood >= 600, 5, "🩸"},
        {"HELLFIRE", "Upgraded fireplace", 1000, &fireplaceUpgradePurchased, fireplaceUpgradePurchased || inventory.wood >= 1000, 6, "🔥"},
        {"WIDE BEAM", "Torch radius +50%", 700, &upgrades.torchScareRadius.purchased, true, 7, "🔦"},
        {"SIXTH SENSE", "Windows glow warning", 800, &upgrades.autoWindowSensor.purchased, true, 8, "👁"}
    };
    
    int totalCards = sizeof(cards) / sizeof(cards[0]);
    int gridStartY = currencyY + 70;
    
    // Card dimensions
    int cardWidth = 340;
    int cardHeight = 280;
    int cardSpacing = 32;
    int cardsPerRow = 3;
    
    int gridWidth = cardsPerRow * cardWidth + (cardsPerRow - 1) * cardSpacing;
    int gridStartX = centerX - gridWidth / 2;
    
    // Draw scroll buttons
    int scrollButtonY = gridStartY + cardHeight/2 - 60;
    
    // Left scroll button
    if (scrollIndex > 0) {
        bool leftHover = CheckCollisionPointRec(GetMousePosition(), 
            (Rectangle){20, (float)scrollButtonY, 50, 120});
        
        float pulseBtn = 0.7f + sinf(GetTime() * 4) * 0.3f;
        Color leftColor = leftHover 
            ? ColorAlpha((Color){220, 70, 70, 255}, pulseBtn) // Brighter
            : (Color){140, 50, 50, 200};
        
        DrawRectangleRounded((Rectangle){20, (float)scrollButtonY, 50, 120}, 0.3f, 8, leftColor);
        DrawText("<", 35, scrollButtonY + 50, 30, leftHover ? WHITE : (Color){230, 230, 230, 255});
    }
    
    // Right scroll button
    int totalPages = (totalCards + 2) / 3;
    bool canScrollRight = (scrollIndex + 1) < totalPages;
    
    if (canScrollRight) {
        bool rightHover = CheckCollisionPointRec(GetMousePosition(), 
            (Rectangle){VIRTUAL_WIDTH - 70, (float)scrollButtonY, 50, 120});
        
        float pulseBtn = 0.7f + sinf(GetTime() * 4) * 0.3f;
        Color rightColor = rightHover 
            ? ColorAlpha((Color){220, 70, 70, 255}, pulseBtn) // Brighter
            : (Color){140, 50, 50, 200};
        
        DrawRectangleRounded((Rectangle){(float)VIRTUAL_WIDTH - 70, (float)scrollButtonY, 50, 120}, 
                           0.3f, 8, rightColor);
        DrawText(">", VIRTUAL_WIDTH - 55, scrollButtonY + 50, 30, rightHover ? WHITE : (Color){230, 230, 230, 255});
    }
    
    // Draw visible cards
    for (int i = 0; i < 3; i++) {
        int cardIndex = scrollIndex * 3 + i;
        if (cardIndex >= totalCards) break;
        
        int col = i % cardsPerRow;
        int x = gridStartX + col * (cardWidth + cardSpacing);
        int y = gridStartY;
        
        // Hover lift effect
        bool isHovered = CheckCollisionPointRec(GetMousePosition(), 
            (Rectangle){(float)x, (float)y, (float)cardWidth, (float)cardHeight});
        float lift = (isHovered && cards[cardIndex].available && !*cards[cardIndex].purchased) ? -6.0f : 0.0f;
        Rectangle cardRect = {(float)x, (float)y + lift, (float)cardWidth, (float)cardHeight};
        
        // Card background with STRONGER CONTRAST
        Color bgColor;
        if (*cards[cardIndex].purchased) {
            bgColor = (Color){30, 70, 30, 240}; // Darker green
        } else if (!cards[cardIndex].available) {
            bgColor = (Color){40, 30, 40, 210}; // Darker gray
        } else if (inventory.wood >= cards[cardIndex].cost) {
            bgColor = (Color){60, 40, 20, 250}; // Darker brown
        } else {
            bgColor = (Color){50, 30, 30, 230}; // Darker red
        }
        
        // Hover effect
        if (isHovered && cards[cardIndex].available && !*cards[cardIndex].purchased) {
            bgColor = ColorBrightness(bgColor, 0.25f); // Stronger hover
        }
        
        DrawRectangleRounded(cardRect, 0.15f, 8, bgColor);
        
        // Purchased overlay
        if (*cards[cardIndex].purchased) {
            DrawRectangleRounded(cardRect, 0.15f, 8, ColorAlpha(BLACK, 0.3f)); // Darker overlay
        }
        
        // Border with STRONGER CONTRAST
        Color borderColor;
        if (*cards[cardIndex].purchased) {
            borderColor = (Color){50, 200, 50, 255}; // Brighter green
        } else if (!cards[cardIndex].available) {
            borderColor = (Color){100, 100, 100, 200};
        } else if (inventory.wood >= cards[cardIndex].cost) {
            borderColor = (Color){220, 170, 40, 255}; // Brighter gold
        } else {
            borderColor = (Color){180, 60, 60, 220}; // Brighter red
        }
        
        DrawRectangleRoundedLinesEx(cardRect, 0.15f, 8, 3, borderColor);
        
        // ========== UPGRADE IMAGE ==========
        int imageSize = 110; // Slightly smaller for better text space
        int imageX = x + cardWidth/2 - imageSize/2;
        int imageY = y + 20; // Higher up to make room for text below
        
        // Image background glow
        DrawCircle(imageX + imageSize/2, imageY + imageSize/2, imageSize/2 + 8, 
                  ColorAlpha(borderColor, 0.2f));
        
        // Draw PNG or fallback
        if (iconsLoaded && cardIndex < 8) {
            Texture2D icon = upgradeIcons[cardIndex];
            DrawTexturePro(icon,
                          (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                          (Rectangle){(float)imageX, (float)imageY, (float)imageSize, (float)imageSize},
                          (Vector2){0, 0}, 0.0f, WHITE);
        } else {
            const char* fallbackIcon = cards[cardIndex].fallbackIcon;
            int fontSize = 55;
            int iconWidth = MeasureText(fallbackIcon, fontSize);
            DrawText(fallbackIcon, imageX + (imageSize - iconWidth)/2, imageY + 25, 
                    fontSize, WHITE);
        }
        
        // ========== UPGRADE TEXT CONTENT ==========
        // Name - PROPERLY CENTERED
        const char* nameText = cards[cardIndex].name;
        int nameFontSize = 22;
        int nameWidth = MeasureText(nameText, nameFontSize);
        int nameY = imageY + imageSize + 25; // Lower position
        DrawText(nameText, x + (cardWidth - nameWidth)/2, nameY, nameFontSize, 
                *cards[cardIndex].purchased ? (Color){100, 255, 100, 255} : WHITE); // White for unpurchased
        
        // Description - LOWER POSITION
        const char* descText = cards[cardIndex].description;
        int descFontSize = 16;
        int descY = nameY + 35; // Lower position for description
        int descWidth = MeasureText(descText, descFontSize);
DrawText(descText, x + (cardWidth - descWidth)/2, descY, descFontSize, WHITE);
        
        // ========== COST/STATUS ==========
        int costY = y + cardHeight - 40;
        
        if (*cards[cardIndex].purchased) {
            // Purchased indicator - CENTERED
            const char* purchasedText = "PURCHASED";
            int purchasedWidth = MeasureText(purchasedText, 18);
            DrawText(purchasedText, x + (cardWidth - purchasedWidth)/2, costY - 5, 18, 
                    (Color){100, 255, 100, 255});
        } else {
            // Cost display - WHITE COLOR AS REQUESTED
            const char* costText = TextFormat("%d", cards[cardIndex].cost);
            int costWidth = MeasureText(costText, 24);
            bool canAfford = inventory.wood >= cards[cardIndex].cost;
            
            // WHITE COLOR for price text
            Color priceColor = WHITE;
            
            // Cost background with better contrast
            DrawRectangleRounded((Rectangle){(float)x + cardWidth - costWidth - 35, 
                                            (float)costY - 8, (float)costWidth + 30, 35}, 
                               0.3f, 6, ColorAlpha((Color){40, 30, 20, 220}, 0.8f));
            
            // Highlight on hover
            if (canAfford && isHovered) {
                DrawRectangleRounded(
                    (Rectangle){(float)x + cardWidth - costWidth - 35, (float)costY - 8,
                                (float)costWidth + 30, 35},
                    0.3f, 6, ColorAlpha(GOLD, 0.15f));
            }
            
            // Wood icon next to price - REMOVED as requested
            // DrawText("🪵", x + cardWidth - costWidth - 60, costY - 5, 24, 
            //         ColorAlpha((Color){200, 160, 50, 255}, 0.9f));
            
            // Draw price in WHITE
            DrawText(costText, x + cardWidth - costWidth - 15, costY - 5, 24, priceColor);
        }
        
        // Key number indicator
        DrawCircle(x + 30, y + 30, 18, (Color){30, 25, 35, 220});
        DrawText(TextFormat("%d", i + 1), x + 23, y + 23, 20, WHITE);
        
        // Hover tooltip
        if (isHovered && !*cards[cardIndex].purchased) {
            int tooltipY = y - 35 + (int)lift;
            if (!cards[cardIndex].available) {
                DrawText("LOCKED", x + 15, tooltipY, 16, (Color){255, 80, 80, 255});
            } else if (inventory.wood < cards[cardIndex].cost) {
                DrawText("NEED MORE WOOD", x + 15, tooltipY, 16, (Color){255, 120, 120, 255});
            } else {
                DrawText("CLICK TO PURCHASE", x + 15, tooltipY, 16, (Color){255, 215, 0, 255});
            }
        }
    }
    
    // ==================== PAGE INDICATOR ====================
    int currentPage = scrollIndex + 1;
    const char* pageText = TextFormat("PAGE %d OF %d", currentPage, totalPages);
    int pageWidth = MeasureText(pageText, 20);
    DrawText(pageText, centerX - pageWidth/2, gridStartY + cardHeight + 30, 20, 
            (Color){200, 170, 140, 255}); // Better contrast
    
    // ==================== FOOTER CONTROLS ====================
    // REMOVED the "Active selections" section as requested
    
    // Controls help at bottom
    int helpY = VIRTUAL_HEIGHT - 50;
    DrawRectangle(0, helpY, VIRTUAL_WIDTH, 50, (Color){15, 10, 18, 245}); // Darker
    DrawLine(0, helpY, VIRTUAL_WIDTH, helpY, (Color){180, 60, 60, 180});
    
    const char* controls = "CLICK: Purchase  |  ARROWS: Scroll  |  ESC/U: Return to Game";
    int controlsWidth = MeasureText(controls, 20);
    DrawText(controls, centerX - controlsWidth/2, helpY + 15, 20, 
            (Color){220, 200, 170, 255}); // Better contrast
    
    // ==================== CORNER DECORATIONS ====================
    // Subtle horror decorations
    DrawText("☠", 25, 25, 35, (Color){150, 50, 50, 100});
    DrawText("🕯", VIRTUAL_WIDTH - 60, 25, 35, (Color){200, 150, 50, 100});
    DrawText("🩸", 25, VIRTUAL_HEIGHT - 70, 35, (Color){180, 40, 40, 100});
    DrawText("👻", VIRTUAL_WIDTH - 60, VIRTUAL_HEIGHT - 70, 35, (Color){150, 150, 200, 100});
}


void DrawMenu() {
    // Clean black background with subtle gradient
    ClearBackground((Color){5, 5, 15, 255});
    
    // Add a subtle gradient effect
    for (int i = 0; i < SCREEN_H; i += 4) {
        float alpha = 0.1f * (1.0f - (float)i / SCREEN_H);
        DrawRectangle(0, i, SCREEN_W, 4, (Color){20, 10, 30, (unsigned char)(alpha * 255)});
    }
    
    // Calculate center positions
    int centerX = SCREEN_W / 2;
    
    // Game title with stunning glow effect
    float pulse = 0.7f + sinf(GetTime() * 1.5f) * 0.3f;
    float glowIntensity = 0.3f + sinf(GetTime() * 3.0f) * 0.1f;
    
    // Main title - centered properly
    const char* title = "DEAD QUITE | HORROR SURVIVAL";
    int titleFontSize = 64;
    int titleWidth = MeasureText(title, titleFontSize);
    int titleX = centerX - titleWidth / 2;
    int titleY = 100;
    
    // Title glow effect (multiple layers)
    Color glowColor = (Color){255, 100, 50, (unsigned char)(100 * glowIntensity)};
    for (int i = 0; i < 5; i++) {
        DrawText(title, titleX - i, titleY - i, titleFontSize, ColorAlpha(glowColor, 0.3f - i * 0.05f));
        DrawText(title, titleX + i, titleY + i, titleFontSize, ColorAlpha(glowColor, 0.3f - i * 0.05f));
    }
    
    // Main title
    Color titleColor = ColorLerp((Color){220, 80, 40, 255}, (Color){255, 140, 60, 255}, pulse);
    DrawText(title, titleX, titleY, titleFontSize, titleColor);
    
    // Divider line
    int dividerY = titleY + titleFontSize + 30;
    DrawLine(centerX - 150, dividerY, centerX + 150, dividerY, (Color){100, 100, 100, 150});
    
    // Game description - centered
    int descFontSize = 24;
    int descY = dividerY + 40;
    
    // Split description into lines
    const char* line1 = "Survive the night. Keep the fire alive.";
    const char* line2 = "Close windows before ghosts enter.";
    
    int line1Width = MeasureText(line1, descFontSize);
    int line2Width = MeasureText(line2, descFontSize);
    
    DrawText(line1, centerX - line1Width / 2, descY, descFontSize, (Color){200, 200, 200, 230});
    DrawText(line2, centerX - line2Width / 2, descY + 30, descFontSize, (Color){200, 200, 200, 230});
    
    // Controls section header
    int controlsHeaderY = descY + 80;
    const char* controlsHeader = "CONTROLS";
    int controlsHeaderWidth = MeasureText(controlsHeader, 32);
    DrawText(controlsHeader, centerX - controlsHeaderWidth / 2, controlsHeaderY, 32, WHITE);
    
    // Controls grid (2 columns)
    int controlsStartY = controlsHeaderY + 50;
    int controlSpacing = 35;
    
    // Column 1 (left)
    int col1X = centerX - 120;
    int col2X = centerX + 20;
    
    DrawText("WASD", col1X, controlsStartY, 22, (Color){180, 180, 180, 255});
    DrawText("Move", col1X, controlsStartY + 25, 18, (Color){150, 150, 150, 200});
    
    DrawText("Mouse", col1X, controlsStartY + controlSpacing * 2, 22, (Color){180, 180, 180, 255});
    DrawText("Aim Torch", col1X, controlsStartY + controlSpacing * 2 + 25, 18, (Color){150, 150, 150, 200});
    
    // Column 2 (right)
    DrawText("E Key", col2X, controlsStartY, 22, (Color){180, 180, 180, 255});
    DrawText("Relight Fire", col2X, controlsStartY + 25, 18, (Color){150, 150, 150, 200});
    
    DrawText("U Key", col2X, controlsStartY + controlSpacing * 2, 22, (Color){180, 180, 180, 255});
    DrawText("Upgrades", col2X, controlsStartY + controlSpacing * 2 + 25, 18, (Color){150, 150, 150, 200});
    
    // Start button - centered with animation
    float buttonY = controlsStartY + controlSpacing * 4 - 25;
    float buttonWidth = 250;
    float buttonHeight = 60;
    float buttonX = centerX - buttonWidth / 2;
    
    // Button animation
    float buttonPulse = 0.6f + sinf(GetTime() * 2.5f) * 0.4f;
    Color buttonColor = (Color){255, 100, 50, (unsigned char)(200 * buttonPulse)};
    Color buttonHoverColor = (Color){255, 140, 80, (unsigned char)(230 * buttonPulse)};
    
    // Check if mouse is over button
    Vector2 mousePos = GetMousePosition();
    bool mouseOver = CheckCollisionPointRec(mousePos, 
        (Rectangle){float(buttonX), float(buttonY), float(buttonWidth), float(buttonHeight)});
    
    Color currentButtonColor = mouseOver ? buttonHoverColor : buttonColor;
    
    // Button background with shadow
    DrawRectangle(buttonX + 3, buttonY + 3, buttonWidth, buttonHeight, (Color){0, 0, 0, 100});
    DrawRectangle(buttonX, buttonY, buttonWidth, buttonHeight, (Color){20, 20, 30, 255});
    DrawRectangleLines(buttonX, buttonY, buttonWidth, buttonHeight, currentButtonColor);
    
    // Button gradient fill
    DrawRectangleGradientEx(
        (Rectangle){buttonX + 2, float(buttonY + 2), float(buttonWidth - 4), buttonHeight - 4},
        ColorAlpha(currentButtonColor, 0.2f),
        ColorAlpha(currentButtonColor, 0.1f),
        ColorAlpha(currentButtonColor, 0.05f),
        ColorAlpha(currentButtonColor, 0.1f)
    );
    
    // Button text
    const char* buttonText = "START GAME";
    float buttonTextWidth = MeasureText(buttonText, 28);
    DrawText(buttonText, centerX - buttonTextWidth / 2, buttonY + 10, 28, currentButtonColor);
    
    // Button subtitle
    const char* buttonSubText = "Press ENTER or Click";
    float subTextWidth = MeasureText(buttonSubText, 16);
    DrawText(buttonSubText, centerX - subTextWidth / 2, buttonY + 40, 16, (Color){180, 180, 180, 180});
    
    // Animated fire particles in background
    static float particleTime = 0;
    particleTime += GetFrameTime();
    
    if (particleTime > 0.05f) {
        particleTime = 0;
        
        // Create particles at random positions
        for (int i = 0; i < 2; i++) {
            Vector2 particlePos = {
                RandRange(50, SCREEN_W - 50),
                RandRange(150, SCREEN_H - 150)
            };
            
            // Only create particles not overlapping with UI elements
            if (particlePos.y < buttonY - 50 || particlePos.y > buttonY + buttonHeight + 50) {
                float particleSize = RandRange(2, 8);
                
                // Create particle effect
                Color particleColor = ColorLerp(
                    (Color){255, 100, 50, 200},
                    (Color){255, 200, 100, 150},
                    RandRange(0, 1)
                );
                
                // Draw particle with trail effect
                for (int j = 0; j < 3; j++) {
                    float trailSize = particleSize * (1.0f - j * 0.3f);
                    float trailAlpha = 0.5f * (1.0f - j * 0.3f);
                    Vector2 trailPos = {particlePos.x, particlePos.y - j * 3};
                    DrawCircleV(trailPos, trailSize, ColorAlpha(particleColor, trailAlpha));
                }
            }
        }
    }
    
    // Version/copyright text at bottom
    const char* versionText = "v1.0 | DEAD QUITE: Survival Horror";
    float versionWidth = MeasureText(versionText, 16);
    DrawText(versionText, centerX - versionWidth / 2, SCREEN_H - 40, 16, (Color){100, 100, 100, 150});
    
    // High score display if available
    if (score > 0) {
        const char* highScoreText = TextFormat("HIGH SCORE: %d", score);
        int highScoreWidth = MeasureText(highScoreText, 20);
        DrawText(highScoreText, centerX - highScoreWidth / 2, SCREEN_H - 70, 20, GOLD);
        
        // Add a crown icon next to high score
        DrawText("👑", centerX - highScoreWidth / 2 - 25, SCREEN_H - 70, 20, GOLD);
    }
}




void DrawMinimap() {
    // =========================
    // MINIMAP SETTINGS - Clean & Simple
    // =========================
    float minimapSize = 200.0f;  // Slightly smaller for better whitespace
    float minimapX = SCREEN_W - minimapSize - 10.0f;
    float minimapY = 70.0f;
    
    // =========================
    // MAIN CONTAINER
    // =========================
    Rectangle container = {minimapX, minimapY, minimapSize, minimapSize};
    
    // Clean background
    DrawRectangleRounded(container, 0.1f, 8, (Color){20, 25, 35, 230});
    DrawRectangleRoundedLinesEx(container, 0.1f, 8, 2.0f, (Color){50, 70, 90, 200});
    
    // =========================
    // MAP AREA - Properly spaced
    // =========================
    float mapPadding = 8.0f;  // Good whitespace
    float mapSize = minimapSize - (mapPadding * 2.0f);
    float mapX = minimapX + mapPadding;
    float mapY = minimapY + mapPadding;
    
    Rectangle mapArea = {mapX, mapY, mapSize, mapSize};
    
    // Map background
    DrawRectangleRounded(mapArea, 0.05f, 6, (Color){30, 35, 45, 255});
    
    // Scale factor
    float scale = mapSize / WORLD_W;
    
    // =========================
    // DRAW ZONES - Clean & Minimal
    // =========================
    
    // Zone colors - muted for clean look
    struct ZoneDisplay {
        Rectangle bounds;
        Color color;
        const char* name;
    };
    
    ZoneDisplay zones[] = {
        {horrorMap.GetHouseBounds(), (Color){80, 160, 240, 120}, ""},
        {horrorMap.GetGraveyardBounds(), (Color){160, 60, 200, 100}, ""},
        {trapArea.bounds, (Color){200, 50, 70, 110}, ""},
        {horrorMap.GetCoalZone(), (Color){120, 100, 80, 100}, ""},
        {horrorMap.GetForestBounds(), (Color){60, 120, 40, 90}, ""},
        {horrorMap.GetYardBounds(), (Color){100, 140, 80, 80}, ""}
    };
    
    for (int i = 0; i < 6; i++) {
        if (zones[i].bounds.width > 0 && zones[i].bounds.height > 0) {
            Rectangle zoneRect = {
                mapX + zones[i].bounds.x * scale,
                mapY + zones[i].bounds.y * scale,
                zones[i].bounds.width * scale,
                zones[i].bounds.height * scale
            };
            
            // Keep within bounds
            if (zoneRect.x + zoneRect.width > mapX + mapSize) 
                zoneRect.width = mapX + mapSize - zoneRect.x;
            if (zoneRect.y + zoneRect.height > mapY + mapSize) 
                zoneRect.height = mapY + mapSize - zoneRect.y;
            if (zoneRect.x < mapX) {
                zoneRect.width -= mapX - zoneRect.x;
                zoneRect.x = mapX;
            }
            if (zoneRect.y < mapY) {
                zoneRect.height -= mapY - zoneRect.y;
                zoneRect.y = mapY;
            }
            
            if (zoneRect.width > 0 && zoneRect.height > 0) {
                DrawRectangleRounded(zoneRect, 0.02f, 4, zones[i].color);
            }
        }
    }
    
    // =========================
    // KEY LOCATIONS - Simple icons
    // =========================
    
    // Campfire
    Vector2 firePos = horrorMap.GetFirePosition();
    Vector2 fireMapPos = {
        mapX + firePos.x * scale,
        mapY + firePos.y * scale
    };
    
    if (fireMapPos.x >= mapX && fireMapPos.x <= mapX + mapSize &&
        fireMapPos.y >= mapY && fireMapPos.y <= mapY + mapSize) {
        DrawCircle((int)fireMapPos.x, (int)fireMapPos.y, 3.0f, ORANGE);
    }
    
    // Trap Key
    if (!trapKey.collected) {
        Vector2 keyMapPos = {
            mapX + trapKey.position.x * scale,
            mapY + trapKey.position.y * scale
        };
        
        if (keyMapPos.x >= mapX && keyMapPos.x <= mapX + mapSize &&
            keyMapPos.y >= mapY && keyMapPos.y <= mapY + mapSize) {
            DrawCircle((int)keyMapPos.x, (int)keyMapPos.y, 2.0f, YELLOW);
        }
    }
    
    // ==================== DRAW WELLS ON MINIMAP ====================
const std::vector<Well>& wells = horrorMap.GetWells();
for (const auto& well : wells) {
    Vector2 wellMapPos = {
        mapX + well.position.x * scale,
        mapY + well.position.y * scale
    };
    
    if (wellMapPos.x >= mapX && wellMapPos.x <= mapX + mapSize &&
        wellMapPos.y >= mapY && wellMapPos.y <= mapY + mapSize) {
        
        // Draw well as a small gray circle
        DrawCircle((int)wellMapPos.x, (int)wellMapPos.y, 2.0f, GRAY);
        
        // Optional: Add a small black dot in center
        DrawCircle((int)wellMapPos.x, (int)wellMapPos.y, 1.0f, DARKGRAY);
    }
}
    // =========================
    // GHOSTS - Minimal indicators
    // =========================
    for (size_t i = 0; i < ghosts.size(); i++) {
        if (ghosts[i].active) {
            Vector2 ghostMapPos = {
    floorf(mapX + ghosts[i].pos.x * scale),  // Exact coordinates
    floorf(mapY + ghosts[i].pos.y * scale)   // No floating point errors
};

            
            if (ghostMapPos.x >= mapX && ghostMapPos.x <= mapX + mapSize &&
                ghostMapPos.y >= mapY && ghostMapPos.y <= mapY + mapSize) {
                
                Color ghostColor = GRAY;
                if (ghosts[i].type == GHOST_YARD) ghostColor = RED;
                else if (ghosts[i].type == GHOST_GRAVEYARD) ghostColor = PURPLE;
                else if (ghosts[i].type == GHOST_TRAP) ghostColor = RED;
                
                DrawCircle((int)ghostMapPos.x, (int)ghostMapPos.y, 1.5f, ghostColor);
            }
        }
    }
    
    // =========================
    // PLAYER - Clean arrow
    // =========================
    Vector2 playerMapPos = {
        mapX + player.pos.x * scale,
        mapY + player.pos.y * scale
    };
    
    // Simple player triangle
    float angle = player.angle;
    float size = 4.0f;
    
    Vector2 tip = {
        playerMapPos.x + cosf(angle) * size,
        playerMapPos.y + sinf(angle) * size
    };
    
    Vector2 left = {
        playerMapPos.x + cosf(angle - 2.0f * DEG2RAD) * size * 0.7f,
        playerMapPos.y + sinf(angle - 2.0f * DEG2RAD) * size * 0.7f
    };
    
    Vector2 right = {
        playerMapPos.x + cosf(angle + 2.0f * DEG2RAD) * size * 0.7f,
        playerMapPos.y + sinf(angle + 2.0f * DEG2RAD) * size * 0.7f
    };
    
    // Draw player
    DrawTriangle(tip, left, right, SKYBLUE);
    DrawCircle((int)playerMapPos.x, (int)playerMapPos.y, 1.0f, BLUE);
    
    // =========================
    // SIMPLE INFO - Below map
    // =========================
    
    // Current zone
    const char* zoneText = "OUTSIDE";
    Color zoneColor = LIGHTGRAY;
    
    if (playerInHouse) {
        zoneText = "SAFE";
        zoneColor = GREEN;
    } else {
        HorrorZone zone = horrorMap.GetZoneAt(player.pos);
        if (zone == ZONE_CLUTTERED_YARD) { zoneText = "YARD"; zoneColor = YELLOW; }
        else if (zone == ZONE_TWISTING_FOREST) { zoneText = "FOREST"; zoneColor = DARKGREEN; }
        else if (zone == ZONE_ACTIVE_GRAVEYARD) { zoneText = "GRAVEYARD"; zoneColor = PURPLE; }
        else if (zone == ZONE_COAL_MINE_SHAFT) { zoneText = "MINE"; zoneColor = BROWN; }
        else if (zone == ZONE_TRAP_FIELD) { zoneText = "TRAP"; zoneColor = RED; }
    }
    
    // Zone display
    int zoneWidth = MeasureText(zoneText, 10);
    DrawText(zoneText, 
            (int)(minimapX + minimapSize/2 - zoneWidth/2),
            (int)(minimapY + minimapSize + 5),
            10, zoneColor);
    
    // Day/Night indicator
    const char* timeText = dayNight.isDaytime ? "DAY" : "NIGHT";
    Color timeColor = dayNight.isDaytime ? SKYBLUE : DARKBLUE;
    
    DrawText(timeText,
            (int)(minimapX + minimapSize - 30),
            (int)(minimapY + minimapSize + 5),
            9, timeColor);
}

// Helper function

void DrawDebugOverlay() {
    if (IsKeyDown(KEY_F3)) {

            // Furniture debug info
    DrawText(TextFormat("Furniture: %zu", furniture.size()), 20, 310, 20, PURPLE);
    
    // In DrawDebugOverlay() function, add health info:
// Add this with the other debug info (around line 3450):

// Health debug info
DrawText(TextFormat("Health: %.1f/100", player.health), 20, 370, 20, 
        player.health > 70 ? GREEN : 
        player.health > 40 ? YELLOW : 
        player.health > 20 ? ORANGE : RED);
    // Count haunted furniture
    int hauntedCount = 0;
    for (const auto& furn : furniture) {
        if (furn.isHaunted) hauntedCount++;
    }
    if (hauntedCount > 0) {
        DrawText(TextFormat("Haunted: %d", hauntedCount), 20, 340, 18, ColorAlpha(PURPLE, 0.8f));
    }
        // House debug info
DrawText(TextFormat("House Center: (%.0f, %.0f)", 
         horrorMap.GetHouseBounds().x + horrorMap.GetHouseBounds().width/2,
         horrorMap.GetHouseBounds().y + horrorMap.GetHouseBounds().height/2), 
         20, 220, 20, YELLOW);
DrawText(TextFormat("Inner Area: %.0fx%.0f", 
         horrorMap.GetInnerHouseBounds().width,
         horrorMap.GetInnerHouseBounds().height), 
         20, 250, 20, GREEN);
DrawText(TextFormat("Walls: %.0fpx thick", horrorMap.GetWallThickness()), 
         20, 280, 20, ORANGE);
        // Zone info
        const char* zoneNames[] = {"HOUSE", "YARD", "GRAVEYARD", "FOREST", "COAL", "LAKE", "TRAP", "PATH"};
        DrawText(TextFormat("ZONE: %s", zoneNames[currentZone]), 20, 100, 20, GREEN);
        DrawText(TextFormat("Player: (%.0f, %.0f)", player.pos.x, player.pos.y), 20, 130, 20, YELLOW);
        DrawText(TextFormat("Camera: (%.0f, %.0f)", camera.target.x, camera.target.y), 20, 160, 20, SKYBLUE);
        
        float treesInYardCount = 0;
        Rectangle yardArea = horrorMap.GetYardBounds();
        std::vector<Tree>& allTrees = horrorMap.GetTrees();
        for (Tree& tree : allTrees) {
            if (tree.hasWood && CheckCollisionPointRec(tree.position, yardArea)) {
                treesInYardCount++;
            }
        }
        DrawText(TextFormat("Trees in yard: %d", treesInYardCount), 20, 190, 20, playerInHouse ? GREEN : RED);
    }
}
// Remove all the complex environmental story layers we just added
// and replace with this simple, effective night overlay:

void DrawNightOverlay() {
    if (!dayNight.isDaytime) {
        // ==================== SPOOKY FLICKERING LIGHT EFFECT ====================
        // Creates the feeling of flickering lights in a spooky area
        static float flickerTimer = 0.0f;
        static float flickerIntensity = 0.0f;
        static float lastFlickerTime = 0.0f;
        
        flickerTimer += GetFrameTime();
        
        // Occasional flickers (like lights about to go out)
        if (flickerTimer - lastFlickerTime > RandRange(1.0f, 4.0f)) {
            lastFlickerTime = flickerTimer;
            flickerIntensity = RandRange(0.1f, 0.3f);
        }
        
        // Fade out flicker
        if (flickerIntensity > 0.0f) {
            flickerIntensity -= GetFrameTime() * 2.0f;
            if (flickerIntensity < 0.0f) flickerIntensity = 0.0f;
            
            // Apply flicker as subtle white flash
            DrawRectangle(0, 0, SCREEN_W, SCREEN_H, 
                         ColorAlpha(WHITE, flickerIntensity * 0.15f));
        }
        
        // ==================== RANDOM BLOOD SPLATTER PARTICLES ====================
        // Simple blood particles that appear randomly at night
        static float bloodTimer = 0.0f;
        bloodTimer += GetFrameTime();
        
        // Spawn blood splatter every 1-3 seconds
        if (bloodTimer > RandRange(1.0f, 3.0f)) {
            bloodTimer = 0.0f;
            
            // Spawn 1-2 blood particles
            for (int i = 0; i < 1 + rand() % 2; i++) {
                Vector2 bloodPos = {
                    RandRange(0, SCREEN_W),
                    RandRange(0, SCREEN_H)
                };
                
                float bloodSize = RandRange(3.0f, 10.0f);
                float bloodAlpha = RandRange(0.4f, 0.8f);
                
                // Draw simple blood splatter
                Color bloodColor = (Color){
                    150 + rand() % 50,
                    30 + rand() % 30,
                    30 + rand() % 30,
                    static_cast<unsigned char>(bloodAlpha * 255)
                };
                
                DrawCircleV(bloodPos, bloodSize, bloodColor);
                
                // Add one smaller dot for splatter effect
                Vector2 dotPos = {
                    bloodPos.x + RandRange(-8, 8),
                    bloodPos.y + RandRange(-8, 8)
                };
                DrawCircleV(dotPos, bloodSize * 0.6f, 
                           ColorAlpha(bloodColor, bloodAlpha * 0.8f));

                           // ==================== HEALTH VISUAL EFFECTS ====================
// Low health red overlay
if (player.health < 30.0f && gameState == PLAYING) {
    float healthPercent = player.health / 30.0f;
    float pulse = 0.2f + sinf(GetTime() * 4.0f) * 0.1f * (1.0f - healthPercent);
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, 
                 ColorAlpha((Color){150, 0, 0, 100}, pulse));
}
    

// Hurt flash effect
static float hurtFlashTimer = 0.0f;
if (hurtFlashTimer > 0.0f) {
    hurtFlashTimer -= GetFrameTime();
    float flashAlpha = hurtFlashTimer / 0.3f;
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, 
                 ColorAlpha((Color){255, 50, 50, 150}, flashAlpha * 0.7f));
}
            }
        }
    }
}

void DrawNightVignette() {
    if (!dayNight.isDaytime) {
        Vector2 center = { SCREEN_W / 2.0f, SCREEN_H / 2.0f };
        float radius = sqrtf(SCREEN_W * SCREEN_W + SCREEN_H * SCREEN_H) / 2.0f; // covers corners

        // subtle dark, transparent center
        DrawCircleGradient(
            center.x,
            center.y,
            radius,
            (Color){0, 0, 0, 50}, // edges darkened slightly
            BLANK                    // center transparent
        );
    }
}


void DrawDebugKeyLocation() {
    if (IsKeyDown(KEY_F6)) { // Press F6 to show key location
        // Draw line from player to key
        DrawLineEx(player.pos, trapKey.position, 2.0f, GOLD);
        
        // Draw distance text
        float distance = Vector2Distance(player.pos, trapKey.position);
        DrawText(TextFormat("Key Distance: %.0f", distance), 
                SCREEN_W/2 - 100, 100, 24, GOLD);
        
        // Draw key coordinates
        DrawText(TextFormat("Key at: (%.0f, %.0f)", 
                trapKey.position.x, trapKey.position.y), 
                SCREEN_W/2 - 150, 130, 20, YELLOW);
        
        // Draw player coordinates
        DrawText(TextFormat("Player at: (%.0f, %.0f)", 
                player.pos.x, player.pos.y), 
                SCREEN_W/2 - 150, 160, 20, SKYBLUE);
    }
}



// Add this Enhanced walls function
void DrawEnhancedWalls() {
    Rectangle house = horrorMap.GetHouseBounds();
    Rectangle inner = horrorMap.GetInnerHouseBounds();
    
    // Calculate wall thickness
    float wallThickness = (house.width - inner.width) / 2.0f;
    
    // ==================== DRAW FLOOR WITH GRADIENT ====================
    // Draw floor with fireplace gradient
    for (float y = inner.y; y < inner.y + inner.height; y += 256.0f) {
        for (float x = inner.x; x < inner.x + inner.width; x += 256.0f) {
            // Calculate distance from fireplace
            float dist = Vector2Distance((Vector2){x + 128, y + 128}, campfire.position);
            float maxDist = Vector2Distance((Vector2){inner.x, inner.y}, 
                                           (Vector2){inner.x + inner.width, inner.y + inner.height}) / 2.0f;
            
            // Brightness based on distance from fireplace
            float brightness = 1.0f - (dist / maxDist) * 0.5f;
            brightness = Clamp(brightness, 0.4f, 1.0f);
            
            Color floorTint = {
                (unsigned char)(255 * brightness),
                (unsigned char)(255 * brightness),
                (unsigned char)(255 * brightness),
                255
            };
            
            Rectangle floorRect = {x, y, 256.0f, 256.0f};
            DrawTexturePro(floorTexture, 
                          (Rectangle){0, 0, 256, 256}, 
                          floorRect, 
                          {0, 0}, 
                          0.0f, 
                          floorTint);
            
            // Add noise overlay for texture
            DrawTexturePro(floorNoiseTexture,
                          (Rectangle){0, 0, 256, 256},
                          floorRect,
                          {0, 0},
                          0.0f,
                          (Color){255, 255, 255, 30});
        }
    }
    
    // ==================== DRAW WALL SECTIONS ====================
    // Top wall
    for (float x = house.x; x < house.x + house.width; x += 64.0f) {
        Rectangle wallRect = {x, house.y, 64.0f, wallThickness};
        Rectangle srcRect = {0, 0, 64, 64};
        
        // Top wall is darker
        Color wallTint = (Color){40, 30, 20, 255};
        
        DrawTexturePro(wallTexture, srcRect, wallRect, {0, 0}, 0.0f, wallTint);
        
        // Add inner edge (lighter line)
        DrawLineEx((Vector2){x, house.y + wallThickness - 2}, 
                  (Vector2){x + 64, house.y + wallThickness - 2}, 
                  2.0f, (Color){70, 60, 50, 255});
    }
    
    // Bottom wall
    for (float x = house.x; x < house.x + house.width; x += 64.0f) {
        Rectangle wallRect = {x, house.y + house.height - wallThickness, 64.0f, wallThickness};
        Rectangle srcRect = {0, 0, 64, 64};
        
        // Bottom wall is slightly lighter
        Color wallTint = (Color){45, 35, 25, 255};
        
        DrawTexturePro(wallTexture, srcRect, wallRect, {0, 0}, 0.0f, wallTint);
        
        // Add shadow at floor
        DrawLineEx((Vector2){x, house.y + house.height - wallThickness}, 
                  (Vector2){x + 64, house.y + house.height - wallThickness}, 
                  3.0f, (Color){20, 15, 10, 255});
    }
    
    // Left wall
    for (float y = house.y; y < house.y + house.height; y += 64.0f) {
        Rectangle wallRect = {house.x, y, wallThickness, 64.0f};
        Rectangle srcRect = {0, 0, 64, 64};
        
        // Left wall has different shading
        Color wallTint = (Color){50, 40, 30, 255};
        
        DrawTexturePro(wallTexture, srcRect, wallRect, {0, 0}, 90.0f, wallTint);
    }
    
    // Right wall
    for (float y = house.y; y < house.y + house.height; y += 64.0f) {
        Rectangle wallRect = {house.x + house.width - wallThickness, y, wallThickness, 64.0f};
        Rectangle srcRect = {0, 0, 64, 64};
        
        // Right wall has different shading
        Color wallTint = (Color){35, 25, 15, 255};
        
        DrawTexturePro(wallTexture, srcRect, wallRect, {0, 0}, -90.0f, wallTint);
    }
    
    // Add corner shadows
    DrawRectangleGradientEx(
        (Rectangle){house.x, house.y, wallThickness, wallThickness},
        (Color){0, 0, 0, 80},
        (Color){0, 0, 0, 20},
        (Color){0, 0, 0, 20},
        (Color){0, 0, 0, 80}
    );
    
    // Add shadow overlay on walls
    for (float x = house.x; x < house.x + house.width; x += 64.0f) {
        Rectangle shadowRect = {x, house.y + wallThickness, 64.0f, 10.0f};
        DrawTexturePro(wallShadowTexture, 
                      (Rectangle){0, 0, 64, 64}, 
                      shadowRect, 
                      {0, 0}, 
                      0.0f, 
                      WHITE);
    }
    
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        DrawText(TextFormat("Wall Thickness: %.0fpx", wallThickness), 
                (int)house.x, (int)house.y - 20, 16, YELLOW);
    }
    #endif
}





// ==================== DRAW FURNITURE ====================
void DrawFurniture() {
    for (const auto& furn : furniture) {
        // Get source rectangle from atlas (6 pieces, 64x64 each)
        Rectangle srcRect = {
            (float)(furn.type * 64.0f),
            0.0f,
            64.0f,
            64.0f
        };
        
        // Destination rectangle with scale
        float scale = 0.75f;  // Scale down to fit better in house
        float drawWidth = 64.0f * scale;
        float drawHeight = 64.0f * scale;
        
        Rectangle destRect = {
            furn.position.x - drawWidth / 2.0f,
            furn.position.y - drawHeight / 2.0f,
            drawWidth,
            drawHeight
        };
        
        // Determine tint based on state
        Color tint = furn.tint;
        if (furn.isHaunted) {
            float pulse = 0.6f + sinf(GetTime() * 4.0f) * 0.4f;
            tint = ColorAlpha((Color){200, 150, 255, 255}, pulse);
            
            // Haunted glow effect
            DrawCircleV(furn.position, 30.0f, ColorAlpha(PURPLE, pulse * 0.15f));
            
            // Occasional shimmer particles
            if (rand() % 100 < 10 * GetFrameTime() * 60.0f) {
                CreateParticle(furn.position,
                             (Color){200, 150, 255, 150},
                             RandRange(1, 3),
                             (Vector2){RandRange(-5, 5), RandRange(-5, 5)},
                             0.5f);
            }
        }
        
        // Draw shadow (offset slightly)
        DrawCircleV((Vector2){furn.position.x + 3.0f, furn.position.y + 3.0f}, 
                   24.0f * scale, 
                   Fade(BLACK, 0.35f));
        
        // Draw furniture with rotation
        Vector2 origin = {drawWidth / 2.0f, drawHeight / 2.0f};
        
        DrawTexturePro(furnitureTexture,
                      srcRect,
                      destRect,
                      origin,
                      furn.rotation * RAD2DEG,  // Convert radians to degrees
                      tint);
        

        // Inside DrawFurniture(), after drawing the furniture, add chest-specific drawing:

// Chest storage indicator (only for type 5)
if (furn.type == 5) {
    // Draw chest lid animation (opens upward)
    float lidAngle = furn.openProgress * 30.0f;  // 30 degree max opening
    float yOffset = furn.openProgress * 8.0f;    // Rises slightly when open
    
    // Draw storage indicator
    if (furn.storedWood > 0) {
        // Wood icon above chest
        DrawCircleV((Vector2){furn.position.x, furn.position.y - 25.0f}, 
                   8.0f, (Color){139, 69, 19, 200});
        DrawText(TextFormat("%d", furn.storedWood),
                (int)furn.position.x - 6,
                (int)furn.position.y - 30,
                12, WHITE);
    }
    
    // Interaction hint when player is near
    if (Vector2Distance(player.pos, furn.position) < 80.0f && playerInHouse) {
        const char* hint = furn.isOpen ? 
            "E: Close | Hold E: Store Wood | Shift+E: Take Wood" :
            "E: Open Chest";
        
        int textWidth = MeasureText(hint, 10);
        DrawText(hint,
                (int)furn.position.x - textWidth/2,
                (int)furn.position.y - 45,
                10,
                (Color){200, 200, 150, 220});
        
        // Show capacity
        DrawText(TextFormat("Storage: %d/20", furn.storedWood),
                (int)furn.position.x - 30,
                (int)furn.position.y - 60,
                10,
                furn.storedWood >= 20 ? RED : GREEN);
    }
}

        // Debug info (F3 to show)
        #ifdef _DEBUG
        if (IsKeyDown(KEY_F3) && Vector2Distance(player.pos, furn.position) < 150.0f) {
            const char* typeNames[] = {"Bed", "Table", "Chair", "Cabinet", "Bookshelf", "Chest"};
            DrawText(TextFormat("%s", typeNames[furn.type]),
                    (int)furn.position.x - 25,
                    (int)furn.position.y - 45,
                    12,
                    furn.isHaunted ? PURPLE : DARKGRAY);
            
            if (furn.isHaunted) {
                DrawText("HAUNTED!",
                        (int)furn.position.x - 25,
                        (int)furn.position.y - 60,
                        10,
                        ColorAlpha(PURPLE, 0.8f));
            }
        }
        #endif
    }
    
    // Debug overlay for furniture count
    #ifdef _DEBUG
    if (IsKeyDown(KEY_F3)) {
        int hauntedCount = 0;
        for (const auto& furn : furniture) {
            if (furn.isHaunted) hauntedCount++;
        }
        
        DrawText(TextFormat("Furniture: %zu (%d haunted)", furniture.size(), hauntedCount),
                SCREEN_W - 250, 120, 18, PURPLE);
    }
    #endif
}




void DrawGame() {
    // STEP 1: Draw EVERYTHING to virtual resolution (1920x1080)
    BeginTextureMode(target);
        ClearBackground((Color){10, 10, 20, 255});
        
        if (gameState == MENU) {
            DrawMenu();
        } else if (gameState == UPGRADES) {
            DrawUpgradesMenu();
        } else {
            // BEGIN 2D MODE FIRST - this sets up the camera
            BeginMode2D(camera);

            // Draw the horror map WITH camera
            horrorMap.Draw(camera);
            horrorMap.DrawWells(camera);

            // Draw zone objects
            std::vector<Tree>& trees = horrorMap.GetTrees();
            for (auto& tree : trees) {
                if (tree.hasWood) {
                    Texture2D* tex = tree.animated ? &treeAnimatedTexture : &treeTexture;
                    float scale = tree.baseScale;
                    
                    if (tree.animated) {
                        tree.animationTimer += GetFrameTime();
                        if (tree.animationTimer > 0.9f) {
                            tree.animationTimer = 0.0f;
                            tree.currentFrame = (tree.currentFrame + 1) % 6;
                        }
                    }
                    
                    Rectangle srcRect = {(float)(tree.currentFrame * 64), 0, 64, 64};
                    Rectangle destRect = {
                        tree.position.x - 32 * scale,
                        tree.position.y - 32 * scale,
                        64 * scale,
                        64 * scale
                    };
                    
                    DrawTexturePro(*tex, srcRect, destRect, {32 * scale, 32 * scale}, 0.0f, tree.tint);
                }
            }

            // Draw graves
            std::vector<Grave>& graves = horrorMap.GetGraves();
            for (auto& grave : graves) {
                if (grave.hasMoney || grave.haunted) {
                    Rectangle destRect = {grave.position.x - 20, grave.position.y - 20, 40, 40};
                    
                    if (grave.haunted) {
                        float pulse = 0.5f + sinf(GetTime() * 2.0f) * 0.3f;
                        DrawCircleV(grave.position, 25, Fade(PURPLE, pulse * 0.2f));
                    }
                    
                    DrawTexturePro(graveTexture, 
                                (Rectangle){0, 0, (float)graveTexture.width, (float)graveTexture.height},
                                destRect, 
                                {20, 20}, 
                                0.0f, 
                                grave.haunted ? (Color){200, 150, 255, 255} : WHITE);
                    
                    if (grave.hasMoney) {
                        DrawCircleV(grave.position, 15, Fade(GOLD, 0.3f));
                    }
                }
            }

            // Draw resources
            std::vector<Resource>& resources = horrorMap.GetResources();
            for (auto& resource : resources) {
                if (!resource.collected) {
                    Texture2D* tex = nullptr;
                    if (resource.type == 0) tex = &treeTexture;
                    else if (resource.type == 1) tex = &coalTexture;
                    else if (resource.type == 2) tex = &moneyTexture;
                    
                    if (tex) {
                        Rectangle destRect = {resource.position.x - 15, resource.position.y - 15, 30, 30};
                        DrawTexturePro(*tex, 
                                    (Rectangle){0, 0, (float)tex->width, (float)tex->height},
                                    destRect, 
                                    {15, 15}, 
                                    0.0f, 
                                    WHITE);
                    }
                }
            }

            // Draw coal deposits
            std::vector<CoalDeposit>& coalDeposits = horrorMap.GetCoalDeposits();
            for (auto& coal : coalDeposits) {
                if (coal.hasCoal) {
                    Rectangle destRect = {coal.position.x - 20, coal.position.y - 20, 40, 40};
                    DrawTexturePro(coalTexture, 
                                (Rectangle){0, 0, (float)coalTexture.width, (float)coalTexture.height},
                                destRect, 
                                {20, 20}, 
                                0.0f, 
                                WHITE);
                }
            }

            // DEBUG: Draw player input info
            if (IsKeyDown(KEY_F1)) {
                Vector2 inputDebug = {0, 0};
                if (IsKeyDown(KEY_W)) inputDebug.y -= 1;
                if (IsKeyDown(KEY_S)) inputDebug.y += 1;
                if (IsKeyDown(KEY_A)) inputDebug.x -= 1;
                if (IsKeyDown(KEY_D)) inputDebug.x += 1;
                
                DrawText(TextFormat("Input: (%.1f, %.1f)", inputDebug.x, inputDebug.y), 
                        player.pos.x - 100, player.pos.y - 80, 20, GREEN);
                DrawText(TextFormat("Pos: (%.1f, %.1f)", player.pos.x, player.pos.y), 
                        player.pos.x - 100, player.pos.y - 60, 20, YELLOW);
                DrawText(TextFormat("In House: %s", playerInHouse ? "YES" : "NO"), 
                        player.pos.x - 100, player.pos.y - 40, 20, playerInHouse ? GREEN : RED);
                
                DrawCircleLines(player.pos.x, player.pos.y, 15, GREEN);
            }

            DrawEnhancedWalls();
            DrawFurniture();
            DrawParticles();
            DrawBloodSplatters();
            DrawCampfire();
            DrawWindows();
            DrawGhost();
            DrawMainHunter();
            DrawPlayer();
            DrawTrapAreaSystem();


            EndMode2D();
            
            // Draw UI elements (AFTER EndMode2D - uses screen coordinates)
            DrawTorchHealthBar();
            DrawFireHealthBar();
            DrawDebugOverlay();
            DrawDebugKeyLocation();
            DrawMobileControls();
            DrawMinimap();
            DrawSimpleUI();
            DrawChallengeUI();
            DrawNightVignette();

            DrawNoteCounter();
    
            DrawNightOverlay();
            
            // Draw game over if needed
            if (gameState == DEAD) {
                DrawGameOver();
            }
            // Draw pause overlay if needed
         if (gameState == PAUSED) {
    DrawPauseOverlay();
               }
        }
    EndTextureMode();
    
    // STEP 2: Draw the virtual texture to real screen (auto-scaled with letterboxing)
    BeginDrawing();
        ClearBackground(BLACK);
        
        // Get real screen size
        float screenWidth = GetScreenWidth();
        float screenHeight = GetScreenHeight();
        
        // Calculate scale to fit screen (maintains aspect ratio)
        float scaleX = screenWidth / VIRTUAL_WIDTH;
float scaleY = screenHeight / VIRTUAL_HEIGHT;
float scaledWidth = VIRTUAL_WIDTH * scaleX;
float scaledHeight = VIRTUAL_HEIGHT * scaleY;

        
        // Calculate letterboxing offset (centers the game)

        float offsetX = (screenWidth - scaledWidth) * 0.5f;
        float offsetY = (screenHeight - scaledHeight) * 0.5f;
        
        // Draw the texture (auto-scaled, maintains aspect ratio)
        DrawTexturePro(target.texture,
                      (Rectangle){0, 0, (float)VIRTUAL_WIDTH, -(float)VIRTUAL_HEIGHT}, // Negative height flips Y
                      (Rectangle){offsetX, offsetY, scaledWidth, scaledHeight},
                      (Vector2){0, 0},
                      0.0f,
                      WHITE);
        
        // DEBUG: Show scaling info (remove in final version)
        #ifdef _DEBUG
        if (IsKeyDown(KEY_F11)) {
            DrawText(TextFormat("Real: %dx%d", (int)screenWidth, (int)screenHeight), 10, 10, 20, GREEN);
            DrawText(TextFormat("Virtual: %dx%d", VIRTUAL_WIDTH, VIRTUAL_HEIGHT), 10, 40, 20, YELLOW);
            DrawText(TextFormat("Scale: %.2f", scaleX, scaleY), 10, 70, 20, SKYBLUE);
            DrawText(TextFormat("Offset: (%.0f, %.0f)", offsetX, offsetY), 10, 100, 20, ORANGE);
        }
        #endif

    EndDrawing();
}

// ==================== HORROR MAP IMPLEMENTATION ====================
void DrawDebugTiles() {
    // Draw tile count in top right
    int tileCount = 0;
    for (int y = 0; y < WORLD_H / TILE_SIZE; y++) {
        for (int x = 0; x < WORLD_W / TILE_SIZE; x++) {
            tileCount++;
        }
    }
    DrawText(TextFormat("TILES: %d", tileCount), SCREEN_W - 150, 100, 20, GREEN);
}



// ==================== HORRORMAP METHOD IMPLEMENTATIONS ====================

// --------------------------- MAIN ---------------------------
int main() {

    #ifdef __GNUC__
        printf("Compiling with GCC\n");
    #endif
    
    #ifdef _MSC_VER
        printf("Compiling with MSVC\n");
    #endif
    
    printf("World Size: %dx%d (LOCKED)\n", WORLD_W, WORLD_H);
    printf("Tile Size: %dx%d (LOCKED)\n", TILE_SIZE, TILE_SIZE);
    printf("House Size: 640x640 (LOCKED)\n");
    printf("Yard Size: 1200x1200 (LOCKED)\n");

    srand(time(0));


    #define BASE_WIDTH  1920
    #define BASE_HEIGHT 720
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    
    InitWindow(SCREEN_W, SCREEN_H, "DEAD QUITE | Survival Horror");

ToggleFullscreen();
SetTargetFPS(60);


    SetTargetFPS(60);

    SetupMobileControls();
    LoadResources();
    LoadUpgradeIcons();

    
    
    // Unlock first few upgrades
    upgrades.fasterMovement.unlocked = true;
    upgrades.longerTorchBattery.unlocked = true;
    upgrades.fireLastsLonger.unlocked = true;
    

    while (!WindowShouldClose()) {

    float dt = GetFrameTime();
    dt = Clamp(dt, 0.0f, 0.033f); // Cap at 30fps for consistency
    
    if (isMobile) {
        UpdateScreenScaling();
        CheckMobileAppearance();
        }

DAY_DURATION = 70.0f + (rand() % 2001) / 100.0f;
NIGHT_DURATION = 50.0f + (rand() % 2001) / 100.0f;

    // Add debug logging throughout the health system:
#ifdef _DEBUG
// In health damage functions:
printf("[HEALTH] Player took damage. New health: %.1f\n", player.health);

// In health regeneration:
if (player.health < 100.0f && player.health > 0.0f) {
    printf("[HEALTH] Regenerating. Current: %.1f, Rate: %.1f/sec\n", 
           player.health);
}

// In death condition:
printf("[HEALTH] Player death. Final health: %.1f\n", player.health);
#endif

    #ifdef _DEBUG
        static int frameCount = 0;
        frameCount++;
        if (frameCount % 60 == 0) { // Every second
            printf("[MAIN LOOP] Frame %d: %zu ghosts in vector\n", 
                   frameCount, ghosts.size());
        }
        #endif
    
    // SIMPLIFIED INPUT HANDLING
    // Torch toggle
    if (IsKeyPressed(KEY_F) || (isMobile && torchButtonPressed)) {
        if (player.torchCharge > 0) {
            torch.isOn = !torch.isOn;
            PlaySound(torchClick);
        }
        torchButtonPressed = false; // Reset mobile flag
    }

    if (isMobile && gameState == PLAYING) {
    DrawMobileControls();
}
    
if (gameState == UPGRADES) {
    HandleUpgradesMenuInput();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        HandleUpgradesMenuClick();
    }
}
// ==================== STATE MANAGEMENT ====================
switch (gameState) {
    case MENU:
        if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            ResetGame();
            gameState = PLAYING;
        }
        break;
        
    case PLAYING:
        // Pause game with P key
        if (IsKeyPressed(KEY_P)) {
            gameState = PAUSED;
            #ifdef _DEBUG
            printf("[GAME] Paused\n");
            #endif
            break; // Don't process other inputs
        }
        
        // View challenge with C key (while playing)
        if (IsKeyPressed(KEY_C) && challengeActive) {
            showChallengeNotification = true;
            challengeNotificationTimer = 3.0f;
            #ifdef _DEBUG
            printf("[CHALLENGE] Details shown\n");
            #endif
            break;
        }
        
        // Open upgrades from playing state
        if (IsKeyPressed(KEY_U)) {
            gameState = UPGRADES;
            #ifdef _DEBUG
            printf("[UI] Upgrades opened from PLAYING state\n");
            #endif
            break;
        }
        
        UpdateGame(dt);
        break;
        
    case PAUSED:
        // Update pause animation timer
        pauseFlashTimer += dt;
        if (pauseFlashTimer > 1.0f) pauseFlashTimer = 0.0f;
        
        // Unpause with P or ESC
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
            gameState = PLAYING;  // This was the fix - was set to PAUSED
            #ifdef _DEBUG
            printf("[GAME] Resumed\n");
            #endif
            break;
        }
        
        // View challenge details while paused
        if (IsKeyPressed(KEY_C)) {
            if (challengeActive) {
                // Show challenge notification again
                showChallengeNotification = true;
                challengeNotificationTimer = 3.0f;
                #ifdef _DEBUG
                printf("[CHALLENGE] Details shown from pause menu\n");
                #endif
            }
            break;
        }
        
        // Allow going to upgrades menu while paused
        if (IsKeyPressed(KEY_U)) {
            gameState = UPGRADES;
            #ifdef _DEBUG
            printf("[UI] Upgrades opened from PAUSED state\n");
            #endif
            break;
        }
        break;
        
case DEAD:
    // In DEAD state, can restart or go to upgrades
    if (IsKeyPressed(KEY_ENTER)) {
        ResetGame();
        gameState = PLAYING;
    }
    
    if (IsKeyPressed(KEY_U)) {
        gameState = UPGRADES;
        #ifdef _DEBUG
        printf("[UI] Upgrades opened from DEAD state\n");
        #endif
        break;
    }
    break;

    case UPGRADES:
        // Handle number keys for purchasing upgrades
        if (IsKeyPressed(KEY_ONE)) {
            if (inventory.wood >= 300 && !upgrades.fasterMovement.purchased) {
                inventory.wood -= 300;
                upgrades.fasterMovement.purchased = true;
                player.speedMultiplier = 1.3f;
            }
        }
        else if (IsKeyPressed(KEY_TWO)) {
            if (inventory.wood >= 500 && !upgrades.longerTorchBattery.purchased) {
                inventory.wood -= 500;
                upgrades.longerTorchBattery.purchased = true;
            }
        }
        else if (IsKeyPressed(KEY_THREE)) {
            if (inventory.wood >= 600 && !upgrades.ghostScareCooldownReduced.purchased) {
                inventory.wood -= 600;
                upgrades.ghostScareCooldownReduced.purchased = true;
            }
        }
        else if (IsKeyPressed(KEY_FOUR)) {
            if (inventory.wood >= 4 && !pskin2Purchased) {
                inventory.wood -= 4;
                currentPlayerSkin = 1;
                pskin2Purchased = true;
            }
        }
        else if (IsKeyPressed(KEY_FIVE)) {
            if (inventory.wood >= 600 && !ghost2Purchased) {
                inventory.wood -= 600;
                ghost2Purchased = true;
            }
        }
        else if (IsKeyPressed(KEY_SIX)) {
            if (inventory.wood >= 1000 && !fireplaceUpgradePurchased) {
                inventory.wood -= 1000;
                fireplaceUpgradePurchased = true;
            }
        }
        else if (IsKeyPressed(KEY_SEVEN)) {
            if (inventory.wood >= 700 && !upgrades.torchScareRadius.purchased) {
                inventory.wood -= 700;
                upgrades.torchScareRadius.purchased = true;
                torch.maxRadius = 200.0f;
                torch.scareRadius = 120.0f;
            }
        }
        else if (IsKeyPressed(KEY_EIGHT)) {
            if (inventory.wood >= 800 && !upgrades.autoWindowSensor.purchased) {
                inventory.wood -= 800;
                upgrades.autoWindowSensor.purchased = true;
            }
        }
        
if (IsKeyPressed(KEY_U) || IsKeyPressed(KEY_ENTER)) {
        if (player.health <= 0.0f) {
            gameState = DEAD;
            #ifdef _DEBUG
            printf("[UI] Returning to DEAD state from upgrades\n");
            #endif
        } else {
            gameState = PLAYING;
            #ifdef _DEBUG
            printf("[UI] Returning to PLAYING state from upgrades\n");
            #endif
        }
        break;
    }

}

// ==================== HOUSE ENTRY/EXIT ====================
// Only handle when playing
if (gameState == PLAYING && IsKeyPressed(KEY_G)) {
    if (playerInHouse) {
        // Exit to yard
        player.pos = Vector2{
            horrorMap.GetFirePosition().x,
            horrorMap.GetHouseBounds().y + horrorMap.GetHouseBounds().height + 50
        };
        playerInHouse = false;
    } else if (Vector2Distance(player.pos, horrorMap.GetFirePosition()) < 100.0f) {
        // Enter house
        player.pos = horrorMap.GetFirePosition();
        playerInHouse = true;
    }
}

// ==================== DRAW FRAME ====================
DrawGame();
}
    UnloadResources();
    CloseWindow();
    return 0;
}