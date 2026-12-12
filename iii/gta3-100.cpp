// gta3-100.cpp -- the 100% checklist for GTA III 1.0: what is left for 100%, a page of the pause menu.
// Unfinished rows first, finished ones green at the bottom. Beside coop3.asi a co-op guest shows the host's progress.
#include "../src/patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
static int ScmFlags(int first, int n) { int d = 0; for(int i = 0; i < n; i++) d += ScriptVar(first + i) != 0; return d; }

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
	case 13: *total = 16; *done = ScmFlags(931, 16); return "PORTLAND IMPORT-EXPORT";
	case 14: *total = 16; *done = ScmFlags(982, 16); return "SHORESIDE IMPORT-EXPORT";
	case 15:
		*total = 7;
		*done = 0;
		for(int i = 0; i < 32; i++) *done += (CRANE_BITS >> i) & 1;
		return "EMERGENCY VEHICLE CRANE";
	}
	return nullptr;
}

// ---- co-op: an extra of coop3.asi (include/coop_plugin.h, its docs/PLUGINS.md) ----
// The guest runs no mission script, so its own counts mean nothing: the host sends its counts and percentage in a block of the
// state packet (twice a second: a lost packet is made good by the next), and a guest with them shows the host's checklist.
// Without co-op, or the other player lacking this plugin, each side shows its own game.
#include "../include/coop_plugin.h"
enum { FEATURE_BIT = 16, BLOCK_TAG = 128, BLOCK_ROWS = 40, SEND_MS = 500 };
static const CoopApi *coop;
static int32_t coopId = -1;
static struct { bool valid; int n; uint8_t done[BLOCK_ROWS]; float percent; } hostRows;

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

static float
OwnPercent(void)
{
	return PROGRESS_TOTAL > 0 ? PROGRESS_MADE * 100.0f / PROGRESS_TOTAL : 0;
}

static int32_t COOP_PLUGIN_CALL
FillBlock(uint8_t *out, int32_t cap)
{
	static uint32_t last;
	if(coop->role() != COOP_ROLE_HOST) return 0;
	uint32_t now = coop->nowMs();
	if(last && (int32_t)(now - last) < SEND_MS) return 0;
	int n = 0, done, total;
	const char *where;
	while(n < BLOCK_ROWS && OwnRow(n, &done, &total, &where)) n++;
	if(2 + n + 2 > cap) return 0;
	last = now;
	uint16_t pct = (uint16_t)(OwnPercent() * 100.0f);
	out[0] = 1;	// this block's version
	out[1] = (uint8_t)n;
	for(int i = 0; i < n; i++){
		OwnRow(i, &done, &total, &where);
		out[2 + i] = (uint8_t)Clamp(done, 0, 255);
	}
	memcpy(out + 2 + n, &pct, 2);
	return 2 + n + 2;
}

static void COOP_PLUGIN_CALL
ApplyBlock(const uint8_t *data, int32_t len)
{
	if(len < 2 || data[0] != 1 || data[1] > BLOCK_ROWS || len < 2 + data[1] + 2) return;
	if(!hostRows.valid) Log("the host's checklist arrived: %d rows", data[1]);
	hostRows.n = data[1];
	memcpy(hostRows.done, data + 2, hostRows.n);
	uint16_t pct;
	memcpy(&pct, data + 2 + hostRows.n, 2);
	hostRows.percent = pct / 100.0f;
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
	desc.name = "gta3-100";
	desc.featureBit = FEATURE_BIT;
	desc.blockTag = BLOCK_TAG;
	desc.link = LinkEvent;
	desc.fillBlock = FillBlock;
	desc.applyBlock = ApplyBlock;
	coopId = coop->registerPlugin(&desc);
	Log(coopId >= 0 ? "co-op extra registered: a guest shows the host's checklist" : "co-op refused the extra (its log says why): own checklist on each side");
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
static const int PAGE = 22, PAGE_PAUSE = 52, ACT_CHANGE = 2;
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
	if(at < 0 || pause.row[17].name[0] || pause.row[17].action || !SameName(p[PAGE].name, "MCDNSP")){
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
	MenuRow back = { ACT_CHANGE, "FEDS_TB", 0, 0 };	// BACK, to the pause menu on our row
	c.row[0] = back;
	// eight rows put QUIT on the title bar: the pause menu's rows move closer
	// (CMenuManager::Draw's pause case: mov [esp+0x34],117 (header); mov [esp+0x30],24 (row height), 20 here)
	static const uint8_t was[] = { 0xC7,0x44,0x24,0x34,0x75,0,0,0, 0xC7,0x44,0x24,0x30,0x18,0,0,0 };
	static const uint8_t now[] = { 0xC7,0x44,0x24,0x34,0x75,0,0,0, 0xC7,0x44,0x24,0x30,0x14,0,0,0 };
	if(!patch::Bytes(0x47B1EE, was, now, sizeof(was))) Log("the pause menu's row spacing was changed by another mod: left as it is");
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
	static wchar_t title[32];
	if(key && (SameName(key, "P100_RW") || SameName(key, "P100_PG"))) return Wide("100% CHECKLIST", title);
	return ((wchar_t *(__fastcall*)(void*, void*, const char*))FN_TEXT_GET)(text, nullptr, key);
}

static void
Text(float x, float y, const char *s)
{
	wchar_t buf[128];
	PrintString(x, y, Wide(s, buf));
}

// the list, under the page's BACK row (drawn by the exe at the top left); the page's title is the exe's, bottom right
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
		strncpy(names[n], l.name, sizeof(names[n]) - 1);	// a row's name may be a static buffer reused by the next
		names[n][sizeof(names[n]) - 1] = 0;
		l.name = names[n];
		lines[n++] = l;
	}
	float pct = AsGuest() ? hostRows.percent : OwnPercent();

	// two columns of up to 13 rows between the BACK row and the title bar, unfinished rows first
	const float colLeft[2] = { 28*sx, 330*sx }, colW = 282*sx, top = 140*sy, rowH = 16.5f*sy;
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
	SetFontStyle(0);
	SetScale(0.5f*sx, 0.9f*sy);
	SetColor(&gold);
	SetRightJustifyOff();
	snprintf(s, sizeof(s), AsGuest() ? "THE HOST'S GAME: %d%% DONE" : "%d%% DONE", (int)pct);
	Text(colLeft[0], 92*sy, s);

	SetScale(0.3f*sx, 0.62f*sy);
	int perCol = (n + 1) / 2, k = 0;
	for(int pass = 0; pass < 2; pass++)
		for(int i = 0; i < n; i++){
			const Line &l = lines[i];
			bool finished = l.done >= l.total;
			if(finished != (pass == 1)) continue;
			float x = colLeft[k / perCol], y = top + 4*sy + (k % perCol) * rowH;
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

// test only (P100_SHOW=1): once the pause menu shows, our page opens 5 s later
static int testOpen;
static DWORD testPauseAt;

static void __fastcall
DrawHook(void *m, void*)
{
	static bool tried;
	if(!tried && MENU_SCREEN == PAGE_PAUSE){	// the first pause menu: co-op's rows are in by then
		tried = true;
		InsertPage();
	}
	if(testOpen && MENU_SCREEN == PAGE_PAUSE){
		if(!testPauseAt) testPauseAt = GetTickCount();
		else if(GetTickCount() - testPauseAt > 5000 && pageIn){
			MENU_SCREEN = PAGE;
			MENU_OPTION = 0;
			testOpen = 0;
			Log("test: our page opened");
		}
	}
	((void(__fastcall*)(void*, void*))prevDraw)(m, nullptr);
	if(pageIn && MENU_SCREEN == PAGE) DrawPage();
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
	char env[16];
	if(GetEnvironmentVariableA("P100_SHOW", env, sizeof(env)) && atoi(env) > 0){
		testOpen = 1;
	}
	Log("100%% checklist in: menu draw chained to 0x%X, %d text calls", (unsigned)prevDraw, n);
}

BOOL WINAPI
DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if(reason == DLL_PROCESS_ATTACH) Init();
	return TRUE;
}
