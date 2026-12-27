// VESPERLINE - shared game declarations.
#pragma once
#include "core.h"
#include "gfx.h"

// ------------------------------------------------------------------ world: exact mesh collision and navigation
namespace world {
struct Hit { float t = 1e9f; V3 p, n; int kind = 0; int prop = -1; };          // kind: 0 none, 1 ground, 2 concrete, 3 metal, 4 rock, 5 alien growth
struct Prop { int mesh, type; const char*name; M4 w; M3 rot; V3 pos; float scale; V4 tint, tintB, glow; V3 lo, hi; };
extern std::vector<Prop> props;
extern std::vector<V3> lamps, fabs_, growths, bunkers;
struct Body { int chk = 0; V3 p, v; float r = 0.35f, h = 1.8f; bool ground = false; V3 gn = V3(0, 1, 0); float fall = 0; };
constexpr float PLAY_R = 67.f;
void  init(const std::string&root);
float terrain(float x, float z);
V3    terrainN(float x, float z);
Hit   ray(V3 o, V3 d, float maxT);
bool  los(V3 a, V3 b);
float floorY(V3 p, float up, float down, V3*n = nullptr);                       // surface under p, or -1e9
V3    pushOut(V3 c, float r, int iter = 3);
void  move(Body&b, float dt, float gravity, bool precise);
enum { FLOWS = 7 };
void  flow(int f, V3 goal);
V3    flowDir(int f, V3 p);
float flowDist(int f, V3 p);
bool  walkable(V3 p);
V3    snap(V3 p);                                                               // nearest walkable floor point
V3    randomPoint(Rng&r, V3 c, float r0, float r1);
void  submit(float time, float pulse);
}

// ------------------------------------------------------------------ animation: every pose is solved, nothing is keyframed
namespace anim {
struct Feet { V3 pos[6], from[6], to[6]; float t[6]; bool init = false; };
u32   stepFeet(Feet&f, int n, const V3*home, V3 vel, float dt, float trigger, float dur, float lift, const u8*group);
// people: each foot is locked to the ground where it lands and stays there until it is lifted
struct Gait { V3 at[2], from[2]; float up[2] = {}, upFrom[2] = {}, roll[2] = {}, yaw[2] = {}, yawFrom[2] = {}, q[2] = {1, 1}; bool plant[2] = {true, true}; float hip = 0, drop = 0, sp = 0; bool rev = false, moving = false, init = false, air = false; };
float cadence(float speed); float duty(float speed);                              // full cycles per second, and the share of a cycle a foot is down
u32   walk(Gait&g, float&phase, V3 pos, float yaw, V3 vel, bool ground, float crouch, float dt);
struct HumanPose { const Gait*gait = nullptr; V3 pos; float yaw = 0; V3 vel; float phase = 0, aimPitch = 0, crouch = 0, air = 0, relax = 0, reload = -1, recoil = 0, flinch = 0, down = 0, time = 0, lookYaw = 0; const MeshAsset*gun = nullptr; };
void  human(const MeshAsset&m, const HumanPose&p, M4*out, M4*gunOut);
struct AlienPose { M4 w; float time = 0, pitch = 0, twist = 0, attack = 0, limp = 0, speed = 0, guard = 0; V3 feet[6]; V3 lag; };
void  skitter(const MeshAsset&m, const AlienPose&p, M4*out);
void  warden(const MeshAsset&m, const AlienPose&p, M4*out, M4*gunOut);
void  bulwark(const MeshAsset&m, const AlienPose&p, M4*out);
void  seer(const MeshAsset&m, const AlienPose&p, M4*out);
void  cantor(const MeshAsset&m, const AlienPose&p, M4*out);
void  pod(const MeshAsset&m, float open, M4*out);
void  fpArms(const MeshAsset&m, V3 leftHand, const M3&leftRot, V3 elbowR, V3 elbowL, float gripRoll, M4*out);
void  limb(M4&u, M4&l, V3 h, V3 k, V3 f, V3 H, V3 F, V3 poleRest, V3 pole, V3*knee = nullptr);
}

// ------------------------------------------------------------------ audio: everything is synthesised at start-up
namespace audio {
enum Sfx { S_HARROW, S_BREAKER, S_LONGFALL, S_KESTREL, S_TEMPEST, S_HAMMER, S_THORN, S_BOLT, S_EXPLODE, S_EXPLODE_BIG, S_HITMARK, S_CRIT, S_KILL, S_IMPACT_DIRT, S_IMPACT_METAL, S_IMPACT_FLESH, S_RICOCHET, S_DRY,
 S_MAGOUT, S_MAGIN, S_RACK, S_SHELL, S_SWAP, S_STEP, S_STEP2, S_LAND, S_JUMP, S_MELEE, S_MELEEHIT, S_THROW, S_BOUNCE, S_SHIELD_HIT, S_SHIELD_POP, S_SHIELD_UP, S_ALARM, S_HURT, S_SKITTER, S_SKITTER_DIE, S_WARDEN, S_WARDEN_DIE, S_BULWARK, S_SEER, S_SEER_BEAM,
 S_ROAR, S_STOMP, S_CHARGE, S_PODFALL, S_PODHIT, S_UI_MOVE, S_UI_OK, S_UI_BACK, S_UI_BUY, S_UI_DENY, S_WAVE, S_CLEAR, S_NOVA, S_MISSILE, S_DASH, S_SLOWIN, S_SLOWOUT, S_PICKUP, S_SCAN, S_THUNDER, S_WHIZ, S_SERVO, S_REVIVE, S_BEAM, S_COUNT };
enum Line { L_BOOT, L_WAVE, L_CLEAR, L_SHIELDLOW, L_SHIELDUP, L_LOWAMMO, L_BOSS, L_BOSSHALF, L_STORM, L_NIGHT, L_ALLYDOWN, L_ALLYUP, L_UPGRADE, L_DEATH, L_WIN, L_SEER, L_BULWARK, L_FAB, L_ABILITY, L_LAST, L_HEALTH, L_COUNT };
extern const char*lineText[L_COUNT];
bool  init(bool device);
void  shutdown();
void  play(Sfx s, float vol = 1, float pitch = 1, float pan = 0);
void  hold(bool h);                                                             // phone build: silence while in the background
void  play3(Sfx s, V3 p, float vol = 1, float pitch = 1, float reach = 14);
void  listener(V3 p, const M3&r);
void  music(float calm, float combat, float boss, float rate);
void  mix(float muffle, float slow);                                             // low-pass amount, slow-motion amount
void  loop(int slot, Sfx s, float vol, float pitch, float pan = 0);               // sustained sounds, refreshed every frame
void  say(Line l);
void  volumes(float master, float music, float voice);
void  update(float dt);
bool  selfTest(const char*report);                                              // renders every sound offline and writes levels
}

// ------------------------------------------------------------------ effects
namespace fx {
void  update(float dt);
void  submit();
void  clear();
void  light(V3 p, V3 c, float r, float life);
void  spark(V3 p, V3 n, int count, V3 col, float speed, float size = 0.012f);
void  smoke(V3 p, V3 v, float size, float grow, float life, V3 col, float alpha, bool hot = false);
void  glow(V3 p, V3 v, float size, float life, V3 col);
void  dust(V3 p, float amount);
void  impact(const world::Hit&h, V3 dir, float power);
void  ichor(V3 p, V3 dir, float amount);
void  muzzle(V3 p, V3 dir, V3 col, float size, bool viewmodel);
void  tracer(V3 a, V3 b, V3 col, float width, float life);
void  rail(V3 a, V3 b, V3 col);
void  arc(V3 a, V3 b, V3 col, float width, float life, int seed);
void  explosion(V3 p, V3 n, float r, V3 col);
void  shock(V3 p, V3 n, float r, V3 col, float life);
void  beam(V3 a, V3 b, V3 col, float width, float wob);                          // one frame
void  casing(V3 p, V3 v);
extern float shake;
void  kick(V3 p, float amount, float radius);
extern V3 eye;
}

// ------------------------------------------------------------------ rules
enum { W_HARROW, W_BREAKER, W_LONGFALL, W_KESTREL, W_TEMPEST, W_HAMMER, W_THORN, W_N };
enum { H_KADE, H_ROOK, H_SOREL, H_N };
enum { E_SKITTER, E_WARDEN, E_BULWARK, E_SEER, E_CANTOR, E_N };
enum { A_SHIELD, A_RECHARGE, A_PLATING, A_SERVO, A_MUNITION, A_NUM };
enum { ZONE_BODY, ZONE_HEAD, ZONE_ARMOR, ZONE_WEAK };
struct WeaponDef { const char*name, *model, *mesh; const char*blurb; float dmg, rps, spread, bloom, recoil; int mag, reserve, pellets; float reload; bool autoFire; float zoom, zoomTime, crit, range; int cost; const char*mod, *modText; V3 hip, ads; float kick; };
extern const WeaponDef WD[W_N];
struct Gun { bool owned = false; int up[4] = {}; int mag = 0, res = 0; };
struct GunStats { float dmg, rps, spread, recoil, reload; int mag, reserve; bool mod; };
GunStats statsOf(int w, const Gun&g, int munition);
int  upCost(int w, int track, int level);
extern const char*UPN[4]; extern const char*UPT[4];
struct HeroDef { const char*name, *call, *role, *mesh, *arms; const char*bio; const char*ability, *abilityText; V3 tintA, tintB; V3 glow; float shield, health, speed, jump, abilityCd; int gun, gun2; };
extern const HeroDef HD[H_N];
struct ArmorDef { const char*name, *text; int cost[3]; }; extern const ArmorDef AD[A_NUM];
struct EnemyDef { const char*name, *mesh; float hp, shield, speed, r, h; int score; };
extern const EnemyDef ED[E_N];

struct Cap { V3 a, b; float r; int zone; };
struct Enemy { V3 lastP; float stuckT = 0;
  int type = 0, id = 0; world::Body b; float yaw = 0, hp = 1, maxHp = 1, sh = 0, maxSh = 0, shT = 0; float flash = 0, shFlash = 0, dissolve = 0; bool dead = false; float deadT = 0; V3 fallV; float roll = 0, rollV = 0;
  int state = 0; float st = 0, cd = 0, strafe = 1, strafeT = 0, think = 0, seen = 0, lost = 0, attack = 0, aimPitch = 0, guard = 0; int target = 0, burst = 0; V3 goal; V3 beamDir; float beamT = 0; float link = 0; int shots = 0; float slow = 0, stagger = 0;
  anim::Feet feet; M4 w, pw; std::vector<M4> bones, pbones; M4 gunW, pgunW; bool posed = false; std::vector<Cap> caps; float born = 0; V3 lag; int phase = 0; float seed = 0, voice = 0, burn = 0; };
struct Shot { V3 p, v; float dmg, r, life; int kind; bool foe; V3 col; float size, grav; int bounces; float spin; int target; };  // kind: 0 ember bolt, 1 heavy blast, 2 hammer shell, 3 pulse grenade, 4 missile, 5 mortar, 6 thorn
struct Pod { V3 from, to; float t = 0, dur = 2.6f; int state = 0; float open = 0; std::vector<int> load; float yaw = 0, life = 0; M4 pw; bool has = false; };
struct Pickup { V3 p; int kind; float t = 0, amount = 0; };                          // 0 salvage, 1 ammo, 2 armour patch
struct Ally { int hero = 0; world::Body b; float yaw = 0, pitch = 0, sh = 100, hp = 100, shT = 0, phase = 0, relax = 1, recoil = 0, fireT = 0, burstT = 0, think = 0, down = 0, crouch = 0, flash = 0, shFlash = 0, reload = -1, abil = 20, reviveT = 0; int target = -1, weapon = 0, mag = 30; bool isDown = false; V3 goal; M4 w, pw, gunW, pgunW; M4 bones[16], pbones[16]; anim::Gait gait; bool posed = false; float seenT = 0; int kills = 0; };
struct Player { int hero = 0; world::Body b; float yaw = 0, pitch = 0, eye = 1.68f, sh = 100, hp = 100, shT = 0; float bob = 0, bobAmt = 0, land = 0, crouch = 0, sprint = 0; V2 sway, recoil, recoilV, lookVel; float kick = 0, kickRot = 0, ads = 0, swap = 0, reload = -1, fireT = 0, bloom = 0, melee = -1, throwT = -1, spin = 0, heat = 0, muzzle = 0; int slot = 0, next = -1, slots[2] = {W_HARROW, W_KESTREL}; Gun guns[W_N]; int armor[A_NUM] = {}; int nades = 2; float abil = 0, abilT = 0; int jumps = 0; int salvage = 0; float hurt = 0; V3 hurtDir; float hurtT = 0; bool torch = false, dead = false; float deadT = 0; int shellQ = 0; float stepT = 0; float coyote = 0; bool meleeHit = false; bool reloadFed = false; float scopeSway = 0; float fallV = 0; };

enum Screen { SC_BOOT, SC_TITLE, SC_SELECT, SC_PLAY, SC_ARMORY, SC_PAUSE, SC_SETTINGS, SC_DEAD, SC_WIN, SC_HELP };
struct Input { bool down[256] = {}, hit[256] = {}; float mx = 0, my = 0; int wheel = 0; float cx = 0, cy = 0; bool click = false, held = false; float ax = 0, ay = 0; };
namespace touch { void pointer(int id, int act, float x, float y); void back(); void frame(float dt, Input&in); void draw(); }  // act: 0 down, 1 move, 2 up, 3 release all
struct Settings { float sens = 1.0f, master = 0.8f, music = 0.6f, voice = 0.9f, fov = 74; int quality = 1; bool autoScale = true, vsync = true, invert = false; int difficulty = 1; float scale = 0.67f; int best = 0; int bestScore = 0; bool bob = true, assist = true; };
struct HitMark { float t = 0; int kind = 0; }; struct Dmg { V3 p; float t; char s[12]; int kind; }; struct Feed { std::string s; float t; gfx::Col c; };

struct Game {
  Screen screen = SC_BOOT, back = SC_TITLE; float screenT = 0, time = 0, rt = 0; Settings set; Player pl; std::vector<Ally> allies; std::vector<Enemy> foes; std::vector<Shot> shots; std::vector<Pod> pods; std::vector<Pickup> picks; Rng rng{7}; int nextId = 1;
  int wave = 0, act = 0; float waveT = 0, breakT = 0; bool inWave = false; std::vector<int> queue; int waveTotal = 0, waveKills = 0; float spawnT = 0; float slowmo = 0, slowTarget = 0; float scan = 0; bool scanning = false; float scanTag = 0; int wire = 0; float flash = 0, lightning = 0, nextBolt = 6; float fade = 1; float actFade = 0; int nextAct = -1;
  int score = 0, kills = 0, crits = 0, shotsFired = 0, shotsHit = 0; float runT = 0; int combo = 0; float comboT = 0;
  HitMark mark; std::vector<Dmg> dmg; std::vector<Feed> feed; std::string banner, banner2; float bannerT = 0; std::string caption; float captionT = 0; std::string prompt; float combat = 0, calm = 0;
  int sel = 1, tab = 0, row = 0, armW = 0; float holoYaw = 0; float msgT = 0; std::string msg; bool quit = false; int bossId = -1; float winT = 0; float tip = 0; int menuRow = 0; float dmgScale = 1; bool bot = false; float hitstop = 0; V3 camP; M3 camR; float camFov = 1.2f; float adsZoom = 0; gfx::Frame frame; bool cut = true; float saidLow = 0, saidAmmo = 0; bool saidSeer = false, saidBul = false; float lowT = 0; V3 gaitV; };
extern Game G;
// game.cpp
void newRun(int hero); void updatePlay(float dt, const Input&in); void startWave(int n); V3 eyePos(); void hurtPlayer(float d, V3 from, const char*by); bool buyUp(int w, int track); bool buyArmor(int a); bool buyGun(int w); void equip(int slot, int w); int armorCost(int a); void pushFeed(const std::string&s, gfx::Col c); void banner(const std::string&a, const std::string&b); void speak(audio::Line l); void damageAlly(int i, float d, V3 from); float maxShield(); float maxHealth(); int maxNades(); void drawPlayer(); void drawScene(float dt); void explode(V3 p, float r, float dmg, bool foe, V3 col, int src);
// ai.cpp
void spawnEnemy(int type, V3 p, bool pod); void updateFoes(float dt); void updateAllies(float dt); void updateShots(float dt); void updatePods(float dt); void drawActors(); bool damageFoe(Enemy&e, float d, int zone, V3 p, V3 dir, int src); struct FoeHit { int i = -1; float t = 1e9f; int zone = 0; V3 p; }; FoeHit rayFoes(V3 o, V3 d, float maxT, int skip = -1); void poseFoe(Enemy&e, float dt); Enemy*foeById(int id); V3 targetPos(int t); void fireShot(const Shot&s); void stagger(Enemy&e, float amt, V3 push);
void drawHero(int hero, V3 p, float yaw, float time, int armorTier, int weapon, int parts, float dissolve, M4*cache);
// ui.cpp
void uiFrame(float dt, Input&in);
bool uiWantsCursor();
void saveSettings(); void loadSettings();
extern std::string gRoot;
