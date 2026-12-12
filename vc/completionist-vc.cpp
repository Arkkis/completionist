// completionist-vc.cpp -- the 100% checklist for GTA Vice City 1.0: what is left for 100%, a page of the pause menu.
// Unfinished rows first, finished ones green at the bottom. Beside coopvc.asi a co-op guest shows the host's progress.
#include "../src/patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ---- the 1.0 exe ----
static const uint32_t ENTRY_10 = 0x267BF0;	// AddressOfEntryPoint of 1.0

struct CRGBA { uint8_t r, g, b, a; };

#define VAR(type, addr) (*(type*)(addr))
static int32_t ScriptVar(int n) { return ((int32_t*)0x821280)[n]; }	// CTheScripts::ScriptSpace
#define PACKAGES		VAR(int32_t, 0x94AD28 + 0xA8)	// CWorld::Players[0].m_nCollectedPackages
#define USJ_FOUND		VAR(int32_t, 0x974B48)	// CStats::NumberOfUniqueJumpsFound
#define RAMPAGES		VAR(int32_t, 0x974C08)	// CStats::NumberKillFrenziesPassed
#define PROPERTIES		VAR(int32_t, 0x978E08)	// CStats::NumPropertyOwned
#define PARAMEDIC		VAR(int32_t, 0x978DB8)	// CStats::HighestLevelAmbulanceMission
#define FIREFIGHTER		VAR(int32_t, 0x975310)	// CStats::HighestLevelFireMission
#define VIGILANTE		VAR(int32_t, 0x94DD60)	// CStats::HighestLevelVigilanteMission
#define PROGRESS_MADE	VAR(float, 0x9B6CDC)
#define PROGRESS_TOTAL	VAR(float, 0x974B0C)
static int32_t *const carTypesCollected = (int32_t*)0x7D52F8;	// CGarages::CarTypesCollected[4]
#define SCREEN_W		VAR(int32_t, 0x9B48D8 + 4)	// RsGlobal.maximumWidth
#define SCREEN_H		VAR(int32_t, 0x9B48D8 + 8)

static void (*const PrintString)(float, float, wchar_t*) = (void(*)(float, float, wchar_t*))0x551040;
static void (*const SetScale)(float, float) = (void(*)(float, float))0x550230;
static void (*const SetColor)(CRGBA*) = (void(*)(CRGBA*))0x550170;
static void (*const Draw2DPolygon)(float, float, float, float, float, float, float, float, const CRGBA*) =
	(void(*)(float, float, float, float, float, float, float, float, const CRGBA*))0x578520;
static void (*const SetPropOn)(void) = (void(*)(void))0x550020;
static void (*const SetFontStyle)(short) = (void(*)(short))0x54FFE0;
static void (*const SetBackgroundOff)(void) = (void(*)(void))0x5500D0;
static void (*const SetCentreOff)(void) = (void(*)(void))0x550110;
static void (*const SetWrapx)(float) = (void(*)(float))0x550100;
static void (*const SetJustifyOff)(void) = (void(*)(void))0x550140;
static void (*const SetRightJustifyOn)(void) = (void(*)(void))0x550060;
static void (*const SetRightJustifyOff)(void) = (void(*)(void))0x550040;
static void (*const SetRightJustifyWrap)(float) = (void(*)(float))0x54FFD0;
static void (*const SetDropColor)(CRGBA*) = (void(*)(CRGBA*))0x54FF30;
static void (*const SetDropShadowPosition)(short) = (void(*)(short))0x54FF20;
static void (*const AsciiToUnicode)(const char*, wchar_t*) = (void(*)(const char*, wchar_t*))0x552500;

// ---- the rows (the same as re3-dl's pause-menu page) ----
static const short storyFlags[] = {
	224,225,226,227,229,230,231,232,233,235,236,237,238,239,242,244,245,246,248,249,250,251,254,255,257,258,259,260,266,267,
	268,272,273,269,270,275,276,277,279,280,281,282,284,285,286,288,289,290,298,299,300,301,302,308,309,310 };
static const struct { const char *name; short flag; const char *where; } oneOffs[] = {	// where: the navigation zone of its start
	{ "HOTRING", 1597, "DOWNTOWN" }, { "BLOODRING", 1598, "DOWNTOWN" }, { "DIRTRING", 55, "DOWNTOWN" },
	{ "RIFLE RANGE", 108, "DOWNTOWN" }, { "TRIAL BY DIRT", 363, "DOWNTOWN" }, { "TEST TRACK", 364, "DOWNTOWN" },
	{ "PCJ PLAYGROUND", 339, "VICE POINT" }, { "CONE CRAZY", 351, "OCEAN BEACH" }, { "RC RAIDER PICKUP", 398, "ESCOBAR INTL" },
	{ "RC BANDIT RACE", 8241, "VICE POINT" }, { "RC BARON RACE", 8485, "VICE POINT" },
	{ "CHOPPER CHECKPOINT", 1584, "DOWNTOWN" }, { "CHOPPER CHECKPOINT", 1585, "OCEAN BEACH" },
	{ "CHOPPER CHECKPOINT", 1586, "VICE POINT" }, { "CHOPPER CHECKPOINT", 1587, "LITTLE HAITI" },
	{ "DISTRIBUTION", 612, "LITTLE HAITI" }, { "CHECKPOINT CHARLIE", 607, "VICEPORT" },
};
#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int Bits(uint32_t v) { int n = 0; for(; v; v &= v - 1) n++; return n; }

// Sunshine Autos' four import lists (CGarages::CarTypesCollected[list], bit i = the list's car i, as the board in the garage)
static const char *const importCars[4][6] = {
	{ "LANDSTALKER", "IDAHO", "ESPERANTO", "STALLION", "RANCHER", "BLISTA COMPACT" },
	{ "SABRE", "VIRGO", "SENTINEL", "STRETCH", "WASHINGTON", "ADMIRAL" },
	{ "CHEETAH", "INFERNUS", "BANSHEE", "PHOENIX", "COMET", "STINGER" },
	{ "VOODOO", "CUBAN HERMES", "CADDY", "BAGGAGE HANDLER", "MR WHOOPEE", "PIZZA BOY" },
};
enum { VEH_LISTS = 4, VEH_CARS = 6, VEH_ROW = COUNT(oneOffs) + 6 };	// VEH_ROW: the imports' row of OwnRow
static uint32_t OwnMask(int list) { return (uint32_t)carTypesCollected[list] & 0x3F; }

static const char*
OwnRow(int row, int *done, int *total, const char **where)
{
	*where = nullptr;
	if(row == 0){
		*total = COUNT(storyFlags);
		*done = 0;
		for(short f : storyFlags) *done += ScriptVar(f) != 0;
		return "STORY MISSIONS";
	}
	if(row >= 1 && row <= COUNT(oneOffs)){
		*total = 1;
		*done = ScriptVar(oneOffs[row-1].flag) != 0;
		*where = oneOffs[row-1].where;
		return oneOffs[row-1].name;
	}
	row -= COUNT(oneOffs);
	switch(row){
	case 1: *total = 100; *done = Clamp(PACKAGES, 0, 100); return "HIDDEN PACKAGES";
	case 2: *total = 36; *done = Clamp(USJ_FOUND, 0, 36); return "UNIQUE STUNT JUMPS";
	case 3: *total = 35; *done = Clamp(RAMPAGES, 0, 35); return "RAMPAGES";
	case 4: *total = 15; *done = Clamp(ScriptVar(1531), 0, 15); return "STORES ROBBED";
	case 5: *total = 6; *done = 0; for(int f = 1588; f <= 1593; f++) *done += ScriptVar(f) != 0; return "SUNSHINE AUTOS RACES";
	case 6: *total = 24; *done = 0; for(int g = 0; g < VEH_LISTS; g++) *done += Bits(OwnMask(g)); return "SUNSHINE AUTOS IMPORTS";
	case 7: *total = 15; *done = Clamp(PROPERTIES, 0, 15); return "PROPERTIES";
	case 8: *total = 12; *done = Clamp(PARAMEDIC, 0, 12); return "PARAMEDIC LEVEL (ONE GO)";
	case 9: *total = 12; *done = Clamp(FIREFIGHTER, 0, 12); return "FIREFIGHTER LEVEL (ONE GO)";
	case 10: *total = 12; *done = Clamp(VIGILANTE, 0, 12); return "VIGILANTE LEVEL (ONE GO)";
	case 11: *total = 100; *done = Clamp(ScriptVar(369), 0, 100); return "TAXI FARES (IN TOTAL)";
	case 12: *total = 1; *done = ScriptVar(389) != 0; *where = "PIZZA BIKE"; return "PIZZA BOY 10 LEVELS (ONE GO)";
	}
	return nullptr;
}

// ---- co-op: an extra of coopvc.asi (include/coop_plugin.h, its docs/PLUGINS.md) ----
// The guest runs no mission script, so its own counts mean nothing: the host sends its counts and percentage in a block of the
// state packet (twice a second: a lost packet is made good by the next), and a guest with them shows the host's checklist.
// Without co-op, or the other player lacking this plugin, each side shows its own game.
#include "../include/coop_plugin.h"
enum { FEATURE_BIT = 16, BLOCK_TAG = 128, BLOCK_ROWS = 40, SEND_MS = 500 };
static const CoopApi *coop;
static int32_t coopId = -1;
static struct { bool valid; int n; uint8_t done[BLOCK_ROWS]; float percent; bool masks; uint8_t mask[VEH_LISTS]; bool stunts; uint64_t stuntMask; } hostRows;

// the unique stunt jumps: where each starts (main.scm's order) and which are done (the script's flag after the jump counter)
static const float usjStart[][2] = {
	{ -1487.78f, -1044.55f }, { -1352.69f, -755.212f }, { -1216.49f, -911.833f }, { -1252.14f, -1054.69f }, { -1551.69f, -1075.67f }, { -1595.71f, -1272.88f },
	{ -1553.34f, -1230.95f }, { -1340.02f, -998.257f }, { 24.721f, 897.801f }, { 317.205f, -223.201f }, { -674.345f, 1162.42f }, { -529.84f, 830.062f },
	{ -839.022f, 1153.53f }, { -312.447f, 1109.2f }, { -1011.58f, -30.098f }, { -942.702f, -114.506f }, { -900.789f, 260.804f }, { -1041.9f, -569.323f },
	{ 208.993f, -963.672f }, { 46.115f, -964.415f }, { 435.854f, -334.321f }, { 110.481f, -1230.6f }, { 7.435f, -1245.9f }, { 9.103f, -1326.51f },
	{ -321.028f, -1379.5f }, { -321.028f, -1276.59f }, { 218.05f, -1152.0f }, { 259.056f, -945.833f }, { 444.5f, -118.4f }, { 284.473f, -494.114f },
	{ 370.79f, -709.863f }, { 461.589f, -522.23f }, { 454.105f, -504.736f }, { 460.91f, -383.362f }, { 259.041f, -480.608f }, { -346.818f, -290.741f },
};
static const int USJ_BASE = 794;
static uint64_t
OwnStuntMask(void)
{
	uint64_t m = 0;
	for(int i = 0; i < COUNT(usjStart); i++) if(ScriptVar(USJ_BASE + 1 + i)) m |= 1ull << i;
	return m;
}

static bool
AsGuest(void)
{
	return coop && coopId >= 0 && coop->role() == COOP_ROLE_GUEST && coop->peerHasMe(coopId) && hostRows.valid;
}

static const char*
Row(int row, int *done, int *total, const char **where)
{
	const char *name = OwnRow(row, done, total, where);	// the names and totals are the game's: the same on both sides
	if(name && AsGuest()) *done = row < hostRows.n ? hostRows.done[row] : 0;
	return name;
}

// which cars of a list are in: the host's on a guest (a host with the version 1 block sends no masks: none shown)
static uint32_t
Mask(int list)
{
	if(AsGuest()) return hostRows.masks ? hostRows.mask[list] : 0;
	return OwnMask(list);
}

static float
OwnPercent(void)
{
	return PROGRESS_TOTAL > 0 ? PROGRESS_MADE * 100.0f / PROGRESS_TOTAL : 0;
}

// test: a few cars marked in (P100_FAKE=1), at the first pause menu or the first co-op block sent, whichever comes first
static bool testFake;
static void
TestFake(void)
{
	if(!testFake) return;
	testFake = false;
	carTypesCollected[0] |= 0x0B;	// Landstalker, Idaho, Stallion
	carTypesCollected[2] |= 0x05;	// Cheetah, Banshee
	Log("test: vehicles marked in");
}

static int32_t COOP_PLUGIN_CALL
FillBlock(uint8_t *out, int32_t cap)
{
	static uint32_t last;
	if(coop->role() != COOP_ROLE_HOST) return 0;
	TestFake();
	uint32_t now = coop->nowMs();
	if(last && (int32_t)(now - last) < SEND_MS) return 0;
	int n = 0, done, total;
	const char *where;
	while(n < BLOCK_ROWS && OwnRow(n, &done, &total, &where)) n++;
	int len = 2 + n + 2 + VEH_LISTS + 5;
	if(len > cap) return 0;
	last = now;
	uint16_t pct = (uint16_t)(OwnPercent() * 100.0f);
	out[0] = 3;	// this block's version: 1 had no import masks, 2 no stunt jumps
	out[1] = (uint8_t)n;
	for(int i = 0; i < n; i++){
		OwnRow(i, &done, &total, &where);
		out[2 + i] = (uint8_t)Clamp(done, 0, 255);
	}
	memcpy(out + 2 + n, &pct, 2);
	for(int g = 0; g < VEH_LISTS; g++) out[2 + n + 2 + g] = (uint8_t)OwnMask(g);	// the cars of each import list
	uint64_t usj = OwnStuntMask();	// the stunt jumps done, for the guest's radar finder (36 bits)
	for(int b = 0; b < 5; b++) out[2 + n + 2 + VEH_LISTS + b] = (uint8_t)(usj >> 8 * b);
	return len;
}

static void COOP_PLUGIN_CALL
ApplyBlock(const uint8_t *data, int32_t len)
{
	if(len < 2 || (data[0] < 1 || data[0] > 3) || data[1] > BLOCK_ROWS || len < 2 + data[1] + 2) return;
	if(!hostRows.valid) Log("the host's checklist arrived: %d rows", data[1]);
	hostRows.n = data[1];
	memcpy(hostRows.done, data + 2, hostRows.n);
	uint16_t pct;
	memcpy(&pct, data + 2 + hostRows.n, 2);
	hostRows.percent = pct / 100.0f;
	hostRows.masks = data[0] >= 2 && len >= 2 + hostRows.n + 2 + VEH_LISTS;
	if(hostRows.masks) memcpy(hostRows.mask, data + 2 + hostRows.n + 2, VEH_LISTS);
	hostRows.stunts = data[0] >= 3 && len >= 2 + hostRows.n + 2 + VEH_LISTS + 5;
	if(hostRows.stunts){
		hostRows.stuntMask = 0;
		for(int b = 0; b < 5; b++) hostRows.stuntMask |= (uint64_t)data[2 + hostRows.n + 2 + VEH_LISTS + b] << 8 * b;
	}
	hostRows.valid = true;
}

static void COOP_PLUGIN_CALL
LinkEvent(int32_t event)
{
	if(event == COOP_LINK_LOST || event == COOP_LINK_ROLE_NONE) hostRows.valid = false;
}

extern "C" __declspec(dllexport) void COOP_PLUGIN_CALL
CoopPluginInit(CoopPluginApiFn api)
{
	coop = api(COOP_PLUGIN_INTERFACE);
	if(!coop){
		Log("co-op serves no interface %d: each side shows its own checklist", COOP_PLUGIN_INTERFACE);
		return;
	}
	static CoopPluginDesc desc;
	desc.interfaceVersion = COOP_PLUGIN_INTERFACE;
	desc.size = sizeof(desc);
	desc.name = "completionist-vc";
	desc.featureBit = FEATURE_BIT;
	desc.blockTag = BLOCK_TAG;
	desc.link = LinkEvent;
	desc.fillBlock = FillBlock;
	desc.applyBlock = ApplyBlock;
	coopId = coop->registerPlugin(&desc);
	Log(coopId >= 0 ? "co-op extra registered: a guest shows the host's checklist" : "co-op refused the extra (its log says why): own checklist on each side");
}

// ---- the radar finders: when the player is near an uncollected hidden package, an undone unique stunt jump or a rampage not
// yet passed, a circle on the radar marks the area it is in (not the spot: a centre moved off it by a hash of its position, the
// same every time). Each kind turns on and off on the menu's RADAR FINDERS page; all on at every start, nothing saved.
// On a co-op guest the pickups are the host's (co-op mirrors them) and the stunt jumps done are the host's (our block).
enum { FIND_PACKAGE, FIND_STUNT, FIND_RAMPAGE, FINDERS_N };
static bool finderOn[FINDERS_N] = { true, true, true };
static const char *const finderNames[FINDERS_N] = { "HIDDEN PACKAGE FINDER", "STUNT JUMP FINDER", "RAMPAGE FINDER" };
static const CRGBA finderColor[FINDERS_N] = { { 0, 200, 255, 100 }, { 255, 0, 200, 110 }, { 255, 80, 0, 110 } };
static const float HINT_RADIUS = 40.0f;
struct V2 { float x, y; };
#pragma pack(push, 1)
struct Pickup { float pos[3]; uint8_t pad0[0x22 - 12]; int16_t model; uint8_t pad1[0x2E - 0x24]; uint8_t type, removed; uint8_t pad2[0x34 - 0x30]; };
#pragma pack(pop)
static_assert(sizeof(Pickup) == 0x34, "CPickup");
static Pickup *const pickups = (Pickup*)0x945D30;	// CPickups::aPickUps
enum { NUM_PICKUPS = 336, PICKUP_COLLECTABLE1 = 6, MODEL_KILLFRENZY = 383 };
#define PLAYER_PED		VAR(uint8_t*, 0x94AD28)	// CWorld::Players[0].m_pPed
#define CUTSCENE_RUNNING	VAR(bool, 0xA10AB2)	// CCutsceneMgr::ms_running
#define RADAR_ORIGIN_X	VAR(float, 0x704734)	// CRadar::vec2DRadarOrigin
#define RADAR_ORIGIN_Y	VAR(float, 0x704738)
#define RADAR_SIN		VAR(float, 0x70483C)	// CRadar::cachedSin, cachedCos: the radar turns with the camera
#define RADAR_COS		VAR(float, 0x704840)
#define RADAR_RANGE		VAR(float, 0x974BEC)	// CRadar::m_radarRange

// the area's centre: up to 38 m from the thing, in a direction and at a distance from a hash of where it is
static V2
HintCentre(float x, float y)
{
	uint32_t h = (uint32_t)(int32_t)(x * 7.0f) * 2654435761u ^ (uint32_t)(int32_t)(y * 13.0f) * 40503u;
	float ang = (h % 360) * 3.14159265f / 180.0f, off = (HINT_RADIUS - 2.0f) * sqrtf((h / 360 % 1000) / 1000.0f);
	return V2{ x + cosf(ang) * off, y + sinf(ang) * off };
}
// the nearest area of one kind the player stands in: false if none
static bool
Nearest(int kind, const V2 &me, V2 *at)
{
	float best = HINT_RADIUS * HINT_RADIUS;
	bool found = false;
	auto consider = [&](float x, float y){
		V2 c = HintCentre(x, y);
		float d = (c.x - me.x) * (c.x - me.x) + (c.y - me.y) * (c.y - me.y);
		if(d < best){
			best = d;
			*at = c;
			found = true;
		}
	};
	if(kind == FIND_STUNT){
		uint64_t done = AsGuest() ? (hostRows.stunts ? hostRows.stuntMask : 0) : OwnStuntMask();
		for(int i = 0; i < COUNT(usjStart); i++) if(!((done >> i) & 1)) consider(usjStart[i][0], usjStart[i][1]);
		return found;
	}
	for(int i = 0; i < NUM_PICKUPS; i++){
		const Pickup &p = pickups[i];
		if(p.removed) continue;
		if(kind == FIND_PACKAGE ? p.type != PICKUP_COLLECTABLE1 : p.model != MODEL_KILLFRENZY) continue;
		consider(p.pos[0], p.pos[1]);
	}
	return found;
}
// the global an instruction at site reads: the address in its operand, off bytes in
template<class T> static const T *
Operand(uintptr_t site, int off)
{
	return *(T *const *)(site + off);
}
// a world point on the screen, as the radar places it (the exe has these steps in-line): into the radar's turned space, kept
// on its rim, then onto the radar's square at the bottom left
static V2
OnScreen(float x, float y)
{
	float dx = (x - RADAR_ORIGIN_X) / RADAR_RANGE, dy = (y - RADAR_ORIGIN_Y) / RADAR_RANGE, sn = RADAR_SIN, cs = RADAR_COS;
	V2 r = { cs * dx + sn * dy, cs * dy - sn * dx };
	float len = sqrtf(r.x * r.x + r.y * r.y);
	if(len > 1.0f){
		r.x /= len;
		r.y /= len;
	}
	// the exe's own steps (DrawBlips' first copy, 0x4C42E5), each number read through the address its instruction names now:
	// a widescreen fix points those at its own numbers, and the circle then follows the radar it moved and narrowed
	float W = (float)*Operand<int32_t>(0x4C42E5, 2), H = (float)*Operand<int32_t>(0x4C42EB, 1);
	float half = *Operand<float>(0x4C430A, 2), w = W * *Operand<float>(0x4C42F4, 2) * *Operand<float>(0x4C42FA, 2);
	float h = H * *Operand<float>(0x4C432C, 2), t = *Operand<float>(0x4C4334, 2) * h;
	return V2{ r.x * w * half + w * half + *Operand<float>(0x4C4318, 2), t * half + H - *Operand<float>(0x4C4354, 2) * h - r.y * t * half };
}
// a filled circle on the radar, a fan of 20 triangles (each a polygon with two corners the same)
static void
DrawArea(const V2 &c, const CRGBA &col)
{
	V2 mid = OnScreen(c.x, c.y), prev = {};
	for(int k = 0; k <= 20; k++){
		float a = k * 2.0f * 3.14159265f / 20.0f;
		V2 out = OnScreen(c.x + cosf(a) * HINT_RADIUS, c.y + sinf(a) * HINT_RADIUS);
		if(k) Draw2DPolygon(mid.x, mid.y, prev.x, prev.y, out.x, out.y, out.x, out.y, &col);
		prev = out;
	}
}
static int testTp;	// P100_TP=N: the player is put beside a hidden package once the radar has shown N s (the opening drive and the hotel scene show it too: 150)
static void TestTeleport(void);
static uintptr_t prevBlips;
static const uintptr_t SITE_BLIPS = 0x55AB18;	// CHud::Draw's call of CRadar::DrawBlips
// the radar's DrawBlips call (CHud::Draw): the areas first, under the blips
static void __cdecl
RadarHook(void)
{
	TestTeleport();
	uint8_t *ped = PLAYER_PED;
	if(ped && !CUTSCENE_RUNNING && (finderOn[0] || finderOn[1] || finderOn[2])){
		V2 me = { *(float*)(ped + 0x34), *(float*)(ped + 0x38) };	// the ped's matrix (+4): its position
		static bool had[FINDERS_N];
		for(int k = 0; k < FINDERS_N; k++){
			V2 at;
			bool any = finderOn[k] && Nearest(k, me, &at);
			if(any != had[k]) Log("finder: %s %s", finderNames[k], any ? "shows an area" : "shows nothing");
			had[k] = any;
			if(any) DrawArea(at, finderColor[k]);
		}
	}
	((void(__cdecl*)(void))prevBlips)();
}
static void
TestTeleport(void)
{
	static DWORD since;
	if(!testTp || !PLAYER_PED || CUTSCENE_RUNNING){
		since = 0;
		return;
	}
	if(!since) since = GetTickCount();
	DWORD t = GetTickCount() - since;
	if(t < (DWORD)testTp * 1000) return;
	for(int i = 0; i < NUM_PICKUPS; i++){
		const Pickup &p = pickups[i];
		if(p.removed || p.type != PICKUP_COLLECTABLE1) continue;
		float *pos = (float*)(PLAYER_PED + 0x34), *speed = (float*)(PLAYER_PED + 0x70);	// CPhysical::m_vecMoveSpeed
		pos[0] = p.pos[0] + 6.0f;
		pos[1] = p.pos[1];
		pos[2] = p.pos[2] + 1.0f;
		speed[0] = speed[1] = speed[2] = 0;
		if(t > (DWORD)testTp * 1000 + 3000){
			testTp = 0;
			Log("test: player put beside the hidden package at %.0f %.0f %.0f", p.pos[0], p.pos[1], p.pos[2]);
		}
		return;
	}
}

// ---- the menu page: a 100% CHECKLIST row in the pause menu after STATS, leading to the exe's unused page 24 (the PS2's
// second save-failed page, never shown on PC) with the list and a BACK row. Beside coopvc.asi, whose CO-OP row and page 22 go
// in at the first front-end frame, ours goes in when the pause menu first opens: the rows are found by name, and every page a
// moved pause row leads to gets its way back moved with it (BRIEFS, OPTIONS, CO-OP, QUIT). A menu another mod changed is left alone.
#pragma pack(push, 1)
struct MenuRow { int16_t action; char name[8]; int8_t slot, target; uint16_t x, y; uint8_t align, pad; };
struct MenuPage { char name[8]; int8_t prev, parent; MenuRow row[12]; };
#pragma pack(pop)
static_assert(sizeof(MenuRow) == 18 && sizeof(MenuPage) == 0xE2, "the 1.0 menu table");
static MenuPage *const menuPages = (MenuPage*)0x6D8B70;	// aScreens
#define MENU_SCREEN		VAR(int32_t, 0x869630 + 0xF8)	// FrontEndMenuManager.m_nCurrScreen
#define MENU_OPTION		VAR(int32_t, 0x869630 + 0x30)	// m_nCurrOption
static const int PAGE = 24, SUB = 23, PAGE_PAUSE = 32, PAGE_NONE = 33, PAGE_STATS = 0, ACT_CHANGE = 4;
static int subList;	// the page SUB shows: the row of PAGE chosen last, an import list or (VEH_LISTS) the radar finders
static const uintptr_t SITE_DRAW = 0x4A32AD;	// DrawBackground's call of CMenuManager::Draw(1) for the current page, before CFont::DrawFonts
static const uintptr_t FN_TEXT_GET = 0x584F30, DRAW_START = 0x49DF40, DRAW_END = 0x4A212D;	// CText::Get; CMenuManager::Draw's body
static bool pageIn;
static MenuRow backRow;	// the stats page's BACK, as our pages use it
// page SUB's rows for what it shows: an import list has only BACK; the finders a toggle row each (it leads to the stats page,
// and the next draw turns that into the toggle: DrawHook), then BACK
static void
SubRows(void)
{
	MenuPage &v = menuPages[SUB];
	memset(v.row, 0, sizeof(v.row));
	if(subList < VEH_LISTS){
		v.row[0] = backRow;
		return;
	}
	for(int i = 0; i < 3; i++){
		MenuRow t = { ACT_CHANGE, "P100_F0", 0, PAGE_STATS, 45, (uint16_t)(110 + i * 24), 1, 0 };
		t.name[6] += i;
		v.row[i] = t;
	}
	v.row[3] = backRow;
}
static uintptr_t prevDraw;

static bool
SameName(const char *a, const char *b)
{
	return strncmp(a, b, 8) == 0;
}

static void
InsertPage(void)
{
	MenuPage *p = menuPages;
	MenuPage &pause = p[PAGE_PAUSE];
	int at = -1;
	for(int i = 0; i < 12; i++) if(SameName(pause.row[i].name, "FEP_STA")) at = i + 1;
	if(at < 0 || pause.row[11].name[0] || pause.row[11].action || !SameName(p[PAGE].name, "FET_LG") ||
	   !SameName(p[PAGE].row[0].name, "FEC_SVU") || !SameName(p[SUB].name, "FET_SG") || !SameName(p[SUB].row[0].name, "FEC_SVU") || !SameName(p[PAGE_STATS].row[0].name, "FEDS_TB")){
		Log("the menu table is not the original's (another mod changed it): no menu page");
		return;
	}
	for(int i = at; i < 12; i++){	// the pages the rows below lead to: their way back moves down a row with them
		const MenuRow &r = pause.row[i];
		int t = r.target;
		if(r.name[0] && r.action == ACT_CHANGE && t >= 0 && t < PAGE_NONE && t != PAGE_PAUSE && p[t].parent == i) p[t].parent = i + 1;
	}
	memmove(&pause.row[at + 1], &pause.row[at], (11 - at) * sizeof(MenuRow));
	MenuRow r = { ACT_CHANGE, "P100_RW", 0, PAGE, 0, 0, 3, 0 };
	pause.row[at] = r;
	for(int i = at; i < 12; i++) if(i > 0) pause.row[i].x = pause.row[i].y = 0;	// placed under the row above by the draw
	MenuPage &c = p[PAGE];
	MenuRow back = p[PAGE_STATS].row[0];	// the stats page's BACK, at the bottom: to the pause menu on our row
	memset(&c, 0, sizeof(c));
	strcpy(c.name, "P100_PG");
	c.prev = PAGE_NONE;
	c.parent = at;
	// a row per import list, two by two under the percentage, to its page (the exe's unused page 23, the PS2's save-failed
	// page), then BACK
	for(int i = 0; i < VEH_LISTS; i++){
		MenuRow v = { ACT_CHANGE, "P100_V0", 0, SUB, (uint16_t)(i % 2 ? 325 : 45), (uint16_t)(i < 2 ? 98 : 120), 1, 0 };
		v.name[6] += i;
		c.row[i] = v;
	}
	c.row[VEH_LISTS] = back;	// RADAR FINDERS, above BACK: the finders' toggles on page SUB
	memcpy(c.row[VEH_LISTS].name, "P100_FN", 8);
	c.row[VEH_LISTS].action = ACT_CHANGE;
	c.row[VEH_LISTS].target = SUB;
	c.row[VEH_LISTS].y = 342;
	c.row[VEH_LISTS + 1] = back;
	c.row[VEH_LISTS + 1].y = 364;	// under the list, which the import rows pushed down
	MenuPage &v = p[SUB];
	memset(&v, 0, sizeof(v));
	strcpy(v.name, "P100_VP");
	v.prev = PAGE;	// BACK: to our page, on the list's row (set when one is chosen)
	v.parent = 0;
	v.row[0] = back;
	backRow = back;
	pageIn = true;
	Log("menu page in: pause menu row %d, page %d", at, PAGE);
}

// CText::Get, at its calls inside CMenuManager::Draw: our two keys
static wchar_t*
Wide(const char *s, wchar_t *buf)
{
	char a[64];
	strncpy(a, s, sizeof(a) - 1);
	a[sizeof(a) - 1] = 0;
	AsciiToUnicode(a, buf);
	return buf;
}
static wchar_t *__fastcall
TextGetHook(void *text, void*, const char *key)
{
	static wchar_t title[32], rows[VEH_LISTS][48], list[40], finders[32], finderRows[FINDERS_N][48];
	if(key && (SameName(key, "P100_RW") || SameName(key, "P100_PG"))) return Wide("100% CHECKLIST", title);
	if(key && SameName(key, "P100_FN")) return Wide("RADAR FINDERS", finders);
	if(key && strncmp(key, "P100_F", 6) == 0 && key[6] >= '0' && key[6] < '0' + FINDERS_N && !key[7]){
		int i = key[6] - '0';
		char s[48];
		snprintf(s, sizeof(s), "%s: %s", finderNames[i], finderOn[i] ? "ON" : "OFF");
		return Wide(s, finderRows[i]);
	}
	if(key && SameName(key, "P100_VP")){
		char s[40];
		if(subList >= VEH_LISTS) return Wide("RADAR FINDERS", list);
		snprintf(s, sizeof(s), "IMPORTS LIST %d", subList + 1);
		return Wide(s, list);
	}
	if(key && strncmp(key, "P100_V", 6) == 0 && key[6] >= '0' && key[6] < '0' + VEH_LISTS && !key[7]){
		int i = key[6] - '0', done = Bits(Mask(i));
		char s[48];
		if(done >= VEH_CARS) snprintf(s, sizeof(s), "IMPORTS %d: DONE", i + 1);
		else snprintf(s, sizeof(s), "IMPORTS %d: %d OF %d", i + 1, done, VEH_CARS);
		return Wide(s, rows[i]);
	}
	return ((wchar_t *(__fastcall*)(void*, void*, const char*))FN_TEXT_GET)(text, nullptr, key);
}

static void
Text(float x, float y, const char *s)
{
	wchar_t buf[128];
	PrintString(x, y, Wide(s, buf));
}

// the list, between the page's title (top) and its BACK row (bottom)
static void
DrawPage(void)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	struct Line { const char *name; const char *where; int done, total; } lines[40];
	static char names[40][40];
	int n = 0;
	for(int r = 0; n < COUNT(lines); r++){
		Line l;
		l.name = Row(r, &l.done, &l.total, &l.where);
		if(!l.name) break;
		if(r == VEH_ROW) continue;	// the import lists are rows of the page: drawn by the exe
		strncpy(names[n], l.name, sizeof(names[n]) - 1);
		names[n][sizeof(names[n]) - 1] = 0;
		l.name = names[n];
		lines[n++] = l;
	}
	float pct = AsGuest() ? hostRows.percent : OwnPercent();

	// two columns, unfinished rows first
	const float colLeft[2] = { 45*sx, 325*sx }, colW = 260*sx, top = 150*sy, rowH = 13*sy;
	CRGBA white = { 235, 235, 235, 255 }, gold = { 255, 200, 60, 255 }, green = { 90, 200, 90, 255 }, black = { 0, 0, 0, 255 };
	SetBackgroundOff();
	SetPropOn();
	SetCentreOff();
	SetJustifyOff();
	SetWrapx(SCREEN_W);
	SetRightJustifyWrap(0);
	SetDropShadowPosition(1);
	SetDropColor(&black);

	char s[64];
	SetFontStyle(1);
	SetScale(0.5f*sx, 0.9f*sy);
	SetColor(&gold);
	SetRightJustifyOff();
	snprintf(s, sizeof(s), AsGuest() ? "THE HOST'S GAME: %d%% DONE" : "%d%% DONE", (int)pct);
	Text(colLeft[0], 78*sy, s);

	SetScale(0.3f*sx, 0.6f*sy);
	int perCol = (n + 1) / 2, k = 0;
	for(int pass = 0; pass < 2; pass++)
		for(int i = 0; i < n; i++){
			const Line &l = lines[i];
			bool finished = l.done >= l.total;
			if(finished != (pass == 1)) continue;
			float x = colLeft[k / perCol], y = top + (k % perCol) * rowH;
			k++;
			SetColor(finished ? &green : &white);
			SetRightJustifyOff();
			Text(x, y, l.name);
			if(finished) snprintf(s, sizeof(s), "DONE");
			else if(l.where) snprintf(s, sizeof(s), "%s", l.where);
			else snprintf(s, sizeof(s), "%d OF %d", l.done, l.total);
			SetRightJustifyOn();
			Text(x + colW, y, s);
		}
	SetRightJustifyOff();
	SetDropShadowPosition(0);
}

// an import list's page: how many are in, then each car, green DONE when in
static void DrawFindersPage(void);
static void
DrawSubPage(void)
{
	if(subList >= VEH_LISTS){
		DrawFindersPage();
		return;
	}
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	uint32_t m = Mask(subList);
	CRGBA white = { 235, 235, 235, 255 }, gold = { 255, 200, 60, 255 }, green = { 90, 200, 90, 255 }, black = { 0, 0, 0, 255 };
	SetBackgroundOff();
	SetPropOn();
	SetCentreOff();
	SetJustifyOff();
	SetWrapx(SCREEN_W);
	SetRightJustifyWrap(0);
	SetDropShadowPosition(1);
	SetDropColor(&black);
	char s[64];
	SetFontStyle(1);
	SetScale(0.5f*sx, 0.9f*sy);
	SetColor(&gold);
	SetRightJustifyOff();
	snprintf(s, sizeof(s), "%s%d OF %d DELIVERED", AsGuest() ? "THE HOST'S GAME: " : "", Bits(m), VEH_CARS);
	Text(45*sx, 78*sy, s);
	SetScale(0.4f*sx, 0.8f*sy);
	for(int i = 0; i < VEH_CARS; i++){
		bool in = (m >> i) & 1;
		float y = 120*sy + i * 24*sy;
		SetColor(in ? &green : &white);
		SetRightJustifyOff();
		Text(120*sx, y, importCars[subList][i]);
		SetRightJustifyOn();
		Text(520*sx, y, in ? "DONE" : "-");
	}
	SetRightJustifyOff();
	SetDropShadowPosition(0);
}

// the finders' page: the toggles are the exe's rows; what they do, under them
static void
DrawFindersPage(void)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	CRGBA white = { 235, 235, 235, 255 }, black = { 0, 0, 0, 255 };
	SetBackgroundOff();
	SetPropOn();
	SetCentreOff();
	SetJustifyOff();
	SetRightJustifyOff();
	SetWrapx(SCREEN_W);
	SetDropShadowPosition(1);
	SetDropColor(&black);
	SetFontStyle(1);
	SetScale(0.3f*sx, 0.6f*sy);
	SetColor(&white);
	static const char *const help[] = {
		"NEAR SOMETHING NOT YET DONE, A CIRCLE ON",
		"THE RADAR SHOWS THE AREA IT IS IN:",
		"BLUE A HIDDEN PACKAGE, PINK A STUNT JUMP,",
		"ORANGE A RAMPAGE. ALL ARE ON AT EVERY START.",
	};
	for(int i = 0; i < COUNT(help); i++) Text(45*sx, 210*sy + i * 16*sy, help[i]);
	SetDropShadowPosition(0);
}

// test only (P100_SHOW=N): the pause menu opens N s after the game starts (a key sent to the Wine window does not reach this
// game headless), our page 5 s after it shows
#define MENU_STARTUP	VAR(uint8_t, 0x869630 + 0x12)	// m_bStartUpFrontEndRequested: Process opens the pause menu
#define MENU_ACTIVE		VAR(uint8_t, 0x869630 + 0x38)	// m_bMenuActive
static int testOpen, testSub = -1;
static DWORD testPageAt;
static DWORD WINAPI
TestPause(LPVOID)
{
	Sleep(testOpen * 1000);
	for(int i = 0; i < 600 && !pageIn; i++){	// again until it shows (a request during a load or a fade is dropped)
		if(!MENU_ACTIVE){
			MENU_STARTUP = 1;
			Log("test: pause menu requested");
		}
		Sleep(3000);
	}
	return 0;
}
static DWORD testPauseAt;
static bool testFind;	// P100_FIND=1: the finders' page opens (as P100_SUB), and 3 s later its stunt jump row is chosen
static DWORD testFindAt;

// our pages get the big fixed panel of the briefs and map pages (the default is a random, smaller one the
// two columns did not fit) and a dark backing inside it, or a running world shows through (co-op)
static void
Panel(void)
{
	float *bg = (float*)0x8187C8;	// menuBg: topLeft, topRight, bottomLeft, bottomRight (x,y), then old, then mult, same order
	static const float want[8] = { 26, 59, 629, 29, 15, 426, 610, 398 };
	for(int i = 0; i < 8; i++)	// the exe's Translate runs every frame: old + 255 * mult lands on ours
		bg[16 + i] = (want[i] - bg[8 + i]) / 255.0f;
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	CRGBA dark = { 8, 8, 12, 215 };
	Draw2DPolygon(bg[0]*sx, bg[1]*sy, bg[2]*sx, bg[3]*sy, bg[4]*sx, bg[5]*sy, bg[6]*sx, bg[7]*sy, &dark);	// top left, top right, bottom left, bottom right
}


// test only (P100_ALONE=1): the plugin with no other mod (screenshots of what a player gets): the logo and intro movies end as on a key
// press, the game runs without the focus (a headless display has no window manager), and the main menu starts a new game
static bool testAlone;
static DWORD WINAPI
TestAlone(LPVOID)
{
	int last = -1;
	for(;;){
		int s = VAR(int, 0x9B5F08);
		if(s != last) Log("test: game state %d", last = s);
		if(s == 2 || s == 4) InterlockedCompareExchange((LONG*)0x9B5F08, s + 1, s);
		VAR(int, 0x6D59FC) = 1;
		Sleep(20);
	}
}
static void
TestNewGame(void)
{
	static int frames;
	if(!testAlone || VAR(int, 0x9B5F08) != 7 || ++frames != 30) return;	// the main menu, a moment after it shows
	void *dma = (void*)0xA10B8A, *menu = (void*)0x869630;	// DMAudio, FrontEndMenuManager: the exe's menu > New Game, which is in-line code
	((void (__thiscall*)(void*))0x5F9D80)(dma);	// DestroyAllGameCreatedEntities
	((void (__thiscall*)(void*))0x5F9E50)(dma);	// Service
	VAR(uint8_t, 0x869630 + 0x11) = 1;	// m_bShutDownFrontEndRequested
	VAR(uint8_t, 0x869630 + 0x39) = 1;	// m_bWantToRestart
	((void (__thiscall*)(void*, uint8_t))0x5F9CC0)(dma, 0);	// SetEffectsFadeVol
	((void (__thiscall*)(void*, uint8_t))0x5F9C90)(dma, 0);	// SetMusicFadeVol
	for(int i = 0; i < 10; i++) ((float*)0x862460)[i] = 0;	// CStats::FavoriteRadioStationList
	((void (__thiscall*)(void*))0x498E5F)(menu);	// SwitchMenuOnAndOff
	((void (__thiscall*)(void*, uint32_t))0x5F98D0)(dma, VAR(uint32_t, 0x974B2C));	// ResetTimers(CTimer::m_snTimeInMilliseconds)
	Log("test: new game started from the main menu");
}
static uintptr_t frontendIdle;
static void __cdecl
FrontendIdleHook(void)
{
	((void(__cdecl*)(void))frontendIdle)();
	TestNewGame();	// after the front end's frame, as the menu's own New Game happens outside its draw
}
static void __fastcall
DrawHook(void *m, void*, int full)
{
	static bool tried;
	static int lastScreen = -1, lastOption;
	if(pageIn && MENU_SCREEN == PAGE_STATS && lastScreen == SUB && subList >= VEH_LISTS && lastOption >= 0 && lastOption < FINDERS_N){
		finderOn[lastOption] = !finderOn[lastOption];	// a toggle row was chosen: back on it, the finder flipped
		Log("%s %s", finderNames[lastOption], finderOn[lastOption] ? "on" : "off");
		MENU_SCREEN = SUB;
		MENU_OPTION = lastOption;
	}
	if(!tried && MENU_SCREEN == PAGE_PAUSE){	// the first pause menu: co-op's rows are in by then
		tried = true;
		InsertPage();
	}
	if(MENU_SCREEN == PAGE_PAUSE) TestFake();
	if(testOpen && MENU_SCREEN == PAGE_PAUSE){
		if(!testPauseAt) testPauseAt = GetTickCount();
		else if(GetTickCount() - testPauseAt > 5000 && pageIn){
			MENU_SCREEN = PAGE;
			MENU_OPTION = 0;
			VAR(int32_t, 0x869630 + 0x104) = 0;	// as SwitchToNewScreen: m_nMenuFadeAlpha,
			VAR(int32_t, 0x869630 + 0x108) = 0;	// m_nOptionHighlightTransitionBlend (else the highlight stays on the pause row)
			testOpen = 0;
			testPageAt = GetTickCount();
			Log("test: our page opened");
		}
	}
	if(testSub >= 0 && testPageAt && MENU_SCREEN == PAGE && GetTickCount() - testPageAt > 3000){
		MENU_OPTION = testSub;	// as if the row were chosen: the next frame takes it as the list
		if(GetTickCount() - testPageAt > 3500){
			MENU_SCREEN = SUB;
			MENU_OPTION = 0;
			VAR(int32_t, 0x869630 + 0x104) = 0;
			VAR(int32_t, 0x869630 + 0x108) = 0;
			Log("test: vehicle list %d opened", testSub);
			testSub = -1;
		}
	}
	if(pageIn && MENU_SCREEN == PAGE && MENU_OPTION >= 0 && MENU_OPTION <= VEH_LISTS && subList != MENU_OPTION){
		subList = MENU_OPTION;	// the row page SUB is opened from, and BACK there returns to
		menuPages[SUB].parent = subList;
		SubRows();
	}
	lastScreen = MENU_SCREEN;
	lastOption = MENU_OPTION;
	if(testFind && MENU_SCREEN == SUB && subList >= VEH_LISTS){
		if(!testFindAt) testFindAt = GetTickCount();
		else if(GetTickCount() - testFindAt > 3000){
			lastOption = FIND_STUNT;	// as if its row were chosen: the stats page asked, which the next draw turns into the toggle
			MENU_SCREEN = PAGE_STATS;
			testFind = false;
			Log("test: finders page opened, stunt jump row chosen");
		}
	}
	if(pageIn && (MENU_SCREEN == PAGE || MENU_SCREEN == SUB)) Panel();
	((void(__fastcall*)(void*, void*, int))prevDraw)(m, nullptr, full);
	if(pageIn && MENU_SCREEN == PAGE) DrawPage();
	if(pageIn && MENU_SCREEN == SUB) DrawSubPage();
}

// test only (COOP_RES=WxH, set by the co-op runner to its Wine desktop's size): the exe starts in 640x480x16 unless its settings file
// says otherwise, so a capture showed the game in a corner; psSelectDevice's call to RwEngineGetVideoModeInfo (0x642B70) at 0x600EEB
// comes right after its mode choice (0x783EEC, read back at 0x600EF0): the choice becomes the deepest full-screen mode of that size
struct VideoMode { int w, h, depth, flags; };
static uintptr_t modeInfo;
static void __cdecl
ModeInfoHook(VideoMode *vm, int idx)
{
	typedef void (__cdecl *InfoFn)(VideoMode *, int);
	int w, h, best = -1, depth = 0;
	char env[32];
	if(GetEnvironmentVariableA("COOP_RES", env, sizeof(env)) && sscanf(env, "%dx%d", &w, &h) == 2){
		for(int i = 0, n = ((int (__cdecl*)(void))0x642B40)(); i < n; i++){	// RwEngineGetNumVideoModes
			((InfoFn)modeInfo)(vm, i);
			if(vm->w == w && vm->h == h && (vm->flags & 1) && vm->depth > depth){
				best = i;
				depth = vm->depth;
			}
		}
		Log("test: video mode %s %s", env, best < 0 ? "not offered, the game's own stays" : "set");
	}
	if(best >= 0) idx = *(int *)0x783EEC = best;
	((InfoFn)modeInfo)(vm, idx);
}

static void
Init(void)
{
	uint32_t entry = patch::EntryRva();
	if(entry != ENTRY_10){
		Log("not GTA Vice City 1.0 (entry point 0x%X): nothing installed", entry);
		return;
	}
	prevDraw = patch::Call(SITE_DRAW, (void*)DrawHook);
	if(!prevDraw){
		Log("the menu draw call at 0x%X is not a call: another mod changed it, nothing installed", (unsigned)SITE_DRAW);
		return;
	}
	// every CText::Get call of the menu's Draw; one another mod pointed elsewhere keeps that mod's target
	int n = 0;
	for(uintptr_t a = DRAW_START; a < DRAW_END; a++){
		uint8_t *p = (uint8_t*)a;
		if(*p != 0xE8 || a + 5 + *(int32_t*)(p + 1) != FN_TEXT_GET) continue;
		patch::Call(a, (void*)TextGetHook);
		n++;
		a += 4;
	}
#ifdef TESTHOOKS	// test switches: tools/build.sh with TESTHOOKS=1 only, never in a release
	char env[16];
	if(GetEnvironmentVariableA("P100_SHOW", env, sizeof(env)) && atoi(env) > 0){
		testOpen = atoi(env);
		CreateThread(nullptr, 0, TestPause, nullptr, 0, nullptr);
		if(GetEnvironmentVariableA("P100_SUB", env, sizeof(env))) testSub = Clamp(atoi(env), 0, VEH_LISTS - 1);
		if(GetEnvironmentVariableA("P100_FIND", env, sizeof(env)) && atoi(env) > 0){
			testSub = VEH_LISTS;
			testFind = true;
		}
	}
	if(GetEnvironmentVariableA("COOP_RES", env, sizeof(env))) modeInfo = patch::Call(0x600EEB, (void*)ModeInfoHook);
	if(GetEnvironmentVariableA("P100_ALONE", env, sizeof(env)) && atoi(env) > 0){
		testAlone = true;
		frontendIdle = patch::Call(0x4A5BF2, (void*)FrontendIdleHook);	// the app's event handler: call FrontendIdle
		CreateThread(nullptr, 0, TestAlone, nullptr, 0, nullptr);
	}
	if(GetEnvironmentVariableA("P100_FAKE", env, sizeof(env)) && atoi(env) > 0) testFake = true;
	if(GetEnvironmentVariableA("P100_TP", env, sizeof(env)) && atoi(env) > 0) testTp = atoi(env);
#endif
	prevBlips = patch::Call(SITE_BLIPS, (void*)RadarHook);
	if(!prevBlips) Log("the radar's blip call at 0x%X is not a call: another mod changed it, no radar finders", (unsigned)SITE_BLIPS);
	Log("100%% checklist in: menu draw chained to 0x%X, %d text calls", (unsigned)prevDraw, n);
}

BOOL WINAPI
DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if(reason == DLL_PROCESS_ATTACH) Init();
	return TRUE;
}
