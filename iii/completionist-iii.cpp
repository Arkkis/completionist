// completionist-iii.cpp -- the 100% checklist for GTA III 1.0: what is left for 100%, a page of the pause menu.
// Unfinished rows first, finished ones green at the bottom. Beside coop3.asi a co-op guest shows the host's progress.
#include "../src/patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ---- the 1.0 exe ----
static const uint32_t ENTRY_10 = 0x1C1E70;	// AddressOfEntryPoint of 1.0 (1.1 is 0x1C2130, Steam 0x1C6FD0)

struct CRGBA { uint8_t r, g, b, a; };

#define VAR(type, addr) (*(type*)(addr))
static int32_t ScriptVar(int n) { return ((int32_t*)0x74B248)[n]; }	// CTheScripts::ScriptSpace
#define PACKAGES		VAR(int32_t, 0x9412F0 + 0xB4)	// CWorld::Players[0].m_nCollectedPackages
#define USJ_FOUND		VAR(int32_t, 0x885B74)
#define RAMPAGES		VAR(int32_t, 0x8E287C)
#define PARAMEDIC		VAR(int32_t, 0x8F2A04)
#define PROGRESS_MADE	VAR(float, 0x8F6224)
#define PROGRESS_TOTAL	VAR(float, 0x885B2C)
#define CRANE_BITS		VAR(uint32_t, 0x8F6248)	// CCranes::CarsCollectedMilitaryCrane
static int32_t *const carTypesCollected = (int32_t*)0x8E286C;	// CGarages::CarTypesCollected[3]: bit i = car i of the list
#define SCREEN_W		VAR(int32_t, 0x8F4360 + 4)	// RsGlobal.maximumWidth
#define SCREEN_H		VAR(int32_t, 0x8F4360 + 8)

static void (*const PrintString)(float, float, wchar_t*) = (void(*)(float, float, wchar_t*))0x500F50;
static void (*const SetScale)(float, float) = (void(*)(float, float))0x501B80;
static void (*const SetColor)(CRGBA*) = (void(*)(CRGBA*))0x501BD0;
static void (*const SetPropOn)(void) = (void(*)(void))0x501DA0;
static void (*const SetFontStyle)(short) = (void(*)(short))0x501DB0;
static void (*const SetBackgroundOff)(void) = (void(*)(void))0x501CF0;
static void (*const SetCentreOff)(void) = (void(*)(void))0x501CB0;
static void (*const SetWrapx)(float) = (void(*)(float))0x501CC0;
static void (*const SetJustifyOff)(void) = (void(*)(void))0x501C80;
static void (*const SetRightJustifyOn)(void) = (void(*)(void))0x501D50;
static void (*const SetRightJustifyOff)(void) = (void(*)(void))0x501D70;
static void (*const SetRightJustifyWrap)(float) = (void(*)(float))0x501DC0;
static void (*const SetBackGroundOnlyTextOff)(void) = (void(*)(void))0x501D40;
static void (*const SetAlphaFade)(float) = (void(*)(float))0x501DD0;
static void (*const SetDropColor)(CRGBA*) = (void(*)(CRGBA*))0x501DE0;
static void (*const SetDropShadowPosition)(short) = (void(*)(short))0x501E70;
static void (*const AsciiToUnicode)(const char*, wchar_t*) = (void(*)(const char*, wchar_t*))0x5009C0;

// ---- the rows (the same as re3-dl's pause-menu page) ----
static const short storyFlags[] = {
	289,290,291,292,248,249,250,251,252,254,255,256,257,258,259,261,262,263,264,265,267,268,269,270,271,300,279,280,281,
	316,317,318,319,320,329,330,331,332,333,322,323,324,325,326,327,335,336,337,339,340,341,342,349,350,351,352,354,355,
	356,359,360,361,362,363,368 };
static const char *const islandNames[] = { "PORTLAND", "STAUNTON", "SHORESIDE" };
static const struct { const char *name; short flag; int island; } oneOffs[] = {
	{ "DIABLO DESTRUCTION", 409, 0 }, { "MAFIA MASSACRE", 410, 0 }, { "CASINO CALAMITY", 412, 1 }, { "RUMPO RAMPAGE", 411, 2 },
	{ "PATRIOT PLAYGROUND", 378, 0 }, { "A RIDE IN THE PARK", 379, 1 }, { "GRIPPED!", 380, 2 }, { "MULTISTOREY MAYHEM", 381, 1 },
};
#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int Bits(uint32_t v) { int n = 0; for(; v; v &= v - 1) n++; return n; }

// the vehicle lists, each with its own page: the two import-export garages' lists (gaCarsToCollectInCraigsGarages, the
// order of their bits) and the emergency vehicle crane (CCranes::RegisterCarForMilitaryCrane's bits)
static const char *const portlandCars[] = { "SECURICAR", "MOONBEAM", "COACH", "FLATBED", "LINERUNNER", "TRASHMASTER", "PATRIOT",
	"MR WHOOPEE", "BLISTA", "MULE", "YANKEE", "BOBCAT", "DODO", "BUS", "RUMPO", "PONY" };
static const char *const shoresideCars[] = { "SENTINEL", "CHEETAH", "BANSHEE", "IDAHO", "INFERNUS", "TAXI", "KURUMA", "STRETCH",
	"PERENNIAL", "STINGER", "MANANA", "LANDSTALKER", "STALLION", "BF INJECTION", "CABBIE", "ESPERANTO" };
static const char *const craneCars[] = { "FIRETRUCK", "AMBULANCE", "ENFORCER", "FBI CAR", "RHINO", "BARRACKS OL", "POLICE" };
static const struct { const char *name; const char *const *cars; int n; const char *verb; } vehLists[] = {
	{ "PORTLAND IMPORT-EXPORT", portlandCars, COUNT(portlandCars), "DELIVERED" },
	{ "SHORESIDE IMPORT-EXPORT", shoresideCars, COUNT(shoresideCars), "DELIVERED" },
	{ "EMERGENCY VEHICLE CRANE", craneCars, COUNT(craneCars), "DELIVERED" },
};
enum { VEH_LISTS = COUNT(vehLists), VEH_ROW0 = COUNT(oneOffs) + 13 };	// the lists' rows of OwnRow
static uint32_t
OwnMask(int list)
{
	uint32_t m = list < 2 ? (uint32_t)carTypesCollected[list] : CRANE_BITS;
	return m & ((1u << vehLists[list].n) - 1);
}

static const char*
OwnRow(int row, int *done, int *total, const char **where)
{
	static char name[40];
	*where = nullptr;
	if(row == 0){
		*total = COUNT(storyFlags);
		*done = 0;
		for(short f : storyFlags) *done += ScriptVar(f) != 0 || (f == 339 && ScriptVar(342));
		return "STORY MISSIONS";
	}
	if(row >= 1 && row <= COUNT(oneOffs)){
		*total = 1;
		*done = ScriptVar(oneOffs[row-1].flag) != 0;
		*where = islandNames[oneOffs[row-1].island];
		return oneOffs[row-1].name;
	}
	row -= COUNT(oneOffs);
	if(row >= 7 && row < 13){
		bool fire = row < 10;
		int i = (row - 7) % 3;
		*total = 20;
		*done = Clamp(ScriptVar((fire ? 1083 : 1075) + i), 0, 20);
		snprintf(name, sizeof(name), "%s %s (IN TOTAL)", fire ? "FIREFIGHTER" : "VIGILANTE", islandNames[i]);
		return name;
	}
	switch(row){
	case 1: *total = 100; *done = Clamp(PACKAGES, 0, 100); return "HIDDEN PACKAGES";
	case 2: *total = 20; *done = Clamp(USJ_FOUND, 0, 20); return "UNIQUE STUNT JUMPS";
	case 3: *total = 20; *done = Clamp(RAMPAGES, 0, 20); return "RAMPAGES";
	case 4: *total = 12; *done = Clamp(PARAMEDIC, 0, 12); return "PARAMEDIC LEVEL (ONE GO)";
	case 5: *total = 70; *done = Clamp(ScriptVar(1078), 0, 70); return "LIVES SAVED (IN TOTAL)";
	case 6: *total = 100; *done = Clamp(ScriptVar(395), 0, 100); return "TAXI FARES (IN TOTAL)";
	case 13: case 14: case 15:
		*total = vehLists[row - 13].n;
		*done = Bits(OwnMask(row - 13));
		return vehLists[row - 13].name;
	}
	return nullptr;
}

// the unique stunt jumps: where each starts (x, y), and the script global its own mission script sets when it is done
static const int USJ_BASE = 782;	// jump N (from 1) is done once global USJ_BASE+N is set
static const float usjStart[][2] = {
	{ 940.375f, -933.688f }, { 1168.94f, -1156.88f }, { 789.688f, -572.25f }, { 470.688f, -918.375f }, { 1231.81f, -1129.81f },
	{ 1136.56f, -976.812f }, { 1375.75f, -952.125f }, { -1182.44f, 22.1875f }, { -1160.56f, 105.938f }, { 991.688f, -470.375f },
	{ 793.125f, -929.938f }, { 157.562f, -998.188f }, { 271.125f, -607.0f }, { 320.188f, -896.312f }, { -994.75f, 253.562f },
	{ -699.0f, -172.25f }, { -1100.5f, -847.438f }, { -1375.75f, -848.625f }, { -1379.81f, -625.062f }, { -1177.38f, -569.875f },
};
static uint32_t
OwnStuntMask(void)
{
	uint32_t m = 0;
	for(int i = 0; i < COUNT(usjStart); i++) if(ScriptVar(USJ_BASE + 1 + i)) m |= 1u << i;
	return m;
}

// ---- the Dodo flare runs (src/dodo.h): a pair of shop spots beside each safehouse (Portland, Staunton, Shoreside: re3-dl's) ----
struct V2 { float x, y; };
static const float dodoSpot[][3] = {
	{ 845.0f, -325.2f, 8.0f }, { 845.0f, -329.2f, 8.0f }, { 100.0f, -464.0f, 16.0f }, { 100.0f, -468.0f, 16.0f },
	{ -652.0f, -14.0f, 19.0f }, { -648.0f, -14.0f, 19.0f },
};
static const int32_t FLARE_PRICE = 25000;
static const uint32_t dodoModelCol[4] = { 0xF0C818, 0xECECEC, 0xC02018, 0xF07818 };	// III's flat pickup colours: flights body, wing, trim, flare-run body
#define DODO_MODEL_Z 0.7f
#define DODO_MODEL_SCALE 0.8f
#include "../src/dodo.h"

// ---- co-op: an extra of coop3.asi (include/coop_plugin.h, its docs/PLUGINS.md) ----
// The guest runs no mission script, so its own counts mean nothing: the host sends its counts and percentage in a block of the
// state packet (twice a second: a lost packet is made good by the next), and a guest with them shows the host's checklist.
// Without co-op, or the other player lacking this plugin, each side shows its own game.
#include "../include/coop_plugin.h"
enum { FEATURE_BIT = 16, BLOCK_TAG = 128, BLOCK_ROWS = 40, SEND_MS = 500 };
static const CoopApi *coop;
static int32_t coopId = -1;
static struct { bool valid; int n; uint8_t done[BLOCK_ROWS]; float percent; bool masks; uint32_t mask[VEH_LISTS]; bool stunts; uint32_t stuntMask; } hostRows;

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

static bool testFake;
// test: a few vehicles marked in (P100_FAKE=1), at the first pause menu or the first co-op block sent, whichever comes first
static void
TestFake(void)
{
	if(!testFake) return;
	testFake = false;
	carTypesCollected[0] |= 0x2D;	// Securicar, Coach, Flatbed, Trashmaster
	carTypesCollected[1] |= 0x06;	// Cheetah, Banshee
	CRANE_BITS |= 0x13;	// Firetruck, Ambulance, Rhino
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
	int len = 2 + n + 2 + 2 + 2 + 1 + 3 + 1 + DODO_BLOCK;
	if(len > cap) return 0;
	last = now;
	uint16_t pct = (uint16_t)(OwnPercent() * 100.0f);
	out[0] = 3;	// this block's version: 1 had no vehicle masks, 2 no stunt jumps
	out[1] = (uint8_t)n;
	for(int i = 0; i < n; i++){
		OwnRow(i, &done, &total, &where);
		out[2 + i] = (uint8_t)Clamp(done, 0, 255);
	}
	memcpy(out + 2 + n, &pct, 2);
	uint16_t m0 = (uint16_t)OwnMask(0), m1 = (uint16_t)OwnMask(1);	// the vehicles of each list: two garages, the crane
	memcpy(out + 2 + n + 2, &m0, 2);
	memcpy(out + 2 + n + 4, &m1, 2);
	out[2 + n + 6] = (uint8_t)OwnMask(2);
	uint32_t usj = OwnStuntMask();	// the stunt jumps done, for the guest's radar finder (20 bits)
	out[2 + n + 7] = (uint8_t)usj;
	out[2 + n + 8] = (uint8_t)(usj >> 8);
	out[2 + n + 9] = (uint8_t)(usj >> 16);
	out[2 + n + 10] = 1;	// the Dodo part's version (after version 3's bytes: an older guest reads up to them and ignores the rest)
	DodoFill(out + 2 + n + 11);
	return len;
}

static void COOP_PLUGIN_CALL
ApplyBlock(const uint8_t *data, int32_t len)
{
	if(len < 2 || data[0] < 1 || data[0] > 3 || data[1] > BLOCK_ROWS || len < 2 + data[1] + 2) return;
	if(!hostRows.valid) Log("the host's checklist arrived: %d rows", data[1]);
	hostRows.n = data[1];
	memcpy(hostRows.done, data + 2, hostRows.n);
	uint16_t pct;
	memcpy(&pct, data + 2 + hostRows.n, 2);
	hostRows.percent = pct / 100.0f;
	const uint8_t *m = data + 2 + hostRows.n + 2;
	hostRows.masks = data[0] >= 2 && len >= 2 + hostRows.n + 2 + 5;
	if(hostRows.masks){
		uint16_t m0, m1;
		memcpy(&m0, m, 2);
		memcpy(&m1, m + 2, 2);
		hostRows.mask[0] = m0;
		hostRows.mask[1] = m1;
		hostRows.mask[2] = m[4];
	}
	hostRows.stunts = data[0] >= 3 && len >= 2 + hostRows.n + 2 + 5 + 3;
	if(hostRows.stunts) hostRows.stuntMask = m[5] | m[6] << 8 | (uint32_t)m[7] << 16;
	if(data[0] >= 3 && len >= 2 + hostRows.n + 10 + 1 + DODO_BLOCK && m[8] == 1) DodoApply(m + 9);
	else DodoHostLost();	// a host without the Dodo part: none shown
	hostRows.valid = true;
}

static void COOP_PLUGIN_CALL
LinkEvent(int32_t event)
{
	if(event == COOP_LINK_LOST || event == COOP_LINK_ROLE_NONE){
		hostRows.valid = false;
		DodoHostLost();
	}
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
	desc.name = "completionist-iii";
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
// same every time). Each kind turns on and off on the menu's RADAR FINDERS page; all on at every start, nothing saved. The page's
// last row shows or hides the Dodo flare runs (src/dodo.h), whose flights bought are kept with the save either way.
// On a co-op guest the pickups are the host's (co-op mirrors them) and the stunt jumps done are the host's (our block).
enum { FIND_PACKAGE, FIND_STUNT, FIND_RAMPAGE, FIND_DODO, FINDERS_N, CIRCLES = FIND_DODO };
static bool finderOn[FINDERS_N] = { true, true, true, true };
static const char *const finderNames[FINDERS_N] = { "HIDDEN PACKAGE FINDER", "STUNT JUMP FINDER", "RAMPAGE FINDER", "DODO FLARE RUNS" };
static const CRGBA finderColor[CIRCLES] = { { 0, 200, 255, 100 }, { 255, 0, 200, 110 }, { 255, 80, 0, 110 } };
static const float HINT_RADIUS = 40.0f;
struct Pickup { uint8_t type, removed; uint16_t quantity; void *object; uint32_t timer; int16_t model; uint16_t index; float pos[3]; };
static_assert(sizeof(Pickup) == 0x1C, "CPickup");
static Pickup *const pickups = (Pickup*)0x878C98;	// CPickups::aPickUps
enum { NUM_PICKUPS = 336, PICKUP_COLLECTABLE1 = 5, MODEL_KILLFRENZY = 1392 };
#define PLAYER_PED		VAR(uint8_t*, 0x9412F0)	// CWorld::Players[0].m_pPed
#define CUTSCENE_RUNNING	VAR(bool, 0x95CCF5)	// CCutsceneMgr::ms_running
static void (__cdecl *const WorldToRadar)(V2&, const V2&) = (void(__cdecl*)(V2&, const V2&))0x4A50D0;	// CRadar::TransformRealWorldPointToRadarSpace
static float (__cdecl *const LimitRadarPoint)(V2&) = (float(__cdecl*)(V2&))0x4A4F30;
static void (__cdecl *const RadarToScreen)(V2&, const V2&) = (void(__cdecl*)(V2&, const V2&))0x4A5040;	// CRadar::TransformRadarPointToScreenSpace
static void (__cdecl *const SetVertices)(float, float, float, float, float, float, float, float, const CRGBA*, const CRGBA*, const CRGBA*, const CRGBA*) =
	(void(__cdecl*)(float, float, float, float, float, float, float, float, const CRGBA*, const CRGBA*, const CRGBA*, const CRGBA*))0x51F070;	// CSprite2d::SetVertices
static int (__cdecl *const RenderStateSet)(int, uintptr_t) = (int(__cdecl*)(int, uintptr_t))0x5A43C0;	// RwRenderStateSet
static int (__cdecl *const Im2DRenderPrimitive)(int, void*, int) = (int(__cdecl*)(int, void*, int))0x5A4430;	// RwIm2DRenderPrimitive
static void *const spriteVertices = (void*)0x6E9168;	// CSprite2d::maVertices
enum { RS_TEXTURERASTER = 1, RS_ZTEST = 6, RS_SHADEMODE = 7, RS_ZWRITE = 8, RS_VERTEXALPHA = 12, PRIM_TRIFAN = 5 };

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
		uint32_t done = AsGuest() ? (hostRows.stunts ? hostRows.stuntMask : 0) : OwnStuntMask();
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
static V2
OnScreen(float x, float y)
{
	V2 w = { x, y }, r, s;
	WorldToRadar(r, w);
	LimitRadarPoint(r);
	RadarToScreen(s, r);
	return s;
}
// a filled circle on the radar, a fan of 20 triangles (each a quad with two corners the same)
static void
DrawArea(const V2 &c, const CRGBA &col)
{
	V2 mid = OnScreen(c.x, c.y), prev = {};
	for(int k = 0; k <= 20; k++){
		float a = k * 2.0f * 3.14159265f / 20.0f;
		V2 out = OnScreen(c.x + cosf(a) * HINT_RADIUS, c.y + sinf(a) * HINT_RADIUS);
		if(k){
			SetVertices(mid.x, mid.y, prev.x, prev.y, out.x, out.y, out.x, out.y, &col, &col, &col, &col);
			Im2DRenderPrimitive(PRIM_TRIFAN, spriteVertices, 4);
		}
		prev = out;
	}
}
static DWORD testHudAt;	// when the radar first showed (the tests')
static int testTp;	// P100_TP=1: the player is put beside a hidden package once the radar has shown 5 s
static void TestTeleport(void);
static uintptr_t prevBlips;
static const uintptr_t SITE_BLIPS = 0x508499;	// CHud::Draw's call of CRadar::DrawBlips
// the radar's DrawBlips call (CHud::Draw): the areas first, under the blips
static void __cdecl
RadarHook(void)
{
	TestTeleport();
	if(!testHudAt) testHudAt = GetTickCount();
	uint8_t *ped = PLAYER_PED;
	if(ped && !CUTSCENE_RUNNING){
		V2 me = { *(float*)(ped + 0x34), *(float*)(ped + 0x38) };	// the ped's matrix (+4): its position
		V2 at[CIRCLES];
		bool any[CIRCLES], drew = false;
		static bool had[CIRCLES];
		for(int k = 0; k < CIRCLES; k++){
			any[k] = finderOn[k] && Nearest(k, me, &at[k]);
			if(any[k] != had[k]) Log("finder: %s %s", finderNames[k], any[k] ? "shows an area" : "shows nothing");
			had[k] = any[k];
		}
		for(int k = 0; k < CIRCLES; k++){
			if(!any[k]) continue;
			if(!drew){
				RenderStateSet(RS_TEXTURERASTER, 0);
				RenderStateSet(RS_SHADEMODE, 1);
				RenderStateSet(RS_ZTEST, 0);
				RenderStateSet(RS_ZWRITE, 0);
				RenderStateSet(RS_VERTEXALPHA, 1);
				drew = true;
			}
			DrawArea(at[k], finderColor[k]);
		}
		if(drew){
			RenderStateSet(RS_ZTEST, 1);
			RenderStateSet(RS_ZWRITE, 1);
			RenderStateSet(RS_SHADEMODE, 2);
			RenderStateSet(RS_VERTEXALPHA, 0);
		}
		DodoPrices();
	}
	((void(__cdecl*)(void))prevBlips)();
	if(ped && !CUTSCENE_RUNNING && dodoShown){	// the shops, flares and plane over the blips: a shop beside a safehouse is not hidden under its icon
		RenderStateSet(RS_TEXTURERASTER, 0);
		RenderStateSet(RS_SHADEMODE, 1);
		RenderStateSet(RS_ZTEST, 0);
		RenderStateSet(RS_ZWRITE, 0);
		RenderStateSet(RS_VERTEXALPHA, 1);
		DodoRadar(9.0f * SCREEN_H / 448.0f);
		RenderStateSet(RS_ZTEST, 1);
		RenderStateSet(RS_ZWRITE, 1);
		RenderStateSet(RS_SHADEMODE, 2);
		RenderStateSet(RS_VERTEXALPHA, 0);
	}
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
	if(t < 5000) return;
	for(int i = 0; i < NUM_PICKUPS; i++){
		const Pickup &p = pickups[i];
		if(p.removed || p.type != PICKUP_COLLECTABLE1) continue;
		float *pos = (float*)(PLAYER_PED + 0x34), *speed = (float*)(PLAYER_PED + 0x70);	// CPhysical::m_vecMoveSpeed
		pos[0] = p.pos[0] + 6.0f;
		pos[1] = p.pos[1];
		pos[2] = p.pos[2] + 1.0f;
		speed[0] = speed[1] = speed[2] = 0;
		if(t > 8000){
			testTp = 0;
			Log("test: player put beside the hidden package at %.0f %.0f %.0f", p.pos[0], p.pos[1], p.pos[2]);
		}
		return;
	}
}

// ---- the menu page: a 100% CHECKLIST row in the pause menu after STATS, leading to the exe's unused page 22 (the PS2's
// save-failed page, never shown on PC) with the list and a BACK row. Beside coop3.asi, whose CO-OP row and page go in first
// (at the first front-end frame or game frame), ours goes in when the pause menu first opens: the rows are found by name, and every page a moved
// pause row leads to gets its way back moved with it (QUIT, CO-OP). A menu another mod changed is left alone (logged).
struct MenuRow { int32_t action; char name[8]; int32_t slot, target; };
struct MenuPage { char name[8]; int32_t shown, prev[2], parent[2]; MenuRow row[18]; };
static MenuPage *const menuPages = (MenuPage*)0x611930;	// aScreens
#define MENU_SCREEN		VAR(int32_t, 0x8F59D8 + 0x548)	// m_nCurrScreen
#define MENU_OPTION		VAR(int32_t, 0x8F59D8 + 0x54C)	// m_nCurrOption
#define START_FRONTEND	VAR(bool, 0x95CCF4)	// CMenuManager::m_bStartUpFrontEndRequested
static const int PAGE = 22, SUB = 23, PAGE_PAUSE = 52, ACT_CHANGE = 2;
// RADAR FINDERS: a row of our page after the vehicle lists, to the exe's unused page 18 (the PS2's debug page) with a row per
// finder; choosing one leads to page 19 (the PS2's memory card page, never shown: the next frame flips the finder and returns)
static const int FINDERS = 18, TOGGLE = 19, FIND_ROW = VEH_LISTS;
static int finderRow;	// the finder row chosen last
static int subList;	// the vehicle list page SUB shows: the row of PAGE chosen last
static const uintptr_t SITE_DRAW = 0x47AB12;	// DrawFrontEndNormal's call of CMenuManager::Draw
static const uintptr_t FN_TEXT_GET = 0x52C5A0, DRAW_START = 0x47AE00, DRAW_END = 0x47D000;	// CText::Get; CMenuManager::Draw's body
static bool pageIn;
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
	for(int i = 0; i < 18; i++) if(SameName(pause.row[i].name, "FEP_STA")) at = i + 1;
	if(at < 0 || pause.row[17].name[0] || pause.row[17].action || !SameName(p[PAGE].name, "MCDNSP") || !SameName(p[SUB].name, "MCGNSP")
		|| !SameName(p[FINDERS].name, "FED_DBG") || !SameName(p[TOGGLE].name, "FEM_MCM")){
		Log("the menu table is not the original's (another mod changed it): no menu page");
		return;
	}
	for(int i = at; i < 18; i++){	// the pages the rows below lead to: their way back moves down a row with them
		int t = pause.row[i].target;
		if(pause.row[i].name[0] && t > 0 && t < 60 && t != PAGE_PAUSE && p[t].parent[1] == i) p[t].parent[1] = i + 1;
	}
	memmove(&pause.row[at + 1], &pause.row[at], (17 - at) * sizeof(MenuRow));
	MenuRow r = { ACT_CHANGE, "P100_RW", 0, PAGE };
	pause.row[at] = r;
	MenuPage &c = p[PAGE];
	memset(&c, 0, sizeof(c));
	strcpy(c.name, "P100_PG");
	c.shown = 1;
	c.parent[0] = 0;	// no row of the main menu leads here
	c.parent[1] = at;
	// a row per vehicle list, to its page (the exe's unused page 23, the PS2's other save-failed page), then BACK to the pause
	// menu on our row
	for(int i = 0; i < VEH_LISTS; i++){
		MenuRow v = { ACT_CHANGE, "P100_V0", 0, SUB };
		v.name[6] += i;
		c.row[i] = v;
	}
	MenuRow back = { ACT_CHANGE, "FEDS_TB", 0, 0 }, find = { ACT_CHANGE, "P100_FN", 0, FINDERS };
	c.row[FIND_ROW] = find;
	c.row[FIND_ROW + 1] = back;
	// the finders' page: a row each, then BACK to our page on its row; the toggle page the same (in case the exe's input runs on it)
	MenuPage &f = p[FINDERS];
	memset(&f, 0, sizeof(f));
	strcpy(f.name, "P100_FP");
	f.shown = 1;
	f.prev[0] = f.prev[1] = PAGE;
	f.parent[0] = f.parent[1] = FIND_ROW;
	for(int i = 0; i < FINDERS_N; i++){
		MenuRow r = { ACT_CHANGE, "P100_F0", 0, TOGGLE };
		r.name[6] += i;
		f.row[i] = r;
	}
	f.row[FINDERS_N] = back;
	p[TOGGLE] = f;
	MenuPage &v = p[SUB];
	memset(&v, 0, sizeof(v));
	strcpy(v.name, "P100_VP");
	v.shown = 1;
	v.prev[0] = v.prev[1] = PAGE;	// BACK: to our page, on the list's row (set when one is chosen)
	v.row[0] = back;
	// eight rows put QUIT on the title bar: the pause menu's rows move closer
	// (CMenuManager::Draw's pause case: mov [esp+0x34],117 (header); mov [esp+0x30],24 (row height), 20 here)
	static const uint8_t was[] = { 0xC7,0x44,0x24,0x34,0x75,0,0,0, 0xC7,0x44,0x24,0x30,0x18,0,0,0 };
	static const uint8_t now[] = { 0xC7,0x44,0x24,0x34,0x75,0,0,0, 0xC7,0x44,0x24,0x30,0x14,0,0,0 };
	if(!patch::Bytes(0x47B1EE, was, now, sizeof(was))) Log("the pause menu's row spacing was changed by another mod: left as it is");
	pageIn = true;
	Log("menu page in: pause menu row %d, page %d", at, PAGE);
}

// CText::Get, at its calls inside CMenuManager::Draw: our keys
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
	static wchar_t title[32], rows[VEH_LISTS][48], list[40];
	if(key && (SameName(key, "P100_RW") || SameName(key, "P100_PG"))) return Wide("100% CHECKLIST", title);
	if(key && SameName(key, "P100_VP")) return Wide(vehLists[subList].name, list);
	static wchar_t finders[FINDERS_N][48], findTitle[16];
	if(key && (SameName(key, "P100_FN") || SameName(key, "P100_FP"))) return Wide("RADAR FINDERS", findTitle);
	if(key && strncmp(key, "P100_F", 6) == 0 && key[6] >= '0' && key[6] < '0' + FINDERS_N && !key[7]){
		int i = key[6] - '0';
		char s[48];
		snprintf(s, sizeof(s), "%s: %s", finderNames[i], finderOn[i] ? "ON" : "OFF");
		return Wide(s, finders[i]);
	}
	if(key && strncmp(key, "P100_V", 6) == 0 && key[6] >= '0' && key[6] < '0' + VEH_LISTS && !key[7]){
		int i = key[6] - '0', done = Bits(Mask(i));
		char s[48];
		if(done >= vehLists[i].n) snprintf(s, sizeof(s), "%s: DONE", vehLists[i].name);
		else snprintf(s, sizeof(s), "%s: %d OF %d", vehLists[i].name, done, vehLists[i].n);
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

static const float LIST_TOP = 214;	// under the exe's five rows of the page (20 apart there, see RowHeight)
static const CRGBA white = { 235, 235, 235, 255 }, gold = { 255, 200, 60, 255 }, green = { 90, 200, 90, 255 }, black = { 0, 0, 0, 255 };

static void
FontSetup(void)
{
	SetBackgroundOff();
	SetPropOn();
	SetCentreOff();
	SetJustifyOff();
	SetWrapx(SCREEN_W);
	SetRightJustifyWrap(0);
	SetDropShadowPosition(1);
	SetDropColor((CRGBA*)&black);
	SetRightJustifyOff();
}

static void
Header(const char *s)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	SetFontStyle(0);
	SetScale(0.5f*sx, 0.9f*sy);
	SetColor((CRGBA*)&gold);
	Text(28*sx, 92*sy, s);
}

// the list, under the page's rows (the vehicle lists and BACK, drawn by the exe at the top left); the page's title is the
// exe's, bottom right
static void
DrawPage(void)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	struct Line { const char *name; const char *where; int done, total; } lines[32];
	static char names[32][40];
	int n = 0;
	for(int r = 0; n < COUNT(lines); r++){
		Line l;
		l.name = Row(r, &l.done, &l.total, &l.where);
		if(!l.name) break;
		if(r >= VEH_ROW0 && r < VEH_ROW0 + VEH_LISTS) continue;	// rows of the page: drawn by the exe
		strncpy(names[n], l.name, sizeof(names[n]) - 1);	// a row's name may be a static buffer reused by the next
		names[n][sizeof(names[n]) - 1] = 0;
		l.name = names[n];
		lines[n++] = l;
	}
	float pct = AsGuest() ? hostRows.percent : OwnPercent();

	// two columns between the page's rows and the title bar, unfinished rows first
	const float colLeft[2] = { 28*sx, 330*sx }, colW = 282*sx, top = LIST_TOP*sy, rowH = 12.5f*sy;
	FontSetup();
	char s[64];
	snprintf(s, sizeof(s), AsGuest() ? "THE HOST'S GAME: %d%% DONE" : "%d%% DONE", (int)pct);
	Header(s);

	SetScale(0.28f*sx, 0.55f*sy);
	int perCol = (n + 1) / 2, k = 0;
	for(int pass = 0; pass < 2; pass++)
		for(int i = 0; i < n; i++){
			const Line &l = lines[i];
			bool finished = l.done >= l.total;
			if(finished != (pass == 1)) continue;
			float x = colLeft[k / perCol], y = top + 4*sy + (k % perCol) * rowH;
			k++;
			SetColor((CRGBA*)(finished ? &green : &white));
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

// a vehicle list's page: how many are in, then each car, green DONE when in
static void
DrawSubPage(void)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	const auto &l = vehLists[subList];
	uint32_t m = Mask(subList);
	FontSetup();
	char s[64];
	snprintf(s, sizeof(s), "%s%d OF %d %s", AsGuest() ? "THE HOST'S GAME: " : "", Bits(m), l.n, l.verb);
	Header(s);
	const float colLeft[2] = { 28*sx, 330*sx }, colW = 282*sx, top = 150*sy, rowH = 16.5f*sy;
	SetScale(0.3f*sx, 0.62f*sy);
	int perCol = (l.n + 1) / 2;
	for(int i = 0; i < l.n; i++){
		bool in = (m >> i) & 1;
		float x = colLeft[i / perCol], y = top + (i % perCol) * rowH;
		SetColor((CRGBA*)(in ? &green : &white));
		SetRightJustifyOff();
		Text(x, y, l.cars[i]);
		SetRightJustifyOn();
		Text(x + colW, y, in ? "DONE" : "-");
	}
	SetRightJustifyOff();
	SetDropShadowPosition(0);
}

// test only (P100_SHOW=1): once the pause menu shows, our page opens 5 s later; with P100_SUB=N the page of vehicle list N
// 3 s after that. P100_FAKE=1 marks a few vehicles of each list in (the host of a pair: the guest shows them).
static int testOpen, testSub = -1;
#define MENU_ACTIVE		VAR(bool, 0x8F59D8 + 0x111)	// m_bMenuActive
#define MENU_STARTUP		VAR(bool, 0x95CCF4)	// CMenuManager::m_bStartUpFrontEndRequested

// P100_SHOW=N (N > 1): the plugin opens the pause menu itself N s in (keys do not reach a headless Wine game reliably)
static DWORD WINAPI
TestPause(LPVOID arg)
{
	Sleep((DWORD)(uintptr_t)arg * 1000);
	for(int i = 0; i < 600 && !pageIn; i++){	// again until it shows (a request during a load or a fade is dropped)
		if(!MENU_ACTIVE){
			MENU_STARTUP = 1;
			Log("test: pause menu requested");
		}
		Sleep(3000);
	}
	return 0;
}
static DWORD testPauseAt, testPageAt;


// test only (P100_ALONE=1): the plugin with no other mod (screenshots of what a player gets): the logo and intro movies end as on a key
// press, the game runs without the focus (a headless display has no window manager), and the main menu starts a new game
static bool testAlone;
static DWORD WINAPI
TestAlone(LPVOID)
{
	int last = -1;
	for(;;){
		int s = VAR(int, 0x8F5838);
		if(s != last) Log("test: game state %d", last = s);
		if(s == 2 || s == 4) InterlockedCompareExchange((LONG*)0x8F5838, s + 1, s);
		VAR(int, 0x60F000) = 1;
		Sleep(20);
	}
}
static void
TestNewGame(void)
{
	static int frames;
	if(!testAlone || VAR(int, 0x8F5838) != 7 || ++frames != 30) return;	// the main menu, a moment after it shows
	((void (__thiscall*)(void*))0x48AB40)((void*)0x8F59D8);	// CMenuManager::DoSettingsBeforeStartingAGame
	Log("test: new game started from the main menu");
}

// COOP_RES=WxH: the exe starts in 640x480x16 unless its settings file says otherwise; psSelectDevice's call to RwEngineGetVideoModeInfo at
// 0x581ECB comes right after its mode choice (0x6510CC): the choice becomes the deepest full-screen mode of that size (co-op does this
// itself, so only with P100_ALONE)
struct VideoMode { int w, h, depth, flags; };
static uintptr_t modeInfo;
static void __cdecl
ModeInfoHook(VideoMode *vm, int idx)
{
	typedef void (__cdecl *InfoFn)(VideoMode *, int);
	int w, h, best = -1, depth = 0;
	char env[32];
	if(GetEnvironmentVariableA("COOP_RES", env, sizeof(env)) && sscanf(env, "%dx%d", &w, &h) == 2){
		for(int i = 0, n = ((int (__cdecl*)(void))0x5A0ED0)(); i < n; i++){	// RwEngineGetNumVideoModes
			((InfoFn)modeInfo)(vm, i);
			if(vm->w == w && vm->h == h && (vm->flags & 1) && vm->depth > depth){
				best = i;
				depth = vm->depth;
			}
		}
		Log("test: video mode %s %s", env, best < 0 ? "not offered, the game's own stays" : "set");
	}
	if(best >= 0) idx = *(int *)0x6510CC = best;
	((InfoFn)modeInfo)(vm, idx);
}
static uintptr_t frontendIdle;
static void __cdecl
FrontendIdleHook(void)
{
	((void(__cdecl*)(void))frontendIdle)();
	TestNewGame();	// after the front end's frame, as the menu's own New Game happens outside its draw
}
// our page's five rows 20 apart, not 24 (CMenuManager::Draw's default case: mov [esp+0x30],24; the other pages it draws keep 24)
static void
RowHeight(bool tight)
{
	static int now = 0;	// 0: the exe's, 1: ours
	if(now == (int)tight) return;
	static const uint8_t r24[] = { 0xC7,0x44,0x24,0x30,0x18,0,0,0 }, r20[] = { 0xC7,0x44,0x24,0x30,0x14,0,0,0 };
	if(!patch::Bytes(0x47B427, tight ? r24 : r20, tight ? r20 : r24, sizeof(r24))) Log("the menu's row height was changed by another mod: left as it is");
	now = tight;
}
// under the finders' rows: what they do
static void
DrawFindersPage(void)
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	FontSetup();
	SetFontStyle(0);
	SetScale(0.3f*sx, 0.62f*sy);
	SetColor((CRGBA*)&white);
	Text(28*sx, 248*sy, "NEAR ONE NOT YET FOUND, A CIRCLE ON THE RADAR");
	Text(28*sx, 262*sy, "MARKS THE AREA IT IS IN.");
	Text(28*sx, 280*sy, "DODO FLARE RUNS: A SHOP BESIDE EACH SAFEHOUSE SELLS");
	Text(28*sx, 294*sy, "THE DODO FLIGHTS, THEN FLARE RUNS: A PLANE DROPS A");
	Text(28*sx, 308*sy, "FLARE ON THE NEAREST THING STILL TO DO.");
	Text(28*sx, 326*sy, "ALL ON AT EVERY START. FLIGHTS BOUGHT ARE KEPT");
	Text(28*sx, 340*sy, "WITH THE SAVE, ON OR OFF.");
	SetDropShadowPosition(0);
}
static int testFind;	// P100_FIND=1: the finders' page opens 3 s after ours, and the stunt jump finder is turned off 3 s later
static DWORD testFindAt;
static void __fastcall
DrawHook(void *m, void*)
{
	if(pageIn && MENU_SCREEN == TOGGLE){	// a finder row was chosen: flip it, back to its row
		finderOn[finderRow] = !finderOn[finderRow];
		dodoShown = finderOn[FIND_DODO];
		Log("%s %s", finderNames[finderRow], finderOn[finderRow] ? "on" : "off");
		MENU_SCREEN = FINDERS;
		MENU_OPTION = finderRow;
	}
	if(pageIn && MENU_SCREEN == FINDERS && MENU_OPTION >= 0 && MENU_OPTION < FINDERS_N) finderRow = MENU_OPTION;
	if(testFind && testPageAt && MENU_SCREEN == PAGE && GetTickCount() - testPageAt > 3000){
		MENU_SCREEN = FINDERS;
		MENU_OPTION = 0;
		testFindAt = GetTickCount();
		testFind = 0;
		Log("test: finders page opened");
	}
	if(testFindAt && MENU_SCREEN == FINDERS && GetTickCount() - testFindAt > 3000){
		finderRow = FIND_STUNT;
		MENU_SCREEN = TOGGLE;	// as the exe does when the row is chosen: the next frame flips it
		testFindAt = 0;
	}
	RowHeight(pageIn && MENU_SCREEN == PAGE);
	static bool tried;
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
			Log("test: vehicle list %d opened", testSub);
			testSub = -1;
		}
	}
	if(pageIn && MENU_SCREEN == PAGE && MENU_OPTION >= 0 && MENU_OPTION < VEH_LISTS && subList != MENU_OPTION){
		subList = MENU_OPTION;	// the row a list's page is opened from, and BACK there returns to
		menuPages[SUB].parent[0] = menuPages[SUB].parent[1] = subList;
	}
	((void(__fastcall*)(void*, void*))prevDraw)(m, nullptr);
	if(pageIn && MENU_SCREEN == PAGE) DrawPage();
	if(pageIn && MENU_SCREEN == SUB) DrawSubPage();
	if(pageIn && MENU_SCREEN == FINDERS) DrawFindersPage();
}

// ---- the Dodo flare runs' game glue (src/dodo.h) and their hooks ----
static void *(__cdecl *const GetPed)(int32_t) = (void*(__cdecl*)(int32_t))0x4A1AA0;	// CPools::GetPed
static void *(__cdecl *const GetVehicle)(int32_t) = (void*(__cdecl*)(int32_t))0x4A1AE0;	// CPools::GetVehicle
static int32_t (__cdecl *const GetVehicleRef)(void*) = (int32_t(__cdecl*)(void*))0x4A1AC0;
static void (__cdecl *const SetHelpMessage)(const wchar_t*, bool) = (void(__cdecl*)(const wchar_t*, bool))0x5051E0;	// CHud::SetHelpMessage
static void (__cdecl *const RegisterCorona)(uint32_t, uint8_t, uint8_t, uint8_t, uint8_t, const V3&, float, float, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, float) =
	(void(__cdecl*)(uint32_t, uint8_t, uint8_t, uint8_t, uint8_t, const V3&, float, float, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, float))0x4FA080;
static void (__cdecl *const AddLight)(uint8_t, V3, V3, float, float, float, float, uint8_t, bool) =
	(void(__cdecl*)(uint8_t, V3, V3, float, float, float, float, uint8_t, bool))0x510790;	// CPointLights::AddLight
static void *(__cdecl *const AddParticle)(int, const V3&, const V3&, void*, float, int, int, int, int) =
	(void*(__cdecl*)(int, const V3&, const V3&, void*, float, int, int, int, int))0x50D140;
static float (__cdecl *const FindGroundZ)(float, float, float, bool*) = (float(__cdecl*)(float, float, float, bool*))0x4B3AE0;	// CWorld::FindGroundZFor3DCoord
static int (__cdecl *const LevelAt)(const V3*) = (int(__cdecl*)(const V3*))0x4B6910;	// CTheZones::GetLevelFromPosition
static bool (__cdecl *const CalcScreenCoors)(const V3&, V3*, float*, float*, bool) = (bool(__cdecl*)(const V3&, V3*, float*, float*, bool))0x51C3A0;
static void (__cdecl *const RequestModel)(int, int) = (void(__cdecl*)(int, int))0x407EA0;
static void *(__cdecl *const VehicleNew)(uint32_t) = (void*(__cdecl*)(uint32_t))0x551120;	// CVehicle::operator new (the vehicle pool)
static void (__thiscall *const PlaneCtor)(void*, int, uint8_t) = (void(__thiscall*)(void*, int, uint8_t))0x54B170;
static void (__thiscall *const SetHeading)(void*, float) = (void(__thiscall*)(void*, float))0x49FA00;	// CPlaceable::SetHeading
static void (__thiscall *const UpdateRW)(void*) = (void(__thiscall*)(void*))0x4B8EC0;	// CMatrix::UpdateRW
static void (__thiscall *const UpdateRwFrame)(void*) = (void(__thiscall*)(void*))0x474330;
static void (__thiscall *const RemoveAndAdd)(void*) = (void(__thiscall*)(void*))0x495540;	// CPhysical: its world sectors again
static void (__cdecl *const WorldAdd)(void*) = (void(__cdecl*)(void*))0x4AE930;
static void (__cdecl *const WorldRemove)(void*) = (void(__cdecl*)(void*))0x4AE9D0;
static void (*const SetCentreOn)(void) = (void(*)(void))0x501C90;
static void (*const SetCentreSize)(float) = (void(*)(float))0x501CD0;
enum { MI_DEADDODO = 141, PERMANENT_VEHICLE = 4, STREAM_DEPENDENCY = 4, PARTICLE_CARFLAME = 21, PARTICLE_ENGINE_SMOKE2 = 49 };
#define MONEY			VAR(int32_t, 0x9412F0 + 0xAC)	// CWorld::Players[0].m_nMoney
#define GAME_MS			VAR(uint32_t, 0x885B48)	// CTimer::m_snTimeInMilliseconds
#define FRAME_COUNT		VAR(uint32_t, 0x9412EC)
#define VALID_SAVE_NAME	((const char*)0x8E2CBC)

static bool
PedAt(uint8_t *ped, V3 *pos, bool *onFoot)
{
	if(!ped) return false;
	uint8_t *veh = *(bool*)(ped + 0x314) ? *(uint8_t**)(ped + 0x310) : nullptr;	// bInVehicle, m_pMyVehicle
	*onFoot = !veh;
	float *p = (float*)((veh ? veh : ped) + 0x34);
	*pos = V3{ p[0], p[1], p[2] };
	return true;
}
static bool GamePlayer(V3 *pos, bool *onFoot) { return !CUTSCENE_RUNNING && PedAt(PLAYER_PED, pos, onFoot); }
static bool
GameAvatar(V3 *pos, bool *onFoot)
{
	if(!coop || coopId < 0 || coop->role() != COOP_ROLE_HOST || !coop->peerHasMe(coopId)) return false;
	int32_t ref = coop->otherPed();
	return ref >= 0 && PedAt((uint8_t*)GetPed(ref), pos, onFoot);
}
static bool GameGuest(void) { return AsGuest(); }
static int32_t &GameMoney(void) { return MONEY; }
static uint32_t GameMs(void) { return GAME_MS; }
static uint32_t GameFrame(void) { return FRAME_COUNT; }
static V3 GameCamera(void) { float *p = (float*)(0x6FACF8 + 0x34); return V3{ p[0], p[1], p[2] }; }	// TheCamera's matrix: its position
static void GameHelp(const wchar_t *s) { SetHelpMessage(s, false); }
static bool testBuyKey;	// P100_DODO: the test's TAB press
static bool
GameBuyKey(void)
{
	if(testBuyKey) return true;
	DWORD pid = 0;
	HWND w = GetForegroundWindow();
	if(!w || !GetWindowThreadProcessId(w, &pid) || pid != GetCurrentProcessId()) return false;
	return (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
}
static void
GameCorona(uint32_t id, uint8_t r, uint8_t g, uint8_t b, const V3 &at, float size, float range)
{
	RegisterCorona(id, r, g, b, 255, at, size, range, 0, 0, 0, 1, 0, 0.0f);
}
static void GameLight(const V3 &at, float radius, float r, float g, float b) { AddLight(0, at, V3{ 0, 0, 0 }, radius, r, g, b, 0, false); }
static void
GamePickupGlow(uint32_t id, const V3 &at, uint8_t r, uint8_t g, uint8_t b)	// as CPickups::DoPickUpEffects: a pulsing ring corona and light
{
	float m = 0.3f * (sinf(((GameMs() + id) & 0x7FF) * 6.2831853f / 0x800) + 1.0f);
	AddLight(0, at, V3{ 0, 0, 0 }, 3.5f, r * m / 256.0f, g * m / 256.0f, b * m / 256.0f, 0, true);
	RegisterCorona(id, (uint8_t)(r * m / 2), (uint8_t)(g * m / 2), (uint8_t)(b * m / 2), 255, at, 0.6f, 65.0f, 7, 0, 0, 0, 0, 0.0f);	// TYPE_RING
}
static void *(__cdecl *const Im3DTransform)(void*, int, void*, uint32_t) = (void*(__cdecl*)(void*, int, void*, uint32_t))0x5B6720;	// RwIm3DTransform
static void *(__cdecl *const Im3DRenderIndexed)(int, const uint16_t*, int) = (void*(__cdecl*)(int, const uint16_t*, int))0x5B6820;	// RwIm3DRenderIndexedPrimitive
static int (__cdecl *const Im3DEnd)(void) = (int(__cdecl*)(void))0x5B67F0;	// RwIm3DEnd
static void
GameMesh(void *verts, int n, const uint16_t *idx, int ni)
{
	RenderStateSet(RS_TEXTURERASTER, 0);
	RenderStateSet(RS_ZTEST, 1);
	RenderStateSet(RS_ZWRITE, 1);
	RenderStateSet(RS_VERTEXALPHA, 0);
	if(Im3DTransform(verts, n, nullptr, 0)){
		Im3DRenderIndexed(3, idx, ni);	// rwPRIMTYPETRILIST
		Im3DEnd();
	}
}
static void
GameParticle(bool smoke, const V3 &at, float rise, float size)
{
	AddParticle(smoke ? PARTICLE_ENGINE_SMOKE2 : PARTICLE_CARFLAME, at, V3{ 0, 0, rise }, nullptr, size, 0, 0, 0, 0);
}
static float GameGroundZ(float x, float y, float z, bool *found) { return FindGroundZ(x, y, z, found); }
static int GameLevel(const V3 &at) { return LevelAt(&at); }
// the game's own full-winged Dodo (the drug drop's: a player's Dodo has its wings clipped), placed here each frame: static (no
// CPlane::ProcessControl flying it along the game's paths), hit already (a rocket passes it: no drug plane crash) and proof to all
static int32_t
GamePlaneMake(const V3 &at, float heading)
{
	if(*(uint8_t*)(0x6C7088 + MI_DEADDODO * 0x14 + 8) != 1){	// CStreaming::ms_aInfoForModel[..].m_loadState: not loaded
		RequestModel(MI_DEADDODO, STREAM_DEPENDENCY);
		return -1;
	}
	uint8_t *v = (uint8_t*)VehicleNew(0x29C);
	if(!v) return -1;
	PlaneCtor(v, MI_DEADDODO, PERMANENT_VEHICLE);
	SetHeading(v, heading);
	float *p = (float*)(v + 0x34);
	p[0] = at.x; p[1] = at.y; p[2] = at.z;
	v[0x51] |= 4;	// bIsStatic
	v[0x52] |= 2;	// bExplosionProof
	v[0x53] |= 0xF;	// bBulletProof, bFireProof, bCollisionProof, bMeleeProof
	v[0x298] = 1;	// CPlane::m_bHasBeenHit
	WorldAdd(v);
	return GetVehicleRef(v);
}
static void *GamePlane(int32_t ref) { return GetVehicle(ref); }
static void
GamePlanePlace(void *v, const V3 &at, float heading)
{
	uint8_t *e = (uint8_t*)v;
	SetHeading(e, heading);
	float *p = (float*)(e + 0x34);
	p[0] = at.x; p[1] = at.y; p[2] = at.z;
	UpdateRW(e + 4);
	UpdateRwFrame(e);
	RemoveAndAdd(e);
}
static void
GamePlaneRemove(void *v)
{
	WorldRemove(v);
	(*(void(__thiscall**)(void*, int))*(void***)v)(v, 1);	// its deleting destructor
}
static int
GameItems(DodoItem *out, int cap)
{
	int n = 0;
	for(int i = 0; i < NUM_PICKUPS && n < cap; i++){
		const Pickup &p = pickups[i];
		if(p.removed) continue;
		uint8_t kind = p.type == PICKUP_COLLECTABLE1 ? FLARE_PACKAGE : p.model == MODEL_KILLFRENZY ? FLARE_RAMPAGE : 0;
		if(kind) out[n++] = DodoItem{ kind, (int16_t)i, V3{ p.pos[0], p.pos[1], p.pos[2] }, true };
	}
	uint32_t done = OwnStuntMask();
	for(int i = 0; i < COUNT(usjStart) && n < cap; i++)
		if(!((done >> i) & 1)) out[n++] = DodoItem{ FLARE_JUMP, (int16_t)i, V3{ usjStart[i][0], usjStart[i][1], 0 }, false };
	return n;
}
static bool
GameItemDone(const DodoItem &f)
{
	if(f.kind == FLARE_JUMP) return (OwnStuntMask() >> f.index) & 1;
	if(f.index < 0 || f.index >= NUM_PICKUPS) return true;
	const Pickup &p = pickups[f.index];
	return p.removed || (f.kind == FLARE_PACKAGE ? p.type != PICKUP_COLLECTABLE1 : p.model != MODEL_KILLFRENZY);
}
static V2 GameRadar(float x, float y) { return OnScreen(x, y); }
static void
GameQuad(const V2 &a, const V2 &b, const V2 &c, const V2 &d, const CRGBA &col)	// a, b, c, d around the quad
{
	SetVertices(a.x, a.y, b.x, b.y, d.x, d.y, c.x, c.y, &col, &col, &col, &col);	// a rectangle's corners (top left, top right, bottom left, bottom right): fanned 3, 4, 2, 1
	Im2DRenderPrimitive(PRIM_TRIFAN, spriteVertices, 4);
}
static bool (__cdecl *const LineClear)(const V3&, const V3&, bool, bool, bool, bool, bool, bool, bool) =
	(bool(__cdecl*)(const V3&, const V3&, bool, bool, bool, bool, bool, bool, bool))0x4AEAA0;	// CWorld::GetIsLineOfSightClear
// as CPickups::DoPickUpEffects and RenderPickUpText draw a pickup's price: 0.7 m over it, within 12 m of the camera (3D), half
// opaque near and fading out to that, sized by its distance (at most 1), the bank font, no shadow; and not through a building,
// object or dummy (the game draws no pickup behind one, so neither its text)
static void
GamePickupText(const V3 &pos, const char *s, uint8_t r, uint8_t g, uint8_t b)
{
	const float maxDist = 12.0f;
	V3 cam = GameCamera(), at = { pos.x, pos.y, pos.z + 0.7f }, sc;
	float dx = at.x - cam.x, dy = at.y - cam.y, dz = at.z - cam.z;
	float dist = sqrtf(dx * dx + dy * dy + dz * dz), w, h;
	if(dist >= maxDist || !CalcScreenCoors(at, &sc, &w, &h, true)) return;
	// buildings, objects and dummies, see-through ones ignored; peds and vehicles ignored so the player/car never blocks it
	if(!LineClear(cam, pos, true, false, false, true, true, true, false) ||
	   !LineClear(cam, at, true, false, false, true, true, true, false)) return;
	uint8_t alpha = (uint8_t)((1.0f - dist / maxDist) * 128.0f);
	if(!alpha) return;
	float sx = w / 100.0f, sy = h / 100.0f;
	CRGBA col = { r, g, b, alpha };
	FontSetup();
	SetBackGroundOnlyTextOff();
	SetAlphaFade(255.0f);
	SetDropShadowPosition(0);
	SetFontStyle(0);	// FONT_BANK
	SetCentreOn();
	SetCentreSize(SCREEN_W);
	SetScale(sx < 1.0f ? sx : 1.0f, sy < 1.0f ? sy : 1.0f);
	SetColor(&col);
	Text(sc.x, sc.y, s);
	SetCentreOff();
}

static int testDodo;	// P100_DODO=1: money, the player into the Dodo flights' spot, then the flare run's, then near the flare
static void
TestDodo(void)
{
	static DWORD since, at;
	static int stage;
	if(!testDodo || !PLAYER_PED || CUTSCENE_RUNNING || !testHudAt) return;	// from 8 s after the radar first showed
	DWORD now = GetTickCount();
	if(!since) since = testHudAt;
	if(now - since < 8000) return;
	uint8_t *ped = PLAYER_PED;
	float *pos = (float*)(ped + 0x34), *speed = (float*)(ped + 0x70);
	auto put = [&](float x, float y, float z, float face){
		pos[0] = x; pos[1] = y; pos[2] = z;
		speed[0] = speed[1] = speed[2] = 0;
		*(float*)(ped + 0x2DC) = *(float*)(ped + 0x2E0) = face;	// m_fRotationCur, m_fRotationDest
	};
	auto spot = [&](int k, float dx){
		bool found = false;
		float z = FindGroundZ(dodoSpot[k][0] + dx, dodoSpot[k][1], dodoSpot[k][2] + 3.0f, &found);
		put(dodoSpot[k][0] + dx, dodoSpot[k][1], (found ? z : dodoSpot[k][2]) + 1.0f, 1.5708f);	// facing -x: the spot ahead
	};
	if(testDodo == 2){	// the shop's model: shut (no money), open ($2,000,000), then one beside a hidden package
		if(stage == 0){ MONEY = 0; stage = 10; at = now; }
		static float fx, fy;	// the camera's way, flat: a teleport keeps it, so the player goes behind what is to be seen
		auto behind = [&](float tx, float ty, float tz, float back){
			bool found = false;
			float x = tx - fx * back, y = ty - fy * back;
			float z = FindGroundZ(x, y, tz + 3.0f, &found);
			put(x, y, (found ? z : tz) + 1.0f, atan2f(-fx, fy));
		};
		{	// every frame: the player turns the camera his way, so it settles behind him
			float *f = (float*)(0x6FACF8 + 0x14);	// TheCamera's matrix: its forward
			float l = sqrtf(f[0] * f[0] + f[1] * f[1]);
			if(l > 0.01f){ fx = f[0] / l; fy = f[1] / l; }else if(fx == 0 && fy == 0) fy = 1.0f;
		}
		if(stage >= 10 && stage <= 12) behind(dodoSpot[0][0], dodoSpot[0][1], dodoSpot[0][2], 4.5f);
		if(stage == 10 && now - at > 5000){ Log("test: model: shut"); stage = 11; at = now; }
		else if(stage == 11 && now - at > 2500){ MONEY = 2000000; stage = 12; at = now; }
		else if(stage == 12 && now - at > 4000){ Log("test: model: open"); stage = 13; at = now; }
		else if(stage == 13 && now - at > 2500){
			static int pick = -1;	// a package on open, level ground: nothing between the camera and it
			for(int i = 0; i < NUM_PICKUPS && pick < 0; i++){
				const Pickup &p = pickups[i];
				if(p.removed || p.type != PICKUP_COLLECTABLE1) continue;
				bool f1 = false, f2 = false;
				float g1 = FindGroundZ(p.pos[0], p.pos[1], p.pos[2] + 3.0f, &f1);
				float g2 = FindGroundZ(p.pos[0] - fx * 4.0f, p.pos[1] - fy * 4.0f, p.pos[2] + 3.0f, &f2);
				float g3 = FindGroundZ(p.pos[0] - fx * 8.0f, p.pos[1] - fy * 8.0f, p.pos[2] + 3.0f, &f2);
				if(f1 && f2 && fabsf(g1 - p.pos[2]) < 1.5f && fabsf(g2 - g1) < 1.0f && fabsf(g3 - g1) < 1.5f) pick = i;
			}
			if(pick >= 0){
				const Pickup &p = pickups[pick];
				behind(p.pos[0], p.pos[1], p.pos[2], 4.0f);
				dodoTestModelAt = V3{ p.pos[0] + fy * 1.6f, p.pos[1] - fx * 1.6f, p.pos[2] };	// to its right
				dodoTestModel = true;
				if(now - at > 7000){ Log("test: model: by the package at %.0f %.0f %.0f", p.pos[0], p.pos[1], p.pos[2]); stage = 14; at = now; }
			}
		}else if(stage == 14 && now - at > 3000){ Log("test: dodo: done"); testDodo = 0; }
		return;
	}
	if(stage == 0){ MONEY = 2000000; Log("test: dodo: money $2,000,000"); stage = 1; at = now; }
	if(stage == 1){ spot(0, 4.0f); if(now - at > 2000){ stage = 2; at = now; } }
	else if(stage == 2){ spot(0, 0.0f); testBuyKey = now - at > 600 && now - at < 900; if(now - at > 1500){ stage = 3; at = now; } }
	else if(stage == 3){ spot(1, 4.0f); if(now - at > 3000){ Log("test: dodo: beside the flare run's spot"); stage = 4; at = now; } }
	else if(stage == 4){ spot(1, 4.0f); if(now - at > 2500){ stage = 5; at = now; } }
	else if(stage == 5){ spot(1, 0.0f); testBuyKey = now - at > 600 && now - at < 900; if(now - at > 1500){ stage = 6; testBuyKey = false; at = now; } }
	else if(stage == 6 && dodo.flying && dodo.started){	// the plane 150 m short of the buyer: the player faces the flare's way
		V3 me = { pos[0], pos[1], pos[2] };
		if(Dist2(dodo.at, me) < 150.0f * 150.0f){
			V3 f = dodo.run.item.at;
			float dx = f.x - me.x, dy = f.y - me.y;
			*(float*)(ped + 0x2DC) = *(float*)(ped + 0x2E0) = atan2f(-dx, dy);
			Log("test: dodo: the player faces the flare's way, the plane coming");
			stage = 7; at = now;
		}
	}else if(stage == 7){	// the flare dropped: the player 16 m short of where it lands, on the plane's side, facing it
		if(dodo.dropped){
			V3 f = dodo.run.item.at;
			float x = f.x - dodo.dir.x * 16.0f, y = f.y - dodo.dir.y * 16.0f;
			bool found = false;
			float z = FindGroundZ(x, y, f.z + 3.0f, &found);
			put(x, y, (found ? z : f.z) + 1.0f, atan2f(-dodo.dir.x, dodo.dir.y));
			Log("test: dodo: by the flare");
			stage = 8; at = now;
		}
	}else if(stage == 8){
		if(!dodo.flying){ Log("test: dodo: done"); testDodo = 0; }
	}
}

static uintptr_t prevFx;
static const uintptr_t SITE_FX = 0x518DCA;	// CSpecialFX::Render's call of CBrightLights::Render: the world drawn, its effects next
static void __cdecl
FxHook(void)
{
	if(!CUTSCENE_RUNNING) DodoModels();
	((void(__cdecl*)(void))prevFx)();
}
static uintptr_t prevPickups, prevSave, prevLoad, prevReInit;
static const uintptr_t SITE_PICKUPS = 0x48C98E, SITE_SAVE = 0x591F16, SITE_LOAD = 0x48C7CC, SITE_REINIT = 0x48C7BE;
// CGame::Process's call of CPickups::Update: the Dodo's frame after the pickups'
static void __cdecl
PickupsHook(void)
{
	((void(__cdecl*)(void))prevPickups)();
	TestDodo();
	DodoFrame();
	DodoPlane();
}
// C_PcSave::SaveSlot's GenericSave: once the save is written, ours beside it
static bool __cdecl
SaveHook(int file)
{
	bool ok = ((bool(__cdecl*)(int))prevSave)(file);
	if(ok) DodoSaved(VALID_SAVE_NAME);
	return ok;
}
// CGame::InitialiseWhenRestarting: ReInitGameObjectVariables (a new game or a load: none bought), then GenericLoad (ours beside it)
static void __cdecl
ReInitHook(void)
{
	DodoReset();
	((void(__cdecl*)(void))prevReInit)();
}
static bool __cdecl
LoadHook(void)
{
	bool ok = ((bool(__cdecl*)(void))prevLoad)();
	if(ok) DodoLoaded(VALID_SAVE_NAME);
	return ok;
}

static void
Init(void)
{
	uint32_t entry = patch::EntryRva();
	if(entry != ENTRY_10){
		Log("not GTA III 1.0 (entry point 0x%X): nothing installed", entry);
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
	prevFx = patch::Call(SITE_FX, (void*)FxHook);
	if(!prevFx) Log("the effects' call at 0x%X is not a call: another mod changed it, no Dodo shop models", (unsigned)SITE_FX);
	prevBlips = patch::Call(SITE_BLIPS, (void*)RadarHook);
	if(!prevBlips) Log("the radar's blip call at 0x%X is not a call: another mod changed it, no radar finders", (unsigned)SITE_BLIPS);
	prevPickups = patch::Call(SITE_PICKUPS, (void*)PickupsHook);
	prevSave = patch::Call(SITE_SAVE, (void*)SaveHook);
	prevLoad = patch::Call(SITE_LOAD, (void*)LoadHook);
	prevReInit = patch::Call(SITE_REINIT, (void*)ReInitHook);
	if(!prevPickups || !prevSave || !prevLoad || !prevReInit){	// all or none: undo the ones made
		if(prevPickups) patch::Call(SITE_PICKUPS, (void*)prevPickups);
		if(prevSave) patch::Call(SITE_SAVE, (void*)prevSave);
		if(prevLoad) patch::Call(SITE_LOAD, (void*)prevLoad);
		if(prevReInit) patch::Call(SITE_REINIT, (void*)prevReInit);
		dodoOff = true;
		Log("a call the Dodo flare runs need is not a call (another mod changed it): no Dodo flare runs");
	}
#ifdef TESTHOOKS	// test switches: tools/build.sh with TESTHOOKS=1 only, never in a release
	char env[16];
	if(GetEnvironmentVariableA("P100_TP", env, sizeof(env)) && atoi(env) > 0) testTp = 1;
	if(GetEnvironmentVariableA("P100_FIND", env, sizeof(env)) && atoi(env) > 0) testFind = 1;
	if(GetEnvironmentVariableA("P100_SHOW", env, sizeof(env)) && atoi(env) > 0){
		testOpen = 1;
		if(atoi(env) > 1) CreateThread(nullptr, 0, TestPause, (LPVOID)(uintptr_t)atoi(env), 0, nullptr);
		if(GetEnvironmentVariableA("P100_SUB", env, sizeof(env)) && !testFind) testSub = Clamp(atoi(env), 0, VEH_LISTS - 1);
	}
	if(GetEnvironmentVariableA("P100_ALONE", env, sizeof(env)) && atoi(env) > 0){
		testAlone = true;
		frontendIdle = patch::Call(0x48E90F, (void*)FrontendIdleHook);	// the app's event handler: call FrontendIdle
		CreateThread(nullptr, 0, TestAlone, nullptr, 0, nullptr);
		if(GetEnvironmentVariableA("COOP_RES", env, sizeof(env))) modeInfo = patch::Call(0x581ECB, (void*)ModeInfoHook);
	}
	if(GetEnvironmentVariableA("P100_FAKE", env, sizeof(env)) && atoi(env) > 0) testFake = true;
	if(GetEnvironmentVariableA("P100_DODO", env, sizeof(env)) && atoi(env) > 0) testDodo = atoi(env);
#endif
	Log("100%% checklist in: menu draw chained to 0x%X, %d text calls", (unsigned)prevDraw, n);
}

BOOL WINAPI
DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if(reason == DLL_PROCESS_ATTACH) Init();
	return TRUE;
}
