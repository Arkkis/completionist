// gta3-100.cpp -- the 100% checklist for GTA III 1.0: what is left for 100%, drawn over the game while a key toggles it.
// Unfinished rows first, finished ones green at the bottom. Beside coop3.asi a co-op guest shows the host's progress
// (the guest runs no script, so its own flags say nothing); alone, or as host, the game's own.
#include "../src/patch.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the 1.0 exe ----
static const uint32_t ENTRY_10 = 0x1C1E70;	// AddressOfEntryPoint of 1.0 (1.1 is 0x1C2130, Steam 0x1C6FD0)
static const uintptr_t SITE_DRAWFONTS = 0x48E443;	// Render2dStuff's call of CFont::DrawFonts

struct CRGBA { uint8_t r, g, b, a; };
struct CRect { float left, bottom, right, top; };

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
static void (*const DrawRect)(const CRect&, const CRGBA&) = (void(*)(const CRect&, const CRGBA&))0x51F970;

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

// ---- co-op: coop3.asi's exports, when it carries them ----
// int CoopIsGuest(void); const char *CoopChecklistRow(int row, int *done, int *total, const char **where); float CoopChecklistPercent(void)
// (the host's rows and percentage, kept by the co-op mod for its guest); without them every side shows its own game.
typedef int (*IsGuestFn)(void);
typedef const char *(*RowFn)(int, int*, int*, const char**);
typedef float (*PercentFn)(void);
static IsGuestFn coopIsGuest;
static RowFn coopRow;
static PercentFn coopPercent;

static void
FindCoop(void)
{
	HMODULE coop = GetModuleHandleA("coop3.asi");
	if(!coop) return;
	coopIsGuest = (IsGuestFn)GetProcAddress(coop, "CoopIsGuest");
	coopRow = (RowFn)GetProcAddress(coop, "CoopChecklistRow");
	coopPercent = (PercentFn)GetProcAddress(coop, "CoopChecklistPercent");
	Log("coop3.asi found: %s", coopIsGuest && coopRow && coopPercent ? "guest shows the host's progress" : "no checklist exports, own progress on both sides");
}

static bool
AsGuest(void)
{
	return coopIsGuest && coopRow && coopPercent && coopIsGuest();
}

static const char*
Row(int row, int *done, int *total, const char **where)
{
	if(AsGuest()) return coopRow(row, done, total, where);
	return OwnRow(row, done, total, where);
}

// ---- the overlay ----
static int toggleKey = VK_F7;
static bool shown;
static uintptr_t prevDrawFonts;

static bool
OurWindowInFront(void)
{
	DWORD pid = 0;
	HWND w = GetForegroundWindow();
	if(w) GetWindowThreadProcessId(w, &pid);
	return pid == GetCurrentProcessId();
}

static void
Text(float x, float y, const char *s)
{
	wchar_t buf[128];
	char a[128];
	strncpy(a, s, sizeof(a) - 1);
	a[sizeof(a) - 1] = 0;
	AsciiToUnicode(a, buf);
	PrintString(x, y, buf);
}

static void
Draw(void)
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
	float pct = AsGuest() ? coopPercent() : PROGRESS_TOTAL > 0 ? PROGRESS_MADE * 100.0f / PROGRESS_TOTAL : 0;

	float left = 70*sx, right = 570*sx, top = 24*sy, rowH = 15*sy;
	CRect box = { left - 10*sx, top + (40 + n*15 + 8)*sy, right + 10*sx, top - 8*sy };
	CRGBA shade = { 0, 0, 0, 190 };
	DrawRect(box, shade);

	CRGBA white = { 230, 230, 230, 255 }, gold = { 255, 200, 60, 255 }, green = { 90, 200, 90, 255 }, black = { 0, 0, 0, 255 };
	SetBackgroundOff();
	SetPropOn();
	SetCentreOff();
	SetJustifyOff();
	SetWrapx(right + 20*sx);
	SetRightJustifyWrap(0);
	SetDropShadowPosition(1);
	SetDropColor(&black);

	char s[64];
	SetFontStyle(2);
	SetScale(0.8f*sx, 1.3f*sy);
	SetColor(&gold);
	SetRightJustifyOff();
	Text(left, top, AsGuest() ? "100% CHECKLIST (HOST)" : "100% CHECKLIST");
	snprintf(s, sizeof(s), "%d%%", (int)pct);
	SetRightJustifyOn();
	Text(right, top, s);

	SetFontStyle(0);
	SetScale(0.42f*sx, 0.75f*sy);
	float y = top + 34*sy;
	for(int pass = 0; pass < 2; pass++)
		for(int i = 0; i < n; i++){
			const Line &l = lines[i];
			bool finished = l.done >= l.total;
			if(finished != (pass == 1)) continue;
			SetColor(finished ? &green : &white);
			SetRightJustifyOff();
			Text(left, y, l.name);
			if(finished) snprintf(s, sizeof(s), "DONE");
			else if(l.where) snprintf(s, sizeof(s), "%s", l.where);
			else snprintf(s, sizeof(s), "%d OF %d", l.done, l.total);
			SetRightJustifyOn();
			Text(right, y, s);
			y += rowH;
		}
	SetRightJustifyOff();
	SetDropShadowPosition(0);
}

static void
DrawFontsHook(void)
{
	static bool held, lookedForCoop;
	if(!lookedForCoop){	// coop3.asi may load after us: every plugin is in by the first draw
		lookedForCoop = true;
		FindCoop();
	}
	bool down = OurWindowInFront() && (GetAsyncKeyState(toggleKey) & 0x8000);
	if(down && !held) shown = !shown;
	held = down;
	if(shown) Draw();
	((void(*)(void))prevDrawFonts)();
}

static int
KeyFromName(const char *k)
{
	if((k[0] == 'F' || k[0] == 'f') && k[1] >= '1' && k[1] <= '9'){
		int f = atoi(k + 1);
		if(f >= 1 && f <= 24) return VK_F1 + f - 1;
	}
	if(k[0] && !k[1] && ((k[0] >= 'A' && k[0] <= 'Z') || (k[0] >= '0' && k[0] <= '9'))) return k[0];
	if(k[0] && !k[1] && k[0] >= 'a' && k[0] <= 'z') return k[0] - 'a' + 'A';
	if(k[0] == '0' && (k[1] == 'x' || k[1] == 'X')) return (int)strtol(k, nullptr, 16);
	return 0;
}

static void
Init(void)
{
	uint32_t entry = patch::EntryRva();
	if(entry != ENTRY_10){
		Log("not GTA III 1.0 (entry point 0x%X): nothing installed", entry);
		return;
	}
	char key[32];
	IniString("checklist", "key", "F7", key, sizeof(key));
	int vk = KeyFromName(key);
	if(vk) toggleKey = vk;
	else Log("key '%s' not understood, F7 used", key);
	char env[8];
	shown = GetEnvironmentVariableA("P100_SHOW", env, sizeof(env)) && env[0] == '1';
	prevDrawFonts = patch::Call(SITE_DRAWFONTS, (void*)DrawFontsHook);
	if(!prevDrawFonts){
		Log("the draw call at 0x%X is not a call: another mod changed it, nothing installed", (unsigned)SITE_DRAWFONTS);
		return;
	}
	Log("100%% checklist in: key 0x%X%s, draw chained to 0x%X", toggleKey, shown ? ", shown" : "", (unsigned)prevDrawFonts);
}

BOOL WINAPI
DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if(reason == DLL_PROCESS_ATTACH) Init();
	return TRUE;
}
