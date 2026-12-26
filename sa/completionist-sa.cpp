// completionist-sa.asi: the 100% checklist in GTA San Andreas 1.0's pause menu, radar finders and Dodo flare runs.
// Alone or beside coopsa.asi. Addresses: the 1.0 US executable (gta-sa.exe, HOODLUM/compact), found in it. No game code or data here.
#include "../src/patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const uint32_t ENTRY_10 = 0x424570;	// AddressOfEntryPoint of 1.0 US

struct CRGBA { uint8_t r, g, b, a; };
struct V2 { float x, y; };

#define VAR(type, addr) (*(type*)(addr))
static int32_t ScriptVar(int n) { return ((int32_t*)0xA49960)[n]; }	// CTheScripts::ScriptSpace
static int32_t StatInt(int id) { return ((int32_t*)0xB79000)[id - 120]; }	// CStats::StatTypesInt
#define PROGRESS_MADE	VAR(float, 0xB79380)	// CStats::StatTypesFloat[STAT_PROGRESS_MADE]
#define SCREEN_W		VAR(int32_t, 0xC17040 + 4)	// RsGlobal.maximumWidth
#define SCREEN_H		VAR(int32_t, 0xC17040 + 8)

static void (*const PrintString)(float, float, const char*) = (void(*)(float, float, const char*))0x71A700;
static void (*const SetScale)(float, float) = (void(*)(float, float))0x719380;
static void (*const SetSlant)(float) = (void(*)(float))0x719420;
static void (*const SetColor)(CRGBA) = (void(*)(CRGBA))0x719430;
static void (*const SetFontStyle)(uint8_t) = (void(*)(uint8_t))0x719490;
static void (*const SetWrapx)(float) = (void(*)(float))0x7194D0;
static void (*const SetCentreSize)(float) = (void(*)(float))0x7194E0;
static void (*const SetRightJustifyWrap)(float) = (void(*)(float))0x7194F0;
static void (*const SetAlphaFade)(float) = (void(*)(float))0x719500;
static void (*const SetDropColor)(CRGBA) = (void(*)(CRGBA))0x719510;
static void (*const SetDropShadowPosition)(int16_t) = (void(*)(int16_t))0x719570;
static void (*const SetEdge)(int8_t) = (void(*)(int8_t))0x719590;
static void (*const SetProportional)(bool) = (void(*)(bool))0x7195B0;
static void (*const SetBackground)(bool, bool) = (void(*)(bool, bool))0x7195C0;
static void (*const SetJustify)(bool) = (void(*)(bool))0x719600;
static void (*const SetOrientation)(uint8_t) = (void(*)(uint8_t))0x719610;
enum { ALIGN_CENTRE, ALIGN_LEFT, ALIGN_RIGHT };
static void (*const Draw2DPolygon)(float, float, float, float, float, float, float, float, const CRGBA*) =
	(void(*)(float, float, float, float, float, float, float, float, const CRGBA*))0x7285B0;

#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int Bits(uint32_t v) { int n = 0; for(; v; v &= v - 1) n++; return n; }

// ---- what the script counts toward 100%: 187 points, each at the global its mission sets when it scores ----
enum { LIST_IMPORTS, LIST_RACES, LIST_PROPERTIES, LIST_FINDERS, LISTS_N };
enum { IMPORTS_N = 30, RACES_N = 27, PROPERTIES_N = 32, POINTS_N = 187 };
// the export board's cars, in the script's order (ten a list)
static const char *const importCars[IMPORTS_N] = {
	"BUFFALO", "SENTINEL", "INFERNUS", "CAMPER", "ADMIRAL", "PATRIOT", "SANCHEZ", "STRETCH", "FELTZER", "REMINGTON",
	"CHEETAH", "RANCHER", "STALLION", "TANKER", "COMET", "SLAMVAN", "BLISTA COMPACT", "STAFFORD", "SABRE", "FCR-900",
	"BANSHEE", "SUPER GT", "JOURNEY", "HUNTLEY", "BF INJECTION", "BLADE", "FREEWAY", "MESA", "ZR-350", "EUROS",
};
static const char *const raceNames[RACES_N] = {
	"LOWRIDER RACE", "LITTLE LOOP", "BACKROAD WANDERER", "CITY CIRCUIT", "VINEWOOD", "FREEWAY", "INTO THE COUNTRY",
	"BADLANDS A", "BADLANDS B", "DIRTBIKE DANGER", "BANDITO COUNTY", "GO-GO KARTING", "SAN FIERRO FASTLANE", "SAN FIERRO HILLS",
	"COUNTRY ENDURANCE", "SF TO LV", "DAM RIDER", "DESERT TRICKS", "LV RINGROAD", "WORLD WAR ACE", "BARNSTORMING",
	"MILITARY SERVICE", "CHOPPER CHECKPOINT", "WHIRLY BIRD WAYPOINT", "HELI HELL", "STADIUM: DIRT TRACK", "STADIUM: 8-TRACK",
};
static const char *const propertyNames[PROPERTIES_N] = {
	"SF DOWNTOWN", "GARCIA", "VERDANT MEADOWS", "SANTA MARIA BEACH", "ROCKSHORE WEST", "FORT CARSON", "PRICKLE PINE", "WHITEWOOD ESTATES",
	"PALOMINO CREEK", "REDSANDS WEST", "VERDANT BLUFFS", "CALTON HEIGHTS", "MULHOLLAND", "PARADISO", "HASHBURY", "VERONA BEACH",
	"PIRATES IN MEN'S PANTS", "THE CAMEL'S TOE", "SF CHINATOWN", "WHETSTONE", "DOHERTY", "QUEENS", "ANGEL PINE", "EL QUEBRADOS",
	"TIERRA ROBADA", "DILLIMORE", "JEFFERSON", "OLD VENTURAS STRIP", "THE CLOWN'S POCKET", "CREEK", "WILLOWFIELD", "BLUEBERRY",
};
enum { PART_NONE, PART_STORY, PART_STAT, PART_VAR, PART_LIST, PART_FREIGHT, PART_STAGE };
// flag: the global set once the row's point is scored; part, arg: how far along it is until then
static const struct { const char *name; short total, flag; uint8_t part; short arg; const char *where; } rowDefs[] = {
	{ "STORY MISSIONS", 95, 0, PART_STORY, 0, nullptr },
	{ "GANG TAGS", 100, 1519, PART_STAT, 322, nullptr },
	{ "SNAPSHOTS", 50, 1518, PART_STAT, 231, nullptr },
	{ "HORSESHOES", 50, 1517, PART_STAT, 241, nullptr },
	{ "OYSTERS", 50, 1516, PART_STAT, 243, nullptr },
	{ "IMPORTS", IMPORTS_N, 0, PART_LIST, LIST_IMPORTS, nullptr },
	{ "RACES", RACES_N, 0, PART_LIST, LIST_RACES, nullptr },
	{ "PROPERTIES", PROPERTIES_N, 0, PART_LIST, LIST_PROPERTIES, nullptr },
	{ "SHOOTING RANGE", 4, 5272, PART_VAR, 1861, nullptr },
	{ "GYM: LOS SANTOS", 1, 8153, PART_NONE, 0, "GANTON" },
	{ "GYM: SAN FIERRO", 1, 8154, PART_NONE, 0, "GARCIA" },
	{ "GYM: LAS VENTURAS", 1, 8158, PART_NONE, 0, "REDSANDS EAST" },
	{ "TRUCKING", 8, 1492, PART_VAR, 8159, nullptr },
	{ "QUARRY", 7, 1493, PART_VAR, 8171, nullptr },
	{ "BOAT SCHOOL", 1, 1969, PART_NONE, 0, "BAYSIDE" },
	{ "BIKE SCHOOL", 1, 2201, PART_NONE, 0, "BLACKFIELD" },
	{ "TAXI FARES", 50, 1491, PART_VAR, 180, nullptr },
	{ "PARAMEDIC", 12, 1487, PART_STAT, 158, nullptr },
	{ "FIREFIGHTER", 12, 1489, PART_STAT, 159, nullptr },
	{ "VIGILANTE", 12, 1488, PART_STAT, 157, nullptr },
	{ "FREIGHT TRAIN", 2, 0, PART_FREIGHT, 0, nullptr },
	{ "PIMPING", 1, 1991, PART_NONE, 0, "ANY BROADWAY" },
	{ "BLOOD RING", 1, 1941, PART_NONE, 0, "BLACKFIELD" },
	{ "KICKSTART", 1, 90, PART_NONE, 0, "BLACKFIELD" },
	{ "COURIER: LOS SANTOS", 1, 1992, PART_NONE, 0, "MARKET" },
	{ "COURIER: SAN FIERRO", 1, 1994, PART_NONE, 0, "HASHBURY" },
	{ "COURIER: LAS VENTURAS", 1, 1993, PART_NONE, 0, "THE STRIP" },
	{ "CHILIAD CHALLENGE", 3, 1801, PART_STAGE, 1799, nullptr },
	{ "BMX CHALLENGE", 1, 2795, PART_NONE, 0, "GLEN PARK" },
	{ "NRG-500 CHALLENGE", 1, 2796, PART_NONE, 0, "EASTER BASIN" },
	{ "VALET PARKING", 1, 1900, PART_NONE, 0, "DOWNTOWN SF" },
};
enum { ROWS_N = COUNT(rowDefs) };

static uint32_t testMask[3];	// P100_FAKE: a few of each list marked in
static uint32_t
OwnMask(int list)
{
	uint32_t m = 0;
	if(list == LIST_IMPORTS){	// $1049 the list on the board, $1060.. its cars delivered, $1184 all three done
		int cur = Clamp(ScriptVar(1049), 0, 2);
		if(ScriptVar(1184) == 1) m = (1u << IMPORTS_N) - 1;
		else{
			m = (1u << cur * 10) - 1;
			for(int i = 0; i < 10; i++) if(ScriptVar(1060 + i) == 1) m |= 1u << (cur * 10 + i);
		}
	}else if(list == LIST_RACES){
		for(int i = 0; i < RACES_N; i++) if(ScriptVar(2300 + i)) m |= 1u << i;
	}else if(list == LIST_PROPERTIES){	// a property bought: its radar blip is the green house (35; for sale 31, not yet 32)
		for(int i = 0; i < PROPERTIES_N; i++){
			uint32_t blip = (uint32_t)ScriptVar(1621 + i), at = blip & 0xFFFF;
			if(!blip || at >= 250) continue;	// MAX_RADAR_TRACES
			const uint8_t *t = (const uint8_t*)0xBA86F0 + at * 0x28;	// CRadar::ms_RadarTrace
			if(*(const uint16_t*)(t + 0x14) == blip >> 16 && t[0x24] == 35) m |= 1u << i;
		}
	}
	return m | testMask[list];
}
static int
OwnDone(int row)
{
	const auto &d = rowDefs[row];
	if(d.flag && ScriptVar(d.flag)) return d.total;
	int v = 0;
	switch(d.part){
	case PART_STAT: v = StatInt(d.arg); break;
	case PART_VAR: v = ScriptVar(d.arg); break;
	case PART_LIST: return Bits(OwnMask(d.arg));
	case PART_FREIGHT: return ScriptVar(8239) ? 2 : ScriptVar(8240) ? 1 : 0;
	case PART_STAGE: v = ScriptVar(d.arg) - 1; break;	// the race up next, from 1
	case PART_STORY: {	// the points made that no other row accounts for
		int other = Bits(OwnMask(LIST_RACES) & ~testMask[LIST_RACES]) + Bits(OwnMask(LIST_PROPERTIES) & ~testMask[LIST_PROPERTIES]);
		for(int l = 0; l < 3; l++) other += ScriptVar(1184) == 1 || l < ScriptVar(1049);
		for(int r = 0; r < ROWS_N; r++) if(rowDefs[r].part != PART_STORY && rowDefs[r].part != PART_LIST){
			if(rowDefs[r].flag == 5272) other += OwnDone(r);	// the range scores each of its four weapons
			else other += OwnDone(r) >= rowDefs[r].total;
		}
		return Clamp((int)(PROGRESS_MADE + 0.5f) - other, 0, d.total);
	}
	default: return 0;
	}
	return Clamp(v, 0, d.total);
}

// ---- the Dodo flare runs (src/dodo.h): the shop is on Grove Street, by the Johnson house ----
static const float dodoSpot[][3] = { { 2507.0f, -1672.0f, 13.4f }, { 2507.0f, -1663.0f, 13.4f } };
static const int32_t FLARE_PRICE = 50000;
static const uint32_t dodoModelCol[4] = { 0xF6F2EA, 0x2E8B57, 0xE0A030, 0xF8A040 };	// flights body, wing, trim, flare
#define DODO_MODEL_Z 0.7f
#define DODO_MODEL_SCALE 0.9f
#define DODO_SLOTS 1	// one flare slot a block: the checklist leaves room for one in COOP_PLUGIN_BLOCK_MAX
#define DODO_ITEMS_MAX 340	// 100 tags, 50 each of three pickups, 70 jumps
#define DODO_WHAT "tag, snapshot, horseshoe, oyster or stunt jump"
#include "../src/dodo.h"

// ---- co-op: an extra of coopsa.asi (include/coop_plugin.h) ----
// The guest runs no mission script: the host sends its counts twice a second, and a guest with them shows the host's checklist.
// Without co-op, or the other player lacking this plugin, each side shows its own game.
#include "../include/coop_plugin.h"
enum { FEATURE_BIT = 16, BLOCK_TAG = 128, SEND_MS = 500, JUMP_BYTES = 9, TAG_BYTES = 6, TAG_PARTS = 3, BLOCK_LEN = 1 + 2 + 14 + 2 + 12 + JUMP_BYTES };
enum { FULL_LEN = BLOCK_LEN + 1 + DODO_BLOCK + 1 + TAG_BYTES };	// the tags sprayed last, a third of them in each block
static_assert(FULL_LEN <= COOP_PLUGIN_BLOCK_MAX, "the block fits");
static const CoopApi *coop;
static int32_t coopId = -1;
static struct { bool valid; uint8_t done[ROWS_N]; float percent; uint32_t mask[3]; uint8_t jumps[JUMP_BYTES], tags[TAG_BYTES * TAG_PARTS]; } hostRows;
static void OwnJumps(uint8_t *out);
static void OwnTags(uint8_t *out);

static bool
AsGuest(void)
{
	return coop && coopId >= 0 && coop->role() == COOP_ROLE_GUEST && coop->peerHasMe(coopId) && hostRows.valid;
}
static uint32_t Mask(int list) { return AsGuest() ? hostRows.mask[list] : OwnMask(list); }
static int
Done(int row)
{
	if(rowDefs[row].part == PART_LIST) return Bits(Mask(rowDefs[row].arg));
	return AsGuest() ? hostRows.done[row] : OwnDone(row);
}
static float OwnPercent(void) { return Clamp((int)(PROGRESS_MADE * 10000.0f / POINTS_N), 0, 10000) / 100.0f; }

static int32_t COOP_PLUGIN_CALL
FillBlock(uint8_t *out, int32_t cap)
{
	static uint32_t last;
	if(coop->role() != COOP_ROLE_HOST || cap < FULL_LEN) return 0;
	uint32_t now = coop->nowMs();
	if(last && (int32_t)(now - last) < SEND_MS) return 0;
	last = now;
	uint8_t *p = out;
	uint16_t pct = (uint16_t)(OwnPercent() * 100.0f), bits = 0;
	*p++ = 1;	// this block's version
	memcpy(p, &pct, 2); p += 2;
	int b = 0;
	for(int r = 0; r < ROWS_N; r++){
		if(rowDefs[r].part == PART_LIST) continue;
		if(rowDefs[r].total > 1) *p++ = (uint8_t)OwnDone(r);
		else bits |= (OwnDone(r) != 0) << b++;
	}
	memcpy(p, &bits, 2); p += 2;
	for(int l = 0; l < 3; l++, p += 4){ uint32_t m = OwnMask(l); memcpy(p, &m, 4); }
	OwnJumps(p); p += JUMP_BYTES;
	if(p - out != BLOCK_LEN) return 0;
	*p++ = 1;	// the Dodo part's version
	DodoFill(p); p += DODO_BLOCK;
	static uint8_t part;
	uint8_t tags[TAG_BYTES * TAG_PARTS] = {};
	OwnTags(tags);
	part = (part + 1) % TAG_PARTS;
	*p++ = part;
	memcpy(p, tags + part * TAG_BYTES, TAG_BYTES);
	return FULL_LEN;
}
static void COOP_PLUGIN_CALL
ApplyBlock(const uint8_t *data, int32_t len)
{
	if(len < BLOCK_LEN || data[0] != 1) return;
	const uint8_t *p = data + 1;
	uint16_t pct, bits;
	memcpy(&pct, p, 2); p += 2;
	memcpy(&bits, p + 14, 2);
	int b = 0;
	for(int r = 0; r < ROWS_N; r++){
		if(rowDefs[r].part == PART_LIST) continue;
		hostRows.done[r] = rowDefs[r].total > 1 ? *p++ : bits >> b++ & 1;
	}
	p += 2;
	memcpy(hostRows.mask, p, 12); p += 12;
	memcpy(hostRows.jumps, p, JUMP_BYTES); p += JUMP_BYTES;
	hostRows.percent = pct / 100.0f;
	if(!hostRows.valid) Log("the host's checklist arrived");
	hostRows.valid = true;
	if(len >= BLOCK_LEN + 1 + DODO_BLOCK && p[0] == 1) DodoApply(p + 1);
	else DodoHostLost();
	p += 1 + DODO_BLOCK;
	if(len >= FULL_LEN && p[0] < TAG_PARTS) memcpy(hostRows.tags + p[0] * TAG_BYTES, p + 1, TAG_BYTES);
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
	desc.name = "completionist-sa";
	desc.featureBit = FEATURE_BIT;
	desc.blockTag = BLOCK_TAG;
	desc.link = LinkEvent;
	desc.fillBlock = FillBlock;
	desc.applyBlock = ApplyBlock;
	coopId = coop->registerPlugin(&desc);
	Log(coopId >= 0 ? "co-op extra registered: a guest shows the host's checklist" : "co-op refused the extra (its log says why): own checklist on each side");
}

// ---- the radar finders: a circle on the radar over the area something not yet done is in ----
enum { FIND_TAG, FIND_SNAPSHOT, FIND_HORSESHOE, FIND_OYSTER, FIND_STUNT, FIND_DODO, FINDERS_N, CIRCLES = FIND_DODO };
static bool finderOn[FINDERS_N] = { true, true, true, true, true, true };
static const char *const finderNames[FINDERS_N] = { "GANG TAG FINDER", "SNAPSHOT FINDER", "HORSESHOE FINDER", "OYSTER FINDER", "STUNT JUMP FINDER", "DODO FLARE RUNS" };
static const CRGBA finderColor[CIRCLES] = { { 90, 220, 90, 110 }, { 255, 220, 0, 100 }, { 255, 120, 0, 110 }, { 0, 200, 255, 100 }, { 255, 0, 200, 110 } };
static const float HINT_RADIUS = 40.0f;

struct Pickup {	// CPickup
	uint8_t pad0[0x10];
	int16_t pos[3], ammo;	// eighths of a metre
	int16_t model;
	uint16_t ref;
	uint8_t type, flags, pad2[2];
};
static_assert(sizeof(Pickup) == 0x20, "CPickup");
static Pickup *const pickups = (Pickup*)0x9788C0;	// CPickups::aPickUps
enum { NUM_PICKUPS = 620, PICKUP_SNAPSHOT = 20, MODEL_OYSTER = 953, MODEL_HORSESHOE = 954 };
#define PLAYER_PED		VAR(uint8_t*, 0xB7CD98)	// CWorld::Players[0].m_pPed
#define CUTSCENE_RUNNING	VAR(bool, 0xB5F851)	// CCutsceneMgr::ms_running

static V3 PickupPos(const Pickup &p) { return V3{ p.pos[0] / 8.0f, p.pos[1] / 8.0f, p.pos[2] / 8.0f }; }
static uint8_t
FlareKind(const Pickup &p)
{
	if(!p.type) return 0;
	return p.type == PICKUP_SNAPSHOT ? FLARE_SNAPSHOT : p.model == MODEL_HORSESHOE ? FLARE_HORSESHOE : p.model == MODEL_OYSTER ? FLARE_OYSTER : 0;
}
// the unique jumps: CStuntJumpManager's pool, 0x44 each: the start box's corners first, done at 0x40
struct JumpPool { uint8_t *objects; uint8_t *flags; int32_t size; };
enum { JUMPS_MAX = JUMP_BYTES * 8, TAGS_MAX = 100 };
static const uint8_t *
Jump(int i)
{
	const JumpPool *p = VAR(JumpPool*, 0xA9A888);
	return p && p->objects && i >= 0 && i < p->size && i < JUMPS_MAX && !(p->flags[i] & 0x80) ? p->objects + i * 0x44 : nullptr;
}
static void
OwnJumps(uint8_t *out)
{
	memset(out, 0, JUMP_BYTES);
	for(int i = 0; i < JUMPS_MAX; i++){
		const uint8_t *j = Jump(i);
		if(j && j[0x40]) out[i >> 3] |= 1 << (i & 7);
	}
}
static bool JumpDone(int i) { return AsGuest() ? hostRows.jumps[i >> 3] >> (i & 7) & 1 : Jump(i)[0x40] != 0; }
static V3
JumpAt(int i)
{
	const float *b = (const float*)Jump(i);
	return V3{ (b[0] + b[3]) / 2, (b[1] + b[4]) / 2, (b[2] + b[5]) / 2 };
}
// the gang tags: CTagManager::ms_tagDesc, sprayed from an alpha of 228
struct Tag { uint8_t *entity; uint8_t alpha, pad[3]; };
static Tag *const tagDesc = (Tag*)0xA9A8C0;
static int TagsN(void) { return Clamp(VAR(int32_t, 0xA9AD70), 0, TAGS_MAX); }
static const V3 &(__cdecl *const TagPos)(int) = (const V3&(__cdecl*)(int))0x49CEA0;
static void
OwnTags(uint8_t *out)
{
	for(int i = 0; i < TagsN(); i++) if(tagDesc[i].alpha >= 228) out[i >> 3] |= 1 << (i & 7);
}
static bool TagDone(int i) { return AsGuest() ? hostRows.tags[i >> 3] >> (i & 7) & 1 : tagDesc[i].alpha >= 228; }

// the area's centre: up to 38 m from the thing, in a direction and at a distance from a hash of where it is
static V2
HintCentre(float x, float y)
{
	uint32_t h = (uint32_t)(int32_t)(x * 7.0f) * 2654435761u ^ (uint32_t)(int32_t)(y * 13.0f) * 40503u;
	float ang = (h % 360) * 3.14159265f / 180.0f, off = (HINT_RADIUS - 2.0f) * sqrtf((h / 360 % 1000) / 1000.0f);
	return V2{ x + cosf(ang) * off, y + sinf(ang) * off };
}
// the nearest area of one kind the player stands in: false if none
// the nearest area of one kind the player stands in: false if none
static bool
Nearest(int kind, const V2 &me, V2 *at)
{
	float best = HINT_RADIUS * HINT_RADIUS;
	bool found = false;
	auto consider = [&](const V3 &p){
		V2 c = HintCentre(p.x, p.y);
		float d = (c.x - me.x) * (c.x - me.x) + (c.y - me.y) * (c.y - me.y);
		if(d < best){
			best = d;
			*at = c;
			found = true;
		}
	};
	if(kind == FIND_TAG){
		for(int i = 0; i < TagsN(); i++) if(tagDesc[i].entity && !TagDone(i)) consider(TagPos(i));
	}else if(kind == FIND_STUNT){
		for(int i = 0; i < JUMPS_MAX; i++) if(Jump(i) && !JumpDone(i)) consider(JumpAt(i));
	}else{
		uint8_t want = kind == FIND_SNAPSHOT ? FLARE_SNAPSHOT : kind == FIND_HORSESHOE ? FLARE_HORSESHOE : FLARE_OYSTER;
		for(int i = 0; i < NUM_PICKUPS; i++) if(FlareKind(pickups[i]) == want) consider(PickupPos(pickups[i]));
	}
	return found;
}
// a world point on the screen, by the radar's own steps (a widescreen fix that moves the radar moves these)
static V2
OnScreen(float x, float y)
{
	V2 in = { x, y }, r, s;
	((void(__cdecl*)(V2*, const V2*))0x583530)(&r, &in);	// CRadar::TransformRealWorldPointToRadarSpace
	((float(__cdecl*)(V2*))0x5832F0)(&r);	// LimitRadarPoint
	((void(__cdecl*)(V2*, const V2*))0x583480)(&s, &r);	// TransformRadarPointToScreenSpace
	return s;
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
static float *EntityPos(uint8_t *e) { float *m = *(float**)(e + 0x14); return m ? m + 12 : (float*)(e + 4); }
static uint8_t *PedCar(uint8_t *ped) { return *(uint32_t*)(ped + 0x46C) & 0x100 ? *(uint8_t**)(ped + 0x58C) : nullptr; }	// bInVehicle, m_pVehicle
static DWORD testHudAt;	// when the radar first showed (the tests')
static int testTp;	// P100_TP=N: the player is put beside a horseshoe once the radar has shown N s
static void TestTeleport(void);
static uintptr_t prevBlips;
static const uintptr_t SITE_BLIPS = 0x58AA2D;	// CHud::DrawRadar's last step, a jmp to CRadar::DrawBlips
// the radar's blips: the areas first, under them
static void __cdecl
RadarHook(void)
{
	TestTeleport();
	if(!testHudAt) testHudAt = GetTickCount();
	uint8_t *ped = PLAYER_PED;
	bool show = ped && !CUTSCENE_RUNNING;
	if(show){
		float *p = EntityPos(ped);
		V2 me = { p[0], p[1] };
		static bool had[CIRCLES];
		for(int k = 0; k < CIRCLES; k++){
			V2 at;
			bool any = finderOn[k] && Nearest(k, me, &at);
			if(any != had[k]) Log("finder: %s %s", finderNames[k], any ? "shows an area" : "shows nothing");
			had[k] = any;
			if(any) DrawArea(at, finderColor[k]);
		}
		DodoPrices();
	}
	((void(__cdecl*)(void))prevBlips)();
	if(show && dodoShown) DodoRadar(9.0f * SCREEN_H / 448.0f);	// the shop, flares and plane over the blips
}
static void
TestTeleport(void)
{
	if(!testTp || !PLAYER_PED || !testHudAt) return;
	DWORD t = GetTickCount() - testHudAt;
	if(t < (DWORD)testTp * 1000) return;
	for(int i = 0; i < NUM_PICKUPS; i++){
		if(FlareKind(pickups[i]) != FLARE_HORSESHOE) continue;
		V3 at = PickupPos(pickups[i]);
		float *pos = EntityPos(PLAYER_PED), *speed = (float*)(PLAYER_PED + 0x44);	// CPhysical::m_vecMoveSpeed
		pos[0] = at.x + 6.0f;
		pos[1] = at.y;
		pos[2] = at.z + 1.0f;
		speed[0] = speed[1] = speed[2] = 0;
		if(t > (DWORD)testTp * 1000 + 3000){
			testTp = 0;
			Log("test: player put beside the horseshoe at %.0f %.0f %.0f", at.x, at.y, at.z);
		}
		return;
	}
}

// ---- the pause menu's pages ----
#pragma pack(push, 1)
struct MenuRow { uint8_t action; char name[8]; uint8_t type; int8_t target; uint8_t pad0; int16_t x, y; uint8_t align, pad1; };
struct MenuPage { char name[8]; int8_t prev, parent; MenuRow row[12]; };	// parent: the row lit on the page gone back to
#pragma pack(pop)
static_assert(sizeof(MenuPage) == 0xE2, "CMenuScreen");
static MenuPage *const menuPages = (MenuPage*)0x8CE008;	// aScreens
static const uintptr_t MENU = 0xBA6748;	// FrontEndMenuManager
#define MENU_SCREEN		VAR(int8_t, MENU + 0x15D)
#define MENU_OPTION		VAR(int32_t, MENU + 0x54)
#define MENU_ACTIVE		VAR(uint8_t, MENU + 0x5C)
// two pages the PC menu never opens (console leftovers); co-op uses 29 and 32
enum { PAGE = 30, SUB = 31, PAGE_PAUSE = 41, PAGE_NONE = 42, ACT_BACK = 2, ACT_CHANGE = 5, ROWS = 12, ROW_LEFT = 1, ROW_CENTRE = 3 };
static const uintptr_t FN_SWITCH = 0x573680, FN_TEXT_GET = 0x6A0050;
static bool pageIn;
static int subList;	// what page SUB shows: a list, or LIST_FINDERS

static MenuRow
MakeRow(uint8_t action, const char *name, int8_t target, int16_t x, int16_t y, uint8_t align)
{
	MenuRow r = {};
	r.action = action;
	strncpy(r.name, name, sizeof(r.name));
	r.target = target;
	r.x = x;
	r.y = y;
	r.align = align;
	return r;
}
static void
SubRows(void)
{
	MenuPage &p = menuPages[SUB];
	memset(p.row, 0, sizeof(p.row));
	int n = 0;
	if(subList == LIST_FINDERS)
		for(; n < FINDERS_N; n++){
			char key[8];
			snprintf(key, sizeof(key), "P100_F%d", n);
			p.row[n] = MakeRow(ACT_CHANGE, key, SUB, 45, 100 + n * 22, ROW_LEFT);
		}
	p.row[n] = MakeRow(ACT_BACK, "FEDS_TB", 0, 320, 390, ROW_CENTRE);
}
static void
InsertPage(void)
{
	MenuPage &pause = menuPages[PAGE_PAUSE];
	int at = -1;
	for(int i = 0; i < ROWS; i++) if(!strncmp(pause.row[i].name, "FEP_STA", 8)) at = i;
	bool free = !strncmp(menuPages[PAGE].name, "FET_SG", 8) && !strncmp(menuPages[PAGE].row[0].name, "FEC_SVU", 8) &&
		!strncmp(menuPages[SUB].name, "FET_LG", 8) && !strncmp(menuPages[SUB].row[0].name, "FEC_SVU", 8);
	if(at < 0 || pause.row[ROWS - 1].action || pause.row[ROWS - 1].name[0] || !free){
		Log("the pause menu is not the game's own (stats row %d, pages %.8s %.8s): no checklist page", at, menuPages[PAGE].name, menuPages[SUB].name);
		return;
	}
	at++;	// under STATS
	for(int i = at; i < ROWS - 1; i++){	// the pages under the rows that move go back to them where they are now
		const MenuRow &r = pause.row[i];
		if(r.action != ACT_CHANGE || r.target < 0 || r.target >= PAGE_NONE) continue;
		MenuPage &t = menuPages[r.target];
		if(t.prev == PAGE_PAUSE && t.parent == i) t.parent = (int8_t)(i + 1);
	}
	memmove(&pause.row[at + 1], &pause.row[at], (ROWS - 1 - at) * sizeof(MenuRow));
	pause.row[at] = MakeRow(ACT_CHANGE, "P100_RW", PAGE, 0, 0, pause.row[at - 1].align);
	pause.row[at].type = pause.row[at - 1].type;
	for(int i = at + 1; i < ROWS; i++) pause.row[i].x = pause.row[i].y = 0;	// each under the row before

	MenuPage &p = menuPages[PAGE];
	memset(&p, 0, sizeof(p));
	strncpy(p.name, "P100_PG", 8);
	p.prev = PAGE_PAUSE;
	p.parent = (int8_t)at;
	p.row[0] = MakeRow(ACT_CHANGE, "P100_V0", SUB, 45, 104, ROW_LEFT);
	p.row[1] = MakeRow(ACT_CHANGE, "P100_V1", SUB, 335, 104, ROW_LEFT);
	p.row[2] = MakeRow(ACT_CHANGE, "P100_V2", SUB, 45, 126, ROW_LEFT);
	p.row[3] = MakeRow(ACT_CHANGE, "P100_FN", SUB, 335, 126, ROW_LEFT);
	p.row[4] = MakeRow(ACT_BACK, "FEDS_TB", 0, 320, 390, ROW_CENTRE);
	memset(&menuPages[SUB], 0, sizeof(MenuPage));
	strncpy(menuPages[SUB].name, "P100_VP", 8);
	menuPages[SUB].prev = PAGE;
	SubRows();
	pageIn = true;
	Log("menu page in: pause row %d, pages %d and %d", at, PAGE, SUB);
}
static uintptr_t prevSwitch, prevText, prevDraw;
static void __fastcall
SwitchHook(void *m, void*, int page)
{
	int cur = MENU_SCREEN;
	int8_t to = (int8_t)page;
	if(pageIn && cur == PAGE && to == SUB){
		subList = Clamp(MENU_OPTION, 0, LIST_FINDERS);
		SubRows();
		menuPages[SUB].parent = (int8_t)subList;
	}else if(pageIn && cur == SUB && to == SUB){	// a finder's row: flipped, the page stays
		int f = MENU_OPTION;
		if(subList == LIST_FINDERS && f >= 0 && f < FINDERS_N){
			finderOn[f] = !finderOn[f];
			dodoShown = finderOn[FIND_DODO];
			Log("%s %s", finderNames[f], finderOn[f] ? "on" : "off");
		}
		return;
	}
	((void(__thiscall*)(void*, int))prevSwitch)(m, page);
}
static const char *const listNames[LISTS_N] = { "IMPORTS", "RACES", "HOUSES", "RADAR FINDERS" };
static const int listTotal[3] = { IMPORTS_N, RACES_N, PROPERTIES_N };
static const char *__fastcall
TextGetHook(void *text, void*, const char *key)
{
	static char buf[64];
	if(key && !strncmp(key, "P100_", 5)){
		int i = key[5] && key[6] ? key[6] - '0' : 0;
		if(!strncmp(key + 5, "RW", 2) || !strncmp(key + 5, "PG", 2)) return "100% Checklist";
		if(!strncmp(key + 5, "FN", 2)) return "RADAR FINDERS";
		if(!strncmp(key + 5, "VP", 2)) return subList == LIST_FINDERS ? "Radar finders" : subList == LIST_RACES ? "Races" : subList == LIST_PROPERTIES ? "Houses" : "Imports";
		if(key[5] == 'F' && i >= 0 && i < FINDERS_N){
			snprintf(buf, sizeof(buf), "%s: %s", finderNames[i], finderOn[i] ? "ON" : "OFF");
			return buf;
		}
		if(key[5] == 'V' && i >= 0 && i < 3){
			int n = Bits(Mask(i));
			if(n >= listTotal[i]) snprintf(buf, sizeof(buf), "%s: DONE", listNames[i]);
			else snprintf(buf, sizeof(buf), "%s: %d OF %d", listNames[i], n, listTotal[i]);
			return buf;
		}
	}
	return ((const char*(__thiscall*)(void*, const char*))prevText)(text, key);
}

static const CRGBA white = { 235, 235, 235, 255 }, gold = { 255, 200, 60, 255 }, green = { 90, 200, 90, 255 }, black = { 0, 0, 0, 255 };
enum { FONT_TEXT = 1, FONT_PRICE = 3 };	// FONT_SUBTITLES, FONT_PRICEDOWN
static void
FontSet(float x, float y)	// for a list, at a scale in the menu's 640x448
{
	SetBackground(false, false);
	SetProportional(true);
	SetJustify(false);
	SetSlant(0);
	SetAlphaFade(255.0f);
	SetOrientation(ALIGN_LEFT);
	SetWrapx((float)SCREEN_W * 2);
	SetRightJustifyWrap(0);
	SetFontStyle(FONT_TEXT);
	SetEdge(0);
	SetDropColor(black);
	SetDropShadowPosition(1);
	SetScale(x * SCREEN_W / 640.0f, y * SCREEN_H / 448.0f);
}
static void
Text(float x, float y, const char *s, const CRGBA &c, uint8_t align = ALIGN_LEFT)
{
	SetColor(c);
	SetOrientation(align);
	PrintString(x * SCREEN_W / 640.0f, y * SCREEN_H / 448.0f, s);
}
static void
Heading(const char *s)
{
	FontSet(0.45f, 1.0f);
	Text(45, 78, s, gold);
}
static void
Panel(void)	// a dark backing for our lists
{
	float sx = SCREEN_W / 640.0f, sy = SCREEN_H / 448.0f;
	CRGBA dark = { 8, 8, 12, 215 };
	Draw2DPolygon(26*sx, 72*sy, 614*sx, 72*sy, 26*sx, 426*sy, 614*sx, 426*sy, &dark);
}
// the list, two columns, unfinished rows first
static void
DrawPage(void)
{
	char s[64];
	snprintf(s, sizeof(s), AsGuest() ? "THE HOST'S GAME: %d%% DONE" : "%d%% DONE", (int)(AsGuest() ? hostRows.percent : OwnPercent()));
	Heading(s);
	FontSet(0.27f, 0.75f);
	int n = 0, k = 0;
	for(int r = 0; r < ROWS_N; r++) n += rowDefs[r].part != PART_LIST;
	int perCol = (n + 1) / 2;
	for(int pass = 0; pass < 2; pass++)
		for(int r = 0; r < ROWS_N; r++){
			const auto &d = rowDefs[r];
			if(d.part == PART_LIST) continue;
			int done = Done(r);
			bool finished = done >= d.total;
			if(finished != (pass == 1)) continue;
			float x = k / perCol ? 325.0f : 45.0f, y = 156.0f + (k % perCol) * 15.5f;
			k++;
			const CRGBA &c = finished ? green : white;
			Text(x, y, d.name, c);
			if(finished) snprintf(s, sizeof(s), "DONE");
			else if(d.where) snprintf(s, sizeof(s), "%s", d.where);
			else snprintf(s, sizeof(s), "%d OF %d", done, d.total);
			Text(x + 260, y, s, c, ALIGN_RIGHT);
		}
	SetOrientation(ALIGN_LEFT);
	SetDropShadowPosition(0);
}
static void
DrawSubPage(void)
{
	if(subList == LIST_FINDERS){	// the toggles are the menu's rows; what they do, under them
		static const char *const help[] = {
			"NEAR SOMETHING NOT YET DONE, A CIRCLE ON THE RADAR SHOWS THE AREA IT IS IN:",
			"GREEN A GANG TAG, YELLOW A SNAPSHOT, ORANGE A HORSESHOE, BLUE AN OYSTER,",
			"PINK A STUNT JUMP.",
			"DODO FLARE RUNS: A SHOP ON GROVE STREET SELLS THE DODO FLIGHTS, THEN FLARE",
			"RUNS: A PLANE DROPS A FLARE ON THE NEAREST THING STILL TO DO.",
			"ALL ON AT EVERY START. FLIGHTS BOUGHT ARE KEPT WITH THE SAVE, ON OR OFF.",
		};
		FontSet(0.27f, 0.75f);
		for(int i = 0; i < COUNT(help); i++) Text(45, 250.0f + i * 16 + (i >= 3 ? 8 : 0) + (i >= 5 ? 8 : 0), help[i], white);
		SetDropShadowPosition(0);
		return;
	}
	uint32_t m = Mask(subList);
	int n = listTotal[subList];
	char s[64];
	snprintf(s, sizeof(s), "%s%d OF %d %s", AsGuest() ? "THE HOST'S GAME: " : "", Bits(m), n,
		subList == LIST_IMPORTS ? "DELIVERED" : subList == LIST_RACES ? "WON" : "BOUGHT");
	Heading(s);
	const char *const *names = subList == LIST_IMPORTS ? importCars : subList == LIST_RACES ? raceNames : propertyNames;
	int cols = subList == LIST_IMPORTS ? 3 : 2, perCol = (n + cols - 1) / cols;
	float top = 112, rowH = 16.5f, step = 560.0f / cols, width = step - 20;
	if(subList == LIST_IMPORTS){
		FontSet(0.32f, 0.85f);
		for(int c = 0; c < 3; c++){ snprintf(s, sizeof(s), "LIST %d", c + 1); Text(45 + c * step, 112, s, gold); }
		top = 138;
		rowH = 23;
	}
	FontSet(0.27f, 0.75f);
	for(int i = 0; i < n; i++){
		bool in = m >> i & 1;
		float x = 45 + i / perCol * step, y = top + i % perCol * rowH;
		Text(x, y, names[i], in ? green : white);
		Text(x + width, y, in ? "DONE" : "-", in ? green : white, ALIGN_RIGHT);
	}
	SetOrientation(ALIGN_LEFT);
	SetDropShadowPosition(0);
}

// ---- test switches (TESTHOOKS builds only set them) ----
static int testOpen, testSub = -1;	// P100_SHOW=N: the pause menu opens after N s, our page 5 s later; P100_SUB=N its row N
static bool testAlone, testFake, testFind, testLoad;
static DWORD WINAPI
TestPause(LPVOID)
{
	Sleep(testOpen * 1000);
	for(int i = 0; i < 600 && !pageIn; i++){	// again until it shows: a request during a load or a fade is dropped
		if(!MENU_ACTIVE && VAR(int, 0xC8D4C0) == 9) VAR(uint8_t, MENU + 0x33) = 1;	// m_bActivateMenuNextFrame
		Sleep(3000);
	}
	return 0;
}
static DWORD WINAPI
TestAlone(LPVOID)	// the logo and intro movies end as on a key press
{
	for(int last = -1;;){
		int s = VAR(int, 0xC8D4C0);
		if(s != last) Log("test: game state %d", last = s);
		if(s == 2 || s == 4) InterlockedCompareExchange((LONG*)0xC8D4C0, s + 1, s);
		Sleep(20);
	}
}
static void
TestMenu(void *m)
{
	static DWORD pauseAt, pageAt, subAt;
	static int frames;
	DWORD now = GetTickCount();
	if(testAlone && VAR(int, 0xC8D4C0) == 7 && ++frames == 30){	// the main menu: its New Game
		VAR(uint8_t, 0xB72910) = 0;
		((void(__thiscall*)(void*))0x573330)(m);	// CMenuManager::DoSettingsBeforeStartingAGame
		VAR(uint8_t, MENU + 0x32) = 1;	// m_bDontDrawFrontEnd
		Log("test: new game started from the main menu");
	}
	if(testLoad && MENU_SCREEN == PAGE_PAUSE){	// slot 8 through the menu's own loading page
		testLoad = false;
		VAR(uint8_t, MENU + 0x15F) = 7;	// m_SelectedSlot
		MENU_SCREEN = 13;	// SCREEN_LOAD_FIRST_SAVE
		Log("test: loading slot 8");
	}
	if(testFake && MENU_SCREEN == PAGE_PAUSE){
		testFake = false;
		testMask[0] = 0x3F1; testMask[1] = 0x20013; testMask[2] = 0x5;
		Log("test: some of each list marked in");
	}
	if(!testOpen || !pageIn) return;
	if(MENU_SCREEN == PAGE_PAUSE && !pageAt){
		if(!pauseAt) pauseAt = now;
		else if(now - pauseAt > 5000){
			pageAt = now;
			SwitchHook(m, nullptr, PAGE);
			Log("test: our page opened");
		}
	}else if(MENU_SCREEN == PAGE && pageAt && testSub >= 0 && now - pageAt > 5000){
		MENU_OPTION = testSub;
		SwitchHook(m, nullptr, SUB);
		Log("test: list %d opened", testSub);
		testSub = -1;
		subAt = now;
	}else if(MENU_SCREEN == SUB && testFind && now - subAt > 3000){
		testFind = false;
		MENU_OPTION = FIND_STUNT;
		SwitchHook(m, nullptr, SUB);
	}
}
static const uintptr_t SITE_DRAW = 0x57BA58, DRAW_START = 0x5794A0, DRAW_END = 0x57A200;	// DrawBackground's call of DrawStandardMenus, and its code
static void __fastcall
DrawHook(void *m, void*, int title)
{
	static bool tried;
	if(!tried && MENU_SCREEN == PAGE_PAUSE){	// the first pause menu: co-op's rows are in by then
		tried = true;
		InsertPage();
	}
#ifdef TESTHOOKS
	TestMenu(m);
#endif
	int page = pageIn ? MENU_SCREEN : -1;
	if(page == PAGE || page == SUB) Panel();
	((void(__thiscall*)(void*, int))prevDraw)(m, title);
	if(page == PAGE) DrawPage();
	if(page == SUB) DrawSubPage();
}

// ---- the Dodo flare runs' game glue (src/dodo.h) and their hooks ----
static uint8_t *(__cdecl *const GetPed)(int32_t) = (uint8_t*(__cdecl*)(int32_t))0x54FF90;	// CPools::GetPed
static void *(__cdecl *const GetVehicle)(int32_t) = (void*(__cdecl*)(int32_t))0x54FFF0;
static int32_t (__cdecl *const GetVehicleRef)(void*) = (int32_t(__cdecl*)(void*))0x54FFC0;
static void (__cdecl *const RegisterCorona)(uint32_t, void*, uint8_t, uint8_t, uint8_t, uint8_t, const V3&, float, float, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, float, bool, float, bool, float, bool, bool) =
	(void(__cdecl*)(uint32_t, void*, uint8_t, uint8_t, uint8_t, uint8_t, const V3&, float, float, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, float, bool, float, bool, float, bool, bool))0x6FC580;
static void (__cdecl *const AddLight)(uint8_t, V3, V3, float, float, float, float, uint8_t, bool, void*) =
	(void(__cdecl*)(uint8_t, V3, V3, float, float, float, float, uint8_t, bool, void*))0x7000E0;	// CPointLights::AddLight
static bool (__cdecl *const LineClear)(const V3&, const V3&, bool, bool, bool, bool, bool, bool, bool) =
	(bool(__cdecl*)(const V3&, const V3&, bool, bool, bool, bool, bool, bool, bool))0x56A490;	// CWorld::GetIsLineOfSightClear
static bool (__cdecl *const CalcScreenCoors)(const V3&, V3*, float*, float*, bool, bool) = (bool(__cdecl*)(const V3&, V3*, float*, float*, bool, bool))0x70CE30;
static float (__cdecl *const FindGroundZ)(float, float, float, bool*, void**) = (float(__cdecl*)(float, float, float, bool*, void**))0x5696C0;
static void (__thiscall *const SetHeading)(void*, float) = (void(__thiscall*)(void*, float))0x43E0C0;	// CPlaceable: its position kept
enum { MI_DODO = 593, KEEP_IN_MEMORY = 8, STATUS_ABANDONED = 4, CARLOCK_LOCKED = 2 };

static bool
PedAt(uint8_t *ped, V3 *pos, bool *onFoot)
{
	if(!ped) return false;
	uint8_t *veh = PedCar(ped);
	*onFoot = !veh;
	float *p = EntityPos(veh ? veh : ped);
	*pos = V3{ p[0], p[1], p[2] };
	return true;
}
static bool GamePlayer(V3 *pos, bool *onFoot) { return !CUTSCENE_RUNNING && PedAt(PLAYER_PED, pos, onFoot); }
static bool
GameAvatar(V3 *pos, bool *onFoot)
{
	if(!coop || coopId < 0 || coop->role() != COOP_ROLE_HOST || !coop->peerHasMe(coopId)) return false;
	int32_t ref = coop->otherPed();
	return ref >= 0 && PedAt(GetPed(ref), pos, onFoot);
}
static bool GameGuest(void) { return AsGuest(); }
static int32_t &GameMoney(void) { return VAR(int32_t, 0xB7CD98 + 0xB8); }	// CWorld::Players[0].m_nMoney
static uint32_t GameMs(void) { return VAR(uint32_t, 0xB7CB84); }
static uint32_t GameFrame(void) { return VAR(uint32_t, 0xB7CB4C); }
static V3 GameCamera(void) { float *p = EntityPos((uint8_t*)0xB6F028); return V3{ p[0], p[1], p[2] }; }	// TheCamera
static void
GameHelp(const wchar_t *s)
{
	char buf[400];
	int n = 0;
	for(; s[n] && n < COUNT(buf) - 1; n++) buf[n] = (char)s[n];
	buf[n] = 0;
	((void(__cdecl*)(const char*, bool, bool, bool))0x588BE0)(buf, false, false, false);	// CHud::SetHelpMessage
}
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
	RegisterCorona(id, nullptr, r, g, b, 255, at, size, range, 0, 0, 0, 1, 0, 0.0f, false, 1.5f, false, 15.0f, false, false);
}
static void GameLight(const V3 &at, float radius, float r, float g, float b) { AddLight(0, at, V3{ 0, 0, 0 }, radius, r, g, b, 0, false, nullptr); }
static void
GamePickupGlow(uint32_t id, const V3 &at, uint8_t r, uint8_t g, uint8_t b)
{
	AddLight(0, at, V3{ 0, 0, 0 }, 3.5f, r / 512.0f, g / 512.0f, b / 512.0f, 0, true, nullptr);
	RegisterCorona(id, nullptr, r / 2, g / 2, b / 2, 255, at, 1.2f, 50.0f, 0, 0, 1, 0, 0, 0.0f, false, 1.5f, false, 15.0f, false, false);
}
static void
GameMesh(void *verts, int n, const uint16_t *idx, int ni)
{
	int (__cdecl *set)(int, uintptr_t) = *(int(__cdecl**)(int, uintptr_t))(VAR(uint8_t*, 0xC97B24) + 0x20);	// RwRenderStateSet
	set(1, 0);	// no texture
	set(6, 1);	// z test
	set(8, 1);	// z write
	set(12, 0);	// no vertex alpha
	if(((void*(__cdecl*)(void*, uint32_t, void*, uint32_t))0x7EF450)(verts, n, nullptr, 0)){	// RwIm3DTransform
		((void*(__cdecl*)(int, const uint16_t*, int))0x7EF550)(3, idx, ni);	// RwIm3DRenderIndexedPrimitive
		((int(__cdecl*)(void))0x7EF520)();	// RwIm3DEnd
	}
}
static void
GameParticle(bool smoke, const V3 &at, float rise, float size)
{
	struct Mult { float r, g, b, a, size, rot, life; } mult = { 0.9f, 0.35f, 0.25f, 0.6f, size, 1.0f, 0.8f };
	if(!smoke){ mult.r = 1.0f; mult.g = 0.5f; mult.b = 0.15f; mult.life = 0.3f; }
	void *system = VAR(void*, 0xA9AE00 + 0x24);	// g_fx.m_SmokeII3expand
	V3 vel = { 0, 0, rise };
	if(system) ((void(__thiscall*)(void*, const V3*, const V3*, float, Mult*, float, float, float, bool))0x4AA540)(system, &at, &vel, 0.0f, &mult, -1.0f, 1.2f, 0.6f, false);
}
static float GameGroundZ(float x, float y, float z, bool *found) { return FindGroundZ(x, y, z, found, nullptr); }
static int GameLevel(const V3 &) { return 0; }	// one map, no islands to load
// the plane, placed here each frame: static (no physics moving it), no collision, engine on, locked, abandoned, and proof to all
static int32_t
GamePlaneMake(const V3 &at, float heading)
{
	if(*(uint8_t*)(0x8E4CC0 + MI_DODO * 0x14 + 0x10) != 1){	// CStreaming::ms_aInfoForModel[..].m_nLoadState
		((void(__cdecl*)(int, int))0x4087E0)(MI_DODO, KEEP_IN_MEMORY);
		return -1;
	}
	uint8_t *v = ((uint8_t*(__cdecl*)(int, V3, bool))0x431F80)(MI_DODO, at, false);	// CCarCtrl::CreateCarForScript
	if(!v) return -1;
	((void(__cdecl*)(int))0x409C10)(MI_DODO);	// CStreaming::SetModelIsDeletable: the vehicle holds it now
	*(uint32_t*)(v + 0x1C) = (*(uint32_t*)(v + 0x1C) & ~1u) | 4;	// not bUsesCollision; bIsStatic
	v[0x36] = (v[0x36] & 7) | STATUS_ABANDONED << 3;
	*(uint32_t*)(v + 0x40) |= 0xBC0000;	// bullet, fire, collision, melee and explosion proof
	v[0x428] |= 0x10;	// bEngineOn
	*(int32_t*)(v + 0x4F8) = CARLOCK_LOCKED;
	GamePlanePlace(v, at, heading);
	return GetVehicleRef(v);
}
static void *GamePlane(int32_t ref) { return GetVehicle(ref); }
static void
GamePlanePlace(void *v, const V3 &at, float heading)
{
	uint8_t *e = (uint8_t*)v;
	SetHeading(e, heading);
	float *p = EntityPos(e);
	p[0] = at.x; p[1] = at.y; p[2] = at.z;
	*(float*)(e + 0x9C4) = 0.34f;	// CPlane::m_fPropSpeed, at full
	((void(__thiscall*)(void*))0x446F90)(e);	// CEntity::UpdateRW
	((void(__thiscall*)(void*))0x532B00)(e);	// UpdateRwFrame
	((void(__thiscall*)(void*))0x542560)(e);	// CPhysical::RemoveAndAdd: its world sectors again
}
static void
GamePlaneRemove(void *v)
{
	((void(__cdecl*)(void*))0x563280)(v);	// CWorld::Remove
	((void(__thiscall*)(void*, int))(*(void***)v)[0])(v, 1);	// its deleting destructor
}
static int
GameItems(DodoItem *out, int cap)
{
	int n = 0;
	for(int i = 0; i < TagsN() && n < cap; i++)
		if(tagDesc[i].entity && !TagDone(i)) out[n++] = DodoItem{ FLARE_TAG, (int16_t)i, TagPos(i), true };
	for(int i = 0; i < NUM_PICKUPS && n < cap; i++){
		uint8_t kind = FlareKind(pickups[i]);
		if(kind) out[n++] = DodoItem{ kind, (int16_t)i, PickupPos(pickups[i]), true };
	}
	for(int i = 0; i < JUMPS_MAX && n < cap; i++)
		if(Jump(i) && !JumpDone(i)) out[n++] = DodoItem{ FLARE_JUMP, (int16_t)i, JumpAt(i), true };
	return n;
}
static bool
GameItemDone(const DodoItem &f)
{
	if(f.index < 0) return true;
	if(f.kind == FLARE_JUMP) return !Jump(f.index) || JumpDone(f.index);
	if(f.kind == FLARE_TAG) return f.index >= TagsN() || TagDone(f.index);
	return f.index >= NUM_PICKUPS || FlareKind(pickups[f.index]) != f.kind;
}
static V2 GameRadar(float x, float y) { return OnScreen(x, y); }
// a, b, c, d around the quad: the polygon takes them as a rectangle's (top left, top right, bottom left, bottom right)
static void GameQuad(const V2 &a, const V2 &b, const V2 &c, const V2 &d, const CRGBA &col) { Draw2DPolygon(a.x, a.y, b.x, b.y, d.x, d.y, c.x, c.y, &col); }
// as the game draws a pickup's price: over it, near the camera, fading out, sized by its distance; not through walls or objects
static void
GamePickupText(const V3 &pos, const char *s, uint8_t r, uint8_t g, uint8_t b)
{
	const float maxDist = 14.0f;
	V3 cam = GameCamera(), at = { pos.x, pos.y, pos.z + 0.7f }, sc;
	float dx = at.x - cam.x, dy = at.y - cam.y, dz = at.z - cam.z;
	float dist = sqrtf(dx * dx + dy * dy + dz * dz), w, h;
	if(dist >= maxDist || !CalcScreenCoors(at, &sc, &w, &h, true, true)) return;
	if(!LineClear(cam, pos, true, false, false, true, true, true, false) ||
	   !LineClear(cam, at, true, false, false, true, true, true, false)) return;
	uint8_t alpha = (uint8_t)((1.0f - dist / maxDist) * 128.0f);
	if(!alpha) return;
	float most = SCREEN_W / 640.0f, sx = w / 30.0f, sy = h / 30.0f;
	FontSet(1, 1);
	SetDropShadowPosition(0);
	SetFontStyle(FONT_PRICE);
	SetOrientation(ALIGN_CENTRE);
	SetCentreSize((float)SCREEN_W);
	SetScale(sx < most ? sx : most, sy < most ? sy : most);
	SetColor(CRGBA{ r, g, b, alpha });
	PrintString(sc.x, sc.y, s);
	SetOrientation(ALIGN_LEFT);
}

static int testDodo;	// P100_DODO=1: money, the player into the flights' spot, then the flare run's, then by the flare; 2: then a save in slot 8 and its load
static void
TestDodo(void)
{
	static DWORD at;
	static int stage;
	DWORD now = GetTickCount();
	if(!testDodo || !PLAYER_PED || CUTSCENE_RUNNING || !testHudAt || now - testHudAt < 20000) return;
	uint8_t *ped = PLAYER_PED;
	auto put = [&](float x, float y, float z, float face){
		float *pos = EntityPos(ped), *speed = (float*)(ped + 0x44);
		pos[0] = x; pos[1] = y; pos[2] = z;
		speed[0] = speed[1] = speed[2] = 0;
		*(float*)(ped + 0x558) = *(float*)(ped + 0x55C) = face;	// m_fCurrentRotation, m_fAimingRotation
	};
	auto spot = [&](int k, float dx){
		bool found = false;
		float z = GameGroundZ(dodoSpot[k][0] + dx, dodoSpot[k][1], dodoSpot[k][2] + 3.0f, &found);
		put(dodoSpot[k][0] + dx, dodoSpot[k][1], (found ? z : dodoSpot[k][2]) + 1.0f, 1.5708f);	// facing -x: the spot ahead
	};
	bool next = false;
	DWORD t = now - at;
	switch(stage){
	case 0: GameMoney() = 2000000; Log("test: dodo: money $2,000,000"); next = true; break;
	case 1: spot(0, 4.0f); next = t > 6000; break;
	case 2: spot(0, 0.0f); testBuyKey = t > 600 && t < 900; next = t > 1500; break;
	case 3: spot(1, 4.0f); next = t > 3000; if(next) Log("test: dodo: beside the flare run's spot"); break;
	case 4: spot(1, 4.0f); next = t > 8000; break;
	case 5: spot(1, 0.0f); testBuyKey = t > 600 && t < 900; next = t > 1500; break;
	case 6:
		if(dodo.flying && dodo.started){	// the plane 150 m short of the buyer: the player faces it
			V3 me = { EntityPos(ped)[0], EntityPos(ped)[1], EntityPos(ped)[2] };
			if(Dist2(dodo.at, me) < 150.0f * 150.0f){
				put(me.x, me.y, me.z, atan2f(-(dodo.at.x - me.x), dodo.at.y - me.y));
				Log("test: dodo: the plane coming, at %.0f %.0f %.0f", dodo.at.x, dodo.at.y, dodo.at.z);
				next = true;
			}
		}
		break;
	case 7:
		if(dodo.dropped){	// the player 16 m short of where the flare lands
			V3 f = dodo.run.item.at;
			float x = f.x - dodo.dir.x * 16.0f, y = f.y - dodo.dir.y * 16.0f;
			bool found = false;
			float z = GameGroundZ(x, y, f.z + 3.0f, &found);
			put(x, y, (found ? z : f.z) + 1.0f, atan2f(-dodo.dir.x, dodo.dir.y));
			Log("test: dodo: by the flare");
			next = true;
		}
		break;
	case 8:
		if(!dodo.flying){
			Log("test: dodo: done");
			if(testDodo == 2) Log("test: saved in slot 8: %s", ((uint32_t(__thiscall*)(void*, int))0x619060)((void*)0xC17034, 7) == 0 ? "ok" : "failed");	// C_PcSave::SaveSlot
			if(testDodo == 2){ testLoad = true; VAR(uint8_t, MENU + 0x33) = 1; }	// m_bActivateMenuNextFrame
			testDodo = 0;
		}
		break;
	}
	if(next){ stage++; at = now; testBuyKey = false; }
}

static uintptr_t prevFx, prevPickups, prevSave, prevLoad, prevReInit;
static const uintptr_t SITE_FX = 0x726ADA, SITE_PICKUPS = 0x53C0AD, SITE_SAVE = 0x619081, SITE_LOAD = 0x53C70B, SITE_REINIT = 0x53C6DB;
// CSpecialFX::Render's call of CBrightLights::Render: the world drawn, its effects next
static void __cdecl
FxHook(void)
{
	if(!CUTSCENE_RUNNING) DodoModels();
	((void(__cdecl*)(void))prevFx)();
}
// CGame::Process's call of CPickups::Update: the Dodo's frame after the pickups'
static void __cdecl
PickupsHook(void)
{
	((void(__cdecl*)(void))prevPickups)();
	TestDodo();
	DodoFrame();
	DodoPlane();
}
// ours beside a save: the user files folder and the save's own file name (the exe keeps it with a folder in one place, without in another)
static const char *
SaveName(const char *name)
{
	static char path[600];
	for(const char *p = name; *p; p++) if(*p == '\\' || *p == '/') name = p + 1;
	snprintf(path, sizeof(path), "%s\\%s", ((const char*(__cdecl*)(void))0x744FB0)(), name);	// InitUserDirectories
	Log("save file: %s", name);
	return path;
}
// C_PcSave::SaveSlot's GenericSave: once the save is written, ours beside it
static bool __cdecl
SaveHook(void)
{
	bool ok = ((bool(__cdecl*)(void))prevSave)();
	if(ok) DodoSaved(SaveName((const char*)0xC16DB8));	// CGenericGameStorage::ms_SaveFileName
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
LoadHook(bool *variables)
{
	bool ok = ((bool(__cdecl*)(bool*))prevLoad)(variables);
	if(ok) DodoLoaded(SaveName((const char*)0xC15F60));	// ms_LoadFileNameWithPath
	return ok;
}

// patch::Call for a jmp: a tail call
static uintptr_t
PatchJmp(uintptr_t at, void *to)
{
	uint8_t *p = (uint8_t*)at;
	if(*p != 0xE9) return 0;
	uintptr_t was = at + 5 + *(int32_t*)(p + 1);
	DWORD old;
	if(!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return 0;
	*(int32_t*)(p + 1) = (int32_t)((uintptr_t)to - at - 5);
	VirtualProtect(p, 5, old, &old);
	FlushInstructionCache(GetCurrentProcess(), p, 5);
	return was;
}
// every call of fn in a range pointed at to; one another mod pointed elsewhere keeps that mod's target
static int
PatchCalls(uintptr_t from, uintptr_t end, uintptr_t fn, void *to)
{
	int n = 0;
	for(uintptr_t a = from; a < end; a++){
		uint8_t *p = (uint8_t*)a;
		if(*p != 0xE8 || a + 5 + *(int32_t*)(p + 1) != fn) continue;
		patch::Call(a, to);
		n++;
		a += 4;
	}
	return n;
}
static void
Init(void)
{
	uint32_t entry = patch::EntryRva();
	if(entry != ENTRY_10){
		Log("not GTA San Andreas 1.0 US (entry point 0x%X): nothing installed", entry);
		return;
	}
	prevSwitch = FN_SWITCH;
	prevText = FN_TEXT_GET;
	prevDraw = patch::Call(SITE_DRAW, (void*)DrawHook);
	if(!prevDraw){
		Log("the menu draw call at 0x%X is not a call: another mod changed it, nothing installed", (unsigned)SITE_DRAW);
		return;
	}
	int texts = PatchCalls(DRAW_START, DRAW_END, FN_TEXT_GET, (void*)TextGetHook);
	int switches = PatchCalls(0x576000, 0x57E000, FN_SWITCH, (void*)SwitchHook);
#ifdef TESTHOOKS	// test switches: tools/build.sh with TESTHOOKS=1 only, never in a release
	auto env = [](const char *name){ char b[16]; return GetEnvironmentVariableA(name, b, sizeof(b)) ? atoi(b) : 0; };
	char b[16];
	testOpen = env("P100_SHOW");
	if(GetEnvironmentVariableA("P100_SUB", b, sizeof(b))) testSub = Clamp(atoi(b), 0, LIST_FINDERS);
	if(env("P100_FIND")){ testSub = LIST_FINDERS; testFind = true; }
	testAlone = env("P100_ALONE") != 0;
	testFake = env("P100_FAKE") != 0;
	testTp = env("P100_TP");
	testDodo = env("P100_DODO");
	if(testFake){ testMask[0] = 0x3F1; testMask[1] = 0x20013; testMask[2] = 0x5; }
	if(testOpen) CreateThread(nullptr, 0, TestPause, nullptr, 0, nullptr);
	if(testAlone) CreateThread(nullptr, 0, TestAlone, nullptr, 0, nullptr);
#endif
	prevFx = patch::Call(SITE_FX, (void*)FxHook);
	if(!prevFx) Log("the effects' call at 0x%X is not a call: another mod changed it, no Dodo shop models", (unsigned)SITE_FX);
	prevBlips = PatchJmp(SITE_BLIPS, (void*)RadarHook);
	if(!prevBlips) Log("the radar's blip jump at 0x%X is not a jump: another mod changed it, no radar finders", (unsigned)SITE_BLIPS);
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
	Log("100%% checklist in: menu draw chained to 0x%X, %d text calls, %d page switches", (unsigned)prevDraw, texts, switches);
}

BOOL WINAPI
DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if(reason == DLL_PROCESS_ATTACH) Init();
	return TRUE;
}
