// SKYWARD COLOSSUS - Open World Action RPG
// Required libraries ONLY: GLFW, GLEW, FreeGLUT (bitmap text), GLM.
// Standard C++17 headers are also used. No external model/physics/audio libraries.
// Controls: WASD move, mouse look, Space jump, F/LMB sword, Shift/RMB dodge,
// F heals, E interacts, Q toggles bow/first-person during Quest 3, ESC quit, R return after defeat.

#define NOMINMAX
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <GL/freeglut.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <initializer_list>
#include <string>
#include <vector>

static constexpr float PI = 3.14159265359f;
static constexpr const char* SAVE_FILE = "skyward_save_v2.txt";

enum class State { WORLD, QUEST, SUB_BOSS, FINAL_BOSS, VICTORY, DEFEAT };
enum class Screen { MAIN_MENU, SETTINGS, PAUSED, GAME };
enum class Attack { IDLE, MELEE_WINDUP, MELEE_ACTIVE, RANGED_WINDUP, RANGED_ACTIVE, AOE_WINDUP, AOE_ACTIVE };
struct Projectile { glm::vec3 pos, vel; float life; bool active; bool enemy; bool homing = false; };
struct Pickup { glm::vec3 pos; bool taken = false; int type = 0; }; // 0 coin, 1 potion
struct Target { glm::vec3 pos; bool hit = false; };
struct StrawDummy { glm::vec3 pos; bool redTarget = true; bool hit = false; };
struct Platform { glm::vec3 pos, size; };
struct SkyCrystal { glm::vec3 pos; bool active = true; float pulse = 0.0f; };
struct WitchPlant { glm::vec3 pos; int type = 0; bool taken = false; };

int W = 1280, H = 720;
GLFWwindow* windowHandle = nullptr;
State state = State::WORLD;
Screen screen = Screen::MAIN_MENU;
float mouseSensitivity = 0.12f;
bool showHelp = false;
// Opening story sequence: 0 = prophecy panel, 1 = traveler dialogue, -1 = finished.
int openingStoryStage = -1;
Screen settingsReturnScreen = Screen::MAIN_MENU;
float timeNow = 0, messageTime = 0;
std::string message = "Explore the kingdom freely.";
bool keys[1024] = {};
glm::vec3 playerPos(0, 0, 0), playerVel(0);
float playerYaw = 180, cameraYaw = 0, cameraPitch = 5, cameraDistance = 9;
bool mouseCaptured = true, firstMouse = true;
double lastMouseX = 0, lastMouseY = 0;
bool grounded = true;
int jumpsUsed = 0;
float attackTimer = 0, attackCooldown = 0, dodgeTimer = 0, dodgeCooldown = 0, invuln = 0;
// Character animation and four-hit katana combo state.
float locomotionPhase = 0.0f, comboChainTimer = 0.0f, attackAnimDuration = 0.46f;
int attackStage = 0;
float arrowCooldown = 0, healCooldown = 0;
glm::vec3 dodgeDir(0, 0, -1);
int maxHP = 100, hp = 100, potions = 0, coins = 0;
float baseDamage = 10, bonusDamage = 0, defence = 0;
bool doubleJumpUnlocked = false, healingUnlocked = false, bowUnlocked = false;
// TEST MODE: keep every quest available for development checks without marking it complete.
const bool UNLOCK_ALL_QUESTS_FOR_TESTING = true;
int questStage = 0, defeatedBosses = 0;
bool questDone[3] = { false,false,false };
bool bossDone[3] = { false,false,false };
int activeQuest = -1, activeBoss = -1;
float bossHP = 0, bossMaxHP = 0, bossStagger = 0, staggerTimer = 0;
bool bossStaggered = false, bossHit = false;
Attack bossAttack = Attack::IDLE;
float bossTimer = 1.5f;
glm::vec3 bossPos(0, 0, -9), bossShotDir(0, 0, 1), attackCenter(0);
float attackRadius = 4.5f, attackAngle = 0;
std::vector<Projectile> projectiles;
std::vector<Pickup> pickups;
std::vector<Target> targets;
std::vector<Platform> platforms;
bool skyQuestActive = false, skyQuestComplete = false, interactPrompt = false;
bool statueIntroOpen = false;
bool horseArcheryTrial = false;
bool horseIntroOpen = false;
bool quest3Active = false;
bool quest3Complete = false;
float quest3TimeLeft = 180.0f;
int quest3Set = 0;
int quest3RedHit = 0;
float quest3SetTransition = 0.0f;
std::vector<StrawDummy> quest3Dummies;
int horseTargetsHit = 0;
bool horseMounted = false;
bool bowAiming = false;
bool bowEquipped = false;
float bowCharge = 0.0f;

// Final Colosseum guardian: a towering ancient mechanical sentinel.
bool finalBossComplete = false;
bool ruinGuardStunned = false;
float ruinGuardHP = 1200.0f, ruinGuardMaxHP = 1200.0f;
float ruinCoreCycle = 20.0f, ruinCoreOpenTime = 0.0f, ruinStunTime = 0.0f;
int ruinAttackType = 0; // 0 idle, 1 five missiles, 2 triple melee, 3 spinning arms, 4 aerial slam
float ruinAttackPhase = 0.0f, ruinAttackCooldown = 1.5f, ruinMissileTick = 0.0f;
int ruinMissilesFired = 0, ruinComboIndex = 0;
bool ruinAttackHit = false, ruinMeleeApplied = false;
glm::vec3 ruinSlamTarget(0.0f);
float horseRideDistance = 0.0f;
float horseRideSpeed = 10.0f;
float horseTrialIntroTime = 0.0f;
bool witchIntroOpen = false, witchQuestActive = false, witchQuestComplete = false;
float witchTimeLeft = 180.0f;
int witchRecipeIndex = 0;
bool witchBasket[19] = {};
int witchBasketCount = 0;
int witchSubmitCount = 0;
int witchRecipes[3][4] = {};
std::vector<WitchPlant> witchPlants;
int nearbyWitchPlant = -1;
const glm::vec3 witchTrashPos(0.0f, 0.0f, 4.0f);

int skyCheckpoint = 0, vulturesRemaining = 0;
int skyRespawnPlatform = 0;
float vultureTime = 0.0f, kingVultureHP = 0.0f, kingVultureMaxHP = 0.0f;
float kingAttackTimer = 1.8f, kingAttackPhase = 0.0f;
int kingAttackType = 0; // 0 idle, 1 rapid spam volley, 2 triple shot, 3 devour charge
bool skyTrialDeath = false;
bool kingStaggered = false;
float kingLaserTick = 0.0f, kingChargeSpeed = 0.0f;
glm::vec3 kingChargeDir(0, 0, 1);
std::vector<glm::vec3> skyVultures;
std::vector<SkyCrystal> skyCrystals;
float skyCrystalSpawnTimer = 10.0f;
int skyCrystalHits = 0;
static constexpr int SKY_CRYSTALS_TO_WIN = 5;


void color(float r, float g, float b, float a = 1) { glColor4f(r, g, b, a); }
void cubeRaw() {
    float h = .5f;glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);glVertex3f(-h, -h, h);glVertex3f(h, -h, h);glVertex3f(h, h, h);glVertex3f(-h, h, h);
    glNormal3f(0, 0, -1);glVertex3f(h, -h, -h);glVertex3f(-h, -h, -h);glVertex3f(-h, h, -h);glVertex3f(h, h, -h);
    glNormal3f(-1, 0, 0);glVertex3f(-h, -h, -h);glVertex3f(-h, -h, h);glVertex3f(-h, h, h);glVertex3f(-h, h, -h);
    glNormal3f(1, 0, 0);glVertex3f(h, -h, h);glVertex3f(h, -h, -h);glVertex3f(h, h, -h);glVertex3f(h, h, h);
    glNormal3f(0, 1, 0);glVertex3f(-h, h, h);glVertex3f(h, h, h);glVertex3f(h, h, -h);glVertex3f(-h, h, -h);
    glNormal3f(0, -1, 0);glVertex3f(-h, -h, -h);glVertex3f(h, -h, -h);glVertex3f(h, -h, h);glVertex3f(-h, -h, h);glEnd();
}
void box(float x, float y, float z) { glPushMatrix();glScalef(x, y, z);cubeRaw();glPopMatrix(); }
void sphere(float r, int slices = 16, int stacks = 12) { for (int j = 0;j < stacks;j++) { float p0 = -PI / 2 + PI * j / stacks, p1 = -PI / 2 + PI * (j + 1) / stacks;glBegin(GL_QUAD_STRIP);for (int i = 0;i <= slices;i++) { float a = 2 * PI * i / slices;for (float p : {p0, p1}) { float nx = cosf(p) * cosf(a), ny = sinf(p), nz = cosf(p) * sinf(a);glNormal3f(nx, ny, nz);glVertex3f(r * nx, r * ny, r * nz); } }glEnd(); } }
void cylinder(float radius, float height, int sides = 16) {
    // OpenGL immediate-mode cylinder with a bottom at y=0 and top at y=height.
    // Implemented locally so the project does not depend on GLU.
    sides = std::max(3, sides);
    const float halfPi = PI * 0.5f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= sides; ++i) {
        const float a = 2.0f * PI * static_cast<float>(i) / static_cast<float>(sides);
        const float x = cosf(a), z = sinf(a);
        glNormal3f(x, 0.0f, z);
        glVertex3f(radius * x, 0.0f, radius * z);
        glVertex3f(radius * x, height, radius * z);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    for (int i = sides; i >= 0; --i) {
        const float a = 2.0f * PI * static_cast<float>(i) / static_cast<float>(sides);
        glVertex3f(radius * cosf(a), 0.0f, radius * sinf(a));
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, height, 0.0f);
    for (int i = 0; i <= sides; ++i) {
        const float a = 2.0f * PI * static_cast<float>(i) / static_cast<float>(sides);
        glVertex3f(radius * cosf(a), height, radius * sinf(a));
    }
    glEnd();
}
void cone(float r, float h, int n = 16) { glBegin(GL_TRIANGLES);for (int i = 0;i < n;i++) { float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;glNormal3f(cosf(a), r / h, sinf(a));glVertex3f(r * cosf(a), 0, r * sinf(a));glNormal3f(cosf(b), r / h, sinf(b));glVertex3f(r * cosf(b), 0, r * sinf(b));glNormal3f(0, 1, 0);glVertex3f(0, h, 0); }glEnd(); }
void torus(float minorR, float majorR, int sides = 8, int rings = 36) { for (int i = 0;i < rings;i++) { float a0 = 2 * PI * i / rings, a1 = 2 * PI * (i + 1) / rings;glBegin(GL_QUAD_STRIP);for (int j = 0;j <= sides;j++) { float b = 2 * PI * j / sides;for (float a : {a0, a1}) { float cb = cosf(b), sb = sinf(b), ca = cosf(a), sa = sinf(a);glNormal3f(ca * cb, sb, sa * cb);glVertex3f((majorR + minorR * cb) * ca, minorR * sb, (majorR + minorR * cb) * sa); } }glEnd(); } }
void octa(float r = 1) { glm::vec3 v[6] = { { 0,r,0 },{ r,0,0 },{ 0,0,r },{ -r,0,0 },{ 0,0,-r },{ 0,-r,0 } };int f[8][3] = { { 0,1,2 },{ 0,2,3 },{ 0,3,4 },{ 0,4,1 },{ 5,2,1 },{ 5,3,2 },{ 5,4,3 },{ 5,1,4 } };glBegin(GL_TRIANGLES);for (auto& t : f) { auto a = v[t[0]], b = v[t[1]], c = v[t[2]], n = glm::normalize(glm::cross(b - a, c - a));glNormal3fv(&n.x);glVertex3fv(&a.x);glVertex3fv(&b.x);glVertex3fv(&c.x); }glEnd(); }
void disk(float r, float y = .035f) { glBegin(GL_TRIANGLE_FAN);glNormal3f(0, 1, 0);glVertex3f(0, y, 0);for (int i = 0;i <= 48;i++) { float a = 2 * PI * i / 48;glVertex3f(cosf(a) * r, y, sinf(a) * r); }glEnd(); }
void text(float x, float y, const std::string& s, void* font = GLUT_BITMAP_HELVETICA_18) { glRasterPos2f(x, y);for (char c : s)glutBitmapCharacter(font, c); }
void rect(float x, float y, float w, float h, float r, float g, float b, float a = 1) { glColor4f(r, g, b, a);glBegin(GL_QUADS);glVertex2f(x, y);glVertex2f(x + w, y);glVertex2f(x + w, y + h);glVertex2f(x, y + h);glEnd(); }
float distXZ(glm::vec3 a, glm::vec3 b) { return glm::length(glm::vec2(a.x - b.x, a.z - b.z)); }

// Solid circular collision around each monumental statue pedestal.
void resolveStatueCollisions(glm::vec3& pos) {
    const glm::vec2 centers[4] = { { 0.0f,-31.5f },{ 31.5f,0.0f },{ 0.0f,31.5f },{ -31.5f,0.0f } };
    constexpr float obstacleRadius = 7.35f;
    constexpr float playerRadius = 0.62f;
    for (const auto& c : centers) {
        glm::vec2 delta(pos.x - c.x, pos.z - c.y);
        float d = glm::length(delta);
        const float minD = obstacleRadius + playerRadius;
        if (d < minD) {
            if (d < 0.001f) delta = glm::vec2(0.0f, 1.0f), d = 1.0f;
            delta /= d;
            pos.x = c.x + delta.x * minD;
            pos.z = c.y + delta.y * minD;
        }
    }
}

// Colosseum collision: keep the player inside the outer arena wall and
// prevent walking through the monumental facade supports.
void resolveEnvironmentCollisions(glm::vec3& pos) {
    constexpr float arenaLimit = 85.8f; // player stays inside the inner face of the tall perimeter wall
    glm::vec2 fromCenter(pos.x, pos.z);
    float radius = glm::length(fromCenter);
    if (radius > arenaLimit) {
        if (radius < 0.001f) radius = 1.0f;
        fromCenter = glm::normalize(fromCenter) * arenaLimit;
        pos.x = fromCenter.x; pos.z = fromCenter.y;
    }
    // Stone facade piers are spaced around the outer colosseum ring.
    for (int i = 0; i < 32; ++i) {
        const float a = 2.0f * PI * i / 32.0f;
        const float x = cosf(a) * 86.5f, z = sinf(a) * 86.5f;
        glm::vec2 delta(pos.x - x, pos.z - z);
        float d = glm::length(delta), minD = 1.55f;
        if (d < minD) {
            if (d < 0.001f) { delta = glm::vec2(cosf(a), sinf(a)); d = 1.0f; }
            delta /= d; pos.x = x + delta.x * minD; pos.z = z + delta.y * minD;
        }
    }
}

// Collision height for EVERY horizontal seating tier plus the four stair aisles.
// The annular seating rings are solid walkable floors, not decorative geometry.
float colosseumStairHeight(const glm::vec3& pos) {
    const float radius = std::sqrt(pos.x * pos.x + pos.z * pos.z);
    if (radius < 47.5f || radius > 81.5f) return 0.0f;

    // First determine the broad annular terrace beneath the player. These
    // heights match the top faces passed to drawAnnularTier() exactly.
    float support = 0.0f;
    if (radius >= 49.0f && radius <= 57.0f) support = 0.22f;
    else if (radius > 57.0f && radius <= 65.0f) support = 1.05f;
    else if (radius > 65.0f && radius <= 73.0f) support = 1.98f;
    else if (radius > 73.0f && radius <= 80.5f) support = 3.00f;

    // Stair treads sit on top of the terraces. Their collision tops include
    // the thin raised stone cap visible in the rendered model (+0.07).
    const float angle = std::atan2(pos.z, pos.x);
    constexpr float halfWidth = 4.2f;
    for (int side = 0; side < 4; ++side) {
        const float stairAngle = side * PI * 0.5f;
        const float delta = std::fabs(std::remainder(angle - stairAngle, 2.0f * PI));
        if (delta * radius > halfWidth) continue;
        const int step = std::clamp((int)((radius - 48.0f) / 2.2f), 0, 14);
        support = std::max(support, 0.22f + step * 0.22f + 0.07f);
        break;
    }
    return support;
}

void notify(const std::string& s, float t = 4) { message = s;messageTime = t; }

void save() { std::ofstream f(SAVE_FILE);if (!f)return;f << questStage << ' ' << defeatedBosses << ' ' << maxHP << ' ' << hp << ' ' << potions << ' ' << coins << ' ' << bonusDamage << ' ' << defence << ' ' << doubleJumpUnlocked << ' ' << healingUnlocked << ' ' << bowUnlocked << '\n';for (int i = 0;i < 3;i++)f << questDone[i] << ' ' << bossDone[i] << '\n'; f << skyQuestComplete << ' ' << witchQuestComplete << '\n'; }
void load() {
    std::ifstream f(SAVE_FILE);if (!f)return;bool oldDoubleJump = false;f >> questStage >> defeatedBosses >> maxHP >> hp >> potions >> coins >> bonusDamage >> defence >> oldDoubleJump >> healingUnlocked >> bowUnlocked;for (int i = 0;i < 3;i++)f >> questDone[i] >> bossDone[i];
    // Quest progression is retired. Keep legacy save fields readable, but expose all bosses directly.
    bool savedSkyComplete = false, savedWitchComplete = false;
    if (f >> savedSkyComplete >> savedWitchComplete) { skyQuestComplete = savedSkyComplete; witchQuestComplete = savedWitchComplete; }
    questDone[0] = questDone[1] = questDone[2] = true;
    doubleJumpUnlocked = oldDoubleJump;
    skyQuestComplete = skyQuestComplete || oldDoubleJump;
    defeatedBosses = std::clamp(defeatedBosses, 0, 3);
    hp = std::clamp(hp, 1, maxHP);
}

void resetNewGame(bool eraseSave = true) {
    state = State::WORLD;
    activeQuest = -1;
    activeBoss = -1;
    finalBossComplete = false;
    ruinGuardStunned = false; ruinGuardHP = ruinGuardMaxHP = 1200.0f;
    ruinCoreCycle = 20.0f; ruinCoreOpenTime = ruinStunTime = 0.0f;
    ruinAttackType = 0; ruinAttackPhase = 0.0f; ruinAttackCooldown = 1.5f;
    ruinMissileTick = 0.0f; ruinMissilesFired = ruinComboIndex = 0;
    ruinAttackHit = ruinMeleeApplied = false;
    horseArcheryTrial = false; quest3Active = false; quest3Complete = false; quest3Dummies.clear(); horseTargetsHit = 0; horseMounted = false; bowAiming = false; bowEquipped = false; bowCharge = 0.0f; horseRideDistance = 0.0f; targets.clear();
    playerPos = glm::vec3(0.0f);
    playerVel = glm::vec3(0.0f);
    playerYaw = 180.0f;
    cameraYaw = 0.0f;
    cameraPitch = 15.0f;
    cameraDistance = 8.0f;
    hp = maxHP = 100;
    potions = coins = 0;
    baseDamage = 10.0f;
    bonusDamage = defence = 0.0f;
    healingUnlocked = bowUnlocked = false;
    doubleJumpUnlocked = false; skyQuestActive = false; skyQuestComplete = false; witchQuestActive = false; witchQuestComplete = false; witchIntroOpen = false; witchRecipeIndex = 0; witchSubmitCount = 0; witchTimeLeft = 180.0f;
    questStage = 0; defeatedBosses = 0;
    for (int i = 0; i < 3; ++i) { questDone[i] = true; bossDone[i] = false; }
    bossHP = bossMaxHP = bossStagger = staggerTimer = 0.0f;
    bossStaggered = bossHit = false;
    bossAttack = Attack::IDLE;
    bossTimer = 1.5f;
    grounded = true;
    jumpsUsed = 0;
    attackTimer = attackCooldown = dodgeTimer = dodgeCooldown = invuln = 0.0f;
    locomotionPhase = comboChainTimer = 0.0f; attackStage = 0; attackAnimDuration = 0.46f;
    arrowCooldown = healCooldown = 0.0f;
    projectiles.clear();
    pickups.clear();
    targets.clear();
    platforms.clear();
    if (eraseSave) {
        std::ofstream f(SAVE_FILE, std::ios::trunc);
        // Empty save means a fresh profile; next save writes the new state.
    }
    save();
    notify("A new journey begins.", 4.0f);
}

void buildSkyTrial() {
    platforms.clear(); skyVultures.clear(); skyCheckpoint = 0;
    // Twenty isolated cloud islands. Narrower platforms and longer alternating gaps
    // make the second mid-air jump essential for the route.
    const glm::vec3 path[20] = {
      { 0,1,-4 },{ 7,3.0f,-12 },{ 14,5.2f,-19 },{ 8,7.4f,-27 },{ -1,9.6f,-34 },
      { -10,11.8f,-42 },{ -17,14.0f,-50 },{ -9,16.2f,-58 },{ 1,18.4f,-66 },{ 11,20.6f,-74 },
      { 19,22.8f,-82 },{ 10,25.0f,-90 },{ 0,27.2f,-98 },{ -10,29.4f,-106 },{ -18,31.6f,-114 },
      { -9,33.8f,-122 },{ 2,36.0f,-130 },{ 13,38.2f,-138 },{ 7,40.4f,-146 },{ 0,42.6f,-155 }
    };
    for (int i = 0;i < 20;i++) platforms.push_back({ path[i], glm::vec3(i == 0 || i == 19 ? 7.0f : 4.8f,1.0f,4.8f) });
    skyVultures = { { 10,10,-29 },{ -13,18,-62 },{ 15,28,-103 },{ -12,37,-132 } };
    vulturesRemaining = (int)skyVultures.size();
}

void beginKingVulture();

void enterSkyTrial() {
    if (!UNLOCK_ALL_QUESTS_FOR_TESTING && (skyQuestComplete || doubleJumpUnlocked)) { notify("The Sky Trial is complete. Double Jump is already unlocked."); return; }
    // Skip the preliminary cloud parkour: the statue sends the player directly
    // to the King Vulture's circular cloud-platform arena.
    skyQuestActive = true; activeQuest = 0; hp = maxHP;
    beginKingVulture();
    notify("TRIAL OF THE SKY: defeat the King Vulture to earn Double Jump!", 7);
}
void beginKingVulture() {
    skyTrialDeath = false;
    skyRespawnPlatform = 0;
    mouseCaptured = true; firstMouse = true;
    if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    skyQuestActive = true;
    state = State::SUB_BOSS; activeBoss = 4; bossPos = { 0,86,-169 };
    kingVultureMaxHP = kingVultureHP = 1000; kingAttackTimer = 2.0f;
    skyCrystals.clear(); skyCrystalSpawnTimer = 10.0f; skyCrystalHits = 0;
    kingAttackType = 0; kingAttackPhase = 0; kingLaserTick = 0; kingStaggered = false; bossStagger = 0;
    // Eight large, disconnected cloud platforms form a broad arena around the boss.
    // There are no enclosing walls, collision blocks, or decorative ring.
    platforms.clear();
    const float ringR = 40.0f;
    for (int i = 0;i < 12;i++) {
        float a = 2.0f * PI * (float)i / 12.0f;
        float y = 80.0f + (i % 3) * 1.4f;
        platforms.push_back({ glm::vec3(cosf(a) * ringR,y,-169.0f + sinf(a) * ringR),
                              glm::vec3(10.5f,1.4f,9.0f) });
    }
    playerPos = platforms[0].pos + glm::vec3(0, 1.0f, 0); playerVel = glm::vec3(0); grounded = true; jumpsUsed = 0; skyRespawnPlatform = 0;
    // Dedicated third-person framing for the aerial boss arena.
    cameraYaw = 0.0f;
    cameraPitch = 16.0f;
    cameraDistance = 14.0f;
    firstMouse = true;
    projectiles.clear();
    notify("KING VULTURE: evade rapid volleys, triple shots and the devour charge!", 7);
}

void buildPlatforms() { platforms.clear();platforms.push_back({ { -22.0f,1.0f,-20.0f },{ 7.0f,1.0f,7.0f } });platforms.push_back({ { -25.0f,2.2f,-24.0f },{ 6.0f,1.0f,6.0f } });platforms.push_back({ { -22.0f,3.4f,-28.0f },{ 6.0f,1.0f,6.0f } });platforms.push_back({ { -17.0f,4.6f,-25.0f },{ 6.0f,1.0f,6.0f } });platforms.push_back({ { -13.0f,5.8f,-29.0f },{ 7.0f,1.0f,7.0f } }); }
void startQuest(int q) {
    activeQuest = q;state = State::QUEST;pickups.clear();targets.clear();
    if (q == 1) { glm::vec3 p[] = { { -45,0,-35 },{ -52,0,5 },{ -38,0,38 },{ 10,0,48 },{ 48,0,34 },{ 55,0,-8 },{ 32,0,-48 } };for (auto v : p)pickups.push_back({ v + glm::vec3(0,0.8f,0),false,1 });notify("Lost Alchemist: explore the kingdom and collect all 7 healing potions.", 6); }
    if (q == 2) {
        // The bow is deliberately locked during this quest. Find five scattered
        // arrow-cache pieces; defeating the Crimson Archer grants the bow.
        const glm::vec3 cacheSpots[] = {
            { -18.0f, 0.0f, -42.0f },{ -8.0f, 0.0f, -48.0f },
            { 8.0f, 0.0f, -45.0f },{ 18.0f, 0.0f, -38.0f },
            { 0.0f, 0.0f, -55.0f }
        };
        for (const auto& spot : cacheSpots)
            pickups.push_back({ spot + glm::vec3(0.0f, 0.8f, 0.0f), false, 2 });
        playerPos = { 0.0f, 0.0f, -28.0f };
        notify("Trial of the Marksman: collect all 5 arrow-cache pieces. The bow is still locked.", 6);
    }
}
void startBoss(int id) { activeBoss = id;state = State::SUB_BOSS;bossPos = { 0,0,-10 };bossMaxHP = id == 0 ? 360 : id == 1 ? 520 : 680;bossHP = bossMaxHP;bossStagger = 0;bossStaggered = false;bossTimer = 1.5f;bossAttack = Attack::IDLE;bossHit = false;playerPos = { 0,0,12 };hp = maxHP;projectiles.clear();notify(id == 0 ? "Skybound Guardian approaches!" : id == 1 ? "The Plague Alchemist emerges!" : "The Crimson Archer takes aim!", 5); }
void backToWorld() { state = State::WORLD;activeQuest = -1;activeBoss = -1;projectiles.clear();playerPos.y = 0; }
void questComplete() { if (activeQuest >= 0 && activeQuest < 3)questDone[activeQuest] = true;state = State::WORLD;activeQuest = -1;notify("Trial complete! Its sub-boss has appeared at the red marker.", 5);save(); }
void unlockReward(int id) { if (id == 3) { state = State::VICTORY;save();notify("The Starfall Warlord has been defeated!", 8);return; }bossDone[id] = true;if (id == 1) { healingUnlocked = true;potions += 3;notify("Healing unlocked! Press E to drink a potion. +3 potions.", 6); }if (id == 2) { bowUnlocked = true;notify("Long-range bow unlocked! Press Q to fire arrows.", 6); }defeatedBosses++;questStage = std::max(questStage, id + 1);maxHP += 10;hp = maxHP;bonusDamage += 3;defence += 0.05f;coins += 100;save();backToWorld(); }

static const char* witchIngredientNames[19] = {
    "Cecilia", "Windwheel Aster", "Small Lamp Grass", "Calla Lily", "Dandelion",
    "Silk Flower", "Glaze Lily", "Qingxin", "Sakura Bloom", "Dendrobium",
    "Naku Weed", "Padisarah", "Nilotpala Lotus", "Kalpalata Lotus", "Mourning Flower",
    "Romaritime Flower", "Lumidouce Bell", "Rainbow Rose", "Frostlamp Flower"
};
static const float witchIngredientColors[19][3] = {
    { .78f,.68f,1 },{ .92f,.45f,.22f },{ .72f,.85f,.28f },{ .96f,.95f,.78f },{ 1,.88f,.18f },
    { .96f,.42f,.68f },{ .68f,.78f,1 },{ .82f,.94f,1 },{ .96f,.35f,.66f },{ .72f,.12f,.22f },
    { .68f,.82f,.28f },{ .82f,.58f,.92f },{ .30f,.78f,.88f },{ .58f,.86f,.34f },{ .88f,.34f,.26f },
    { .34f,.72f,.92f },{ .92f,.62f,.78f },{ 1,.48f,.62f },{ .68f,.88f,.96f }
};
static void clearWitchBasket() { for (bool& v : witchBasket)v = false; witchBasketCount = 0; }
static void restoreBasketPlants() { for (int i = 0;i < (int)witchPlants.size();i++) if (witchBasket[witchPlants[i].type]) witchPlants[i].taken = false; clearWitchBasket(); }
static void makeWitchRecipes() {
    // New randomized ingredient combinations each time the trial starts.
    for (int r = 0;r < 3;r++) {
        int pool[19]; for (int i = 0;i < 19;i++)pool[i] = i;
        for (int i = 18;i > 0;i--) { int j = rand() % (i + 1);std::swap(pool[i], pool[j]); }
        for (int j = 0;j < 4;j++)witchRecipes[r][j] = pool[j];
    }
}
static void spawnWitchGardenPlants() {
    witchPlants.clear();
    // Nineteen clearly separated garden beds in a tidy 5-column grid.
    for (int type = 0;type < 19;type++) {
        int col = type % 5, row = type / 5;
        float cx = -38.0f + col * 19.0f, cz = -4.0f + row * 13.0f;
        for (int n = 0;n < 7;n++) {
            int gx = n % 3, gz = n / 3;
            float ox = (gx - 1) * 2.15f + ((n % 2) ? 0.28f : -0.28f);
            float oz = (gz - 1) * 1.9f;
            witchPlants.push_back({ glm::vec3(cx + ox,0,cz + oz),type,false });
        }
    }
}
void startWitchQuest() {
    if (!UNLOCK_ALL_QUESTS_FOR_TESTING && !skyQuestComplete && !doubleJumpUnlocked) { notify("The Witch Queen will only receive one who has conquered the skies.", 5); return; }
    if (witchQuestComplete && !UNLOCK_ALL_QUESTS_FOR_TESTING) { notify("The Local Brewery is complete. The Witch Queen's garden is at peace.", 5); return; }
    witchQuestActive = true; witchIntroOpen = false; state = State::QUEST; activeQuest = 3;
    witchTimeLeft = 180.0f; witchRecipeIndex = 0; witchSubmitCount = 0; clearWitchBasket();
    makeWitchRecipes(); spawnWitchGardenPlants(); nearbyWitchPlant = -1;
    playerPos = { 0.0f,0.0f,32.0f }; playerVel = glm::vec3(0); grounded = true; jumpsUsed = 0;
    mouseCaptured = true; firstMouse = true; if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    notify("LOCAL BREWERY: collect the four herbs shown, then brew them with the Witch!", 6);
}
void finishWitchQuest() {
    witchQuestActive = false; witchQuestComplete = true; healingUnlocked = true; potions += 5; state = State::WORLD; activeQuest = -1;
    playerPos = { -22.0f,0.0f,0.0f }; playerVel = glm::vec3(0); grounded = true; clearWitchBasket();
    save(); notify("LOCAL BREWERY COMPLETE! Healing potion ability unlocked. +5 potions.", 8);
}
void collectWitchIngredient() {
    if (!witchQuestActive || witchRecipeIndex >= 3 || witchBasketCount >= 4) { if (witchBasketCount >= 4)notify("Basket full! Return to the Witch or empty it at the trash bin.", 3); return; }
    int nearest = -1; float best = 3.0f;
    for (int i = 0;i < (int)witchPlants.size();i++) if (!witchPlants[i].taken) { float d = distXZ(playerPos, witchPlants[i].pos);if (d < best) { best = d;nearest = i; } }
    if (nearest < 0)return;
    int type = witchPlants[nearest].type;
    if (witchBasket[type]) { notify("You already have this ingredient in your basket.", 2);return; }
    witchPlants[nearest].taken = true; witchBasket[type] = true; witchBasketCount++;
    notify(std::string("Collected: ") + witchIngredientNames[type], 2.2f);
}
void emptyWitchBasket() { restoreBasketPlants(); notify("Basket emptied. All ingredients discarded.", 3); }
void submitWitchRecipe() {
    if (witchBasketCount != 4) { notify("The basket must contain exactly the four requested ingredients.", 3);return; }
    for (int j = 0;j < 4;j++)if (!witchBasket[witchRecipes[witchRecipeIndex][j]]) { notify("Wrong ingredients! Empty the entire basket at the trash bin and try again.", 4);return; }
    witchSubmitCount++; restoreBasketPlants(); witchRecipeIndex++;
    if (witchRecipeIndex >= 3) { finishWitchQuest();return; }
    notify("Potion brewed! Recipe " + std::to_string(witchRecipeIndex + 1) + " of 3. A new recipe awaits!", 4);
}

void triggerJump() {
    // Jump input is independent of horizontal movement and sprint state.
    // This keeps both jumps available while walking or holding Shift to sprint.
    const bool skyArena = (state == State::SUB_BOSS && activeBoss == 4);
    const bool canDoubleJump = doubleJumpUnlocked || (skyQuestActive && skyArena);
    if (grounded) {
        playerVel.y = skyArena ? 14.5f : 11.5f;
        grounded = false;
        jumpsUsed = 1;
    }
    else if (canDoubleJump && jumpsUsed < 2) {
        playerVel.y = skyArena ? 13.5f : 11.5f;
        jumpsUsed = 2;
        notify("Double jump!");
    }
}
void triggerDodge() {
    if (dodgeCooldown > 0 || dodgeTimer > 0) return;
    dodgeTimer = .25f; dodgeCooldown = .85f; invuln = .38f;
    if (state == State::SUB_BOSS && activeBoss == 4) {
        // In the King Vulture arena, dash is strictly lateral around the fixed arena centre.
        const glm::vec3 arenaCenter(0.0f, 86.0f, -169.0f);
        glm::vec3 radial = playerPos - arenaCenter; radial.y = 0.0f;
        if (glm::length(radial) < .01f) radial = glm::vec3(1, 0, 0);
        radial = glm::normalize(radial);
        glm::vec3 tangent(-radial.z, 0.0f, radial.x);
        // A dashes left, D dashes right; with no direction pressed, dash left.
        dodgeDir = keys[GLFW_KEY_D] ? -tangent : tangent;
    }
    else {
        float y = cameraYaw * PI / 180;
        glm::vec3 f(-sinf(y), 0, -cosf(y)), r(cosf(y), 0, -sinf(y)), d(0);
        if (keys[GLFW_KEY_W]) d += f;
        if (keys[GLFW_KEY_S]) d -= f;
        if (keys[GLFW_KEY_A]) d -= r;
        if (keys[GLFW_KEY_D]) d += r;
        dodgeDir = glm::length(d) > .01f ? glm::normalize(d) : f;
    }
}
void melee() {
    if (attackCooldown > 0.0f) return;
    // Four distinct chained attacks: horizontal, vertical, two-handed overhead, then forward thrust.
    attackStage = (comboChainTimer > 0.0f) ? (attackStage % 4) + 1 : 1;
    attackAnimDuration = (attackStage == 3) ? 0.70f : (attackStage == 4 ? 0.54f : 0.46f);
    attackTimer = attackAnimDuration;
    ruinMeleeApplied = false;
    attackCooldown = (attackStage == 3) ? 0.30f : 0.18f;
    comboChainTimer = 0.95f;
}
void fireArrow() { if (arrowCooldown > 0 || (!bowUnlocked && !horseArcheryTrial)) { if (!bowUnlocked && !horseArcheryTrial) notify("Bow is locked. Complete the Horse Statue trial to learn archery."); return; }arrowCooldown = .55f;float y = cameraYaw * PI / 180, p = cameraPitch * PI / 180;glm::vec3 d(-sinf(y) * cosf(p), sinf(p), -cosf(y) * cosf(p));projectiles.push_back({ playerPos + glm::vec3(0.0f,1.45f,0.0f) + d * 1.0f,d * 42.0f,2.5f,true,false }); }
void drinkPotion() {
    // Healing is an unlimited ability after Quest 2; only the 30-second cooldown limits use.
    if (!healingUnlocked) { notify("Healing is locked. Complete LOCAL BREWERY first."); return; }
    if (healCooldown > 0.0f) { notify("Healing is recharging. Please wait.", 2); return; }
    if (hp >= maxHP) { notify("Health is already full.", 2); return; }
    hp = std::min(maxHP, hp + 35);
    healCooldown = 30.0f;
    notify("Healing potion used! Ability recharges in 30 seconds.", 3);
}
void returnToStatueAfterDeath() {
    // Keep the trial context until the player chooses Retry or Back to Plaza.
    hp = 0; state = State::DEFEAT; skyTrialDeath = true; playerVel = glm::vec3(0);
    mouseCaptured = false; firstMouse = true;
    if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    projectiles.clear(); kingAttackType = 0; kingStaggered = false;
}
void hurt(int n) {
    if (invuln > 0) return;
    hp -= std::max(1, n - (int)(defence * 10));
    invuln = 1.0f;
    if (hp <= 0) {
        hp = 0;
        if (state == State::FINAL_BOSS && activeBoss == 5) {
            // Losing the final duel returns the player to the plaza without
            // wiping quest progress or unlocked abilities. The Knight plate
            // remains available, so the Ruin Guard can be summoned again.
            state = State::DEFEAT;
            // Keep activeBoss == 5 so the result panel knows this was the Ruin Guard duel.
            hp = 0;
            playerPos = glm::vec3(0.0f, 0.0f, 18.0f);
            playerVel = glm::vec3(0.0f);
            grounded = true;
            jumpsUsed = 0;
            invuln = 2.0f;
            bowEquipped = false;
            bowAiming = false;
            bowCharge = 0.0f;
            projectiles.clear();
            ruinAttackType = 0;
            ruinAttackPhase = 0.0f;
            ruinMissilesFired = 0;
            mouseCaptured = false;
            firstMouse = true;
            if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            notify("The Ruin Guard has defeated you.", 7.0f);
        }
        else if (skyQuestActive || (state == State::SUB_BOSS && activeBoss == 4)) {
            returnToStatueAfterDeath();
        }
        else {
            state = State::DEFEAT;
            notify("You have fallen. Press R to return to the kingdom.", 8);
        }
    }
}
void damageBoss(float d, float s) { if (activeBoss == 4) { kingVultureHP = std::max(0.0f, kingVultureHP - d); if (kingVultureHP < kingVultureMaxHP * .68f && kingVultureHP>0) kingStaggered = true; return; } bossHP = std::max(0.0f, bossHP - d * (bossStaggered ? 1.5f : 1));if (!bossStaggered) { bossStagger += s;if (bossStagger >= 100) { bossStagger = 100;bossStaggered = true;staggerTimer = 4;bossAttack = Attack::IDLE;notify("Boss staggered! Attack now!"); } }if (bossHP <= 0)unlockReward(activeBoss); }

void setupQuest3Set() {
    quest3Dummies.clear();

    // Build a fresh random formation for every set while preserving the
    // drawing's two-row layout: four targets in the far row, three in front.
    // All positions remain on the dummy side of the fence (z < 75).
    std::vector<float> farRowX = { 47.0f, 54.0f, 61.0f, 68.0f, 74.0f };
    std::vector<float> nearRowX = { 49.0f, 56.0f, 63.0f, 70.0f, 75.0f };

    // Fisher-Yates shuffle using the C++ standard library RNG already seeded
    // once in main(). The selected slots and target colours vary per set.
    auto shuffleValues = [](std::vector<float>& values) {
        for (int i = static_cast<int>(values.size()) - 1; i > 0; --i) {
            const int j = std::rand() % (i + 1);
            std::swap(values[i], values[j]);
        }
        };
    shuffleValues(farRowX);
    shuffleValues(nearRowX);

    const float farZ = 51.0f + static_cast<float>(std::rand() % 6);
    const float nearZ = 62.0f + static_cast<float>(std::rand() % 6);

    std::vector<glm::vec3> formation;
    for (int i = 0; i < 4; ++i) {
        const float jitter = (static_cast<float>(std::rand() % 9) - 4.0f) * 0.22f;
        formation.push_back(glm::vec3(farRowX[i] + jitter, 0.0f, farZ));
    }
    for (int i = 0; i < 3; ++i) {
        const float jitter = (static_cast<float>(std::rand() % 9) - 4.0f) * 0.22f;
        formation.push_back(glm::vec3(nearRowX[i] + jitter, 0.0f, nearZ));
    }

    // Randomly assign exactly three red targets and four blue decoys.
    std::vector<int> colourOrder = { 0, 1, 2, 3, 4, 5, 6 };
    for (int i = static_cast<int>(colourOrder.size()) - 1; i > 0; --i) {
        const int j = std::rand() % (i + 1);
        std::swap(colourOrder[i], colourOrder[j]);
    }
    bool redFlags[7] = { false, false, false, false, false, false, false };
    for (int i = 0; i < 3; ++i) redFlags[colourOrder[i]] = true;

    for (int i = 0; i < 7; ++i)
        quest3Dummies.push_back({ formation[i], redFlags[i], false });

    quest3RedHit = 0;
    quest3SetTransition = 0.0f;
}

void startQuest3Trial() {
    quest3Active = true;
    quest3Complete = false;
    quest3TimeLeft = 180.0f;
    quest3Set = 0;
    quest3RedHit = 0;
    quest3SetTransition = 0.0f;
    setupQuest3Set();
    horseIntroOpen = false;
    horseArcheryTrial = false;
    horseMounted = false;
    bowAiming = false;
    bowEquipped = false;
    bowCharge = 0.0f;
    projectiles.clear();
    // Fixed firing lane: the player starts behind the line and faces the dummies.
    playerPos = glm::vec3(60.0f, 0.0f, 87.0f);
    playerVel = glm::vec3(0.0f);
    playerYaw = 0.0f;
    cameraYaw = 0.0f;       // yaw 0 looks toward negative Z, where every dummy set is placed
    cameraPitch = -1.5f;
    cameraDistance = 8.0f;
    grounded = true;
    jumpsUsed = 0;
    arrowCooldown = 0.0f;
    state = State::WORLD;
    activeQuest = -1;
    mouseCaptured = true;
    firstMouse = true;
    if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    notify("SHOOTING RANGE: Walk behind the fence. Equip with Q, shoot RED dummies beyond the fence, and avoid BLUE dummies.", 8.0f);
}

void finishQuest3(bool success) {
    quest3Active = false;
    bowAiming = false;
    bowEquipped = false;
    projectiles.clear();
    quest3Dummies.clear();
    playerPos = glm::vec3(0.0f, 0.0f, 22.0f);
    playerVel = glm::vec3(0.0f);
    grounded = true;
    mouseCaptured = true;
    firstMouse = true;
    if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (success) {
        quest3Complete = true;
        bowUnlocked = true;
        save();
        notify("TAKE AIM COMPLETE! All 5 dummy sets cleared. Bow ability unlocked!", 8.0f);
    }
    else {
        notify("TIME UP! You cleared " + std::to_string(quest3Set) + " / 5 sets. Return to the Horse Statue to retry.", 8.0f);
    }
}

void update(float dt) {
    if (statueIntroOpen || witchIntroOpen || horseIntroOpen) return; // Freeze gameplay while a quest introduction is open.
    if (witchQuestActive) { witchTimeLeft -= dt; if (witchTimeLeft <= 0.0f) { witchTimeLeft = 0.0f; witchQuestActive = false; state = State::WORLD; activeQuest = -1; playerPos = { -22.0f,0.0f,0.0f }; notify("Time is up! The Witch Queen asks you to try again.", 6); } }
    timeNow += dt;if (messageTime > 0)messageTime -= dt;if (state == State::VICTORY || state == State::DEFEAT)return;
    if (quest3Active) {
        quest3TimeLeft -= dt;
        if (quest3TimeLeft <= 0.0f) { quest3TimeLeft = 0.0f; finishQuest3(false); return; }
        if (quest3SetTransition > 0.0f) {
            quest3SetTransition -= dt;
            if (quest3SetTransition <= 0.0f) {
                ++quest3Set;
                if (quest3Set >= 5) { finishQuest3(true); return; }
                setupQuest3Set();
                notify("SET " + std::to_string(quest3Set + 1) + " / 5 - New dummy positions!", 3.0f);
            }
        }
    }
    if (horseArcheryTrial) {
        // Continuous oval training circuit. The mount never stops; one full lap
        // carries the rider past all ten targets placed on alternating sides.
        constexpr float trackRX = 20.0f, trackRZ = 26.0f, distanceScale = 24.0f;
        constexpr float trackCX = 66.0f, trackCZ = 62.0f;
        constexpr float lapDistance = 2.0f * PI * distanceScale;
        horseRideDistance += horseRideSpeed * dt;
        const float theta = horseRideDistance / distanceScale;
        playerPos = glm::vec3(trackCX + trackRX * sinf(theta), 0.0f, trackCZ + trackRZ * cosf(theta));
        const glm::vec3 tangent = glm::normalize(glm::vec3(trackRX * cosf(theta), 0.0f, -trackRZ * sinf(theta)));
        playerYaw = atan2f(-tangent.x, -tangent.z) * 180.0f / PI;
        // Keep the view travelling with the horse while still allowing mouse aim.
        if (!bowAiming) cameraYaw = playerYaw;
        for (int i = 0; i < (int)targets.size(); ++i) {
            if (targets[i].hit) continue;
            const float a = 0.42f + (2.0f * PI * i / 10.0f);
            glm::vec3 outward = glm::normalize(glm::vec3(cosf(a) / trackRX, 0.0f, -sinf(a) / trackRZ));
            const float side = (i % 2 == 0) ? 8.0f : -8.0f;
            const glm::vec3 centre(trackCX + trackRX * sinf(a), 0.0f, trackCZ + trackRZ * cosf(a));
            const glm::vec3 along(-trackRX * cosf(a), 0.0f, trackRZ * sinf(a));
            targets[i].pos = centre + outward * side + glm::normalize(along) * (sinf(timeNow * 1.15f + i) * 1.6f);
            targets[i].pos.y = 2.8f + sinf(timeNow * 1.7f + i) * 0.35f;
        }
        if (horseRideDistance > lapDistance + 3.0f && horseTargetsHit < 10) {
            horseArcheryTrial = false; horseMounted = false; bowAiming = false; state = State::WORLD; activeQuest = -1;
            targets.clear(); projectiles.clear(); mouseCaptured = true; firstMouse = true;
            if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            notify("Training lap complete: " + std::to_string(horseTargetsHit) + " / 10 targets. Visit the remote archery sign to retry.", 7.0f);
        }
    }
    if (bowAiming) bowCharge = std::min(1.5f, bowCharge + dt);
    if (invuln > 0)invuln -= dt;if (attackCooldown > 0)attackCooldown -= dt;if (comboChainTimer > 0) comboChainTimer -= dt; else attackStage = 0;if (dodgeCooldown > 0)dodgeCooldown -= dt;if (arrowCooldown > 0)arrowCooldown -= dt;if (healCooldown > 0)healCooldown -= dt;
    if (horseArcheryTrial) {
        // Horse movement is automatic during the timed straight course.
        playerVel = glm::vec3(0.0f); grounded = true;
    }
    float cy = cameraYaw * PI / 180;
    glm::vec3 forward(-sinf(cy), 0, -cosf(cy)), right(cosf(cy), 0, -sinf(cy)), move(0);
    if (quest3Active) {
        // The player can walk around the lower firing/walkable area only.
        // The fence separates this area from the dummy field.
        if (keys[GLFW_KEY_W]) move += forward;
        if (keys[GLFW_KEY_S]) move -= forward;
        if (keys[GLFW_KEY_D]) move += right;
        if (keys[GLFW_KEY_A]) move -= right;
    }
    else if (state == State::SUB_BOSS && activeBoss == 4) {
        // Circular boss arena: movement is constrained to the tangent (left/right)
        // around the King Vulture. W/S do not move the player toward/away from the boss.
        const glm::vec3 arenaCenter(0.0f, 86.0f, -169.0f);
        glm::vec3 radial = playerPos - arenaCenter; radial.y = 0.0f;
        if (glm::length(radial) < 0.01f) radial = glm::vec3(1, 0, 0);
        radial = glm::normalize(radial);
        glm::vec3 tangent(-radial.z, 0.0f, radial.x);
        // Match the player's screen-relative controls while facing the boss:
        // A moves left around the arena, D moves right.
        if (keys[GLFW_KEY_A]) move += tangent;
        if (keys[GLFW_KEY_D]) move -= tangent;
    }
    else {
        if (keys[GLFW_KEY_W])move += forward;
        if (keys[GLFW_KEY_S])move -= forward;
        if (keys[GLFW_KEY_D])move += right;
        if (keys[GLFW_KEY_A])move -= right;
    }
    if (!horseArcheryTrial && dodgeTimer > 0) { dodgeTimer -= dt;playerPos += dodgeDir * 23.0f * dt; }
    else if (!horseArcheryTrial && glm::length(move) > .01f) {
        move = glm::normalize(move);
        const bool sprinting = (keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]);
        const float moveSpeed = sprinting ? 14.5f : 9.0f;
        playerPos += move * moveSpeed * dt;
        float desiredYaw = atan2f(move.x, move.z) * 180 / PI;
        float yawDelta = fmodf(desiredYaw - playerYaw + 540.0f, 360.0f) - 180.0f;
        playerYaw += yawDelta * std::min(1.0f, dt * 13.0f);
        locomotionPhase += dt * (sprinting ? 15.5f : 10.0f);
    }
    else if (!horseArcheryTrial) {
        locomotionPhase += dt * 2.0f;
    }
    const float previousY = playerPos.y;
    if (quest3Active) {
        playerPos.y = 0.0f;
        playerVel.y = 0.0f;
        grounded = true;
        jumpsUsed = 0;
    }
    else if (!horseArcheryTrial) {
        playerVel.y -= 26.0f * dt;
        playerPos.y += playerVel.y * dt;
    }
    const float stairTop = colosseumStairHeight(playerPos);
    float supportY = std::max(0.0f, stairTop);
    if ((skyQuestActive && state == State::QUEST) || (state == State::SUB_BOSS && activeBoss == 4)) {
        for (const auto& pf : platforms) {
            const bool over = std::fabs(playerPos.x - pf.pos.x) <= pf.size.x * .5f && std::fabs(playerPos.z - pf.pos.z) <= pf.size.z * .5f;
            const float top = pf.pos.y + pf.size.y * .5f;
            if (over && previousY >= top - .22f && playerVel.y <= 0.0f) supportY = std::max(supportY, top);
        }
    }
    // Land on terrace/stair tops while descending. Also allow a small upward
    // step without jumping, but do not snap the character onto a higher tier.
    const bool smallStepUp = supportY > previousY && supportY - previousY <= 0.28f;
    if ((playerVel.y <= 0.0f && previousY >= supportY - 0.16f && playerPos.y <= supportY) ||
        (grounded && smallStepUp && playerPos.y <= supportY + 0.08f)) {
        playerPos.y = supportY; playerVel.y = 0; grounded = true; jumpsUsed = 0;
    }
    else if (playerPos.y > supportY + 0.05f) grounded = false;
    if (!skyQuestActive && !witchQuestActive && !horseArcheryTrial) { playerPos.x = std::clamp(playerPos.x, -95.0f, 95.0f); playerPos.z = std::clamp(playerPos.z, -95.0f, 95.0f); }
    if (witchQuestActive) { playerPos.x = std::clamp(playerPos.x, -48.0f, 48.0f); playerPos.z = std::clamp(playerPos.z, -48.0f, 48.0f); }
    if (quest3Active) {
        playerPos.x = std::clamp(playerPos.x, 44.0f, 76.0f);
        playerPos.z = std::clamp(playerPos.z, 78.0f, 94.0f);
        playerPos.y = 0.0f;
        playerVel.y = 0.0f;
        grounded = true;
    }
    if (state == State::FINAL_BOSS && activeBoss == 5) {
        // Keep the final duel inside the Colosseum's open central arena.
        glm::vec2 radial(playerPos.x, playerPos.z);
        const float radius = glm::length(radial);
        if (radius > 27.0f) {
            radial = glm::normalize(radial) * 27.0f;
            playerPos.x = radial.x; playerPos.z = radial.y;
        }
    }
    if (skyQuestActive && state == State::QUEST) {
        if (playerPos.y < -12.0f) { returnToStatueAfterDeath(); return; }
        for (int i = 0;i < 20;i++) if (distXZ(playerPos, platforms[i].pos) < 2.7f && playerPos.y >= platforms[i].pos.y) skyCheckpoint = std::max(skyCheckpoint, i);
        if (skyCheckpoint >= 19 && playerPos.y > platforms[19].pos.y - 0.2f) { skyQuestActive = false; beginKingVulture(); }
        vultureTime += dt;
        for (size_t i = 0;i < skyVultures.size();++i) { skyVultures[i].x += sinf(vultureTime * 1.7f + (float)i) * dt * 2.0f; skyVultures[i].z += cosf(vultureTime * 1.3f + (float)i) * dt * 1.2f; if (distXZ(playerPos, skyVultures[i]) < 1.7f && fabsf(playerPos.y - skyVultures[i].y) < 2.2f) hurt(12); }
    }
    if (state == State::WORLD && !quest3Active) { resolveStatueCollisions(playerPos); resolveEnvironmentCollisions(playerPos); }
    if (attackTimer > 0) { attackTimer -= dt;if (attackTimer < attackAnimDuration * .58f && attackTimer > attackAnimDuration * .34f && (state == State::SUB_BOSS || state == State::FINAL_BOSS) && activeBoss != 5 && distXZ(playerPos, bossPos) < (activeBoss == 4 ? 22.0f : 5.2f)) damageBoss((baseDamage + bonusDamage) * dt * 7.5f, 18 * dt * 7.5f); }
    for (auto& p : projectiles)if (p.active) {
        if (p.homing && state == State::SUB_BOSS && activeBoss == 4) {
            glm::vec3 targetDir = bossPos - p.pos;
            if (glm::length(targetDir) > .01f) p.vel = glm::normalize(targetDir) * 78.0f;
        }
        // Quest 3 arrows are tuned for a fixed shooting lane: near-straight
        // flight, while arrows elsewhere in the game keep normal gravity.
        if (!p.enemy && !p.homing)
            p.vel.y -= (quest3Active ? 1.6f : 9.8f) * dt;
        const glm::vec3 previousProjectilePos = p.pos;
        p.pos += p.vel * dt;
        p.life -= dt;
        if (p.life <= 0.0f) p.active = false;
        if (horseArcheryTrial && !p.enemy && p.active) {
            for (auto& target : targets) {
                if (!target.hit && glm::length(p.pos - target.pos) < 1.05f) {
                    target.hit = true; p.active = false; ++horseTargetsHit;
                    notify("TARGET HIT! " + std::to_string(horseTargetsHit) + " / 10", 2.0f);
                    break;
                }
            }
            if (horseTargetsHit >= 10) {
                horseArcheryTrial = false; horseMounted = false; bowAiming = false; bowUnlocked = true; state = State::WORLD; activeQuest = -1;
                targets.clear(); projectiles.clear(); save();
                mouseCaptured = true; firstMouse = true; if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                notify("TAKE AIM COMPLETE! Bow projectile ability unlocked. Press Q to equip, hold LMB to aim and release to shoot.", 8.0f);
            }
        }
        if (quest3Active && !p.enemy && p.active && quest3SetTransition <= 0.0f) {
            // Test the complete arrow path against the chest plate centre.
            // A swept test avoids missed hits when an arrow moves several
            // world units during one frame.
            const glm::vec3 shotSegment = p.pos - previousProjectilePos;
            const float segmentLengthSq = glm::dot(shotSegment, shotSegment);
            for (auto& dummy : quest3Dummies) {
                if (dummy.hit) continue;
                const glm::vec3 plateCentre = dummy.pos + glm::vec3(0.0f, 1.72f, 0.37f);
                float t = 0.0f;
                if (segmentLengthSq > 0.000001f) {
                    t = std::clamp(glm::dot(plateCentre - previousProjectilePos, shotSegment) /
                        segmentLengthSq, 0.0f, 1.0f);
                }
                const glm::vec3 closest = previousProjectilePos + shotSegment * t;
                if (glm::length(closest - plateCentre) <= 0.72f) {
                    p.active = false;
                    if (dummy.redTarget) {
                        dummy.hit = true;
                        ++quest3RedHit;
                        notify("RED TARGET HIT! " + std::to_string(quest3RedHit) + " / 3", 1.8f);
                        if (quest3RedHit >= 3) {
                            quest3SetTransition = 1.4f;
                            notify("SET " + std::to_string(quest3Set + 1) + " COMPLETE! Preparing next formation...", 2.5f);
                        }
                    }
                    else {
                        notify("WRONG TARGET! BLUE DUMMIES MUST NOT BE SHOT.", 2.5f);
                    }
                    break;
                }
            }
        }
        if (!p.enemy && state == State::FINAL_BOSS && activeBoss == 5 && p.active) {
            // Bow attacks can damage the Ruin Guard at any time. Use a swept
            // arrow segment against the boss body so fast arrows do not pass
            // through it between frames.
            const glm::vec3 bodyCentre = bossPos + glm::vec3(0.0f, 3.45f, 0.0f);
            const glm::vec3 arrowSegment = p.pos - previousProjectilePos;
            const float arrowSegmentSq = glm::dot(arrowSegment, arrowSegment);
            float along = 0.0f;
            if (arrowSegmentSq > 0.000001f)
                along = std::clamp(glm::dot(bodyCentre - previousProjectilePos, arrowSegment) /
                    arrowSegmentSq, 0.0f, 1.0f);
            const glm::vec3 nearestArrowPoint = previousProjectilePos + arrowSegment * along;
            if (glm::length(nearestArrowPoint - bodyCentre) < 3.25f) {
                const float arrowDamage = (baseDamage + bonusDamage) * 1.2f;
                ruinGuardHP = std::max(0.0f, ruinGuardHP - arrowDamage);
                notify("RUIN GUARD HIT! -" + std::to_string((int)arrowDamage), 0.8f);
                p.active = false;
            }
        }
        else if (!p.enemy && (state == State::SUB_BOSS || state == State::FINAL_BOSS) &&
            (activeBoss == 4 ? glm::length(p.pos - bossPos) < 5.5f : distXZ(p.pos, bossPos) < 2.8f)) {
            if (activeBoss == 4) { kingVultureHP = std::max(0.0f, kingVultureHP - 200.0f); notify("DIVINE CRYSTAL HIT!", 1.8f); }
            else damageBoss((baseDamage + bonusDamage) * 1.2f, 14);
            p.active = false;
        }
        else if (p.enemy && glm::length(p.pos - (playerPos + glm::vec3(0, 1.0f, 0))) < (activeBoss == 4 ? 2.0f : 1.45f)) { hurt(activeBoss == 4 ? 10 : (activeBoss == 2 ? 18 : 12));p.active = false; }
    }
    if ((state == State::SUB_BOSS || state == State::FINAL_BOSS) && activeBoss != 4 && activeBoss != 5) {
        if (bossStaggered) { staggerTimer -= dt;if (staggerTimer <= 0) { bossStaggered = false;bossStagger = 0;bossAttack = Attack::IDLE;bossTimer = 1.0f; } }
        else {
            // Boss pursues the player, but repositions to create room for ranged attacks.
            glm::vec3 toPlayer = playerPos - bossPos;float d = glm::length(glm::vec2(toPlayer.x, toPlayer.z));
            float preferred = (activeBoss == 0 ? 4.2f : activeBoss == 1 ? 9.0f : 13.0f);
            if (d > preferred + 1.5f) { glm::vec3 dir = glm::normalize(glm::vec3(toPlayer.x, 0, toPlayer.z));bossPos += dir * (activeBoss == 2 ? 2.8f : 3.8f) * dt; }
            else if (d < preferred - 2.0f && activeBoss != 0) { glm::vec3 dir = glm::normalize(glm::vec3(toPlayer.x, 0, toPlayer.z));bossPos -= dir * 2.2f * dt; }
            bossPos.x = std::clamp(bossPos.x, -17.0f, 17.0f);bossPos.z = std::clamp(bossPos.z, -22.0f, 5.0f);
            bossTimer -= dt;
            if (bossAttack == Attack::IDLE && bossTimer <= 0) { bossHit = false;float r = (float)(rand() % 100) / 100;bossAttack = (activeBoss == 0 ? (r < .25f ? Attack::RANGED_WINDUP : (r < .70f ? Attack::AOE_WINDUP : Attack::MELEE_WINDUP)) : (activeBoss == 1 ? (r < .68f ? Attack::RANGED_WINDUP : Attack::MELEE_WINDUP) : (r < .80f ? Attack::RANGED_WINDUP : Attack::MELEE_WINDUP)));bossTimer = 1.05f;attackCenter = playerPos; }
            else if ((bossAttack == Attack::MELEE_WINDUP || bossAttack == Attack::RANGED_WINDUP || bossAttack == Attack::AOE_WINDUP) && bossTimer <= 0) {
                bossAttack = (bossAttack == Attack::MELEE_WINDUP ? Attack::MELEE_ACTIVE : bossAttack == Attack::RANGED_WINDUP ? Attack::RANGED_ACTIVE : Attack::AOE_ACTIVE);bossTimer = .38f;
                if (bossAttack == Attack::RANGED_ACTIVE) { glm::vec3 d = playerPos - bossPos;d.y = 0;if (glm::length(d) > .01f)d = glm::normalize(d);projectiles.push_back({ bossPos + glm::vec3(0,2.0f,0),d * 18.0f,3.5f,true,true }); }
            }
            else if (bossAttack == Attack::MELEE_ACTIVE || bossAttack == Attack::AOE_ACTIVE) { float range = bossAttack == Attack::MELEE_ACTIVE ? 5.0f : activeBoss == 0 ? 7.5f : 6.5f;if (!bossHit && distXZ(playerPos, bossPos) < range && playerPos.y < 2.3f) { bossHit = true;hurt(activeBoss == 2 ? 20 : activeBoss == 1 ? 16 : 13); }if (bossTimer <= 0) { bossAttack = Attack::IDLE;bossTimer = 1.35f; } }
            else if (bossAttack == Attack::RANGED_ACTIVE && bossTimer <= 0) { bossAttack = Attack::IDLE;bossTimer = 1.45f; }
        }
    }
    // Remember the most recently landed cloud platform as the recovery point.
    // Walking, sprinting and jumping all use the same landing detection above.
    if (state == State::SUB_BOSS && activeBoss == 4 && grounded) {
        for (int i = 0; i < (int)platforms.size(); ++i) {
            const auto& pf = platforms[i];
            const bool over = std::fabs(playerPos.x - pf.pos.x) <= pf.size.x * 0.5f &&
                std::fabs(playerPos.z - pf.pos.z) <= pf.size.z * 0.5f;
            const float top = pf.pos.y + pf.size.y * 0.5f;
            if (over && std::fabs(playerPos.y - top) < 0.18f) skyRespawnPlatform = i;
        }
    }

    // Falling off the cloud arena no longer kills the player or exits the trial.
    // Recover them at the last cloud platform they safely touched and deduct health.
    if (state == State::SUB_BOSS && activeBoss == 4 && playerPos.y < 30.0f) {
        const int safeIndex = std::clamp(skyRespawnPlatform, 0, (int)platforms.size() - 1);
        const auto& safe = platforms[safeIndex];
        playerPos = safe.pos + glm::vec3(0.0f, safe.size.y * 0.5f + 0.12f, 0.0f);
        playerVel = glm::vec3(0.0f);
        grounded = true;
        jumpsUsed = 0;
        hp = std::max(1, hp - 20);
        invuln = 1.5f;
        dodgeTimer = 0.0f;
        notify("You fell! Returned to the last cloud platform. -20 HP", 3.5f);
    }
    if (state == State::FINAL_BOSS && activeBoss == 5) {
        // The guardian constantly pursues the player but leaves enough room
        // for its large, clearly telegraphed attacks.
        glm::vec3 toPlayer = playerPos - bossPos;
        toPlayer.y = 0.0f;
        const float distanceToPlayer = glm::length(toPlayer);
        if (distanceToPlayer > 4.7f && ruinAttackType != 4) {
            const glm::vec3 chaseDir = glm::normalize(toPlayer);
            bossPos += chaseDir * 4.2f * dt;
        }
        bossPos.x = std::clamp(bossPos.x, -22.0f, 22.0f);
        bossPos.z = std::clamp(bossPos.z, -22.0f, 22.0f);

        // The Ruin Guard is never locked behind a weak-point cycle or stun
        // mechanic. Keep its four attack patterns active throughout the fight.
        ruinAttackPhase += dt;
        if (ruinAttackType == 0) {
            ruinAttackCooldown -= dt;
            if (ruinAttackCooldown <= 0.0f) {
                const int roll = std::rand() % 100;
                ruinAttackType = roll < 28 ? 1 : (roll < 54 ? 2 : (roll < 78 ? 3 : 4));
                ruinAttackPhase = 0.0f;
                ruinMissilesFired = 0;
                ruinMissileTick = 0.0f;
                ruinComboIndex = 0;
                ruinAttackHit = false;
                if (ruinAttackType == 4) {
                    ruinSlamTarget = playerPos;
                    ruinSlamTarget.y = 0.0f;
                }
            }
        }
        else if (ruinAttackType == 1) {
            // Five-missile barrage: warning first, then five aimed launches.
            if (ruinAttackPhase < 0.8f) {
                ruinMissileTick = 0.0f;
            }
            else {
                ruinMissileTick -= dt;
                if (ruinMissilesFired < 5 && ruinMissileTick <= 0.0f) {
                    glm::vec3 aim = playerPos + glm::vec3(0.0f, 0.9f, 0.0f) -
                        (bossPos + glm::vec3(0.0f, 4.8f, 0.0f));
                    if (glm::length(aim) > 0.001f) aim = glm::normalize(aim);
                    const float spread = (static_cast<float>(ruinMissilesFired) - 2.0f) * 0.075f;
                    aim.x += spread;
                    if (glm::length(aim) > 0.001f) aim = glm::normalize(aim);
                    projectiles.push_back({ bossPos + glm::vec3(0.0f, 4.8f, 0.0f),
                        aim * 23.0f, 4.0f, true, true, false });
                    ++ruinMissilesFired;
                    ruinMissileTick = 0.22f;
                }
                if (ruinMissilesFired >= 5 && ruinMissileTick <= 0.0f) {
                    ruinAttackType = 0; ruinAttackPhase = 0.0f; ruinAttackCooldown = 1.6f;
                }
            }
        }
        else if (ruinAttackType == 2) {
            // Three separate forward arm strikes with short recovery beats.
            if (ruinAttackPhase >= 0.72f + ruinComboIndex * 0.58f &&
                ruinComboIndex < 3 && !ruinAttackHit) {
                if (distXZ(playerPos, bossPos) < 6.2f && playerPos.y < 2.8f) {
                    hurt(13);
                    invuln = std::min(invuln, 0.28f);
                }
                ++ruinComboIndex;
                ruinAttackHit = true;
            }
            if (ruinAttackPhase >= 0.72f + ruinComboIndex * 0.58f - 0.20f)
                ruinAttackHit = false;
            if (ruinComboIndex >= 3 && ruinAttackPhase > 2.65f) {
                ruinAttackType = 0; ruinAttackPhase = 0.0f; ruinAttackCooldown = 1.4f;
            }
        }
        else if (ruinAttackType == 3) {
            // A high-damage rotating-arm sweep. The red warning precedes it.
            if (ruinAttackPhase > 0.78f && ruinAttackPhase < 3.0f) {
                if (distanceToPlayer < 8.0f && ruinAttackPhase - ruinMissileTick > 0.48f) {
                    hurt(25);
                    invuln = std::min(invuln, 0.30f);
                    ruinMissileTick = ruinAttackPhase;
                }
            }
            if (ruinAttackPhase >= 3.0f) {
                ruinAttackType = 0; ruinAttackPhase = 0.0f; ruinAttackCooldown = 1.7f;
            }
        }
        else if (ruinAttackType == 4) {
            // Jump above the arena, then crash onto the marked player location.
            if (ruinAttackPhase < 0.95f) {
                bossPos.y = 8.0f * sinf((ruinAttackPhase / 0.95f) * (PI * 0.5f));
            }
            else if (ruinAttackPhase < 1.25f) {
                bossPos.y = 8.0f * (1.0f - (ruinAttackPhase - 0.95f) / 0.30f);
            }
            else {
                bossPos.y = 0.0f;
                if (ruinAttackPhase < 1.45f &&
                    distXZ(playerPos, ruinSlamTarget) < 5.5f) {
                    hurt(34);
                }
                if (ruinAttackPhase >= 1.65f) {
                    ruinAttackType = 0; ruinAttackPhase = 0.0f; ruinAttackCooldown = 1.8f;
                }
            }
        }

        // One melee hit per sword swing. Sword damage stays consistent.
        if (attackTimer > 0.0f && !ruinMeleeApplied &&
            attackTimer < attackAnimDuration * 0.58f &&
            attackTimer > attackAnimDuration * 0.30f &&
            distXZ(playerPos, bossPos) < 5.6f) {
            // Katana strikes deal 2.5x damage against the final boss.
            const float damage = (baseDamage + bonusDamage) * 2.5f;
            ruinGuardHP = std::max(0.0f, ruinGuardHP - damage);
            ruinMeleeApplied = true;
            notify("KATANA HIT! -" + std::to_string((int)damage), 0.8f);
        }

        if (ruinGuardHP <= 0.0f) {
            ruinGuardHP = 0.0f;
            finalBossComplete = true;
            state = State::VICTORY;
            // Keep activeBoss == 5 until the player dismisses the victory panel.
            ruinGuardStunned = false;
            projectiles.clear();
            playerVel = glm::vec3(0.0f);
            bowAiming = false;
            mouseCaptured = false; firstMouse = true;
            if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            save();
            notify("THE RUIN GUARD HAS FALLEN! THE COLOSSEUM IS FREE!", 10.0f);
        }
    }

    if (state == State::SUB_BOSS && activeBoss == 4) {
        // A new sky crystal appears on a random cloud platform every ten seconds.
        skyCrystalSpawnTimer -= dt;
        for (auto& crystal : skyCrystals) crystal.pulse += dt;
        if (skyCrystalSpawnTimer <= 0.0f && !platforms.empty()) {
            const int index = rand() % (int)platforms.size();
            const auto& pf = platforms[index];
            skyCrystals.push_back({ pf.pos + glm::vec3(0, pf.size.y * 0.5f + 1.15f, 0), true, 0.0f });
            skyCrystalSpawnTimer = 10.0f;
            notify("A SKY CRYSTAL HAS APPEARED! Strike it with your katana!", 4);
        }
        // The active katana swing can activate a crystal within sword reach.
        if (attackTimer > 0.0f && attackTimer < attackAnimDuration * .62f && attackTimer > attackAnimDuration * .22f) {
            for (auto& crystal : skyCrystals) {
                if (!crystal.active) continue;
                if (glm::length(playerPos - crystal.pos) < 3.25f) {
                    crystal.active = false;
                    ++skyCrystalHits;
                    glm::vec3 shotDir = bossPos + glm::vec3(0, 0, 0) - crystal.pos;
                    if (glm::length(shotDir) > .01f) shotDir = glm::normalize(shotDir);
                    // A struck crystal releases a homing divine bolt that always targets the King Vulture.
                    projectiles.push_back({ crystal.pos, shotDir * 78.0f, 5.0f, true, false, true });
                    notify("CRYSTAL ACTIVATED! Divine energy strikes the King Vulture!", 3.5f);
                }
            }
        }
        if (!kingStaggered) {
            kingAttackPhase += dt;
            if (kingAttackType == 0) { kingAttackTimer -= dt; if (kingAttackTimer <= 0) { int roll = rand() % 100; kingAttackType = (roll < 52 ? 3 : (roll < 82 ? 1 : 2)); kingAttackPhase = 0; kingLaserTick = 0; kingAttackTimer = 0.65f; } }
            glm::vec3 toP = playerPos - bossPos; float d = glm::length(toP);
            if (kingAttackType == 1) { // rapid aimed spam volley, then a clear recovery window
                if (kingAttackPhase < 2.4f) {
                    kingLaserTick -= dt;
                    if (kingLaserTick <= 0) { glm::vec3 dir = playerPos + glm::vec3(0, 1.0f, 0) - bossPos; if (glm::length(dir) > .01f)dir = glm::normalize(dir); projectiles.push_back({ bossPos + glm::vec3(0,-.5f,0),dir * 46.0f,3.2f,true,true }); kingLaserTick = .19f; }
                }
                else { kingAttackType = 0; kingAttackTimer = 2.0f; kingAttackPhase = 0; }
            }
            else if (kingAttackType == 2) { // exactly three aimed shots, then recovery
                if (kingAttackPhase < 1.35f) { int shot = (int)(kingAttackPhase / .42f); if (shot < 3 && kingAttackPhase >= shot * .42f + .06f && kingAttackPhase < shot * .42f + .11f) { glm::vec3 dir = playerPos + glm::vec3(0, 1, 0) - bossPos; if (glm::length(dir) > .01f)dir = glm::normalize(dir); projectiles.push_back({ bossPos,dir * 27.0f,3.0f,true,true }); } }
                else { kingAttackType = 0; kingAttackTimer = 2.0f; kingAttackPhase = 0; }
            }
            else if (kingAttackType == 3) { // high-speed devour charge toward player's latest position
                if (kingAttackPhase < 1.05f) {
                    // Telegraph the thrust for a full second; keep updating aim during the warning.
                    kingChargeDir = toP;
                    if (glm::length(kingChargeDir) > .01f) kingChargeDir = glm::normalize(kingChargeDir);
                }
                else if (kingAttackPhase < 2.32f) {
                    // Long forward thrust: commit to the player's position and travel much farther.
                    bossPos += kingChargeDir * (76.0f * dt);
                    float hitDistance = glm::length(playerPos - bossPos);
                    if (hitDistance < 5.8f) hurt(35);
                }
                else { kingAttackType = 0; kingAttackTimer = 1.35f; kingAttackPhase = 0; }
            }
        }
        if (kingStaggered) { kingAttackTimer -= dt; if (kingAttackTimer <= 0) { kingStaggered = false;kingAttackType = 0;kingAttackTimer = 1.0f; } }
        if (kingAttackType != 3) { bossPos.x = sinf(timeNow * .65f) * 2.5f; bossPos.z = -169.0f; bossPos.y = 86.0f + sinf(timeNow * 1.8f) * 1.1f; }
        else if (kingAttackPhase > 2.40f) { bossPos = { 0,86,-169 }; }
        if (kingVultureHP <= 0) {
            kingVultureHP = 0; doubleJumpUnlocked = true; skyQuestComplete = true; skyQuestActive = false;
            save(); state = State::WORLD; activeBoss = -1; playerPos = { 0,0,-20 }; playerVel = glm::vec3(0);
            grounded = true; jumpsUsed = 0; platforms.clear(); skyCrystals.clear(); projectiles.clear();
            notify("KING VULTURE DEFEATED! DOUBLE JUMP PERMANENTLY UNLOCKED!", 10);
        }
    }
}

void drawKnight() {
    // Samurai redesign only: gameplay, player position/yaw, hit flash and attack
    // timing are deliberately untouched. Character faces local +Z.
    const bool flash = invuln > 0 && ((int)(timeNow * 20) % 2 == 0);
    const bool moving = keys[GLFW_KEY_W] || keys[GLFW_KEY_A] || keys[GLFW_KEY_S] || keys[GLFW_KEY_D];
    const bool sprinting = moving && (keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]) && dodgeTimer <= 0.0f;
    const float gait = moving ? sinf(locomotionPhase) : 0.0f;
    const float legSwing = dodgeTimer > 0.0f ? -24.0f : (grounded ? gait * (sprinting ? 34.0f : 23.0f) : 0.0f);
    const float torsoBob = grounded && moving ? fabsf(gait) * (sprinting ? .09f : .045f) : 0.0f;
    const float torsoLean = (dodgeTimer > 0.0f ? 22.0f : (sprinting ? 9.0f : (grounded ? 0.0f : (playerVel.y > 0 ? -7.0f : 12.0f))));
    float attackProgress = attackTimer > 0.0f ? 1.0f - attackTimer / attackAnimDuration : 0.0f;
    attackProgress = std::clamp(attackProgress, 0.0f, 1.0f);
    const float clothR = flash ? 1.0f : 0.48f;
    const float clothG = flash ? 0.82f : 0.19f;
    const float clothB = flash ? 0.78f : 0.10f;

    glPushMatrix();
    glTranslatef(playerPos.x, playerPos.y + torsoBob, playerPos.z);
    glRotatef(playerYaw, 0, 1, 0);

    // Dark hakama trousers and split lower-leg wraps.
    color(.16f, .13f, .12f);
    glPushMatrix(); glTranslatef(-.24f, .82f, 0); glRotatef(legSwing, 1, 0, 0); glTranslatef(.24f, -.82f, 0); glTranslatef(-.24f, .43f, 0); box(.39f, .82f, .43f); glPopMatrix();
    glPushMatrix(); glTranslatef(.24f, .82f, 0); glRotatef(-legSwing, 1, 0, 0); glTranslatef(-.24f, -.82f, 0); glTranslatef(.24f, .43f, 0); box(.39f, .82f, .43f); glPopMatrix();
    color(.34f, .25f, .18f);
    glPushMatrix(); glTranslatef(-.24f, .82f, 0); glRotatef(legSwing, 1, 0, 0); glTranslatef(.24f, -.82f, 0); glTranslatef(-.24f, .12f, .025f); box(.42f, .18f, .46f); glPopMatrix();
    glPushMatrix(); glTranslatef(.24f, .82f, 0); glRotatef(-legSwing, 1, 0, 0); glTranslatef(-.24f, -.82f, 0); glTranslatef(.24f, .12f, .025f); box(.42f, .18f, .46f); glPopMatrix();
    color(.10f, .09f, .085f);
    glPushMatrix(); glTranslatef(-.24f, .82f, 0); glRotatef(legSwing, 1, 0, 0); glTranslatef(.24f, -.82f, 0); glTranslatef(-.24f, .055f, .12f); box(.43f, .11f, .58f); glPopMatrix();
    glPushMatrix(); glTranslatef(.24f, .82f, 0); glRotatef(-legSwing, 1, 0, 0); glTranslatef(-.24f, -.82f, 0); glTranslatef(.24f, .055f, .12f); box(.43f, .11f, .58f); glPopMatrix();

    // Kimono body with layered chest panels and broad waist sash.
    color(clothR, clothG, clothB);
    glPushMatrix(); glTranslatef(0, 1.22f + torsoBob, 0); glRotatef(torsoLean, 1, 0, 0); box(.94f, 1.12f, .58f); glPopMatrix();
    color(.24f, .15f, .10f);
    glPushMatrix(); glTranslatef(0, 1.02f, .315f); box(.98f, .25f, .10f); glPopMatrix();
    // Overlapping front lapels.
    color(.63f, .36f, .18f);
    glPushMatrix(); glTranslatef(-.16f, 1.48f, .315f); glRotatef(-18, 0, 0, 1); box(.25f, .78f, .075f); glPopMatrix();
    glPushMatrix(); glTranslatef(.13f, 1.48f, .322f); glRotatef(18, 0, 0, 1); box(.25f, .78f, .075f); glPopMatrix();
    color(.78f, .61f, .34f);
    glPushMatrix(); glTranslatef(0, 1.03f, .38f); box(.72f, .10f, .055f); glPopMatrix();
    // Back robe panel/cape gives the silhouette a samurai-warrior shape.
    color(.30f, .12f, .075f);
    glPushMatrix(); glTranslatef(0, .92f, -.34f); glRotatef(4 + sinf(timeNow * 3.0f) * 2.0f, 1, 0, 0);
    glBegin(GL_QUADS);
    glVertex3f(-.48f, .65f, 0); glVertex3f(.48f, .65f, 0);
    glVertex3f(.34f, -.85f, -.06f); glVertex3f(-.34f, -.85f, -.06f);
    glEnd(); glPopMatrix();

    // Shoulder guards and arms. The right arm retains the original attack pose.
    color(.31f, .25f, .19f);
    glPushMatrix(); glTranslatef(-.61f, 1.70f, 0); glRotatef(-10, 0, 0, 1); box(.48f, .27f, .66f); glPopMatrix();
    glPushMatrix(); glTranslatef(.61f, 1.70f, 0); glRotatef(10, 0, 0, 1); box(.48f, .27f, .66f); glPopMatrix();
    color(clothR, clothG, clothB);
    glPushMatrix();
    glTranslatef(-.66f, 1.22f + torsoBob, .02f); glRotatef(-8, 0, 0, 1);
    float supportArmAngle = moving ? gait * (sprinting ? 24.0f : 15.0f) : 0.0f;
    if (attackTimer > 0.0f) {
        float swing = sinf(attackProgress * PI);
        if (attackStage == 3) supportArmAngle = -125.0f * swing + 12.0f; // second hand joins overhead grip
        else if (attackStage == 4) supportArmAngle = 65.0f * swing - 18.0f; // braces the thrust
        else supportArmAngle = 12.0f * swing;
    }
    glRotatef(supportArmAngle, 1, 0, 0);
    box(.34f, .76f, .38f); glTranslatef(0, -.43f, .02f); box(.30f, .22f, .34f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(.66f, 1.22f, .02f);
    float swordArmAngle = 8.0f + (moving ? -gait * (sprinting ? 22.0f : 14.0f) : 0.0f);
    float swordArmSide = 0.0f;
    if (attackTimer > 0.0f) {
        float swing = sinf(attackProgress * PI);
        if (attackStage == 1) { swordArmAngle = -35.0f + 25.0f * swing; swordArmSide = -105.0f * swing; } // horizontal sweep
        else if (attackStage == 2) { swordArmAngle = -155.0f * swing + 12.0f; swordArmSide = 8.0f; } // vertical cut
        else if (attackStage == 3) { swordArmAngle = -145.0f * swing + 18.0f; swordArmSide = 0.0f; } // two-hand overhead
        else { swordArmAngle = 72.0f - 38.0f * swing; swordArmSide = 0.0f; } // forward thrust
    }
    glRotatef(swordArmAngle, 1, 0, 0); glRotatef(swordArmSide, 0, 0, 1);
    box(.34f, .76f, .38f); glTranslatef(0, -.43f, .02f); box(.30f, .22f, .34f);
    glPopMatrix();
    // Bracers and simple hands.
    color(.20f, .19f, .17f);
    glPushMatrix(); glTranslatef(-.66f, .89f, .04f); box(.37f, .25f, .42f); glPopMatrix();
    glPushMatrix(); glTranslatef(.66f, .89f, .04f); glRotatef(swordArmAngle, 1, 0, 0); box(.37f, .25f, .42f); glPopMatrix();
    color(.62f, .43f, .29f);
    glPushMatrix(); glTranslatef(-.66f, .70f, .10f); sphere(.16f, 12, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(.66f, .70f, .10f); glRotatef(swordArmAngle, 1, 0, 0); sphere(.16f, 12, 8); glPopMatrix();

    // Katana follows the right arm to the hand, then gets its OWN wrist motion.
    // Keeping the extra rotation at the grip avoids the old shoulder-pivot wobble.
    glPushMatrix();
    glTranslatef(.66f, 1.22f, .02f);
    glRotatef(swordArmAngle, 1, 0, 0);
    glRotatef(swordArmSide, 0, 0, 1);
    glTranslatef(0.0f, -0.53f, 0.20f); // wrist / grip pivot
    if (attackTimer > 0.0f) {
        float swordMotion = sinf(attackProgress * PI);
        float swordFollowThrough = sinf(attackProgress * PI * 2.0f);
        if (attackStage == 1) {
            // Horizontal cut: wrist rolls the blade across the body, with a small follow-through.
            glRotatef(-62.0f * swordMotion + 9.0f * swordFollowThrough, 0, 0, 1);
            glRotatef(8.0f * swordMotion, 1, 0, 0);
        }
        else if (attackStage == 2) {
            // Vertical cut: independent wrist hinge tips the blade through the downward strike.
            glRotatef(24.0f * swordMotion, 0, 0, 1);
            glRotatef(-32.0f * swordMotion + 7.0f * swordFollowThrough, 1, 0, 0);
        }
        else if (attackStage == 3) {
            // Heavy two-handed overhead strike: a controlled wrist snap, not a second arm swing.
            glRotatef(-18.0f * swordMotion, 0, 0, 1);
            glRotatef(22.0f * swordMotion + 5.0f * swordFollowThrough, 1, 0, 0);
        }
        else {
            // Thrust: blade pitches forward from the grip and settles after the lunge.
            glRotatef(78.0f * swordMotion, 1, 0, 0);
            glRotatef(6.0f * swordFollowThrough, 0, 0, 1);
        }
    }

    // Wrapped handle (tsuka) and pommel.
    color(.16f, .10f, .075f);
    glPushMatrix(); glTranslatef(0.0f, -0.02f, 0.0f); box(.13f, .48f, .13f); glPopMatrix();
    color(.70f, .57f, .36f);
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, -0.19f + i * .105f, .071f);
        glRotatef((i % 2) ? 35.0f : -35.0f, 0, 0, 1);
        box(.145f, .025f, .018f);
        glPopMatrix();
    }
    color(.30f, .27f, .22f);
    glPushMatrix(); glTranslatef(0.0f, .235f, 0.0f); sphere(.085f, 10, 8); glPopMatrix();

    // Guard (tsuba).
    color(.58f, .48f, .29f);
    glPushMatrix(); glTranslatef(0.0f, .29f, 0.0f); box(.34f, .075f, .22f); glPopMatrix();

    // Slightly tapered steel blade, with a bright edge and darker spine.
    color(.72f, .78f, .82f);
    glPushMatrix(); glTranslatef(0.0f, .91f, 0.0f); box(.105f, 1.18f, .045f); glPopMatrix();
    color(.91f, .94f, .96f);
    glPushMatrix(); glTranslatef(-.031f, .91f, .026f); box(.025f, 1.12f, .012f); glPopMatrix();
    color(.43f, .49f, .54f);
    glPushMatrix(); glTranslatef(.048f, .91f, -.027f); box(.018f, 1.10f, .012f); glPopMatrix();
    // Point of the katana.
    glBegin(GL_TRIANGLES);
    glVertex3f(-.052f, 1.50f, .0f);
    glVertex3f(.052f, 1.50f, .0f);
    glVertex3f(0.0f, 1.68f, .0f);
    glEnd();
    glPopMatrix();

    // Neck, shadowed face and traditional broad kasa hat.
    color(.42f, .28f, .20f);
    glPushMatrix(); glTranslatef(0, 1.92f, 0); box(.27f, .25f, .27f); glPopMatrix();
    color(.12f, .10f, .09f);
    glPushMatrix(); glTranslatef(0, 2.20f, .015f); sphere(.34f, 16, 12); glPopMatrix();
    // Face mask / shadow beneath the hat.
    color(.055f, .045f, .04f);
    glPushMatrix(); glTranslatef(0, 2.17f, .30f); box(.40f, .20f, .075f); glPopMatrix();
    color(.88f, .55f, .18f);
    glPushMatrix(); glTranslatef(-.105f, 2.22f, .345f); sphere(.035f, 8, 6); glPopMatrix();
    glPushMatrix(); glTranslatef(.105f, 2.22f, .345f); sphere(.035f, 8, 6); glPopMatrix();
    // Kasa brim is a flattened cylinder-like disc; cone crown sits above it.
    color(.25f, .19f, .13f);
    glPushMatrix(); glTranslatef(0, 2.43f, 0); glScalef(1.0f, .10f, 1.0f); disk(.92f, 0); glPopMatrix();
    color(.37f, .27f, .17f);
    glPushMatrix(); glTranslatef(0, 2.43f, 0); cone(.62f, .36f, 12); glPopMatrix();
    color(.68f, .48f, .25f);
    glPushMatrix(); glTranslatef(0, 2.44f, 0); torus(.025f, .56f, 6, 24); glPopMatrix();

    // Small lamellar plates on the chest and waist, kept decorative and weapon-free.
    color(.39f, .32f, .23f);
    for (int i = 0; i < 3; ++i) {
        glPushMatrix(); glTranslatef(0, 1.38f - i * .13f, .365f); box(.48f, .055f, .045f); glPopMatrix();
    }
    glPopMatrix();
}

void drawBoss() {
    glPushMatrix();
    glTranslatef(bossPos.x, bossPos.y, bossPos.z);
    if (activeBoss == 5) {
        // Original low-poly ancient machine guardian: broad plated torso,
        // compact head, segmented hanging arms, heavy legs and a luminous core.
        glm::vec3 toPlayer = playerPos - bossPos;
        float faceYaw = 180.0f;
        if (glm::length(glm::vec2(toPlayer.x, toPlayer.z)) > 0.001f)
            faceYaw = atan2f(toPlayer.x, toPlayer.z) * 180.0f / PI;
        glRotatef(faceYaw, 0, 1, 0);
        const float slamBob = ruinAttackType == 4 ? bossPos.y : 0.0f;
        const float armSpin = (ruinAttackType == 3 && ruinAttackPhase > .78f)
            ? ruinAttackPhase * 720.0f : 0.0f;
        const float armWind = ruinAttackType == 2 ? sinf(ruinAttackPhase * 7.0f) * 32.0f : 0.0f;
        const bool coreLit = false;
        color(.20f, .19f, .17f);
        glPushMatrix(); glTranslatef(0, 3.55f, 0); box(3.15f, 2.65f, 1.85f); glPopMatrix();
        color(.34f, .31f, .26f);
        glPushMatrix(); glTranslatef(0, 4.85f, .05f); box(3.55f, .72f, 2.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 2.25f, .02f); box(2.5f, .48f, 1.55f); glPopMatrix();
        // Chest plates and dark recess around the circular core.
        color(.10f, .10f, .095f);
        glPushMatrix(); glTranslatef(0, 3.75f, .98f); glScalef(.95f, .88f, .22f); sphere(1.0f, 20, 14); glPopMatrix();
        color(.52f, .43f, .29f);
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix(); glTranslatef(side * 1.05f, 3.8f, 1.00f); glRotatef(side * 12.0f, 0, 0, 1); box(.72f, 1.55f, .30f); glPopMatrix();
        }
        color(.38f, .34f, .27f);
        glPushMatrix(); glTranslatef(0, 4.95f, 1.0f); glRotatef(45, 0, 0, 1); box(.70f, .70f, .28f); glPopMatrix();
        // Core ring, luminous centre and radial braces.
        color(.61f, .50f, .32f);
        glPushMatrix(); glTranslatef(0, 3.75f, 1.22f); glRotatef(90, 1, 0, 0); torus(.73f, .16f, 12, 28); glPopMatrix();
        for (int i = 0; i < 8; ++i) {
            glPushMatrix(); glTranslatef(0, 3.75f, 1.22f); glRotatef(i * 45.0f, 0, 0, 1);
            glTranslatef(0, .78f, 0); box(.16f, .42f, .18f); glPopMatrix();
        }
        if (coreLit) {
            glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            color(1.0f, .48f, .06f, .48f); glPushMatrix(); glTranslatef(0, 3.75f, 1.35f); sphere(1.0f, 18, 12); glPopMatrix();
            color(1.0f, .88f, .30f, 1.0f); glPushMatrix(); glTranslatef(0, 3.75f, 1.48f); sphere(.43f, 18, 12); glPopMatrix();
            glDisable(GL_BLEND); glEnable(GL_LIGHTING);
        }
        else {
            color(.20f, .48f, .55f);
            glPushMatrix(); glTranslatef(0, 3.75f, 1.42f); sphere(.34f, 16, 10); glPopMatrix();
        }
        // Small helmet-like head with a single dark visor and crown plates.
        color(.25f, .24f, .21f);
        glPushMatrix(); glTranslatef(0, 5.72f, .08f); box(1.45f, 1.25f, 1.35f); glPopMatrix();
        color(.52f, .45f, .33f);
        glPushMatrix(); glTranslatef(0, 6.32f, .15f); box(1.78f, .24f, 1.45f); glPopMatrix();
        color(.08f, .10f, .11f);
        glPushMatrix(); glTranslatef(0, 5.78f, .78f); box(.92f, .24f, .10f); glPopMatrix();
        color(.95f, .42f, .08f);
        glPushMatrix(); glTranslatef(-.25f, 5.78f, .86f); sphere(.10f, 10, 8); glPopMatrix();
        glPushMatrix(); glTranslatef(.25f, 5.78f, .86f); sphere(.10f, 10, 8); glPopMatrix();
        // Massive shoulders and articulated arms with stacked stone-metal segments.
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(side * 2.0f, 4.75f, 0.0f);
            glRotatef(side * (armWind + armSpin), 0, 0, 1);
            color(.48f, .40f, .29f); glPushMatrix(); glScalef(.95f, .72f, .85f); sphere(1.0f, 16, 12); glPopMatrix();
            color(.25f, .23f, .20f); glTranslatef(side * .25f, -.78f, 0); box(.90f, 1.15f, .92f);
            color(.45f, .38f, .28f); glTranslatef(0, -.72f, .04f); glScalef(.78f, .78f, .82f); sphere(1.0f, 14, 10);
            color(.22f, .20f, .18f); glTranslatef(0, -.75f, 0); box(.80f, 1.10f, .82f);
            color(.52f, .43f, .31f); glTranslatef(0, -.72f, .08f); glScalef(1.0f, .75f, 1.0f); sphere(.62f, 14, 10);
            glPopMatrix();
        }
        // Heavy segmented legs and broad feet.
        for (int side = -1; side <= 1; side += 2) {
            color(.25f, .23f, .20f);
            glPushMatrix(); glTranslatef(side * .92f, 1.55f, 0); box(.92f, 1.55f, 1.0f); glPopMatrix();
            color(.48f, .40f, .29f);
            glPushMatrix(); glTranslatef(side * .92f, .82f, .08f); box(1.12f, .35f, 1.48f); glPopMatrix();
            color(.19f, .18f, .16f);
            glPushMatrix(); glTranslatef(side * .92f, .12f, .32f); box(1.28f, .25f, 1.78f); glPopMatrix();
            color(.57f, .48f, .35f);
            glPushMatrix(); glTranslatef(side * .92f, 2.22f, .04f); box(1.12f, .36f, 1.16f); glPopMatrix();
        }
        // Red exclamation warning for missile volley and combo; slam uses a ground marker.
        if ((ruinAttackType == 1 || ruinAttackType == 2) && ruinAttackPhase < .8f) {
            glDisable(GL_LIGHTING); glPushMatrix(); glTranslatef(0, 7.65f, 0);
            color(1.0f, .035f, .02f); box(.22f, .92f, .22f);
            glTranslatef(0, -.62f, 0); sphere(.16f, 12, 8);
            glPopMatrix(); glEnable(GL_LIGHTING);
        }
        glPopMatrix();
        return;
    }
    float s = activeBoss == 0 ? 1.25f : activeBoss == 1 ? 1.1f : 1.5f;glScalef(s, s, s);
    if (activeBoss == 0) { color(.22f, .45f, .56f);glPushMatrix();glTranslatef(0, 2.6f, 0);box(2.0f, 2.5f, 1.4f);glPopMatrix();color(.65f, .72f, .75f);glPushMatrix();glTranslatef(0, 4.3f, 0);sphere(.65f);glPopMatrix();color(.15f, .22f, .3f);for (int i = -1;i <= 1;i += 2) { glPushMatrix();glTranslatef(i * 1.2f, 3.4f, 0);box(.7f, 1.2f, .8f);glPopMatrix(); }color(.8f, .65f, .3f);glPushMatrix();glTranslatef(.9f, 2.6f, .6f);box(.15f, 2.5f, .15f);glPopMatrix(); }
    else if (activeBoss == 1) { color(.3f, .12f, .18f);glPushMatrix();glTranslatef(0, 2.5f, 0);box(1.8f, 2.6f, 1.3f);glPopMatrix();color(.55f, .3f, .22f);glPushMatrix();glTranslatef(0, 4.1f, 0);sphere(.62f);glPopMatrix();color(.15f, .65f, .24f);glPushMatrix();glTranslatef(0, 3.0f, .72f);sphere(.35f);glPopMatrix();color(.25f, .12f, .12f);for (int i = -1;i <= 1;i += 2) { glPushMatrix();glTranslatef(i * 1.25f, 3.4f, 0);box(.55f, 1.6f, .7f);glPopMatrix(); } }
    else { color(.35f, .08f, .1f);glPushMatrix();glTranslatef(0, 2.8f, 0);box(2.2f, 2.5f, 1.3f);glPopMatrix();color(.7f, .3f, .2f);glPushMatrix();glTranslatef(0, 4.5f, 0);sphere(.58f);glPopMatrix();color(.7f, .65f, .55f);for (int i = -1;i <= 1;i += 2) { glPushMatrix();glTranslatef(i * 1.4f, 3.7f, .2f);box(.2f, 3.0f, .18f);glPopMatrix(); }color(.55f, .1f, .08f);glPushMatrix();glTranslatef(0, 4.9f, -.3f);box(.2f, 1.8f, .2f);glPopMatrix(); }
    glPopMatrix();
}

void drawArrowProjectile(const Projectile& p) {
    glm::vec3 direction = p.vel;
    if (glm::length(direction) < 0.001f) return;
    direction = glm::normalize(direction);

    // Build a stable local coordinate frame with the arrow pointing along +Z.
    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 right = glm::cross(worldUp, direction);
    if (glm::length(right) < 0.001f)
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    else
        right = glm::normalize(right);
    glm::vec3 up = glm::normalize(glm::cross(direction, right));

    glm::mat4 model(1.0f);
    model[0] = glm::vec4(right, 0.0f);
    model[1] = glm::vec4(up, 0.0f);
    model[2] = glm::vec4(direction, 0.0f);
    model[3] = glm::vec4(p.pos, 1.0f);

    glPushMatrix();
    glMultMatrixf(&model[0][0]);

    // Bright shaft and fletching make the projectile readable at a distance.
    if (p.enemy) color(1.0f, 0.18f, 0.08f);
    else color(1.0f, 0.78f, 0.18f);

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.43f);
    box(0.075f, 0.075f, 0.88f);
    glPopMatrix();

    // Arrowhead, pointing forward along local +Z.
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0, 1);
    glVertex3f(0.0f, 0.0f, 1.22f);
    glVertex3f(-0.19f, 0.0f, 0.86f);
    glVertex3f(0.19f, 0.0f, 0.86f);

    glVertex3f(0.0f, 0.16f, 1.22f);
    glVertex3f(0.0f, -0.16f, 1.22f);
    glVertex3f(0.0f, 0.0f, 0.86f);
    glEnd();

    // Two small tail feathers.
    color(p.enemy ? 1.0f : 0.18f, p.enemy ? 0.35f : 0.82f, p.enemy ? 0.08f : 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(-0.15f, 0.10f, -0.08f);
    glVertex3f(0.0f, 0.0f, 0.32f);
    glVertex3f(0.0f, 0.0f, 0.12f);
    glVertex3f(0.15f, 0.10f, -0.08f);
    glVertex3f(0.0f, 0.0f, 0.32f);
    glEnd();

    glPopMatrix();
}

// Central hub: circular brick plaza with four distinct statue gateways.
void drawCircularBrickPlaza() {
    glPushMatrix();
    // A single dark grout foundation sits below every tile, preventing z-fighting.
    color(.19f, .19f, .18f);
    glPushMatrix(); glTranslatef(0.0f, -.055f, 0.0f); glScalef(91.0f, .24f, 91.0f); box(1, 1, 1); glPopMatrix();
    // Continuous stone underlay; all decorative tiles are raised above it.
    color(.34f, .32f, .29f); disk(44.65f, .071f);

    // Broad, uncluttered central arena: deliberately left open for the future final boss.
    color(.49f, .44f, .37f); disk(10.8f, .112f);
    color(.66f, .57f, .43f); glPushMatrix(); glTranslatef(0, .13f, 0); torus(.12f, 10.55f, 10, 128); glPopMatrix();
    color(.37f, .36f, .33f); glPushMatrix(); glTranslatef(0, .125f, 0); torus(.055f, 9.95f, 8, 128); glPopMatrix();

    // Concentric courses of separate wedge bricks. Their top faces are above the
    // underlay, with visible grout gaps, so the renderer never draws coplanar faces.
    const int segments = 96;
    const float radii[] = { 11.15f, 17.0f, 23.0f, 29.0f, 35.0f, 41.0f, 44.35f };
    for (int ring = 0; ring < 6; ++ring) {
        for (int i = 0; i < segments; ++i) {
            const float stagger = (ring % 2) ? .5f : 0.0f;
            float a0 = 2.0f * PI * (i + stagger) / segments + .0015f;
            float a1 = 2.0f * PI * (i + 1 + stagger) / segments - .0015f;
            float inner = radii[ring] + .075f;
            float outer = radii[ring + 1] - .075f;
            float shade = ((i + ring * 5) % 7 == 0) ? .035f : (((i + ring * 2) % 5 == 0) ? -.025f : 0.0f);
            color(.48f + shade, .43f + shade, .36f + shade);
            glBegin(GL_QUADS); glNormal3f(0, 1, 0);
            glVertex3f(cosf(a0) * inner, .145f, sinf(a0) * inner);
            glVertex3f(cosf(a0) * outer, .145f, sinf(a0) * outer);
            glVertex3f(cosf(a1) * outer, .145f, sinf(a1) * outer);
            glVertex3f(cosf(a1) * inner, .145f, sinf(a1) * inner);
            glEnd();
        }
    }
    // Thick, clean outer curb.
    color(.43f, .42f, .38f); glPushMatrix(); glTranslatef(0, .12f, 0); torus(.42f, 44.35f, 12, 144); glPopMatrix();
    glPopMatrix();
}

void drawStatueGateway(int kind, float x, float z, float facing) {
    glPushMatrix(); glTranslatef(x, 0.0f, z); glRotatef(facing, 0, 1, 0); glScalef(2.35f, 2.35f, 2.35f);
    // Shared monumental stone gateway and pedestal. The statue itself is unique per direction.
    color(.25f, .27f, .28f); glPushMatrix(); glTranslatef(0, .28f, 0); box(6.0f, .58f, 2.35f); glPopMatrix();
    color(.52f, .48f, .41f); glPushMatrix(); glTranslatef(0, .66f, 0); box(5.0f, .22f, 1.85f); glPopMatrix();
    color(.32f, .34f, .35f);
    glPushMatrix(); glTranslatef(-2.35f, 3.0f, 0); box(.62f, 5.0f, .72f); glPopMatrix();
    glPushMatrix(); glTranslatef(2.35f, 3.0f, 0); box(.62f, 5.0f, .72f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 5.55f, 0); box(5.25f, .72f, .9f); glPopMatrix();
    color(.68f, .57f, .39f); glPushMatrix(); glTranslatef(0, 5.95f, 0); box(4.55f, .12f, 1.02f); glPopMatrix();

    // Portal halo behind each guardian; colour-coded but inactive for now.
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (kind == 0) color(.25f, .72f, .82f, .22f); else if (kind == 1) color(.78f, .70f, .46f, .22f);
    else if (kind == 2) color(.48f, .78f, .43f, .22f); else color(.62f, .38f, .86f, .24f);
    glPushMatrix(); glTranslatef(0, 3.0f, -.38f); glRotatef(90, 1, 0, 0); torus(.13f, 1.65f, 10, 48); glPopMatrix();
    glDisable(GL_BLEND); glEnable(GL_LIGHTING);

    glPushMatrix(); glTranslatef(0, .80f, .20f);
    if (kind == 0) { // NORTH: Statue of Liberty-inspired divine guardian, crown and raised torch.
        color(.28f, .58f, .52f);
        glPushMatrix(); glTranslatef(0, 1.65f, 0); cone(.92f, 2.35f, 10); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 3.05f, 0); sphere(.43f, 20, 16); glPopMatrix();
        // Seven crown rays around the head.
        color(.34f, .66f, .59f); glPushMatrix(); glTranslatef(0, 3.30f, 0); torus(.07f, .48f, 8, 40); glPopMatrix();
        for (int i = 0;i < 7;i++) { float a = 2 * PI * i / 7.0f; glPushMatrix(); glTranslatef(cosf(a) * .48f, 3.42f, sinf(a) * .48f); glRotatef(cosf(a) * 18, 0, 0, 1); cone(.12f, .78f, 7); glPopMatrix(); }
        // Left arm holds a tablet; right arm raises the eternal torch high.
        color(.28f, .58f, .52f); glPushMatrix(); glTranslatef(-.88f, 2.15f, .02f); glRotatef(-18, 0, 0, 1); box(.34f, 1.55f, .38f); glPopMatrix();
        color(.48f, .43f, .34f); glPushMatrix(); glTranslatef(-1.05f, 1.25f, .28f); box(.62f, .92f, .18f); glPopMatrix();
        glPushMatrix(); glTranslatef(.88f, 2.45f, 0); glRotatef(-24, 0, 0, 1); box(.34f, 1.75f, .38f); glPopMatrix();
        glPushMatrix(); glTranslatef(1.48f, 3.55f, 0); box(.18f, 1.35f, .18f); glPopMatrix();
        color(.76f, .62f, .35f); glPushMatrix(); glTranslatef(1.48f, 4.28f, 0); torus(.10f, .34f, 8, 32); glPopMatrix();
        glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        color(1, .70f, .20f, .38f); glPushMatrix(); glTranslatef(1.48f, 4.72f, 0); sphere(.34f, 18, 12); glPopMatrix();
        glDisable(GL_BLEND); glEnable(GL_LIGHTING);
    }
    else if (kind == 1) { // EAST: imposing full-plate knight with sword and shield.
        color(.48f, .50f, .52f); glPushMatrix(); glTranslatef(0, 1.72f, 0); box(1.30f, 1.85f, .82f); glPopMatrix();
        color(.36f, .39f, .42f); glPushMatrix(); glTranslatef(0, 2.98f, 0); sphere(.48f, 20, 16); glPopMatrix();
        // closed visor and helmet crest
        color(.18f, .20f, .22f); glPushMatrix(); glTranslatef(0, 2.98f, .43f); box(.48f, .20f, .08f); glPopMatrix();
        color(.68f, .55f, .34f); glPushMatrix(); glTranslatef(0, 3.45f, -.02f); cone(.16f, .82f, 8); glPopMatrix();
        color(.52f, .54f, .56f); glPushMatrix(); glTranslatef(-.88f, 1.95f, 0); glRotatef(-12, 0, 0, 1); box(.42f, 1.55f, .48f); glPopMatrix();
        glPushMatrix(); glTranslatef(.88f, 1.95f, 0); glRotatef(12, 0, 0, 1); box(.42f, 1.55f, .48f); glPopMatrix();
        glPushMatrix(); glTranslatef(-.42f, .62f, 0); box(.48f, 1.15f, .55f); glPopMatrix();
        glPushMatrix(); glTranslatef(.42f, .62f, 0); box(.48f, 1.15f, .55f); glPopMatrix();
        // sword held upright in the right hand
        color(.72f, .75f, .78f); glPushMatrix(); glTranslatef(1.22f, 2.45f, .10f); glRotatef(-8, 0, 0, 1); box(.12f, 2.25f, .16f); glPopMatrix();
        color(.72f, .57f, .32f); glPushMatrix(); glTranslatef(1.22f, 1.48f, .10f); box(.72f, .13f, .22f); glPopMatrix();
        // broad shield on the left
        color(.55f, .22f, .18f); glPushMatrix(); glTranslatef(-1.20f, 1.72f, .28f); box(.78f, 1.48f, .20f); glPopMatrix();
        color(.78f, .64f, .37f); glPushMatrix(); glTranslatef(-1.20f, 1.72f, .40f); box(.10f, 1.22f, .05f); glPopMatrix();
    }
    else if (kind == 2) { // SOUTH: rearing warhorse, sculpted body, neck, head and four legs.
        color(.43f, .29f, .20f);
        // torso and raised chest
        glPushMatrix(); glTranslatef(0, 1.78f, -.05f); glScalef(.78f, 1.0f, 1.35f); sphere(1.0f, 24, 18); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 2.55f, .78f); glRotatef(-25, 1, 0, 0); glScalef(.48f, .88f, .48f); sphere(1.0f, 20, 16); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 3.12f, 1.20f); glScalef(.42f, .48f, .52f); sphere(1.0f, 20, 16); glPopMatrix();
        // muzzle and ears
        color(.30f, .20f, .15f); glPushMatrix(); glTranslatef(0, 2.98f, 1.62f); glScalef(.30f, .22f, .32f); sphere(1); glPopMatrix();
        color(.40f, .27f, .19f); for (int side : {-1, 1}) { glPushMatrix(); glTranslatef(side * .25f, 3.48f, 1.18f); glRotatef(side * 12, 0, 0, 1); cone(.12f, .52f, 7); glPopMatrix(); }
        // flowing mane and tail
        color(.16f, .13f, .12f); glPushMatrix(); glTranslatef(0, 2.95f, .72f); glRotatef(20, 1, 0, 0); box(.24f, 1.0f, .32f); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 2.35f, -1.25f); glRotatef(28, 1, 0, 0); cone(.22f, 1.35f, 8); glPopMatrix();
        // hind legs planted, forelegs lifted in a dramatic rearing pose
        color(.36f, .24f, .17f);
        for (int side : {-1, 1}) {
            glPushMatrix(); glTranslatef(side * .43f, .78f, -.82f); glRotatef(side * 5, 0, 0, 1); box(.30f, 1.55f, .34f); glPopMatrix();
            glPushMatrix(); glTranslatef(side * .43f, 1.05f, .78f); glRotatef(side * 22, 0, 0, 1); box(.30f, 1.38f, .34f); glPopMatrix();
        }
        color(.20f, .16f, .13f); for (int side : {-1, 1}) { glPushMatrix(); glTranslatef(side * .43f, .18f, -.82f); box(.38f, .28f, .46f); glPopMatrix(); }
        color(.62f, .48f, .29f); glPushMatrix(); glTranslatef(0, 1.95f, -.05f); box(1.18f, .20f, 1.65f); glPopMatrix();
    }
    else { // WEST: witch queen with pointed hat, sweeping robe and arcane staff.
        color(.22f, .19f, .31f); glPushMatrix(); glTranslatef(0, 1.55f, 0); cone(1.02f, 2.35f, 12); glPopMatrix();
        color(.58f, .48f, .40f); glPushMatrix(); glTranslatef(0, 2.98f, .04f); sphere(.40f, 20, 16); glPopMatrix();
        color(.17f, .14f, .24f); glPushMatrix(); glTranslatef(0, 3.36f, .02f); torus(.075f, .58f, 8, 40); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 3.38f, .02f); glRotatef(-8, 0, 0, 1); cone(.62f, 1.28f, 10); glPopMatrix();
        // sleeves and hands
        color(.25f, .21f, .35f); glPushMatrix(); glTranslatef(-.88f, 2.0f, 0); glRotatef(-24, 0, 0, 1); box(.34f, 1.65f, .42f); glPopMatrix();
        glPushMatrix(); glTranslatef(.88f, 2.0f, 0); glRotatef(24, 0, 0, 1); box(.34f, 1.65f, .42f); glPopMatrix();
        // crooked staff and luminous violet crystal
        color(.43f, .29f, .20f); glPushMatrix(); glTranslatef(1.25f, 2.18f, .08f); glRotatef(-5, 0, 0, 1); box(.13f, 3.55f, .15f); glPopMatrix();
        color(.55f, .30f, .85f); glPushMatrix(); glTranslatef(1.25f, 4.12f, .08f); octa(.48f); glPopMatrix();
        glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        color(.55f, .25f, .95f, .30f); glPushMatrix(); glTranslatef(1.25f, 4.12f, .08f); sphere(.60f, 18, 12); glPopMatrix();
        glDisable(GL_BLEND); glEnable(GL_LIGHTING);
    }
    glPopMatrix();
    // Corner capstones finish the shared gateway silhouette.
    color(.62f, .55f, .43f);
    for (int side : {-1, 1}) { glPushMatrix(); glTranslatef(side * 2.35f, 5.65f, 0); box(.92f, .35f, 1.0f); glPopMatrix(); }
    glPopMatrix();
}

void drawCentralStatuePlaza() {
    drawCircularBrickPlaza();
    // Gateways sit at the four compass points and face the plaza centre.
    drawStatueGateway(0, 0.0f, -31.5f, 0.0f);   // North: Liberty guardian
    drawStatueGateway(1, 31.5f, 0.0f, -90.0f);  // East: knight
    drawStatueGateway(2, 0.0f, 31.5f, 180.0f);  // South: rearing horse
    drawStatueGateway(3, -31.5f, 0.0f, 90.0f);  // West: witch queen
}

// ------------------------- COLOSSEUM ENVIRONMENT -------------------------
// The outer world is now a monumental Roman-inspired stadium surrounding the
// central statue plaza. Annular stone tiers are separated vertically to avoid
// coplanar surfaces and preserve a broad, open arena floor.
void drawAnnularTier(float innerR, float outerR, float y, float thickness) {
    // A fully closed annular stone mesh. `y` is the walkable top surface;
    // thickness extends downward so collision heights remain consistent.
    const float bottom = y - thickness;
    const int segments = 192;

    // Top and bottom faces.
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const float a = 2.0f * PI * i / segments;
        const float c = cosf(a), sn = sinf(a);
        glNormal3f(0, 1, 0);
        glVertex3f(c * innerR, y, sn * innerR);
        glVertex3f(c * outerR, y, sn * outerR);
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const float a = 2.0f * PI * i / segments;
        const float c = cosf(a), sn = sinf(a);
        glNormal3f(0, -1, 0);
        glVertex3f(c * outerR, bottom, sn * outerR);
        glVertex3f(c * innerR, bottom, sn * innerR);
    }
    glEnd();

    // Outer and inner cylindrical walls.
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const float a = 2.0f * PI * i / segments;
        const float c = cosf(a), sn = sinf(a);
        glNormal3f(c, 0, sn);
        glVertex3f(c * outerR, bottom, sn * outerR);
        glVertex3f(c * outerR, y, sn * outerR);
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        const float a = 2.0f * PI * i / segments;
        const float c = cosf(a), sn = sinf(a);
        glNormal3f(-c, 0, -sn);
        glVertex3f(c * innerR, y, sn * innerR);
        glVertex3f(c * innerR, bottom, sn * innerR);
    }
    glEnd();

    // Close the mesh at every segment boundary; these faces are hidden in
    // normal viewing but make the ring a genuinely solid closed volume.
    glBegin(GL_QUADS);
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * PI * i / segments;
        const float a1 = 2.0f * PI * (i + 1) / segments;
        const glm::vec3 p0(cosf(a0) * innerR, 0, sinf(a0) * innerR);
        const glm::vec3 p1(cosf(a0) * outerR, 0, sinf(a0) * outerR);
        const glm::vec3 p2(cosf(a1) * outerR, 0, sinf(a1) * outerR);
        const glm::vec3 p3(cosf(a1) * innerR, 0, sinf(a1) * innerR);
        const glm::vec3 n = glm::normalize(glm::cross(p1 - p0, p3 - p0));
        glNormal3fv(&n.x);
        glVertex3f(p0.x, bottom, p0.z); glVertex3f(p1.x, bottom, p1.z);
        glVertex3f(p1.x, y, p1.z);      glVertex3f(p0.x, y, p0.z);
        glNormal3f(-n.x, 0, -n.z);
        glVertex3f(p3.x, bottom, p3.z); glVertex3f(p2.x, bottom, p2.z);
        glVertex3f(p2.x, y, p2.z);      glVertex3f(p3.x, y, p3.z);
    }
    glEnd();
}

void drawColosseum() {
    // Continuous solid ground floor at y=0 (player vertical collision is resolved in update) and warm limestone foundation.
    color(.30f, .34f, .27f);
    glPushMatrix(); glTranslatef(0.0f, -0.30f, 0.0f); box(220.0f, 0.60f, 220.0f); glPopMatrix();
    color(.39f, .35f, .29f); drawAnnularTier(88.0f, 92.0f, .02f, .38f);

    // Tiered seating bowl: the lowest rows begin well beyond the statue plaza.
    color(.48f, .43f, .35f);
    drawAnnularTier(49.0f, 57.0f, .22f, .72f);
    drawAnnularTier(57.0f, 65.0f, 1.05f, .82f);
    drawAnnularTier(65.0f, 73.0f, 1.98f, .90f);
    drawAnnularTier(73.0f, 80.5f, 3.00f, 1.00f);
    color(.59f, .52f, .42f);
    glPushMatrix(); glTranslatef(0, .42f, 0); torus(.42f, 49.0f, 10, 192); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.25f, 0); torus(.34f, 57.0f, 10, 192); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 2.18f, 0); torus(.34f, 65.0f, 10, 192); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 3.20f, 0); torus(.38f, 73.0f, 10, 192); glPopMatrix();

    // Continuous closed masonry core: the decorative blocks sit on this
    // solid annular wall, so the colosseum is not a hollow shell with gaps.
    color(.36f, .31f, .26f);
    drawAnnularTier(86.9f, 91.4f, 16.8f, 16.8f);

    // Tall, deliberately blocky perimeter wall. Each stone course is built
    // from individual chunky blocks over the continuous solid core.
    const int wallBlocks = 64;
    const float wallRadius = 89.8f;
    const float blockArc = 2.0f * PI * wallRadius / wallBlocks;
    for (int course = 0; course < 4; ++course) {
        const float blockH = 3.65f;
        const float y = 1.85f + course * 3.72f;
        for (int i = 0; i < wallBlocks; ++i) {
            const float a = 2.0f * PI * (i + 0.5f) / wallBlocks;
            const float x = cosf(a) * wallRadius;
            const float z = sinf(a) * wallRadius;
            glPushMatrix();
            glTranslatef(x, y, z);
            glRotatef(-a * 180.0f / PI + 90.0f, 0, 1, 0);
            color((course + i) % 3 == 0 ? .53f : .45f, .40f, .32f);
            box(blockArc * .94f, blockH, 4.4f);
            // Raised face stone creates a readable masonry block pattern.
            color(.62f, .52f, .41f);
            glPushMatrix(); glTranslatef(0, 0, 2.22f);
            box(blockArc * .76f, blockH * .72f, .10f);
            glPopMatrix();
            glPopMatrix();
        }
    }
    // Heavy square corner-like buttresses reinforce the tall wall.
    for (int i = 0; i < 16; ++i) {
        const float a = 2.0f * PI * i / 16.0f;
        glPushMatrix();
        glTranslatef(cosf(a) * 86.9f, 7.8f, sinf(a) * 86.9f);
        glRotatef(-a * 180.0f / PI + 90.0f, 0, 1, 0);
        color(.39f, .34f, .28f); box(3.2f, 16.0f, 5.2f);
        color(.64f, .54f, .42f);
        glPushMatrix(); glTranslatef(0, 8.15f, 0); box(3.8f, .65f, 5.8f); glPopMatrix();
        glPopMatrix();
    }
    // Continuous upper coping makes the wall read as one enclosed stadium.
    color(.66f, .56f, .44f); drawAnnularTier(87.2f, 92.2f, 15.9f, .9f);

    // Four wide block-built stairways. Every tread has a matching support
    // height in colosseumStairHeight(), so the player can climb each step.
    for (int side = 0; side < 4; ++side) {
        const float a = side * PI * 0.5f;
        glPushMatrix();
        glRotatef(-a * 180.0f / PI, 0, 1, 0);
        for (int step = 0; step < 15; ++step) {
            const float r = 48.0f + step * 2.2f;
            const float top = 0.22f + step * 0.22f;
            glPushMatrix(); glTranslatef(r, top * 0.5f, 0);
            color(step % 2 ? .55f : .62f, .49f, .39f);
            box(2.24f, top, 8.4f);
            color(.72f, .62f, .49f);
            glPushMatrix(); glTranslatef(0, top * 0.5f + .035f, 0);
            box(2.18f, .07f, 8.35f); glPopMatrix();
            glPopMatrix();
        }
        glPopMatrix();
    }

    // Decorative inner stair aisles and four large entrance portals aligned
    // with the statue gateways. These are visual openings in the seating bowl.
    for (int side = 0; side < 4; ++side) {
        float a = side * PI * .5f;
        glPushMatrix(); glTranslatef(cosf(a) * 77.0f, 0, sinf(a) * 77.0f); glRotatef(-a * 180.0f / PI + 90.0f, 0, 1, 0);
        color(.31f, .28f, .24f); glPushMatrix(); glTranslatef(-3.1f, 2.4f, 0); box(.75f, 4.8f, 2.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(3.1f, 2.4f, 0); box(.75f, 4.8f, 2.0f); glPopMatrix();
        color(.68f, .56f, .39f); glPushMatrix(); glTranslatef(0, 5.0f, 0); box(7.0f, .8f, 2.2f); glPopMatrix();
        glPopMatrix();
    }

    // Banners and warm braziers add scale and a ceremonial stadium atmosphere.
    for (int i = 0;i < 16;i++) {
        float a = 2.0f * PI * i / 16.0f, x = cosf(a) * 83.0f, z = sinf(a) * 83.0f;
        glPushMatrix(); glTranslatef(x, 0, z); glRotatef(-a * 180.0f / PI + 90.0f, 0, 1, 0);
        color(.28f, .22f, .17f); glPushMatrix(); glTranslatef(0, 6.5f, 0); box(.16f, 5.0f, .16f); glPopMatrix();
        color((i % 2) ? .48f : .58f, .12f, .10f); glPushMatrix(); glTranslatef(0, 5.2f, .10f); box(1.35f, 2.5f, .10f); glPopMatrix();
        color(.68f, .53f, .32f); glPushMatrix(); glTranslatef(0, 9.2f, 0); sphere(.32f, 12, 8); glPopMatrix();
        glPopMatrix();
    }
}

void drawWitchGarden() {
    color(.13f, .22f, .15f); glPushMatrix(); glTranslatef(0, -.28f, 0); box(112, .55f, 112); glPopMatrix();
    // Curving stone paths and a mossy ritual circle.
    color(.35f, .32f, .27f); glPushMatrix(); glTranslatef(0, .015f, 2); box(7, .06f, 92); glPopMatrix();
    glPushMatrix(); glTranslatef(0, .02f, -22); disk(8); glPopMatrix();
    color(.46f, .38f, .29f); glPushMatrix(); glTranslatef(0, .08f, -22); torus(.20f, 7.0f, 8, 64); glPopMatrix();
    // Witch hut: crooked timber cottage, stone chimney and purple roof.
    color(.27f, .17f, .12f); glPushMatrix(); glTranslatef(0, 2.0f, -34); box(13, 4, 10); glPopMatrix();
    color(.20f, .12f, .10f); glPushMatrix(); glTranslatef(0, 5.0f, -34); glRotatef(45, 1, 0, 0); box(15, 1.0f, 12); glPopMatrix();
    color(.22f, .14f, .27f); glPushMatrix(); glTranslatef(0, 5.0f, -34); glRotatef(90, 0, 1, 0); cone(8.0f, 5.2f, 4); glPopMatrix();
    color(.10f, .07f, .08f); glPushMatrix(); glTranslatef(0, 1.25f, -28.85f); box(2.1f, 2.5f, .16f); glPopMatrix();
    color(.38f, .40f, .43f); glPushMatrix(); glTranslatef(4.8f, 5.2f, -36); box(1.3f, 4.8f, 1.3f); glPopMatrix();
    color(.52f, .25f, .70f); glPushMatrix(); glTranslatef(4.8f, 7.8f, -36); sphere(.75f); glPopMatrix();
    // Glowing potion windows.
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    color(.55f, .22f, .9f, .35f); glPushMatrix(); glTranslatef(-4.1f, 2.7f, -28.8f); sphere(.85f); glPopMatrix();
    glDisable(GL_BLEND); glEnable(GL_LIGHTING);

    // Witch Queen figure stands directly in front of her hut, facing the garden entrance.
    // A stylized hooded NPC built from the project's existing OpenGL primitives.
    glPushMatrix(); glTranslatef(0.0f, 0.0f, -24.0f);
    // Long dark-purple robe and shoulders.
    color(.20f, .10f, .30f); glPushMatrix(); glTranslatef(0, 1.35f, 0); glScalef(1.0f, 1.45f, .72f); sphere(1.0f, 18, 12); glPopMatrix();
    color(.34f, .18f, .48f); glPushMatrix(); glTranslatef(0, 2.05f, 0); glScalef(1.05f, .55f, .72f); sphere(1.0f, 18, 12); glPopMatrix();
    // Hood and shadowed face.
    color(.12f, .07f, .19f); glPushMatrix(); glTranslatef(0, 2.75f, 0); sphere(.72f, 18, 12); glPopMatrix();
    color(.48f, .31f, .25f); glPushMatrix(); glTranslatef(0, 2.70f, .34f); glScalef(.42f, .52f, .24f); sphere(1.0f, 16, 10); glPopMatrix();
    // Glowing eyes.
    glDisable(GL_LIGHTING); glColor3f(.72f, .95f, 1.0f); glPointSize(5.0f); glBegin(GL_POINTS); glVertex3f(-.16f, 2.78f, .565f); glVertex3f(.16f, 2.78f, .565f); glEnd(); glEnable(GL_LIGHTING);
    // Wide pointed witch hat.
    color(.13f, .08f, .22f); glPushMatrix(); glTranslatef(0, 3.25f, 0); glRotatef(180, 1, 0, 0); cone(.95f, 1.15f, 20); glPopMatrix();
    color(.38f, .20f, .55f); glPushMatrix(); glTranslatef(0, 3.18f, 0); glScalef(1.0f, .10f, .85f); sphere(1.0f, 18, 8); glPopMatrix();
    // Staff held at her right side, topped with a glowing crystal.
    color(.28f, .16f, .10f); glPushMatrix(); glTranslatef(.92f, 1.45f, .08f); glRotatef(-7, 0, 0, 1); cylinder(.075f, 2.65f, 10); glPopMatrix();
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glColor4f(.62f, .28f, 1.0f, .72f);
    glPushMatrix(); glTranslatef(.83f, 2.92f, .08f); octa(.32f); glPopMatrix(); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
    glPopMatrix();

    // Ancient trees and twisted branches frame the garden.
    const glm::vec3 trees[] = { { -43,0,-36 },{ 42,0,-35 },{ -43,0,35 },{ 43,0,38 },{ -34,0,5 },{ 36,0,9 },{ -12,0,44 },{ 15,0,45 } };
    for (int i = 0;i < 8;i++) { auto t = trees[i]; color(.22f, .13f, .09f); glPushMatrix(); glTranslatef(t.x, 3, t.z); box(1.1f, 6, 1.1f); glPopMatrix(); color(.10f, .25f, .16f); glPushMatrix(); glTranslatef(t.x, 6.5f, t.z); sphere(3.6f, 14, 10); glPopMatrix(); }
    // A tidy, readable grid of nineteen labeled botanical beds.
    for (int type = 0;type < 19;type++) {
        int col = type % 5, row = type / 5; float cx = -38.0f + col * 19.0f, cz = -4.0f + row * 13.0f;
        color(.30f, .19f, .12f); glPushMatrix(); glTranslatef(cx, .12f, cz); box(9.2f, .24f, 8.2f); glPopMatrix();
        color(.16f, .25f, .12f); glPushMatrix(); glTranslatef(cx, .26f, cz); box(8.5f, .12f, 7.5f); glPopMatrix();
        glDisable(GL_LIGHTING); glColor3f(1, 1, .88f); glRasterPos3f(cx - 3.9f, 1.0f, cz - 3.1f); for (const char* c = witchIngredientNames[type];*c;c++)glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c); glEnable(GL_LIGHTING);
    }
    for (const auto& plant : witchPlants) if (!plant.taken) {
        glPushMatrix(); glTranslatef(plant.pos.x, .34f, plant.pos.z);
        color(.13f, .34f, .13f); glPushMatrix(); glTranslatef(0, .42f, 0); box(.12f, .84f, .12f); glPopMatrix();
        color(witchIngredientColors[plant.type][0], witchIngredientColors[plant.type][1], witchIngredientColors[plant.type][2]);
        glPushMatrix(); glTranslatef(0, .94f, 0); sphere(.34f, 12, 8); glPopMatrix();
        color(.22f, .48f, .18f); glPushMatrix(); glTranslatef(.25f, .48f, 0); glRotatef(35, 0, 0, 1); box(.42f, .10f, .10f); glPopMatrix(); glPopMatrix();
    }
    // Witch's trash barrel: discards the whole basket, even correct ingredients.
    color(.25f, .20f, .16f); glPushMatrix(); glTranslatef(witchTrashPos.x, .8f, witchTrashPos.z); cylinder(.72f, 1.6f, 12); glPopMatrix();
    color(.12f, .10f, .09f); glPushMatrix(); glTranslatef(witchTrashPos.x, 1.65f, witchTrashPos.z); cylinder(.78f, .16f, 12); glPopMatrix();
    glDisable(GL_LIGHTING); glColor3f(1, .85f, .65f); glRasterPos3f(witchTrashPos.x - 1.2f, 2.0f, witchTrashPos.z); const char* trashLabel = "TRASH";for (const char* c = trashLabel;*c;c++)glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);glEnable(GL_LIGHTING);
}

void drawAttackIndicator();
void drawStrawDummy(const StrawDummy& dummy) {
    glPushMatrix();
    glTranslatef(dummy.pos.x, dummy.pos.y, dummy.pos.z);
    // Straw bundle body and simple wooden support frame.
    color(.48f, .30f, .12f); glPushMatrix(); glTranslatef(0, 1.0f, 0); box(.16f, 2.0f, .16f); glPopMatrix();
    color(.68f, .48f, .22f); glPushMatrix(); glTranslatef(0, 1.55f, 0); box(1.15f, .18f, .18f); glPopMatrix();
    color(.78f, .61f, .34f); glPushMatrix(); glTranslatef(0, 1.65f, 0); glScalef(.62f, .82f, .38f); sphere(1.0f, 14, 10); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 2.65f, 0); glScalef(.42f, .42f, .38f); sphere(1.0f, 14, 10); glPopMatrix();
    // Bright chest marker: red means shoot; blue means avoid.
    if (dummy.redTarget) color(dummy.hit ? .20f : .95f, dummy.hit ? .78f : .08f, dummy.hit ? .25f : .06f);
    else color(.08f, .30f, dummy.hit ? .50f : .98f);
    glPushMatrix(); glTranslatef(0, 1.72f, .37f); box(.72f, .62f, .10f); glPopMatrix();
    color(.38f, .23f, .10f); glPushMatrix(); glTranslatef(-.52f, .82f, 0); glRotatef(18, 0, 0, 1); box(.18f, .95f, .18f); glPopMatrix();
    glPushMatrix(); glTranslatef(.52f, .82f, 0); glRotatef(-18, 0, 0, 1); box(.18f, .95f, .18f); glPopMatrix();
    glPopMatrix();
}

void drawQuest3Arena() {
    // Old-town practice lane: cobblestones, timber-and-plaster buildings,
    // warm lanterns, market awnings and a clear firing lane toward the dummies.
    // Continuous solid stone foundation. Its top face is exactly y=0 and
    // extends past the playable bounds, so cobblestone seams are decorative
    // only and can never become holes in the floor.
    color(.39f, .35f, .29f);
    glPushMatrix(); glTranslatef(60.0f, -.36f, 70.0f); box(48.0f, .72f, 58.0f); glPopMatrix();

    // Individual cobblestones add a readable old-town street surface.
    for (int row = 0; row < 18; ++row) {
        for (int col = 0; col < 13; ++col) {
            const float x = 42.2f + col * 2.95f + ((row % 2) ? 1.45f : 0.0f);
            const float z = 46.8f + row * 2.95f;
            if (x > 79.0f) continue;
            const float shade = ((row + col) % 3 == 0) ? .43f : .50f;
            color(shade, shade * .91f, shade * .78f);
            glPushMatrix(); glTranslatef(x, .015f, z); box(2.72f, .07f, 2.68f); glPopMatrix();
        }
    }

    // Left old-town building row. Keep the walls outside the shooting corridor.
    color(.68f, .52f, .36f);
    glPushMatrix(); glTranslatef(36.2f, 5.0f, 62.0f); box(5.0f, 10.0f, 25.0f); glPopMatrix();
    color(.43f, .25f, .16f);
    glPushMatrix(); glTranslatef(36.2f, 10.2f, 62.0f); glRotatef(-8, 0, 0, 1); box(5.8f, .65f, 27.0f); glPopMatrix();
    // Right old-town building row.
    color(.72f, .60f, .43f);
    glPushMatrix(); glTranslatef(83.8f, 5.0f, 62.0f); box(5.0f, 10.0f, 25.0f); glPopMatrix();
    color(.38f, .23f, .15f);
    glPushMatrix(); glTranslatef(83.8f, 10.2f, 62.0f); glRotatef(8, 0, 0, 1); box(5.8f, .65f, 27.0f); glPopMatrix();

    // Timber framing and windows on both sides of the street.
    for (int side = -1; side <= 1; side += 2) {
        const float bx = side < 0 ? 33.55f : 86.45f;
        color(.30f, .18f, .12f);
        for (int zIndex = 0; zIndex < 5; ++zIndex) {
            const float z = 51.0f + zIndex * 5.2f;
            glPushMatrix(); glTranslatef(bx, 5.1f, z); box(.18f, 9.8f, .22f); glPopMatrix();
            color(.24f, .15f, .10f);
            glPushMatrix(); glTranslatef(bx + (side < 0 ? .12f : -.12f), 5.8f, z); box(.12f, .16f, 4.7f); glPopMatrix();
            // Deep blue window glass with a wooden frame.
            color(.18f, .28f, .34f);
            glPushMatrix(); glTranslatef(bx + (side < 0 ? .18f : -.18f), 6.1f, z + 1.5f); box(.10f, 2.1f, 1.45f); glPopMatrix();
            color(.30f, .18f, .11f);
            glPushMatrix(); glTranslatef(bx + (side < 0 ? .25f : -.25f), 6.1f, z + 1.5f); box(.13f, 2.3f, .12f); glPopMatrix();
        }
    }

    // Timber market awnings and stalls near the rear of the lane.
    for (int side = -1; side <= 1; side += 2) {
        const float x = side < 0 ? 41.2f : 78.8f;
        color(.32f, .20f, .13f);
        glPushMatrix(); glTranslatef(x, 2.0f, 51.0f); box(.20f, 4.0f, .20f); glPopMatrix();
        glPushMatrix(); glTranslatef(x, 2.0f, 57.0f); box(.20f, 4.0f, .20f); glPopMatrix();
        color(side < 0 ? .65f : .22f, side < 0 ? .20f : .38f, side < 0 ? .16f : .48f);
        glPushMatrix(); glTranslatef(x, 4.0f, 54.0f); glRotatef(side < 0 ? -7.0f : 7.0f, 0, 0, 1); box(5.0f, .22f, 7.0f); glPopMatrix();
        color(.38f, .24f, .14f);
        glPushMatrix(); glTranslatef(x, 1.1f, 54.0f); box(4.4f, 1.2f, 2.0f); glPopMatrix();
    }

    // Old-town lantern posts along the outer edges, glowing warm amber.
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 3; ++i) {
            const float x = side < 0 ? 40.0f : 80.0f;
            const float z = 61.0f + i * 10.0f;
            color(.20f, .15f, .11f);
            glPushMatrix(); glTranslatef(x, 2.0f, z); cylinder(.10f, 4.0f, 8); glPopMatrix();
            color(.95f, .63f, .20f);
            glPushMatrix(); glTranslatef(x, 4.2f, z); sphere(.30f, 12, 8); glPopMatrix();
            color(.28f, .19f, .12f);
            glPushMatrix(); glTranslatef(x, 4.55f, z); box(.55f, .12f, .55f); glPopMatrix();
        }
    }

    // A continuous low wooden fence runs across the range, exactly between
    // the dummy field and the player's walkable area. It is low enough that
    // charged arrows can pass over it while the player remains behind it.
    color(.28f, .17f, .10f);
    for (int i = 0; i <= 12; ++i) {
        const float x = 42.0f + i * 3.0f;
        glPushMatrix(); glTranslatef(x, .62f, 75.0f); box(.20f, 1.24f, .20f); glPopMatrix();
    }
    color(.48f, .31f, .17f);
    glPushMatrix(); glTranslatef(60.0f, .98f, 75.0f); box(38.0f, .18f, .20f); glPopMatrix();
    glPushMatrix(); glTranslatef(60.0f, .36f, 75.0f); box(38.0f, .16f, .20f); glPopMatrix();

    // The seven straw dummies are all on the far side of the fence.
    for (const auto& dummy : quest3Dummies) drawStrawDummy(dummy);
    for (const auto& projectile : projectiles) if (projectile.active) drawArrowProjectile(projectile);
}

void drawWorld() {
    if (state == State::FINAL_BOSS && activeBoss == 5) {
        // The four statue gateways are removed from view during the final duel.
        drawColosseum();
        // Bright target circle shows exactly where the aerial slam will land.
        if (ruinAttackType == 4 && ruinAttackPhase < 1.25f) {
            glDisable(GL_LIGHTING); glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glPushMatrix(); glTranslatef(ruinSlamTarget.x, .08f, ruinSlamTarget.z);
            color(1.0f, .08f, .035f, .58f); disk(5.5f);
            color(1.0f, .24f, .08f, .95f);
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 48; ++i) {
                const float a = 2.0f * PI * i / 48.0f;
                glVertex3f(cosf(a) * 5.5f, .10f, sinf(a) * 5.5f);
            }
            glEnd(); glPopMatrix();
            glDisable(GL_BLEND); glEnable(GL_LIGHTING);
        }
        drawBoss();
        for (const auto& p : projectiles) if (p.active) drawArrowProjectile(p);
        return;
    }
    if (quest3Active) { drawQuest3Arena(); return; }
    if (witchQuestActive) { drawWitchGarden(); return; }
    if ((state == State::QUEST && !horseArcheryTrial) || (state == State::SUB_BOSS && activeBoss == 4)) {
        // Open sky arena: deliberately no enclosing walls or giant collision-looking ground plane.
        color(.91f, .97f, 1.0f); for (const auto& pf : platforms) { glPushMatrix(); glTranslatef(pf.pos.x, pf.pos.y, pf.pos.z); box(pf.size.x, pf.size.y, pf.size.z); color(.72f, .86f, .96f); glPushMatrix(); glTranslatef(0, -.62f, 0); sphere(1.0f, 12, 8); glPopMatrix(); glPopMatrix(); }
        // Floating, glowing sky crystals are visible and slashable on their platforms.
        for (const auto& crystal : skyCrystals) if (crystal.active) {
            glPushMatrix(); glTranslatef(crystal.pos.x, crystal.pos.y + sinf(timeNow * 3.0f + crystal.pulse) * .16f, crystal.pos.z);
            glRotatef(timeNow * 65.0f, 0, 1, 0); glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            // Divine crystals are now golden-yellow, with a warm luminous aura.
            color(1.0f, .68f, .08f, .38f); sphere(1.05f, 16, 12); color(1.0f, .88f, .24f, 1.0f); octa(.78f);
            glDisable(GL_BLEND); glEnable(GL_LIGHTING); glPopMatrix();
        }
        for (const auto& v : skyVultures) { glPushMatrix(); glTranslatef(v.x, v.y, v.z); color(.48f, .20f, .12f); sphere(.62f); glPushMatrix(); glTranslatef(0, .25f, .48f); color(.78f, .30f, .12f); sphere(.42f); glPopMatrix(); glPushMatrix(); glTranslatef(0, .25f, .88f); color(.9f, .72f, .18f); glRotatef(90, 1, 0, 0); cone(.18f, .48f); glPopMatrix(); color(.12f, .10f, .09f); glPushMatrix(); glTranslatef(-1.0f, .1f, 0); glRotatef(sinf(timeNow * 8) * 18, 0, 0, 1); box(2.0f, .16f, .62f); glPopMatrix(); glPushMatrix(); glTranslatef(1.0f, .1f, 0); glRotatef(-sinf(timeNow * 8) * 18, 0, 0, 1); box(2.0f, .16f, .62f); glPopMatrix(); glPopMatrix(); }
        if (state == State::SUB_BOSS && activeBoss == 4) {
            // Broad, disconnected cloud islands; intentionally no ring or perimeter collider.
            // King Vulture model follows the supplied bird reference: compact dark body,
            // rusty orange neck/ruff, pale hooked beak, long raised feathered wings and tail.
            glPushMatrix();
            glTranslatef(bossPos.x, bossPos.y, bossPos.z);
            // Keep the bird's beak and body facing the player's live position, including during movement.
            glm::vec3 faceDir = playerPos - bossPos;
            float faceYaw = 180.0f;
            if (glm::length(glm::vec2(faceDir.x, faceDir.z)) > 0.001f)
                faceYaw = atan2f(faceDir.x, faceDir.z) * 180.0f / PI;
            glRotatef(faceYaw, 0, 1, 0);
            glScalef(2.30f, 2.30f, 2.30f);
            const float flap = sinf(timeNow * 3.2f);
            // Body and belly
            color(.105f, .085f, .070f);
            glPushMatrix(); glTranslatef(0, -.12f, -.05f); glScalef(.92f, .82f, 1.65f); sphere(1.0f, 24, 16); glPopMatrix();
            color(.18f, .14f, .11f);
            glPushMatrix(); glTranslatef(0, -.42f, -.18f); glScalef(.72f, .38f, 1.05f); sphere(1.0f, 20, 12); glPopMatrix();
            // Rust-red head and thick neck ruff
            color(.58f, .22f, .105f);
            glPushMatrix(); glTranslatef(0, .38f, 1.02f); glScalef(.72f, .76f, .86f); sphere(1.0f, 22, 14); glPopMatrix();
            color(.72f, .30f, .12f);
            glPushMatrix(); glTranslatef(0, .60f, 1.42f); glScalef(.48f, .55f, .58f); sphere(1.0f, 20, 12); glPopMatrix();
            // Crownless natural vulture head, eye and pale hooked beak.
            color(.70f, .35f, .17f);
            glPushMatrix(); glTranslatef(0, .88f, 1.72f); glScalef(.43f, .42f, .48f); sphere(1.0f, 20, 12); glPopMatrix();
            color(.95f, .78f, .48f);
            glPushMatrix(); glTranslatef(0, .82f, 2.12f); glRotatef(90, 1, 0, 0); cone(.24f, .62f, 16); glPopMatrix();
            color(.92f, .82f, .57f);
            glPushMatrix(); glTranslatef(0, .65f, 2.28f); glRotatef(90, 1, 0, 0); cone(.12f, .38f, 12); glPopMatrix();
            color(.98f, .78f, .22f);
            glPushMatrix(); glTranslatef(.34f, .94f, 1.91f); sphere(.10f, 12, 8); glPopMatrix();
            color(.04f, .035f, .03f);
            glPushMatrix(); glTranslatef(.40f, .95f, 1.98f); sphere(.045f, 10, 8); glPopMatrix();
            // Long wings lifted in a shallow V, with individual tapered feather shapes.
            for (int side = -1; side <= 1; side += 2) {
                glPushMatrix();
                glTranslatef((float)side * .62f, .34f, .02f);
                glRotatef((float)side * (25.0f + flap * 7.0f), 0, 0, 1);
                color(.12f, .095f, .075f);
                glPushMatrix(); glScalef(2.55f, .20f, .82f); sphere(1.0f, 20, 12); glPopMatrix();
                color(.20f, .15f, .11f);
                for (int f = 0; f < 7; ++f) {
                    glPushMatrix();
                    glTranslatef((float)side * (.65f + .34f * f), -.12f, -.08f - .10f * f);
                    glRotatef((float)side * (-8.0f - 2.0f * f), 0, 1, 0);
                    glScalef(.30f, .105f, 1.12f - .055f * f);
                    sphere(1.0f, 12, 8);
                    glPopMatrix();
                }
                // Pale flight-feather tips catch the sky light.
                color(.43f, .36f, .27f);
                for (int f = 4; f < 7; ++f) {
                    glPushMatrix();
                    glTranslatef((float)side * (.82f + .34f * f), -.10f, -.20f - .10f * f);
                    glScalef(.22f, .07f, .68f);
                    sphere(1.0f, 10, 8);
                    glPopMatrix();
                }
                glPopMatrix();
            }
            // Short fan tail behind the body.
            color(.16f, .12f, .09f);
            for (int f = -2; f <= 2; ++f) {
                glPushMatrix(); glTranslatef(f * .18f, -.05f, -1.62f);
                glRotatef(f * 7.0f, 0, 1, 0); glScalef(.16f, .12f, 1.05f);
                sphere(1.0f, 12, 8); glPopMatrix();
            }
            glPopMatrix();

            // Minimal thrust telegraph: a small, pulsing red exclamation mark floating
            // directly above the Vulture. No screen-wide warning panel or text.
            if (kingAttackType == 3 && kingAttackPhase < 1.05f && !kingStaggered) {
                const float pulse = 0.88f + 0.12f * sinf(timeNow * 14.0f);
                glPushMatrix();
                glTranslatef(bossPos.x, bossPos.y + 7.1f + 0.18f * sinf(timeNow * 7.0f), bossPos.z);
                glScalef(pulse, pulse, pulse);
                glDisable(GL_LIGHTING);
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                // Bright red stem and separate dot make a clear 3D exclamation mark.
                color(1.0f, 0.035f, 0.025f, 1.0f);
                glPushMatrix(); glTranslatef(0, 0.48f, 0); box(0.24f, 1.05f, 0.24f); glPopMatrix();
                glPushMatrix(); glTranslatef(0, -0.32f, 0); sphere(0.19f, 14, 10); glPopMatrix();
                glDisable(GL_BLEND);
                glEnable(GL_LIGHTING);
                glPopMatrix();
            }
        }
        for (const auto& p : projectiles) if (p.active) drawArrowProjectile(p);
        return;
    }
    // Quest 3 training environment is temporarily removed. Keep the central
    // colosseum, horse statue and its plate in the world.
    drawColosseum();
    drawCentralStatuePlaza();
    // After completing the Sky Trial, a divine column of light marks the Liberty statue.
    if (skyQuestComplete && doubleJumpUnlocked) {
        glPushMatrix(); glTranslatef(0, 15.0f, -31.5f); glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        color(.65f, .88f, 1.0f, .22f); glBegin(GL_QUADS); glVertex3f(-2.2f, -15.0f, -2.2f); glVertex3f(2.2f, -15.0f, -2.2f); glVertex3f(1.0f, 34.0f, 1.0f); glVertex3f(-1.0f, 34.0f, 1.0f); glEnd();
        color(.82f, .94f, 1.0f, .72f); glPushMatrix(); glTranslatef(0, 0, 0); sphere(1.1f, 18, 12); glPopMatrix();
        glDisable(GL_BLEND); glEnable(GL_LIGHTING); glPopMatrix();
        glDisable(GL_LIGHTING); glColor3f(.72f, .92f, 1.0f); glRasterPos3f(-4.8f, 7.5f, -31.5f); const char* doneLabel = "TRIAL COMPLETE - DOUBLE JUMP AWAKENED"; for (const char* c = doneLabel;*c;++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c); glEnable(GL_LIGHTING);
    }
    // Four statue quest plates. The two future gateways are visibly sealed until
    // their quests are implemented; completed quests display their reward above the plate.
    auto drawQuestPlate = [](float x, float z, const float rgb[3], const char* label, bool unlocked, bool complete) {
        glPushMatrix(); glTranslatef(x, .08f, z);
        color(.20f, .21f, .25f); box(4.5f, .20f, 3.5f);
        color(rgb[0], rgb[1], rgb[2], unlocked ? .92f : .34f);
        glPushMatrix(); glTranslatef(0, .115f, 0); box(4.05f, .045f, 3.05f); glPopMatrix();
        // Small central rune makes each plate read as an intentional quest seal.
        color(rgb[0], rgb[1], rgb[2], unlocked ? .9f : .3f);
        glPushMatrix(); glTranslatef(0, .17f, 0); glRotatef(45, 0, 1, 0); box(.72f, .055f, .72f); glPopMatrix();
        if (!unlocked) {
            // Simple padlock emblem on sealed plates.
            color(.52f, .55f, .62f); glPushMatrix(); glTranslatef(0, .34f, 0); box(.62f, .48f, .18f); glPopMatrix();
            glPushMatrix(); glTranslatef(0, .60f, 0); glRotatef(90, 1, 0, 0); torus(.20f, .065f, 8, 20); glPopMatrix();
        }
        glPopMatrix();
        glDisable(GL_LIGHTING); glColor4f(rgb[0], rgb[1], rgb[2], 1.0f);
        glRasterPos3f(x - 3.8f, 2.35f, z);
        for (const char* c = label; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        glEnable(GL_LIGHTING);
        };
    const float gold[3] = { .95f,.76f,.32f }, violet[3] = { .76f,.55f,.98f }, sealed[3] = { .55f,.60f,.68f };
    drawQuestPlate(0.0f, -22.0f, gold, skyQuestComplete ? "QUEST COMPLETE - DOUBLE JUMP AWAKENED" : "SKY THE LIMIT - QUEST 1", true, skyQuestComplete);
    drawQuestPlate(-22.0f, 0.0f, violet, witchQuestComplete ? "QUEST COMPLETE - HEALING POTION AWAKENED" : (skyQuestComplete ? "LOCAL BREWERY - QUEST 2" : "LOCKED - COMPLETE QUEST 1"), skyQuestComplete, witchQuestComplete);
    drawQuestPlate(22.0f, 0.0f, gold, finalBossComplete ? "RUIN GUARD DEFEATED - SUMMON AGAIN" : ((skyQuestComplete && witchQuestComplete && quest3Complete) ? "FINAL TRIAL - RUIN GUARD" : "LOCKED - COMPLETE ALL THREE QUESTS"), (skyQuestComplete && witchQuestComplete && quest3Complete) || finalBossComplete, finalBossComplete);
    // Quest 3 is intentionally a placeholder while its gameplay is redesigned.
    // Keep the Horse Statue and its plate visible in the central plaza.
    drawQuestPlate(0.0f, 22.0f, gold, quest3Complete ? "QUEST COMPLETE - TAKE AIM" : "TAKE AIM - QUEST 3", true, quest3Complete);
    if (witchQuestComplete) { glPushMatrix(); glTranslatef(-31.5f, 15.0f, 0.0f); glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); color(.78f, .56f, 1.0f, .24f); glBegin(GL_QUADS); glVertex3f(-2.2f, -15, -2.2f);glVertex3f(2.2f, -15, -2.2f);glVertex3f(1.0f, 34, 1.0f);glVertex3f(-1.0f, 34, 1.0f);glEnd(); color(.9f, .76f, 1, .8f); sphere(1.1f, 18, 12); glDisable(GL_BLEND);glEnable(GL_LIGHTING);glPopMatrix(); }
    for (const auto& p : projectiles) {
        if (p.active) drawArrowProjectile(p);
    }
}
void drawAttackIndicator() { if (bossAttack == Attack::IDLE || bossAttack == Attack::MELEE_ACTIVE || bossAttack == Attack::RANGED_ACTIVE)return;glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);glDisable(GL_LIGHTING);glPushMatrix();if (bossAttack == Attack::AOE_WINDUP) { glTranslatef(bossPos.x, 0, bossPos.z);color(1, .15f, .08f, .38f);disk(attackRadius); } else if (bossAttack == Attack::MELEE_WINDUP) { glTranslatef(bossPos.x, 0, bossPos.z);color(1, .45f, .05f, .4f);disk(5); } else { glTranslatef(playerPos.x, 0, playerPos.z);color(1, .1f, .1f, .35f);disk(2.2f); }glPopMatrix();glEnable(GL_LIGHTING);glDisable(GL_BLEND); }

void drawHUD() {
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();gluOrtho2D(0, W, 0, H);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Enhanced dark-fantasy status panel inspired by the uploaded UI version.
    const float panelX = 24.0f, panelY = (float)H - 142.0f;
    const float panelW = 410.0f, panelH = 120.0f;
    rect(panelX - 2, panelY - 2, panelW + 4, panelH + 4, .38f, .27f, .12f, .92f);
    rect(panelX, panelY, panelW, panelH, .018f, .023f, .034f, .96f);
    rect(panelX + 4, panelY + 4, panelW - 8, panelH - 8, .035f, .043f, .058f, .98f);
    rect(panelX + 14, panelY + panelH - 10, panelW - 28, 2.0f, .72f, .52f, .25f, .92f);
    glColor3f(1.0f, .78f, .66f); text(panelX + 18, panelY + 91, "VITALITY", GLUT_BITMAP_HELVETICA_18);
    glColor3f(.92f, .88f, .80f); text(panelX + 310, panelY + 92, std::to_string(hp) + " / " + std::to_string(maxHP), GLUT_BITMAP_HELVETICA_12);
    rect(panelX + 17, panelY + 63, panelW - 34, 17, .46f, .34f, .17f, 1.0f);
    rect(panelX + 19, panelY + 65, panelW - 38, 13, .095f, .065f, .065f, 1.0f);
    const float hpRatio = maxHP > 0 ? std::clamp((float)hp / (float)maxHP, 0.0f, 1.0f) : 0.0f;
    if (hpRatio > 0.0f) {
        const float fillW = (panelW - 42.0f) * hpRatio;
        rect(panelX + 21, panelY + 67, fillW, 9, .62f, .075f, .065f, 1.0f);
        rect(panelX + 21, panelY + 73, fillW, 2, .88f, .27f, .17f, .92f);
    }
    for (int i = 1; i < 10; ++i) {
        const float tx = panelX + 21.0f + (panelW - 42.0f) * (float)i / 10.0f;
        rect(tx, panelY + 65, 1.0f, 13.0f, .025f, .025f, .03f, .65f);
    }
    rect(panelX + 17, panelY + 17, 34, 31, .40f, .28f, .13f, 1.0f);
    rect(panelX + 19, panelY + 19, 30, 27, .09f, .075f, .055f, 1.0f);
    glColor3f(1.0f, .91f, .68f); text(panelX + 29, panelY + 27, "F", GLUT_BITMAP_HELVETICA_18);
    glColor3f(.94f, .86f, .70f); text(panelX + 61, panelY + 29, "HEAL", GLUT_BITMAP_HELVETICA_12);
    glColor3f(1.0f, .95f, .84f); text(panelX + 61, panelY + 14, "UNLIMITED", GLUT_BITMAP_HELVETICA_12);
    if (!healingUnlocked) { glColor3f(.60f, .58f, .54f); text(panelX + 140, panelY + 25, "LOCKED", GLUT_BITMAP_HELVETICA_12); }
    else if (healCooldown > 0.0f) { glColor3f(.82f, .72f, .52f); text(panelX + 140, panelY + 25, std::to_string((int)ceilf(healCooldown)) + "s", GLUT_BITMAP_HELVETICA_12); }
    else { glColor3f(.52f, .90f, .60f); text(panelX + 140, panelY + 25, "READY", GLUT_BITMAP_HELVETICA_12); }
    rect(panelX + 245, panelY + 17, 145, 31, .12f, .105f, .065f, .95f);
    glColor3f(1.0f, .82f, .36f); text(panelX + 257, panelY + 27, "COINS", GLUT_BITMAP_HELVETICA_12);
    glColor3f(1.0f, .94f, .72f); text(panelX + 310, panelY + 27, std::to_string(coins), GLUT_BITMAP_HELVETICA_12);
    // Compact visual control dock: keycaps and ability tiles replace the old text-heavy strip.
    const float dockY = 16.0f;
    auto keyTile = [&](float x, float y, const char* key, const char* label, float cr, float cg, float cb) {
        rect(x, y, 43, 34, .10f, .12f, .17f, .94f);
        rect(x + 2, y + 2, 39, 30, cr, cg, cb, .92f);
        glColor3f(1, 1, 1); text(x + (std::string(key).size() > 2 ? 7.0f : 13.0f), y + 12, key, GLUT_BITMAP_HELVETICA_12);
        glColor3f(.78f, .83f, .91f); text(x + 49, y + 12, label, GLUT_BITMAP_HELVETICA_12);
        };
    float cx = 18.0f;
    keyTile(cx, dockY, "WASD", "MOVE", .18f, .27f, .38f); cx += 103.0f;
    keyTile(cx, dockY, "SPACE", "JUMP", .22f, .34f, .48f); cx += 104.0f;
    if (doubleJumpUnlocked || skyQuestActive) { keyTile(cx, dockY, "SPACE x2", "DOUBLE", .28f, .23f, .48f); cx += 116.0f; }
    keyTile(cx, dockY, "SHIFT", "SPRINT", .22f, .38f, .29f); cx += 108.0f;
    keyTile(cx, dockY, "RMB", "DASH", .42f, .25f, .16f); cx += 91.0f;
    keyTile(cx, dockY, "LMB", "ATTACK", .42f, .18f, .18f); cx += 105.0f;
    keyTile(cx, dockY, "E", "INTERACT", .34f, .28f, .14f);

    // Healing ability is anchored to the lower-right corner with a visible cooldown bar.
    const float healX = (float)W - 224.0f, healY = 14.0f;
    rect(healX, healY, 208, 58, .025f, .035f, .065f, .94f);
    rect(healX + 5, healY + 5, 42, 48, healingUnlocked ? .20f : .12f, healingUnlocked ? .38f : .14f, healingUnlocked ? .27f : .16f, 1.0f);
    glColor3f(1, 1, 1); text(healX + 18, healY + 22, "F", GLUT_BITMAP_HELVETICA_18);
    glColor3f(healingUnlocked ? .66f : .48f, healingUnlocked ? 1.0f : .52f, healingUnlocked ? .72f : .56f);
    text(healX + 56, healY + 38, "HEAL", GLUT_BITMAP_HELVETICA_12);
    const bool healReady = healingUnlocked && healCooldown <= 0.0f;
    glColor3f(healReady ? .58f : 1.0f, healReady ? .95f : .48f, healReady ? .68f : .35f);
    text(healX + 56, healY + 20, !healingUnlocked ? "LOCKED" : (healReady ? "READY" : std::to_string((int)ceilf(healCooldown)) + "s"), GLUT_BITMAP_HELVETICA_12);
    rect(healX + 56, healY + 8, 140, 5, .15f, .17f, .20f, 1.0f);
    const float healProgress = healingUnlocked ? std::clamp(1.0f - healCooldown / 30.0f, 0.0f, 1.0f) : 0.0f;
    if (healProgress > 0.0f) rect(healX + 56, healY + 8, 140.0f * healProgress, 5, .38f, .88f, .56f, 1.0f);
    if (quest3Active) {
        rect(18, H - 116, 310, 94, .025f, .035f, .065f, .90f);
        glColor3f(1.0f, .84f, .42f); text(34, H - 48, "TAKE AIM - SHOOTING RANGE", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1, .92f, .82f); text(34, H - 76, "TIME: " + std::to_string((int)ceilf(quest3TimeLeft)) + "s", GLUT_BITMAP_HELVETICA_18);
        text(34, H - 99, "SET " + std::to_string(quest3Set + 1) + " / 5   RED: " + std::to_string(quest3RedHit) + " / 3", GLUT_BITMAP_HELVETICA_12);
        glColor3f(.95f, .25f, .20f); text(W - 245, H - 48, "RED = SHOOT", GLUT_BITMAP_HELVETICA_18);
        glColor3f(.20f, .55f, 1.0f); text(W - 245, H - 76, "BLUE = AVOID", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1, .88f, .55f); text(W - 245, H - 104, bowEquipped ? "Q: UNEQUIP / THIRD PERSON" : "Q: EQUIP / FIRST PERSON", GLUT_BITMAP_HELVETICA_12);
    }
    if (bowEquipped || bowAiming) {
        const float cxAim = W * .5f, cyAim = H * .5f;
        glColor3f(1.0f, .88f, .55f); glBegin(GL_LINES);
        glVertex2f(cxAim - 13, cyAim); glVertex2f(cxAim - 4, cyAim); glVertex2f(cxAim + 4, cyAim); glVertex2f(cxAim + 13, cyAim);
        glVertex2f(cxAim, cyAim - 13); glVertex2f(cxAim, cyAim - 4); glVertex2f(cxAim, cyAim + 4); glVertex2f(cxAim, cyAim + 13); glEnd();
        rect(cxAim - 90, 112, 180, 12, .05f, .06f, .08f, .9f);
        rect(cxAim - 88, 114, 176 * std::clamp(bowCharge / 1.5f, 0.0f, 1.0f), 8, .85f, .58f, .18f, 1.0f);
        glColor3f(1, .9f, .65f); text(cxAim - 42, 132, "BOW CHARGE", GLUT_BITMAP_HELVETICA_12);
    }
    if (bowUnlocked) { rect((float)W - 224.0f, 82.0f, 208, 28, .025f, .035f, .065f, .88f); rect((float)W - 219.0f, 87.0f, 34, 18, .20f, .28f, .40f, 1); glColor3f(1, 1, 1); text((float)W - 208.0f, 92.0f, "Q", GLUT_BITMAP_HELVETICA_12); glColor3f(.78f, .85f, .95f); text((float)W - 178.0f, 92.0f, "BOW", GLUT_BITMAP_HELVETICA_12); }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(-22, 0, 0)) < 4.2f && !witchIntroOpen) { rect(W / 2 - 205, H / 2 - 24, 410, 48, .03f, .04f, .07f, .9f); glColor3f(.86f, .72f, 1); text(W / 2 - 180, H / 2 + 3, (!UNLOCK_ALL_QUESTS_FOR_TESTING && !skyQuestComplete && !doubleJumpUnlocked) ? "Witch Quest Locked - Complete Sky Trial" : (witchQuestComplete ? "E - Replay LOCAL BREWERY" : "E - Interact with Witch Statue")); }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(0, 0, -22.0f)) < 4.2f && !statueIntroOpen) { rect(W / 2 - 205, H / 2 - 24, 410, 48, .03f, .04f, .07f, .9f); glColor3f(1, .88f, .45f); text(W / 2 - 180, H / 2 + 3, (doubleJumpUnlocked && !UNLOCK_ALL_QUESTS_FOR_TESTING) ? "Trial Complete - Double Jump Unlocked" : "E - Interact with Statue"); }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(0, 0, 22.0f)) < 4.6f && !horseIntroOpen) { rect(W / 2 - 225, H / 2 - 24, 450, 48, .03f, .04f, .07f, .92f); glColor3f(1, .84f, .42f); text(W / 2 - 198, H / 2 + 3, "E - Interact with Quest 3 Statue Plate"); }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(22.0f, 0.0f, 0.0f)) < 4.8f) {
        rect(W / 2 - 245, H / 2 - 24, 490, 48, .03f, .04f, .07f, .94f);
        glColor3f(1.0f, .35f, .18f);
        text(W / 2 - 215, H / 2 + 3, finalBossComplete ? "E - SUMMON RUIN GUARD AGAIN" : ((skyQuestComplete && witchQuestComplete && quest3Complete) ? "E - SUMMON RUIN GUARD" : "COMPLETE ALL THREE QUESTS TO UNLOCK"));
    }
    if (statueIntroOpen) {
        // Fantasy quest introduction modal.
        rect(0, 0, (float)W, (float)H, 0.005f, 0.008f, 0.018f, .72f);
        const float panelW = 650, panelH = 390, px = (W - panelW) * .5f, py = (H - panelH) * .5f;
        rect(px - 3, py - 3, panelW + 6, panelH + 6, .48f, .31f, .12f, .98f);
        rect(px, py, panelW, panelH, .035f, .045f, .075f, .99f);
        rect(px + 24, py + panelH - 5, panelW - 48, 2, .82f, .65f, .29f, .95f);
        glColor3f(1.0f, .82f, .42f); text(px + 190, py + panelH - 66, "SKY THE LIMIT", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(.78f, .84f, .94f); text(px + 72, py + panelH - 122, "Beyond the mortal realm, the heavens await the worthy.", GLUT_BITMAP_HELVETICA_18);
        text(px + 72, py + panelH - 151, "Only those who brave the clouds may claim the sky.", GLUT_BITMAP_HELVETICA_18);
        rect(px + 62, py + 116, panelW - 124, 58, .10f, .12f, .17f, .95f);
        glColor3f(1.0f, .82f, .42f); text(px + 86, py + 151, "QUEST", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1.0f, .95f, .86f); text(px + 180, py + 151, "Defeat the King Vulture", GLUT_BITMAP_HELVETICA_18);
        rect(px + 92, py + 38, 205, 52, .55f, .36f, .14f, 1);
        rect(px + 353, py + 38, 205, 52, .17f, .20f, .27f, 1);
        glColor3f(1, 1, 1); text(px + 166, py + 57, "START", GLUT_BITMAP_HELVETICA_18);
        text(px + 423, py + 57, "BACK", GLUT_BITMAP_HELVETICA_18);
    }
    if (horseIntroOpen) {
        // Quest 3 straw-dummy training introduction.
        rect(0, 0, (float)W, (float)H, .005f, .008f, .018f, .76f);
        const float px = (W - 650.0f) * .5f, py = (H - 390.0f) * .5f;
        rect(px - 3, py - 3, 656, 396, .50f, .34f, .13f, .99f);
        rect(px, py, 650, 390, .035f, .045f, .075f, .99f);
        rect(px + 24, py + 385, 602, 2, .88f, .68f, .30f, .98f);
        glColor3f(1.0f, .82f, .42f); text(px + 218, py + 324, "TAKE AIM", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(.84f, .88f, .96f);
        text(px + 58, py + 267, "Shoot the RED straw training dummies. Avoid the BLUE ones.", GLUT_BITMAP_HELVETICA_18);
        text(px + 58, py + 238, "Clear 5 groups before the 3-minute timer runs out.", GLUT_BITMAP_HELVETICA_18);
        text(px + 58, py + 209, "Press Q for first-person bow view; hold and release LEFT CLICK.", GLUT_BITMAP_HELVETICA_18);
        rect(px + 62, py + 116, 526, 48, .10f, .12f, .17f, .96f);
        glColor3f(1.0f, .82f, .42f); text(px + 86, py + 145, "OBJECTIVE", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1.0f, .95f, .86f); text(px + 205, py + 145, "3 RED TARGETS x 5 SETS", GLUT_BITMAP_HELVETICA_18);
        glColor3f(.80f, .84f, .92f); text(px + 190, py + 103, "180 seconds  |  5 changing formations", GLUT_BITMAP_HELVETICA_12);
        rect(px + 92, py + 38, 205, 52, .55f, .36f, .14f, 1);
        rect(px + 353, py + 38, 205, 52, .17f, .20f, .27f, 1);
        glColor3f(1, 1, 1); text(px + 166, py + 57, "START");
        text(px + 423, py + 57, "BACK");
    }
    if (witchQuestActive) {
        rect(W - 350, H - 300, 332, 282, .025f, .035f, .055f, .93f);
        glColor3f(.92f, .75f, .98f); text(W - 332, H - 43, "LOCAL BREWERY", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1, .86f, .42f); text(W - 332, H - 72, "TIME: " + std::to_string((int)ceilf(witchTimeLeft)) + "s");
        glColor3f(.86f, .90f, 1); text(W - 332, H - 101, "POTION SET " + std::to_string(witchRecipeIndex + 1) + " / 3");
        for (int i = 0;i < 4;i++) { int t = witchRecipes[witchRecipeIndex][i];glColor3f(witchBasket[t] ? .45f : 1.0f, witchBasket[t] ? 1.0f : .88f, witchBasket[t] ? .48f : .78f);text(W - 332, H - 137 - i * 25, std::string(witchBasket[t] ? "[X] " : "[ ] ") + witchIngredientNames[t], GLUT_BITMAP_HELVETICA_12); }
        glColor3f(.9f, .9f, .95f); text(W - 332, H - 250, "BASKET: " + std::to_string(witchBasketCount) + " / 4", GLUT_BITMAP_HELVETICA_12);
        if (distXZ(playerPos, glm::vec3(0, 0, -20)) < 4.2f) { rect(W / 2 - 190, H / 2 - 24, 380, 48, .03f, .04f, .07f, .9f);glColor3f(1, .88f, .45f);text(W / 2 - 155, H / 2 + 3, "E - Give ingredients to Witch"); }
        else if (distXZ(playerPos, witchTrashPos) < 3.0f) { rect(W / 2 - 190, H / 2 - 24, 380, 48, .03f, .04f, .07f, .9f);glColor3f(1, .55f, .42f);text(W / 2 - 155, H / 2 + 3, "E - Empty entire basket"); }
        else { int nearest = -1;float best = 3.0f;for (int i = 0;i < (int)witchPlants.size();i++)if (!witchPlants[i].taken) { float d = distXZ(playerPos, witchPlants[i].pos);if (d < best) { best = d;nearest = i; } }if (nearest >= 0) { rect(W / 2 - 210, H / 2 - 24, 420, 48, .03f, .04f, .07f, .9f);glColor3f(1, .88f, .45f);text(W / 2 - 185, H / 2 + 3, std::string("E - Pick up ") + witchIngredientNames[witchPlants[nearest].type]); } }
        glColor3f(.8f, .95f, 1); text(28, H - 145, "Find the four herbs, then return to the Witch", GLUT_BITMAP_HELVETICA_12);
    }
    if (state == State::QUEST && !witchQuestActive) { glColor3f(.8f, .95f, 1); text(W / 2 - 140, H - 38, "TRIAL OF THE SKY  |  Platforms: " + std::to_string(skyCheckpoint + 1) + " / 20"); }
    if (witchIntroOpen) {
        rect(0, 0, (float)W, (float)H, .005f, .008f, .018f, .74f);
        const float px = (W - 650.0f) * .5f, py = (H - 390.0f) * .5f;
        rect(px - 3, py - 3, 656, 396, .40f, .27f, .56f, .98f); rect(px, py, 650, 390, .035f, .035f, .065f, .99f);
        rect(px + 24, py + 385, 602, 2, .72f, .48f, .88f, .95f);
        glColor3f(.85f, .68f, 1.0f); text(px + 220, py + 324, "LOCAL BREWERY", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(.84f, .86f, .94f); text(px + 54, py + 267, "Deep within the Witch Queen's enchanted garden, rare herbs", GLUT_BITMAP_HELVETICA_18);
        text(px + 54, py + 238, "hold the secrets of powerful potions. Gather each ingredient", GLUT_BITMAP_HELVETICA_18);
        text(px + 54, py + 209, "before the sands of time run dry, and prove your worth as", GLUT_BITMAP_HELVETICA_18);
        text(px + 54, py + 180, "the witch's apprentice.", GLUT_BITMAP_HELVETICA_18);
        rect(px + 62, py + 116, 526, 46, .10f, .08f, .15f, .96f); glColor3f(1, .88f, .65f); text(px + 86, py + 132, "QUEST: Gather ingredients to make potions");
        glColor3f(.80f, .78f, .90f); text(px + 105, py + 88, "3 potion recipes  |  3 minutes  |  Basket holds 4 herbs", GLUT_BITMAP_HELVETICA_12);
        rect(px + 92, py + 28, 205, 48, .38f, .22f, .55f, 1); rect(px + 353, py + 28, 205, 48, .17f, .20f, .27f, 1);
        glColor3f(1, 1, 1); text(px + 166, py + 45, "START"); text(px + 423, py + 45, "BACK");
    }
    if (state == State::FINAL_BOSS && activeBoss == 5) {
        rect(W / 2 - 280, H - 66, 560, 25, .08f, .07f, .06f, .96f);
        rect(W / 2 - 276, H - 62, 552 * (ruinGuardHP / std::max(1.0f, ruinGuardMaxHP)), 17,
            ruinGuardStunned ? .95f : .66f, ruinGuardStunned ? .62f : .27f, .12f, 1.0f);
        glColor3f(1.0f, .82f, .48f);
        text(W / 2 - 95, H - 34, "RUIN GUARD", GLUT_BITMAP_HELVETICA_18);
        glColor3f(1.0f, .78f, .38f);
        text(W / 2 - 120, H - 91, "SWORD AND BOW DAMAGE THE RUIN GUARD", GLUT_BITMAP_HELVETICA_12);
    }
    if (state == State::SUB_BOSS && activeBoss == 4) {
        rect(W / 2 - 250, H - 62, 500, 22, .12f, .08f, .08f, .94f);
        rect(W / 2 - 247, H - 59, 494 * (kingVultureHP / std::max(1.0f, kingVultureMaxHP)), 16, .78f, .13f, .08f, 1);
        glColor3f(1, .85f, .55f); text(W / 2 - 70, H - 34, "KING VULTURE");
        glColor3f(.58f, .91f, 1.0f); text(W / 2 - 110, H - 83, "Strike sky crystals with your katana: " + std::to_string(skyCrystalHits) + " / " + std::to_string(SKY_CRYSTALS_TO_WIN), GLUT_BITMAP_HELVETICA_12);
    }
    if (messageTime > 0) { rect(W / 2 - 340, 52, 680, 42, .03f, .04f, .07f, .9f);glColor3f(1, .9f, .62f);text(W / 2 - 320, 78, message, GLUT_BITMAP_HELVETICA_18); }
    if (state == State::DEFEAT && skyTrialDeath) {
        rect(W / 2 - 250, H / 2 - 125, 500, 250, .025f, .035f, .075f, .97f);
        glColor3f(1, .48f, .34f); text(W / 2 - 78, H / 2 + 75, "YOU FELL", GLUT_BITMAP_HELVETICA_18);
        glColor3f(.88f, .91f, 1); text(W / 2 - 150, H / 2 + 43, "The clouds have claimed you.", GLUT_BITMAP_HELVETICA_12);
        rect(W / 2 - 190, H / 2 - 15, 380, 48, .18f, .34f, .52f, 1); glColor3f(1, 1, 1); text(W / 2 - 48, H / 2 + 3, "RETRY BOSS");
        rect(W / 2 - 190, H / 2 - 78, 380, 48, .30f, .22f, .12f, 1); glColor3f(1, 1, 1); text(W / 2 - 48, H / 2 - 60, "BACK TO PLAZA");
    }
    else if ((state == State::DEFEAT || state == State::VICTORY) && activeBoss == 5) {
        // Full-screen Ruin Guard result panel. Victory and defeat both offer clear next actions.
        rect(0, 0, (float)W, (float)H, .008f, .012f, .025f, .78f);
        const float rx = W * .5f - 285.0f, ry = H * .5f - 185.0f;
        rect(rx - 4, ry - 4, 578, 378, .52f, .36f, .16f, .99f);
        rect(rx, ry, 570, 370, .025f, .035f, .055f, .99f);
        rect(rx + 20, ry + 342, 530, 2, state == State::VICTORY ? .82f : .72f, state == State::VICTORY ? .67f : .20f, .30f, .98f);
        if (state == State::VICTORY) {
            glColor3f(1.0f, .83f, .42f);
            text(rx + 168, ry + 292, "VICTORY", GLUT_BITMAP_TIMES_ROMAN_24);
            glColor3f(.91f, .90f, .82f);
            text(rx + 112, ry + 248, "THE RUIN GUARD HAS BEEN DEFEATED", GLUT_BITMAP_HELVETICA_18);
            glColor3f(.72f, .86f, .76f);
            text(rx + 112, ry + 212, "The Colosseum is free. Your abilities and progress are saved.", GLUT_BITMAP_HELVETICA_12);
            rect(rx + 85, ry + 116, 400, 48, .34f, .25f, .12f, 1);
            glColor3f(1, .95f, .82f); text(rx + 232, ry + 134, "RETURN TO PLAZA", GLUT_BITMAP_HELVETICA_18);
            rect(rx + 85, ry + 48, 400, 48, .14f, .20f, .28f, 1);
            glColor3f(.92f, .94f, 1); text(rx + 232, ry + 66, "FIGHT AGAIN", GLUT_BITMAP_HELVETICA_18);
        }
        else {
            glColor3f(1.0f, .43f, .32f);
            text(rx + 205, ry + 292, "DEFEAT", GLUT_BITMAP_TIMES_ROMAN_24);
            glColor3f(.91f, .90f, .82f);
            text(rx + 130, ry + 248, "THE RUIN GUARD HAS OVERPOWERED YOU", GLUT_BITMAP_HELVETICA_18);
            glColor3f(.76f, .80f, .88f);
            text(rx + 124, ry + 212, "Your quests and unlocked abilities remain intact.", GLUT_BITMAP_HELVETICA_12);
            rect(rx + 85, ry + 116, 400, 48, .22f, .34f, .48f, 1);
            glColor3f(1, 1, 1); text(rx + 232, ry + 134, "RETRY BOSS", GLUT_BITMAP_HELVETICA_18);
            rect(rx + 85, ry + 48, 400, 48, .30f, .22f, .12f, 1);
            glColor3f(1, 1, 1); text(rx + 232, ry + 66, "BACK TO PLAZA", GLUT_BITMAP_HELVETICA_18);
        }
    }
    else if (state == State::DEFEAT || state == State::VICTORY) {
        rect(W / 2 - 220, H / 2 - 55, 440, 110, .02f, .03f, .06f, .95f);
        glColor3f(1, .65f, .3f);
        text(W / 2 - 120, H / 2 + 10, state == State::VICTORY ? "STARFALL WARLORD DEFEATED" : "YOU HAVE FALLEN");
        glColor3f(1, 1, 1); text(W / 2 - 135, H / 2 - 20, "Press R to return to the world");
    }
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
}

void startHorseArcheryTrial() {
    // Quest 3 is being rebuilt. This function deliberately does not start
    // the retired horse-riding or archery trial.
    horseArcheryTrial = false;
    horseMounted = false;
    bowAiming = false;
    bowCharge = 0.0f;
    horseTargetsHit = 0;
    horseRideDistance = 0.0f;
    targets.clear();
    projectiles.clear();
    notify("Quest 3 is being redesigned. A new trial will be added here.", 5.0f);
}
void startFinalBoss() {
    // The three quests are a one-time unlock. Once the Knight's seal has
    // opened, the player may summon and fight the guardian again at any time.
    if (!(skyQuestComplete && witchQuestComplete && quest3Complete) && !finalBossComplete) {
        notify("The Knight's seal remains closed. Complete all three statue quests first.", 5.0f);
        return;
    }

    state = State::FINAL_BOSS;
    activeBoss = 5;
    bossPos = glm::vec3(0.0f, 0.0f, -4.0f);
    ruinGuardHP = ruinGuardMaxHP = 1200.0f;
    ruinGuardStunned = false;
    ruinCoreCycle = 20.0f;
    ruinCoreOpenTime = ruinStunTime = 0.0f;
    ruinAttackType = 0;
    ruinAttackPhase = 0.0f;
    ruinAttackCooldown = 1.5f;
    ruinMissileTick = 0.0f;
    ruinMissilesFired = ruinComboIndex = 0;
    ruinAttackHit = ruinMeleeApplied = false;
    bossAttack = Attack::IDLE;
    projectiles.clear();
    playerPos = glm::vec3(0.0f, 0.0f, 15.0f);
    playerVel = glm::vec3(0.0f);
    playerYaw = 180.0f;
    cameraYaw = 0.0f;
    cameraPitch = 7.0f;
    cameraDistance = 12.0f;
    hp = maxHP;
    bowEquipped = false;
    bowAiming = false;
    mouseCaptured = true;
    firstMouse = true;
    if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    notify("FINAL TRIAL: THE RUIN GUARD AWAKENS IN THE COLOSSEUM!", 7.0f);
}

void interact() {
    if (statueIntroOpen || witchIntroOpen || horseIntroOpen) return;
    if (witchQuestActive) {
        if (distXZ(playerPos, glm::vec3(0, 0, -20)) < 4.2f) { submitWitchRecipe(); return; }
        if (distXZ(playerPos, witchTrashPos) < 3.0f) { emptyWitchBasket(); return; }
        collectWitchIngredient(); return;
    }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(-22, 0, 0)) < 4.2f) {
        if (!UNLOCK_ALL_QUESTS_FOR_TESTING && !skyQuestComplete && !doubleJumpUnlocked) { notify("Complete SKY THE LIMIT before the Witch Queen's quest unlocks.", 5); return; }
        if (witchQuestComplete && !UNLOCK_ALL_QUESTS_FOR_TESTING) { notify("LOCAL BREWERY is already complete.", 4); return; }
        witchIntroOpen = true; mouseCaptured = false; firstMouse = true; if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL); for (bool& key : keys) key = false; return;
    }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(0, 0, -22.0f)) < 4.2f) {
        if (!UNLOCK_ALL_QUESTS_FOR_TESTING && (skyQuestComplete || doubleJumpUnlocked)) { notify("The Sky Trial is complete. Double Jump is already unlocked."); return; }
        statueIntroOpen = true; mouseCaptured = false; firstMouse = true;
        if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        for (bool& key : keys) key = false;
        return;
    }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(0.0f, 0.0f, 22.0f)) < 4.6f) {
        horseIntroOpen = true; mouseCaptured = false; firstMouse = true;
        if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        for (bool& key : keys) key = false;
        return;
    }
    if (state == State::WORLD && distXZ(playerPos, glm::vec3(22.0f, 0.0f, 0.0f)) < 4.8f) {
        startFinalBoss();
        return;
    }
    if (state == State::SUB_BOSS && activeBoss == 4 && kingAttackType == 3 && kingAttackPhase > .78f && kingAttackPhase < 1.02f) { kingStaggered = true; kingAttackTimer = 2.8f; kingAttackType = 0; notify("Perfect parry! King Vulture staggered!"); return; }
    // E is interaction-only. Healing is handled exclusively by the F key.
}

// ------------------------- MENU / SETTINGS UI -------------------------
struct UIButton { float x, y, w, h; const char* label; int action; };

bool pointInButton(double mx, double my, const UIButton& b) {
    const float py = static_cast<float>(H - my);
    return mx >= b.x && mx <= b.x + b.w && py >= b.y && py <= b.y + b.h;
}

void drawButton(const UIButton& b, bool hovered) {
    // Clean fantasy-game menu button with a restrained metallic-gold focus state.
    const float edge = hovered ? 0.78f : 0.34f;
    rect(b.x, b.y, b.w, b.h, edge, hovered ? 0.58f : 0.39f,
        hovered ? 0.22f : 0.13f, 0.96f);
    rect(b.x + 2, b.y + 2, b.w - 4, b.h - 4,
        hovered ? 0.15f : 0.035f, hovered ? 0.12f : 0.045f,
        hovered ? 0.065f : 0.075f, 0.98f);
    if (hovered) rect(b.x + 8, b.y + 5, 3, b.h - 10, 0.95f, 0.76f, 0.38f, 0.95f);
    glColor3f(hovered ? 1.0f : 0.86f, hovered ? 0.91f : 0.82f,
        hovered ? 0.62f : 0.67f);
    int textWidth = 0;
    for (const char* c = b.label; *c; ++c)
        textWidth += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, *c);
    text(b.x + (b.w - textWidth) * 0.5f, b.y + (b.h - 7.0f) * 0.5f,
        b.label, GLUT_BITMAP_HELVETICA_18);
}

void beginUI2D() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void endUI2D() {
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void drawStrokeCentered(float y, const std::string& value, float maxWidth, float height, float r, float g, float b) {
    int width = 0;
    for (unsigned char c : value) width += glutStrokeWidth(GLUT_STROKE_ROMAN, c);
    if (width <= 0) return;
    const float scale = std::min(maxWidth / (float)width, height / 119.05f);
    const float drawWidth = width * scale;
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef((W - drawWidth) * 0.5f, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    for (unsigned char c : value) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();
}

void drawMenuBackground() {
    // Cinematic cover-page overlay: the existing 3D kingdom remains visible behind it.
    rect(0, 0, (float)W, (float)H, 0.008f, 0.014f, 0.028f, 0.88f);
    rect(0, H * 0.72f, (float)W, H * 0.28f, 0.018f, 0.028f, 0.048f, 0.48f);
    rect(W * 0.5f - 330, 82, 660, H * 0.48f, 0.012f, 0.020f, 0.034f, 0.58f);

    // Fine frame and corner ornaments.
    const float m = 24.0f;
    rect(m, m, W - 2 * m, 1.5f, 0.58f, 0.42f, 0.20f, 0.72f);
    rect(m, H - m - 1.5f, W - 2 * m, 1.5f, 0.58f, 0.42f, 0.20f, 0.72f);
    rect(m, m, 1.5f, H - 2 * m, 0.58f, 0.42f, 0.20f, 0.72f);
    rect(W - m - 1.5f, m, 1.5f, H - 2 * m, 0.58f, 0.42f, 0.20f, 0.72f);
    for (int side = 0; side < 2; ++side) {
        float x = side == 0 ? W * 0.5f - 330.0f : W * 0.5f + 326.0f;
        rect(x, H * 0.64f, 4, 34, 0.78f, 0.58f, 0.28f, 0.9f);
    }

    drawStrokeCentered(H * 0.775f, "SKYWARD COLOSSUS", W - 110.0f, 76.0f,
        0.96f, 0.82f, 0.52f);
    rect(W * 0.5f - 250, H * 0.755f, 500, 2, 0.72f, 0.50f, 0.22f, 0.92f);
    glColor3f(0.82f, 0.85f, 0.90f);
    const std::string subtitle = "THE FORGOTTEN KINGDOM";
    int width = 0;
    for (unsigned char c : subtitle) width += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, c);
    text((W - width) * 0.5f, H * 0.718f, subtitle, GLUT_BITMAP_HELVETICA_18);
    glColor3f(0.64f, 0.67f, 0.73f);
    const std::string edition = "AN OPEN WORLD ACTION RPG";
    width = 0;
    for (unsigned char c : edition) width += glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, c);
    text((W - width) * 0.5f, H * 0.688f, edition, GLUT_BITMAP_HELVETICA_12);

    // Small decorative divider above the menu choices.
    rect(W * 0.5f - 145, H * 0.615f, 290, 1, 0.48f, 0.36f, 0.19f, 0.8f);
}

void drawWrappedText(float x, float y, float maxWidth, const std::string& value, void* font, float lineHeight) {
    std::string line, word;
    for (size_t i = 0; i <= value.size(); ++i) {
        const char c = (i < value.size()) ? value[i] : ' ';
        if (c != ' ' && i < value.size()) { word += c; continue; }
        if (!word.empty()) {
            const std::string candidate = line.empty() ? word : line + " " + word;
            int width = 0;
            for (unsigned char ch : candidate) width += glutBitmapWidth(font, ch);
            if (!line.empty() && width > maxWidth) {
                glColor3f(0.94f, 0.93f, 0.88f);
                text(x, y, line, font);
                y -= lineHeight;
                line = word;
            }
            else line = candidate;
            word.clear();
        }
    }
    if (!line.empty()) { glColor3f(0.94f, 0.93f, 0.88f); text(x, y, line, font); }
}

void drawOpeningStory() {
    // Keep the 3D world visible behind a cinematic, parchment-like story panel.
    rect(0, 0, (float)W, (float)H, 0.005f, 0.009f, 0.018f, 0.70f);
    if (openingStoryStage == 0) {
        const float pw = std::min(850.0f, W - 70.0f), ph = std::min(420.0f, H - 70.0f);
        const float px = (W - pw) * 0.5f, py = (H - ph) * 0.5f;
        rect(px, py, pw, ph, 0.025f, 0.030f, 0.042f, 0.98f);
        rect(px + 5, py + 5, pw - 10, ph - 10, 0.10f, 0.085f, 0.065f, 0.98f);
        rect(px + 9, py + 9, pw - 18, ph - 18, 0.035f, 0.040f, 0.052f, 1.0f);
        rect(px + 22, py + ph - 58, pw - 44, 2, 0.76f, 0.57f, 0.27f, 0.95f);
        glColor3f(0.98f, 0.79f, 0.43f);
        const char* heading = "THE PROPHECY OF THE STORM DRAGON";
        int hw = 0; for (const char* c = heading; *c; ++c) hw += glutBitmapWidth(GLUT_BITMAP_TIMES_ROMAN_24, *c);
        text(W * 0.5f - hw * 0.5f, py + ph - 43, heading, GLUT_BITMAP_TIMES_ROMAN_24);
        const std::string story =
            "An ancient prophecy speaks of a Storm Dragon named Veldora, whose return will soon cast a shadow over the kingdom. "
            "If he is allowed to grow stronger, no kingdom will be safe. A chosen warrior must rise, seek out the power hidden across the world, "
            "and gather the strength needed to defeat him before the storm consumes the land. The people are counting on that warrior.";
        drawWrappedText(px + 42, py + ph - 105, pw - 84, story, GLUT_BITMAP_HELVETICA_18, 31.0f);
        UIButton next{ W * 0.5f - 115, py + 25, 230, 48, "CONTINUE", 90 };
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my);
        drawButton(next, pointInButton(mx, my, next));
    }
    else if (openingStoryStage == 1) {
        const float px = 48.0f, py = 42.0f, pw = W - 96.0f, ph = std::min(170.0f, H * 0.27f);
        // Layered RPG dialogue frame and speaker nameplate.
        rect(px, py, pw, ph, 0.015f, 0.018f, 0.023f, 0.98f);
        rect(px + 5, py + 5, pw - 10, ph - 10, 0.66f, 0.64f, 0.58f, 1.0f);
        rect(px + 9, py + 9, pw - 18, ph - 18, 0.12f, 0.13f, 0.14f, 1.0f);
        rect(px + 18, py + ph - 4, 250, 34, 0.04f, 0.045f, 0.052f, 1.0f);
        rect(px + 21, py + ph + 2, 244, 27, 0.10f, 0.085f, 0.065f, 1.0f);
        rect(px + 23, py + ph + 4, 240, 23, 0.72f, 0.48f, 0.20f, 1.0f);
        glColor3f(0.08f, 0.055f, 0.025f);
        text(px + 42, py + ph + 10, "THE TRAVELER", GLUT_BITMAP_HELVETICA_18);
        const std::string line = "To defeat Veldora, I must travel the world and gather its hidden powers. Only then will I have the strength to protect these people.";
        drawWrappedText(px + 34, py + ph - 42, pw - 68, line, GLUT_BITMAP_HELVETICA_18, 27.0f);
        glColor3f(0.76f, 0.72f, 0.62f);
        text(px + pw - 178, py + 20, "ENTER / CLICK TO CONTINUE", GLUT_BITMAP_HELVETICA_12);
    }
}

void drawUI() {
    if (screen == Screen::GAME && openingStoryStage < 0) return;
    beginUI2D();
    if (screen == Screen::GAME && openingStoryStage >= 0) {
        drawOpeningStory();
        endUI2D();
        return;
    }
    drawMenuBackground();

    double mx, my;
    glfwGetCursorPos(windowHandle, &mx, &my);
    const float bw = 270.0f, bh = 48.0f, gap = 13.0f;
    const float x = (W - bw) * 0.5f;
    float y = H * 0.52f;

    if (screen == Screen::MAIN_MENU) {
        glColor3f(0.82f, 0.79f, 0.70f);
        text(x + 82, H * 0.585f, "CHOOSE YOUR PATH", GLUT_BITMAP_HELVETICA_12);
        UIButton buttons[] = {
            { x, y, bw, bh, "NEW GAME", 1 },
            { x, y - (bh + gap), bw, bh, "CONTINUE", 2 },
            { x, y - 2 * (bh + gap), bw, bh, "SETTINGS", 3 },
            { x, y - 3 * (bh + gap), bw, bh, "HOW TO PLAY", 4 },
            { x, y - 4 * (bh + gap), bw, bh, "QUIT", 5 }
        };
        for (const auto& b : buttons) drawButton(b, pointInButton(mx, my, b));
        glColor3f(0.68f, 0.72f, 0.78f);
        text(22, 22, "GLFW  |  GLEW  |  FreeGLUT  |  GLM", GLUT_BITMAP_HELVETICA_12);
    }
    else if (screen == Screen::SETTINGS) {
        glColor3f(0.95f, 0.82f, 0.52f);
        text(W * 0.5f - 55, H * 0.64f, "SETTINGS", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.88f, 0.89f, 0.92f);
        text(x - 105, H * 0.53f, "Mouse sensitivity", GLUT_BITMAP_HELVETICA_18);
        text(x - 105, H * 0.42f, "Camera distance", GLUT_BITMAP_HELVETICA_18);
        UIButton controls[] = {
            { x + 145, H * 0.50f, 48, 40, "-", 10 },
            { x + 205, H * 0.50f, 48, 40, "+", 11 },
            { x + 145, H * 0.39f, 48, 40, "-", 12 },
            { x + 205, H * 0.39f, 48, 40, "+", 13 },
            { x, H * 0.22f, bw, bh, "BACK", 14 }
        };
        for (const auto& b : controls) drawButton(b, pointInButton(mx, my, b));
        glColor3f(1.0f, 0.88f, 0.55f);
        text(x + 270, H * 0.515f, std::to_string(mouseSensitivity).substr(0, 4));
        text(x + 270, H * 0.405f, std::to_string(cameraDistance).substr(0, 4));
        glColor3f(0.7f, 0.74f, 0.8f);
        text(x - 105, H * 0.32f, "Mouse: rotate camera | ESC: back", GLUT_BITMAP_HELVETICA_12);
    }
    else if (screen == Screen::PAUSED) {
        glColor3f(0.95f, 0.82f, 0.52f);
        text(W * 0.5f - 42, H * 0.65f, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);
        UIButton buttons[] = {
            { x, y, bw, bh, "RESUME", 20 },
            { x, y - (bh + gap), bw, bh, "RESTART GAME", 21 },
            { x, y - 2 * (bh + gap), bw, bh, "SETTINGS", 22 },
            { x, y - 3 * (bh + gap), bw, bh, "MAIN MENU", 23 },
            { x, y - 4 * (bh + gap), bw, bh, "QUIT", 24 }
        };
        for (const auto& b : buttons) drawButton(b, pointInButton(mx, my, b));
    }
    else if (screen == Screen::GAME && showHelp) {
        // Reserved for in-game help overlay.
    }

    if (showHelp && screen == Screen::MAIN_MENU) {
        rect(W * 0.5f - 280, 70, 560, 150, 0.025f, 0.035f, 0.055f, 0.97f);
        glColor3f(0.95f, 0.85f, 0.62f);
        text(W * 0.5f - 245, 190, "HOW TO PLAY");
        glColor3f(0.9f, 0.91f, 0.94f);
        text(W * 0.5f - 245, 160, "WASD: Move     Mouse: Camera     Space: Jump");
        text(W * 0.5f - 245, 135, "Left Click: Sword     Shift: Sprint     Right Click: Dash");
        text(W * 0.5f - 245, 110, "F: Heal (30s cooldown)     Q: Bow (after unlock)     E: Interact");
        text(W * 0.5f - 245, 85, "ESC: Pause during gameplay");
        UIButton closeHelp{ W * 0.5f + 205, 78, 45, 32, "OK", 6 };
        drawButton(closeHelp, pointInButton(mx, my, closeHelp));
    }
    endUI2D();
}

void setScreen(Screen next) {
    screen = next;
    const bool inGame = (screen == Screen::GAME);
    mouseCaptured = inGame;
    firstMouse = true;
    glfwSetInputMode(windowHandle, GLFW_CURSOR,
        inGame ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    for (bool& k : keys) k = false;
}

void handleUIClick(double mx, double my) {
    const float bw = 270.0f, bh = 48.0f, gap = 13.0f;
    const float x = (W - bw) * 0.5f;
    const float y = H * 0.52f;
    auto hit = [&](const UIButton& b) { return pointInButton(mx, my, b); };

    if (showHelp && screen == Screen::MAIN_MENU) {
        UIButton close{ W * 0.5f + 205, 78, 45, 32, "OK", 6 };
        if (hit(close)) showHelp = false;
        return;
    }

    if (screen == Screen::MAIN_MENU) {
        UIButton b[] = {
            { x,y,bw,bh,"NEW GAME",1 },
            { x,y - (bh + gap),bw,bh,"CONTINUE",2 },
            { x,y - 2 * (bh + gap),bw,bh,"SETTINGS",3 },
            { x,y - 3 * (bh + gap),bw,bh,"HOW TO PLAY",4 },
            { x,y - 4 * (bh + gap),bw,bh,"QUIT",5 }
        };
        for (const auto& v : b) if (hit(v)) {
            if (v.action == 1) { resetNewGame(true); setScreen(Screen::GAME); openingStoryStage = 0; mouseCaptured = false; firstMouse = true; glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL); }
            if (v.action == 2) { load();setScreen(Screen::GAME);notify("Saved journey loaded."); }
            if (v.action == 3) { settingsReturnScreen = Screen::MAIN_MENU; setScreen(Screen::SETTINGS); }
            if (v.action == 4) showHelp = true;
            if (v.action == 5) glfwSetWindowShouldClose(windowHandle, GLFW_TRUE);
            return;
        }
    }
    else if (screen == Screen::SETTINGS) {
        UIButton b[] = {
            { x + 145,H * .50f,48,40,"-",10 },{ x + 205,H * .50f,48,40,"+",11 },
            { x + 145,H * .39f,48,40,"-",12 },{ x + 205,H * .39f,48,40,"+",13 },
            { x,H * .22f,bw,bh,"BACK",14 }
        };
        for (const auto& v : b) if (hit(v)) {
            if (v.action == 10) mouseSensitivity = std::max(0.03f, mouseSensitivity - 0.01f);
            if (v.action == 11) mouseSensitivity = std::min(0.35f, mouseSensitivity + 0.01f);
            if (v.action == 12) cameraDistance = std::max(4.0f, cameraDistance - 0.5f);
            if (v.action == 13) cameraDistance = std::min(15.0f, cameraDistance + 0.5f);
            if (v.action == 14) setScreen(settingsReturnScreen);
            return;
        }
    }
    else if (screen == Screen::PAUSED) {
        UIButton b[] = {
            { x,y,bw,bh,"RESUME",20 },
            { x,y - (bh + gap),bw,bh,"RESTART GAME",21 },
            { x,y - 2 * (bh + gap),bw,bh,"SETTINGS",22 },
            { x,y - 3 * (bh + gap),bw,bh,"MAIN MENU",23 },
            { x,y - 4 * (bh + gap),bw,bh,"QUIT",24 }
        };
        for (const auto& v : b) if (hit(v)) {
            if (v.action == 20) setScreen(Screen::GAME);
            if (v.action == 21) { resetNewGame(true); setScreen(Screen::GAME); openingStoryStage = 0; mouseCaptured = false; firstMouse = true; glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL); }
            if (v.action == 22) { settingsReturnScreen = Screen::PAUSED; setScreen(Screen::SETTINGS); }
            if (v.action == 23) setScreen(Screen::MAIN_MENU);
            if (v.action == 24) glfwSetWindowShouldClose(windowHandle, GLFW_TRUE);
            return;
        }
    }
}

void render() {
    glClearColor(.48f, .62f, .72f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)W / (double)H, .1, 400.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Third-person orbit camera. Positive pitch now raises the camera,
    // rather than placing it below the player and looking upward.
    const float yaw = cameraYaw * PI / 180.0f;
    const float pitch = cameraPitch * PI / 180.0f;
    const bool kingArena = (state == State::SUB_BOSS && activeBoss == 4);
    const glm::vec3 playerTarget = playerPos + glm::vec3(0.0f, 1.35f, 0.0f);
    const glm::vec3 cameraOffset(
        sinf(yaw) * cosf(pitch),
        sinf(pitch),
        cosf(yaw) * cosf(pitch)
    );
    glm::vec3 cam;
    glm::vec3 lookTarget;
    if (kingArena) {
        // Camera follows the player but remains locked onto the King Vulture.
        // It sits just behind the player on the radial line away from the boss.
        // Camera orbit is anchored to the arena centre, not the moving boss.
        // The King Vulture can thrust/charge without dragging the camera or changing framing.
        const glm::vec3 arenaCenter(0.0f, 86.0f, -169.0f);
        glm::vec3 away = playerPos - arenaCenter; away.y = 0.0f;
        if (glm::length(away) < 0.01f) away = glm::vec3(0, 0, 1);
        away = glm::normalize(away);
        glm::vec3 side(-away.z, 0.0f, away.x);
        glm::vec3 orbitOffset = away * (cameraDistance * cosf(pitch)) +
            side * (sinf(yaw) * cameraDistance * 0.35f) +
            glm::vec3(0.0f, cameraDistance * sinf(pitch) + 2.0f, 0.0f);
        cam = playerTarget + orbitOffset;
        // Keep a stable aim point at the Vulture's home position; never track its charge movement.
        lookTarget = arenaCenter + glm::vec3(0.0f, 1.0f, 0.0f);
    }
    else if (bowAiming || bowEquipped) {
        // First-person aiming stays active from Q equip until Q is pressed again.
        const float aimYaw = cameraYaw * PI / 180.0f, aimPitch = cameraPitch * PI / 180.0f;
        cam = playerPos + glm::vec3(0.0f, 1.72f, 0.0f);
        glm::vec3 aimDir(-sinf(aimYaw) * cosf(aimPitch), sinf(aimPitch), -cosf(aimYaw) * cosf(aimPitch));
        lookTarget = cam + aimDir * 45.0f;
    }
    else {
        cam = playerTarget + cameraOffset * cameraDistance;
        lookTarget = playerTarget;
        cam.y = std::max(cam.y, 0.42f);
    }
    const glm::mat4 view = glm::lookAt(cam, lookTarget, glm::vec3(0.0f, 1.0f, 0.0f));
    glLoadMatrixf(&view[0][0]);

    GLfloat lp[] = { -20,50,25,0 }, amb[] = { .35f,.38f,.42f,1 }, dif[] = { .9f,.88f,.82f,1 };
    glLightfv(GL_LIGHT0, GL_POSITION, lp);
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);

    drawWorld();
    if (!bowEquipped && !bowAiming) drawKnight();
    if (screen == Screen::GAME) drawHUD();
    drawUI();
}

void keyCallback(GLFWwindow* w, int k, int sc, int action, int mods) {
    if (k >= 0 && k < 1024) keys[k] = action != GLFW_RELEASE;
    if (action != GLFW_PRESS) return;

    if (screen == Screen::GAME && openingStoryStage >= 0) {
        if (openingStoryStage == 0 && (k == GLFW_KEY_ENTER || k == GLFW_KEY_KP_ENTER || k == GLFW_KEY_SPACE)) openingStoryStage = 1;
        else if (openingStoryStage == 1 && (k == GLFW_KEY_ENTER || k == GLFW_KEY_KP_ENTER || k == GLFW_KEY_SPACE)) {
            openingStoryStage = -1; mouseCaptured = true; firstMouse = true;
            glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        return;
    }

    if (k == GLFW_KEY_ESCAPE) {
        if (statueIntroOpen || witchIntroOpen || horseIntroOpen) {
            statueIntroOpen = false; witchIntroOpen = false; horseIntroOpen = false; mouseCaptured = true; firstMouse = true;
            glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        else if (screen == Screen::GAME) setScreen(Screen::PAUSED);
        else if (screen == Screen::PAUSED) setScreen(Screen::GAME);
        else if (screen == Screen::SETTINGS) setScreen(settingsReturnScreen);
        else if (screen == Screen::MAIN_MENU) glfwSetWindowShouldClose(w, GLFW_TRUE);
        return;
    }

    if (screen != Screen::GAME) return;

    if (k == GLFW_KEY_SPACE && !quest3Active) triggerJump();
    if (!quest3Active && (k == GLFW_KEY_LEFT_SHIFT || k == GLFW_KEY_RIGHT_SHIFT)) triggerDodge();
    if (k == GLFW_KEY_F) drinkPotion();
    if (k == GLFW_KEY_Q && (quest3Active || bowUnlocked)) {
        bowEquipped = !bowEquipped;
        bowAiming = false;
        bowCharge = 0.0f;
        firstMouse = true;
        if (bowEquipped) {
            // Align the player with the firing lane before entering first person.
            if (quest3Active) { playerYaw = 0.0f; cameraYaw = 0.0f; cameraPitch = -1.5f; }
            notify("BOW EQUIPPED - FIRST PERSON. Hold LEFT CLICK to charge; release to shoot.", 3.0f);
        }
        else {
            notify("BOW UNEQUIPPED - THIRD PERSON VIEW RESTORED.", 3.0f);
        }
    }
    if (k == GLFW_KEY_E) interact();
    if (k == GLFW_KEY_R && state == State::DEFEAT && activeBoss == 5) {
        hp = maxHP; invuln = 1.5f; state = State::WORLD; activeBoss = -1;
        playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
        mouseCaptured = true; firstMouse = true;
        if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        startFinalBoss(); return;
    }
    if (k == GLFW_KEY_ENTER && state == State::VICTORY && activeBoss == 5) {
        state = State::WORLD; activeBoss = -1; hp = maxHP;
        playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
        mouseCaptured = true; firstMouse = true;
        if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        return;
    }
    if (k == GLFW_KEY_ESCAPE && (state == State::DEFEAT || state == State::VICTORY) && activeBoss == 5) {
        state = State::WORLD; activeBoss = -1; hp = maxHP;
        playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
        mouseCaptured = true; firstMouse = true;
        if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        return;
    }
    if (k == GLFW_KEY_R && state == State::DEFEAT && skyTrialDeath) { beginKingVulture(); hp = maxHP; skyTrialDeath = false; return; }
    if (k == GLFW_KEY_R && (state == State::DEFEAT || state == State::VICTORY)) {
        resetNewGame(true); setScreen(Screen::GAME); notify("A new journey begins.");
    }
}

void mouseMove(GLFWwindow*, double x, double y) {
    if (!mouseCaptured || screen != Screen::GAME) return;
    if (firstMouse) {
        lastMouseX = x;
        lastMouseY = y;
        firstMouse = false;
    }
    float dx = static_cast<float>(x - lastMouseX);
    float dy = static_cast<float>(y - lastMouseY);
    lastMouseX = x;
    lastMouseY = y;
    // Natural vertical mouse-look: dragging upward raises the view;
    // dragging downward lowers the view (GLFW cursor Y grows downward).
    cameraYaw -= dx * mouseSensitivity;
    cameraPitch = std::clamp(cameraPitch - dy * mouseSensitivity, -85.0f, 85.0f);
}

void mouseScroll(GLFWwindow*, double, double yOffset) {
    if (screen != Screen::GAME) return;
    // Scroll up to zoom in, down to zoom out. Keep the third-person camera
    // within a comfortable range in both the world and the sky boss arena.
    cameraDistance = std::clamp(cameraDistance - static_cast<float>(yOffset) * 1.0f, 3.5f, 30.0f);
}

void mouseButton(GLFWwindow*, int b, int a, int) {
    if (screen == Screen::GAME && b == GLFW_MOUSE_BUTTON_LEFT && (horseArcheryTrial || bowEquipped || bowAiming)) {
        if (a == GLFW_PRESS) { if (horseArcheryTrial || bowEquipped) { bowAiming = true; bowCharge = 0.0f; } return; }
        if (a == GLFW_RELEASE && bowAiming) {
            const float yaw = cameraYaw * PI / 180.0f, pitch = cameraPitch * PI / 180.0f;
            glm::vec3 dir(-sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch));
            const float charge = std::clamp(bowCharge / 1.5f, 0.0f, 1.0f);
            const float power = quest3Active ? (58.0f + 18.0f * charge) : (28.0f + 34.0f * charge);
            const float eyeHeight = quest3Active ? 1.72f : 1.55f;
            glm::vec3 origin = playerPos + glm::vec3(0.0f, eyeHeight, 0.0f) + dir * .9f;
            projectiles.push_back({ origin, dir * power, quest3Active ? 3.0f : 4.0f, true, false });
            arrowCooldown = .22f; bowCharge = 0.0f;
            bowAiming = false;
            return;
        }
    }
    if (a != GLFW_PRESS) return;
    if (screen == Screen::GAME && openingStoryStage >= 0 && b == GLFW_MOUSE_BUTTON_LEFT) {
        if (openingStoryStage == 0) {
            double mx, my; glfwGetCursorPos(windowHandle, &mx, &my);
            const float pw = std::min(850.0f, W - 70.0f), ph = std::min(420.0f, H - 70.0f);
            const float px = (W - pw) * 0.5f, py = (H - ph) * 0.5f;
            UIButton next{ W * 0.5f - 115, py + 25, 230, 48, "CONTINUE", 90 };
            if (pointInButton(mx, my, next)) openingStoryStage = 1;
        }
        else {
            openingStoryStage = -1; mouseCaptured = true; firstMouse = true;
            glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        return;
    }
    if (witchIntroOpen && b == GLFW_MOUSE_BUTTON_LEFT) {
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my); float x = (float)mx, y = (float)(H - my);
        const float px = (W - 650.0f) * .5f, py = (H - 390.0f) * .5f;
        if (x >= px + 92 && x <= px + 297 && y >= py + 28 && y <= py + 76) { startWitchQuest(); return; }
        if (x >= px + 353 && x <= px + 558 && y >= py + 28 && y <= py + 76) { witchIntroOpen = false; mouseCaptured = true; firstMouse = true; glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED); return; }
        return;
    }
    if (horseIntroOpen && b == GLFW_MOUSE_BUTTON_LEFT) {
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my); float x = (float)mx, y = (float)(H - my);
        const float px = (W - 650.0f) * .5f, py = (H - 390.0f) * .5f;
        if (x >= px + 92 && x <= px + 297 && y >= py + 38 && y <= py + 90) {
            startQuest3Trial();
            return;
        }
        if (x >= px + 353 && x <= px + 558 && y >= py + 38 && y <= py + 90) {
            horseIntroOpen = false; mouseCaptured = true; firstMouse = true;
            glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED); return;
        }
        return;
    }
    if (statueIntroOpen && b == GLFW_MOUSE_BUTTON_LEFT) {
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my); float x = (float)mx, y = (float)(H - my);
        const float px = (W - 650.0f) * .5f, py = (H - 390.0f) * .5f;
        if (x >= px + 92 && x <= px + 297 && y >= py + 38 && y <= py + 90) {
            statueIntroOpen = false; enterSkyTrial(); return;
        }
        if (x >= px + 353 && x <= px + 558 && y >= py + 38 && y <= py + 90) {
            statueIntroOpen = false; mouseCaptured = true; firstMouse = true;
            glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            return;
        }
        return;
    }
    if (screen == Screen::GAME && b == GLFW_MOUSE_BUTTON_LEFT &&
        (state == State::DEFEAT || state == State::VICTORY) && activeBoss == 5) {
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my);
        const float x = (float)mx, y = (float)(H - my);
        const float rx = W * .5f - 285.0f, ry = H * .5f - 185.0f;
        if (x >= rx + 85 && x <= rx + 485 && y >= ry + 116 && y <= ry + 164) {
            if (state == State::DEFEAT) {
                hp = maxHP; state = State::WORLD; activeBoss = -1;
                playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
                mouseCaptured = true; firstMouse = true;
                if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                startFinalBoss();
            }
            else {
                state = State::WORLD; activeBoss = -1; hp = maxHP;
                playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
                mouseCaptured = true; firstMouse = true;
                if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            }
            return;
        }
        if (x >= rx + 85 && x <= rx + 485 && y >= ry + 48 && y <= ry + 96) {
            if (state == State::VICTORY) {
                state = State::WORLD; activeBoss = -1; hp = maxHP;
                mouseCaptured = true; firstMouse = true;
                if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                startFinalBoss();
            }
            else {
                state = State::WORLD; activeBoss = -1; hp = maxHP;
                playerPos = glm::vec3(0.0f, 0.0f, 18.0f); playerVel = glm::vec3(0.0f);
                mouseCaptured = true; firstMouse = true;
                if (windowHandle) glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            }
            return;
        }
        return;
    }
    if (screen == Screen::GAME && b == GLFW_MOUSE_BUTTON_LEFT && state == State::DEFEAT && skyTrialDeath) {
        double mx, my; glfwGetCursorPos(windowHandle, &mx, &my); float x = (float)mx, y = (float)(H - my);
        if (x >= W / 2 - 190 && x <= W / 2 + 190 && y >= H / 2 - 15 && y <= H / 2 + 33) { beginKingVulture(); hp = maxHP; skyTrialDeath = false; return; }
        if (x >= W / 2 - 190 && x <= W / 2 + 190 && y >= H / 2 - 78 && y <= H / 2 - 30) {
            skyTrialDeath = false; hp = maxHP; state = State::WORLD; skyQuestActive = false; activeBoss = -1; platforms.clear(); projectiles.clear();
            playerPos = { 0,0,-22.0f }; playerVel = glm::vec3(0); grounded = true; jumpsUsed = 0; invuln = 1.5f; notify("Returned to the Statue of Liberty plaza.", 5); return;
        }
        return;
    }
    if (screen != Screen::GAME) {
        if (b == GLFW_MOUSE_BUTTON_LEFT) {
            double x, y;
            glfwGetCursorPos(windowHandle, &x, &y);
            handleUIClick(x, y);
        }
        return;
    }
    if (b == GLFW_MOUSE_BUTTON_LEFT) melee();
    if (b == GLFW_MOUSE_BUTTON_RIGHT) triggerDodge();
}
void resize(GLFWwindow*, int w, int h) { W = std::max(1, w);H = std::max(1, h);glViewport(0, 0, W, H); }

int main(int argc, char** argv) { srand((unsigned)time(nullptr));glutInit(&argc, argv);if (!glfwInit()) { std::cerr << "GLFW init failed\n";return -1; }glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);windowHandle = glfwCreateWindow(W, H, "Skyward Colossus - Open World RPG", nullptr, nullptr);if (!windowHandle) { std::cerr << "Window creation failed\n";glfwTerminate();return -1; }glfwMakeContextCurrent(windowHandle);glfwSwapInterval(1);glewExperimental = GL_TRUE;if (glewInit() != GLEW_OK) { std::cerr << "GLEW init failed\n";return -1; }glfwSetKeyCallback(windowHandle, keyCallback);glfwSetCursorPosCallback(windowHandle, mouseMove);glfwSetScrollCallback(windowHandle, mouseScroll);glfwSetMouseButtonCallback(windowHandle, mouseButton);glfwSetFramebufferSizeCallback(windowHandle, resize);glfwSetInputMode(windowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);glEnable(GL_NORMALIZE);load();screen = Screen::MAIN_MENU;mouseCaptured = false;double last = glfwGetTime();while (!glfwWindowShouldClose(windowHandle)) { double now = glfwGetTime();float dt = std::min(.05f, (float)(now - last));last = now;if (screen == Screen::GAME) update(dt);render();glfwSwapBuffers(windowHandle);glfwPollEvents(); }glfwDestroyWindow(windowHandle);glfwTerminate();return 0; }
