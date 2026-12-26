// dodo.h -- the Dodo flare runs, from re3-dl's co-op extras (re3/src/extras/coop.cpp): a shop spot beside each safehouse sells
// the Dodo flights once per save (TAB in the spot) ($1,000,000); then the spot beside it sells flare runs: a plane flies over the buyer and drops a
// burning flare on the nearest hidden package, unique stunt jump or rampage still to do. The flare burns (a red mark on the radar)
// until that thing is done. Bought flights and burning flares are kept beside the save (<save>.completionist), so a load brings
// back that save's own. The RADAR FINDERS page turns it all off and on: off hides the spots, flares and plane, and keeps what
// was bought. On a co-op guest the host's flights, flares and plane show (our block); the guest's avatar buys with the host's money.
//
// The game's file defines, before including this: struct V2, struct CRGBA, COUNT, Log, dodoSpot[][3] (pairs: the flights' spot,
// the run's spot beside it) and FLARE_PRICE; after it, the game glue declared below.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
struct V3 { float x, y, z; };
#ifndef DODO_ITEMS_MAX
#define DODO_ITEMS_MAX 200
#endif
#ifndef DODO_WHAT
#define DODO_WHAT "hidden package, stunt jump or rampage"
#endif
enum { DODO_FLARES = 8, DODO_ITEMS = DODO_ITEMS_MAX, FLARE_PACKAGE = 1, FLARE_JUMP, FLARE_RAMPAGE, FLARE_TAG, FLARE_SNAPSHOT, FLARE_HORSESHOE, FLARE_OYSTER };
struct DodoItem { uint8_t kind; int16_t index; V3 at; bool hasZ; };

// ---- the game glue (the game's file) ----
static bool GamePlayer(V3 *pos, bool *onFoot);	// the local player
static bool GameAvatar(V3 *pos, bool *onFoot);	// a co-op host: the guest's avatar
static bool GameGuest(void);	// a co-op guest of a host running this
static int32_t &GameMoney(void);
static uint32_t GameMs(void);	// the game's clock (stops in the pause menu)
static uint32_t GameFrame(void);
static V3 GameCamera(void);
static void GameHelp(const wchar_t *s);
static bool GameBuyKey(void);	// the buy key (TAB) held, the game's window in front
static void GamePickupGlow(uint32_t id, const V3 &at, uint8_t r, uint8_t g, uint8_t b);	// the game's own glow of a pickup there
static void GameMesh(void *verts, int n, const uint16_t *idx, int ni);	// world-space Im3D triangles (36-byte RwIm3DVertex), in the render
static void GameCorona(uint32_t id, uint8_t r, uint8_t g, uint8_t b, const V3 &at, float size, float range);
static void GameLight(const V3 &at, float radius, float r, float g, float b);
static void GameParticle(bool smoke, const V3 &at, float rise, float size);
static float GameGroundZ(float x, float y, float z, bool *found);
static int GameLevel(const V3 &at);
static int32_t GamePlaneMake(const V3 &at, float heading);	// a vehicle ref, -1 while its model loads
static void *GamePlane(int32_t ref);
static void GamePlanePlace(void *v, const V3 &at, float heading);
static void GamePlaneRemove(void *v);
static int GameItems(DodoItem *out, int cap);	// what is still to do
static bool GameItemDone(const DodoItem &f);
static V2 GameRadar(float x, float y);	// a world point on the radar, on screen (held inside its rim)
static void GameQuad(const V2 &a, const V2 &b, const V2 &c, const V2 &d, const CRGBA &col);
static void GamePickupText(const V3 &at, const char *s, uint8_t r, uint8_t g, uint8_t b);	// a text over a pickup at at, as the game draws its own pickups' texts (their range, fade, size and font), not through walls or objects
static const int32_t DODO_PRICE = 1000000;

// ---- the state ----
static const float flareFall = 60.0f, flareFallMs = 6000.0f, flareRunIn = 500.0f, planeSpeed = 40.0f;
struct Flare { bool on, zFixed; DodoItem item; uint32_t droppedAt; };
static struct {
	bool live;	// reset once (its plane refs -1)
	bool bought, reached;	// reached: the player has had the flights' price once (the shop is open from then on)
	Flare flares[DODO_FLARES];
	bool flying; int32_t planeRef; Flare run; V3 from, at; V2 dir; float dropAt; uint32_t start; bool started, dropped;
	bool armed[2][64], helpShown[64], keyWas;	// per spot: the player's and the avatar's
	float spotZ[64]; bool spotFound[64];
	// a guest: the host's
	bool hostBought, hostReached, hostFlying; V3 hostAt; V2 hostDir; uint32_t hostAtMs; Flare host[DODO_FLARES]; int32_t guestRef;
} dodo;
static bool dodoShown = true;	// the finders page's row
static bool dodoOff;	// a hook it needs could not go in: none of it
enum { DODO_SPOTS = COUNT(dodoSpot) };

static void
DodoReset(void)
{
	if(dodo.live && dodo.planeRef >= 0) if(void *v = GamePlane(dodo.planeRef)) GamePlaneRemove(v);
	if(dodo.live && dodo.guestRef >= 0) if(void *v = GamePlane(dodo.guestRef)) GamePlaneRemove(v);
	memset(&dodo, 0, sizeof(dodo));
	dodo.live = true;
	dodo.planeRef = dodo.guestRef = -1;
}
static bool DodoRun(int k) { return k & 1; }
static bool DodoBought(void) { return GameGuest() ? dodo.hostBought : dodo.bought; }
static bool DodoReached(void) { return GameGuest() ? dodo.hostReached || dodo.hostBought : dodo.reached || dodo.bought; }
static bool DodoOpen(int k) { return DodoRun(k) || DodoReached(); }	// the flights' shop: shown greyed and shut until the price was once had
static bool DodoSpotShown(int k) { return dodoShown && !dodoOff && (DodoRun(k) ? DodoBought() : !DodoBought()); }
static V3 DodoSpotAt(int k) { return V3{ dodoSpot[k][0], dodoSpot[k][1], dodo.spotFound[k] ? dodo.spotZ[k] : dodoSpot[k][2] }; }
static float Dist2(const V3 &a, const V3 &b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y); }
static const char *
KindName(int k)
{
	static const char *const names[] = { "package", "stunt jump", "rampage", "tag", "snapshot", "horseshoe", "oyster" };
	return k >= 1 && k <= COUNT(names) ? names[k - 1] : "thing";
}

static void
DodoHelp(const char *s)
{
	static wchar_t w[256];
	int i;
	for(i = 0; s[i] && i < 255; i++) w[i] = (uint8_t)s[i];
	w[i] = 0;
	GameHelp(w);
}
static void
Price(int32_t v, char *out, int n)
{
	if(v >= 1000000) snprintf(out, n, "$%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000);
	else snprintf(out, n, "$%d,%03d", v / 1000, v % 1000);
}

// a flare, or the run in the air, already near it
static bool
Flared(const V3 &at)
{
	for(const Flare &f : dodo.flares) if(f.on && Dist2(f.item.at, at) < 4.0f) return true;
	return dodo.flying && Dist2(dodo.run.item.at, at) < 4.0f;
}
static bool
NearestUndone(const V3 &me, DodoItem *best)
{
	static DodoItem items[DODO_ITEMS];
	int n = GameItems(items, DODO_ITEMS);
	float bd = -1;
	for(int i = 0; i < n; i++){
		if(Flared(items[i].at)) continue;
		float d = Dist2(items[i].at, me);
		if(bd < 0 || d < bd){ bd = d; *best = items[i]; }
	}
	return bd >= 0;
}
static void
FixFlareZ(Flare *f)
{
	if(f->zFixed) return;
	V3 me; bool foot;
	if(!GamePlayer(&me, &foot) || Dist2(me, f->item.at) > 150.0f * 150.0f) return;
	bool found = false;
	float z = GameGroundZ(f->item.at.x, f->item.at.y, 300.0f, &found);
	if(found){ f->item.at.z = z; f->zFixed = true; }
}

static void
DodoBuy(int k, const V3 &where, bool byGuest)
{
	const char *say = nullptr;
	char t[96];
	int32_t &money = GameMoney();
	if(!DodoRun(k)){
		if(dodo.bought) return;
		if(money < DODO_PRICE) say = "You need $1,000,000 for the Dodo flights.";
		else{
			money -= DODO_PRICE;
			dodo.bought = true;
			say = DODO_SPOTS > 2 ? "Dodo flights bought. Flare runs are sold at the spot next to this one, and at every safehouse."
				: "Dodo flights bought. Flare runs are sold at the spot next to this one.";
			Log("dodo: flights bought by the %s", byGuest ? "guest" : "player");
		}
	}else if(dodo.bought){
		DodoItem it;
		if(dodo.flying) say = "The plane is already in the air.";
		else if(!NearestUndone(where, &it)) say = "Nothing left for the Dodo to find.";
		else if(money < FLARE_PRICE){
			char p[16];
			Price(FLARE_PRICE, p, sizeof(p));
			snprintf(t, sizeof(t), "You need %s for a flare run.", p);
			say = t;
		}else{
			money -= FLARE_PRICE;
			if(!it.hasZ) it.at.z = where.z;
			memset(&dodo.run, 0, sizeof(dodo.run));
			dodo.run.item = it;
			dodo.run.zFixed = it.hasZ;
			float dx = it.at.x - where.x, dy = it.at.y - where.y, d = sqrtf(dx * dx + dy * dy);
			dodo.dir = d > 0.1f ? V2{ dx / d, dy / d } : V2{ 0, 1 };
			float z = (it.at.z > where.z ? it.at.z : where.z) + flareFall;
			dodo.from = V3{ where.x - dodo.dir.x * flareRunIn, where.y - dodo.dir.y * flareRunIn, z };
			dodo.dropAt = flareRunIn + d;
			dodo.at = dodo.from;
			dodo.flying = true;
			dodo.started = dodo.dropped = false;
			say = "The plane is on its way: it flies over you, then drops its flare.";
			Log("dodo: flare run bought by the %s: %s %d at %.0f %.0f %.0f, %.0f m away", byGuest ? "guest" : "player",
				KindName(it.kind), it.index, it.at.x, it.at.y, it.at.z, d);
		}
	}
	if(say && !byGuest) DodoHelp(say);
}
static void
DodoBuyer(int who, int k, const V3 &pos, bool onFoot, bool byGuest)
{
	V3 s = DodoSpotAt(k);
	bool in = onFoot && DodoSpotShown(k) && Dist2(pos, s) < 1.2f * 1.2f && fabsf(pos.z - s.z) < 3.0f;
	if(!in){ dodo.armed[who][k] = true; return; }
	if(!dodo.armed[who][k] || !DodoOpen(k)) return;
	if(byGuest){	// the guest's avatar (its keys are not ours): on walking in; again after walking out
		dodo.armed[who][k] = false;
		DodoBuy(k, pos, byGuest);
	}else if(GameBuyKey() && !dodo.keyWas) DodoBuy(k, pos, byGuest);	// the player: on pressing TAB in it
}

static void
DrawFlare(int id, const V3 &at, uint32_t age)
{
	float fall = age / flareFallMs;
	if(fall > 1.0f) fall = 1.0f;
	V3 pos = { at.x, at.y, at.z + 0.4f + flareFall * (1.0f - fall) };
	V3 cam = GameCamera();
	float d2 = Dist2(pos, cam) + (pos.z - cam.z) * (pos.z - cam.z);
	if(d2 > 900.0f * 900.0f) return;
	float flick = 0.85f + 0.15f * sinf(GameMs() * 0.031f + id * 1.7f);
	GameCorona(0xD0D0F000u + id, 255, 50, 30, pos, 5.5f * flick, 900.0f);	// the red glow
	GameCorona(0xD0D0F100u + id, 255, 220, 200, pos, 1.8f * flick, 900.0f);	// its white-hot core
	if(d2 > 250.0f * 250.0f) return;
	GameLight(pos, 30.0f, flick, 0.25f, 0.15f);
	GameParticle(false, pos, 0.01f, 0.25f);
	if(GameFrame() % 4 == (uint32_t)id % 4) GameParticle(true, pos, 0.06f, 0.6f);
}

// ---- the shop's own pickup: a small plane, drawn the way the game draws its pickups (flat colours, spinning) ----
struct DodoVert { float x, y, z, nx, ny, nz; uint32_t col; float u, v; };	// RwIm3DVertex
enum { DODO_MESH_MAX = 7 * 6 * 12 * DODO_SPOTS };
static DodoVert dodoMesh[DODO_MESH_MAX];
static uint16_t dodoMeshIdx[DODO_MESH_MAX];
static int dodoMeshN;
// a six-faced block from its corners (bottom 0-3 then top 4-7, both counter-clockwise from above), each face lit flat by a sun from up front
static void
MeshBlock(const V3 *c, const V3 &at, float cs, float sn, float scale, uint32_t rgb, bool grey)
{
	static const int face[6][4] = { {0,3,2,1}, {4,5,6,7}, {0,1,5,4}, {1,2,6,5}, {2,3,7,6}, {3,0,4,7} };
	V3 w[8];
	for(int i = 0; i < 8; i++)
		w[i] = V3{ at.x + (c[i].x * cs - c[i].y * sn) * scale, at.y + (c[i].x * sn + c[i].y * cs) * scale, at.z + c[i].z * scale };
	for(const int *f : face){
		if(dodoMeshN + 12 > DODO_MESH_MAX) return;
		const V3 &a = w[f[0]], &b = w[f[1]], &d = w[f[2]];
		V3 e1 = { b.x - a.x, b.y - a.y, b.z - a.z }, e2 = { d.x - a.x, d.y - a.y, d.z - a.z };
		V3 n = { e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x };
		float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
		if(l < 1e-6f) continue;
		float lit = (n.x * 0.35f + n.y * 0.25f + n.z * 0.9f) / l;	// a fixed light: the faces read apart as it spins
		lit = 0.55f + 0.45f * (lit > 0 ? lit : -lit * 0.3f);
		int r = rgb >> 16 & 255, g = rgb >> 8 & 255, bl = rgb & 255;
		if(grey){ int y = (r * 3 + g * 6 + bl) / 10; r = g = bl = y / 2 + 30; }
		uint32_t col = 0xFF000000u | (uint32_t)(r * lit) << 16 | (uint32_t)(g * lit) << 8 | (uint32_t)(bl * lit);
		static const int tri[12] = { 0,1,2, 0,2,3, 0,2,1, 0,3,2 };	// both sides: whichever way the game culls
		for(int t : tri){
			const V3 &p = w[f[t]];
			dodoMeshIdx[dodoMeshN] = (uint16_t)dodoMeshN;
			dodoMesh[dodoMeshN++] = DodoVert{ p.x, p.y, p.z, n.x / l, n.y / l, n.z / l, col, 0, 0 };
		}
	}
}
// a block from x0..x1 with its cross-sections (half width, bottom, top) at both ends
static void
MeshPart(float x0, float hw0, float b0, float t0, float x1, float hw1, float b1, float t1,
	const V3 &at, float cs, float sn, float scale, uint32_t rgb, bool grey)
{
	V3 c[8] = { {x0,-hw0,b0}, {x1,-hw1,b1}, {x1,hw1,b1}, {x0,hw0,b0}, {x0,-hw0,t0}, {x1,-hw1,t1}, {x1,hw1,t1}, {x0,hw0,t0} };
	MeshBlock(c, at, cs, sn, scale, rgb, grey);
}
// one plane: nose, cabin and tail boom in the body colour, a high wing and tailplane, a fin, propeller and wheels in the trim
static void
DodoModel(const V3 &at, float cs, float sn, uint32_t body, bool grey)
{
	uint32_t wing = dodoModelCol[1], trim = dodoModelCol[2];
	MeshPart(0.12f, 0.10f, -0.10f, 0.11f, 0.48f, 0.06f, -0.06f, 0.06f, at, cs, sn, DODO_MODEL_SCALE, body, grey);	// cabin to nose
	MeshPart(-0.55f, 0.03f, 0.00f, 0.06f, 0.12f, 0.10f, -0.10f, 0.11f, at, cs, sn, DODO_MODEL_SCALE, body, grey);	// tail boom
	MeshPart(-0.04f, 0.62f, 0.11f, 0.14f, 0.18f, 0.62f, 0.11f, 0.15f, at, cs, sn, DODO_MODEL_SCALE, wing, grey);	// the high wing
	MeshPart(-0.55f, 0.24f, 0.03f, 0.05f, -0.40f, 0.24f, 0.03f, 0.05f, at, cs, sn, DODO_MODEL_SCALE, wing, grey);	// tailplane
	MeshPart(-0.56f, 0.015f, 0.06f, 0.32f, -0.38f, 0.015f, 0.06f, 0.06f, at, cs, sn, DODO_MODEL_SCALE, trim, grey);	// fin
	MeshPart(0.48f, 0.02f, -0.22f, 0.22f, 0.51f, 0.02f, -0.22f, 0.22f, at, cs, sn, DODO_MODEL_SCALE, trim, grey);	// propeller
	MeshPart(0.06f, 0.20f, -0.24f, -0.10f, 0.12f, 0.20f, -0.24f, -0.10f, at, cs, sn, DODO_MODEL_SCALE, trim, grey);	// wheels
}
static bool dodoTestModel;	// the test build's P100_DODO=2: one more, beside a regular pickup
static V3 dodoTestModelAt;
// in the render, with the world's other effects: each shop spot in sight, spinning as a pickup
static void
DodoModels(void)
{
	V3 me; bool f;
	if(!dodo.live || !dodoShown || dodoOff || !GamePlayer(&me, &f)) return;
	V3 cam = GameCamera();
	float ang = (GameMs() & 0x7FF) * 6.2831853f / 0x800, cs = cosf(ang), sn = sinf(ang);
	dodoMeshN = 0;
	for(int k = 0; k < DODO_SPOTS; k++){
		if(!DodoSpotShown(k)) continue;
		V3 s = DodoSpotAt(k);
		if(Dist2(cam, s) > 100.0f * 100.0f) continue;
		DodoModel(V3{ s.x, s.y, s.z + DODO_MODEL_Z }, cs, sn, DodoRun(k) ? dodoModelCol[3] : dodoModelCol[0], !DodoOpen(k));
	}
	if(dodoTestModel) DodoModel(dodoTestModelAt, cs, sn, dodoModelCol[0], false);
	if(dodoMeshN) GameMesh(dodoMesh, dodoMeshN, dodoMeshIdx, dodoMeshN);
}

// every frame, before the world is drawn: the spots, the buying, the flares, the plane
static void
DodoFrame(void)
{
	if(!dodo.live) DodoReset();
	uint32_t now = GameMs();
	V3 me = {}; bool onFoot = false;
	bool have = GamePlayer(&me, &onFoot), guest = GameGuest();
	if(!guest && !dodo.reached && GameMoney() >= DODO_PRICE){
		dodo.reached = true;
		Log("dodo: the player has $1,000,000: the flights' shop opens");
	}
	for(int k = 0; k < DODO_SPOTS; k++){
		if(!have || !DodoSpotShown(k)) continue;
		V3 s = DodoSpotAt(k);
		float d2 = Dist2(me, s);
		if(!dodo.spotFound[k] && d2 < 120.0f * 120.0f){
			bool found = false;
			float z = GameGroundZ(s.x, s.y, dodoSpot[k][2] + 3.0f, &found);
			if(found){ dodo.spotZ[k] = z; dodo.spotFound[k] = true; }
		}
		if(d2 < 100.0f * 100.0f && DodoOpen(k))	// an open shop glows as the game's pickups do: the flights yellow, the run orange
			GamePickupGlow(0xD0D0E000u + k, V3{ s.x, s.y, s.z + DODO_MODEL_Z }, 255, DodoRun(k) ? 110 : 220, 30);
		bool close = onFoot && d2 < 5.0f * 5.0f;	// what it sells, told once as the player walks up
		if(close && !dodo.helpShown[k] && !DodoOpen(k)){
			DodoHelp("Dodo flights: come back with $1,000,000.");
			dodo.helpShown[k] = true;
		}else if(close && !dodo.helpShown[k]){
			char t[200], p[16];
			Price(FLARE_PRICE, p, sizeof(p));
			snprintf(t, sizeof(t), "Flare run: %s. A plane flies over you and drops a flare on the nearest " DODO_WHAT " still to do. %s to buy one.", p, guest ? "Walk into it" : "Stand in it and press TAB");
			DodoHelp(DodoRun(k) ? t : guest ? "Dodo flights: $1,000,000. Walk into it to buy them: then flare runs are sold beside it."
				: "Dodo flights: $1,000,000. Stand in it and press TAB to buy them: then flare runs are sold beside it.");
			dodo.helpShown[k] = true;
		}else if(d2 > 8.0f * 8.0f) dodo.helpShown[k] = false;
	}
	if(guest){
		for(int i = 0; i < DODO_FLARES; i++){
			Flare &f = dodo.host[i];
			if(!f.on || !dodoShown) continue;
			FixFlareZ(&f);
			DrawFlare(i, f.item.at, now - f.droppedAt);
		}
		return;
	}
	bool key = GameBuyKey();
	for(int k = 0; k < DODO_SPOTS; k++){
		if(have) DodoBuyer(0, k, me, onFoot, false);
		V3 av; bool avFoot;
		if(GameAvatar(&av, &avFoot)) DodoBuyer(1, k, av, avFoot, true);
	}
	dodo.keyWas = key;
	for(int i = 0; i < DODO_FLARES; i++){
		Flare &f = dodo.flares[i];
		if(!f.on) continue;
		if(GameItemDone(f.item)){
			f.on = false;
			Log("dodo: flare %d out: its %s is done", i, KindName(f.item.kind));
			continue;
		}
		FixFlareZ(&f);
		if(dodoShown) DrawFlare(i, f.item.at, now - f.droppedAt);
	}
}

// the plane where its run says (the guest: its copy where the host's is)
static V3
HostPlaneAt(void)
{
	float t = (int32_t)(GameMs() - dodo.hostAtMs) / 1000.0f;
	if(t > 1.0f) t = 1.0f;
	if(t < 0) t = 0;
	return V3{ dodo.hostAt.x + dodo.hostDir.x * planeSpeed * t, dodo.hostAt.y + dodo.hostDir.y * planeSpeed * t, dodo.hostAt.z };
}
static void
DodoPlane(void)
{
	if(!dodo.live) DodoReset();
	void *g = dodo.guestRef >= 0 ? GamePlane(dodo.guestRef) : nullptr;
	if(!GameGuest() || !dodo.hostFlying || !dodoShown){
		if(g) GamePlaneRemove(g);
		dodo.guestRef = -1;
	}else{
		V3 at = HostPlaneAt();
		float heading = atan2f(-dodo.hostDir.x, dodo.hostDir.y);
		if(!g && (dodo.guestRef = GamePlaneMake(at, heading)) >= 0) Log("dodo: my copy of the host's plane at %.0f %.0f %.0f", at.x, at.y, at.z);
		if(g) GamePlanePlace(g, at, heading);
	}
	if(!dodo.flying || GameGuest()) return;
	uint32_t now = GameMs();
	float heading = atan2f(-dodo.dir.x, dodo.dir.y);
	void *v = dodo.planeRef >= 0 ? GamePlane(dodo.planeRef) : nullptr;
	if(!dodoShown && v){ GamePlaneRemove(v); v = nullptr; dodo.planeRef = -1; }
	if(dodoShown && !v){
		V3 at = dodo.started ? dodo.at : dodo.from;
		dodo.planeRef = GamePlaneMake(at, heading);
		v = dodo.planeRef >= 0 ? GamePlane(dodo.planeRef) : nullptr;
		if(!v && !dodo.started) return;	// its model is loading
	}
	if(!dodo.started){ dodo.started = true; dodo.start = now; }
	float d = (int32_t)(now - dodo.start) / 1000.0f * planeSpeed;
	float was = sqrtf(Dist2(dodo.at, dodo.from));
	dodo.at = V3{ dodo.from.x + dodo.dir.x * d, dodo.from.y + dodo.dir.y * d, dodo.from.z };
	if(was < flareRunIn && d >= flareRunIn) Log("dodo: the plane passes over the buyer at %.0f %.0f %.0f", dodo.at.x, dodo.at.y, dodo.at.z);
	if(!dodo.dropped && d >= dodo.dropAt){
		dodo.dropped = true;
		int slot = 0;
		for(int i = 0; i < DODO_FLARES; i++){
			if(!dodo.flares[i].on){ slot = i; break; }
			if((int32_t)(dodo.flares[i].droppedAt - dodo.flares[slot].droppedAt) < 0) slot = i;	// all burning: the oldest goes
		}
		dodo.flares[slot] = dodo.run;
		dodo.flares[slot].on = true;
		dodo.flares[slot].droppedAt = now;
		Log("dodo: flare %d dropped at %.0f %.0f", slot, dodo.run.item.at.x, dodo.run.item.at.y);
	}
	bool seen = d < dodo.dropAt;	// past its drop it flies on until it is out of every player's sight
	if(!seen){
		const float sight = 450.0f * 450.0f;
		V3 p, c = GameCamera(); bool f;
		if(GamePlayer(&p, &f) && Dist2(dodo.at, p) < sight) seen = true;
		if(Dist2(dodo.at, c) < sight) seen = true;
		if(GameAvatar(&p, &f) && Dist2(dodo.at, p) < sight) seen = true;
		if(d > dodo.dropAt + 4000.0f) seen = false;	// a player keeping after it: it goes anyway
	}
	if(!seen){
		if(v) GamePlaneRemove(v);
		dodo.planeRef = -1;
		dodo.flying = false;
		Log("dodo: the plane is gone, %.0f m past its drop", d - dodo.dropAt);
		return;
	}
	if(v) GamePlanePlace(v, dodo.at, heading);
}

// ---- the radar and the prices over the spots (from the HUD) ----
static void
Box(const V2 &c, const V2 &f, const V2 &r, float x0, float y0, float x1, float y1, float grow, const CRGBA &col)
{
	x0 -= grow; y0 -= grow; x1 += grow; y1 += grow;
	V2 a = { c.x + r.x * x0 + f.x * y0, c.y + r.y * x0 + f.y * y0 }, b = { c.x + r.x * x1 + f.x * y0, c.y + r.y * x1 + f.y * y0 };
	V2 cc = { c.x + r.x * x1 + f.x * y1, c.y + r.y * x1 + f.y * y1 }, d = { c.x + r.x * x0 + f.x * y1, c.y + r.y * x0 + f.y * y1 };
	GameQuad(a, b, cc, d, col);
}
// a plane on the radar, black edged: nose along dir in the world (none: up the screen). The radar's turn is measured from me (the
// player, inside the radar): measured at a plane beyond the rim, both ends were held on the rim and gave the rim's direction
static void
PlaneIcon(const V3 &at, const V2 &dir, const V3 &me, uint8_t r, uint8_t g, uint8_t b, float unit)
{
	V2 out = GameRadar(at.x, at.y), f = { 0, -1 };
	if(dir.x * dir.x + dir.y * dir.y > 0.01f){
		V2 a = GameRadar(me.x, me.y), c = GameRadar(me.x + dir.x * 20.0f, me.y + dir.y * 20.0f);
		float dx = c.x - a.x, dy = c.y - a.y, l = sqrtf(dx * dx + dy * dy);
		if(l > 0.01f) f = V2{ dx / l, dy / l };
	}
	f = V2{ f.x * unit, f.y * unit };
	V2 rt = { -f.y, f.x };
	for(int pass = 0; pass < 2; pass++){
		float grow = pass ? 0.0f : 0.14f;
		CRGBA col = pass ? CRGBA{ r, g, b, 255 } : CRGBA{ 0, 0, 0, 255 };
		Box(out, f, rt, -0.13f, -0.85f, 0.13f, 1.0f, grow, col);	// body
		Box(out, f, rt, -1.0f, 0.05f, 1.0f, 0.35f, grow, col);	// wings
		Box(out, f, rt, -0.45f, -0.9f, 0.45f, -0.68f, grow, col);	// tail
	}
}
static void
FlareMark(const V3 &at, float unit)
{
	V2 c = GameRadar(at.x, at.y);
	float s = unit * 0.45f, e = s + unit * 0.15f;
	GameQuad(V2{ c.x - e, c.y - e }, V2{ c.x + e, c.y - e }, V2{ c.x + e, c.y + e }, V2{ c.x - e, c.y + e }, CRGBA{ 0, 0, 0, 255 });
	GameQuad(V2{ c.x - s, c.y - s }, V2{ c.x + s, c.y - s }, V2{ c.x + s, c.y + s }, V2{ c.x - s, c.y + s }, CRGBA{ 255, 0, 0, 255 });
}
// unit: half a plane icon's length on screen
static void
DodoRadar(float unit)
{
	V3 me; bool f;
	if(!dodoShown || dodoOff || !GamePlayer(&me, &f)) return;
	int level = GameLevel(me);
	for(int k = 0; k < DODO_SPOTS; k++){
		V3 at = DodoSpotAt(k);
		if(DodoSpotShown(k) && DodoOpen(k) && GameLevel(at) == level) PlaneIcon(at, V2{ 0, 0 }, me, 255, DodoRun(k) ? 110 : 220, 30, unit);	// the shops of the player's own island
	}
	bool guest = GameGuest();
	for(const Flare &fl : guest ? dodo.host : dodo.flares) if(fl.on) FlareMark(fl.item.at, unit);
	if(guest ? dodo.hostFlying : dodo.flying) PlaneIcon(guest ? HostPlaneAt() : dodo.at, guest ? dodo.hostDir : dodo.dir, me, 255, 255, 255, unit);
}
// each open shop's price over its pickup, as the game's own pickup prices ("IN THE AIR" while a run flies)
static void
DodoPrices(void)
{
	V3 me; bool f;
	if(dodoOff || !GamePlayer(&me, &f)) return;
	bool flying = GameGuest() ? dodo.hostFlying : dodo.flying;
	for(int k = 0; k < DODO_SPOTS; k++){
		if(!DodoSpotShown(k) || !DodoOpen(k) || !dodo.spotFound[k]) continue;
		V3 s = DodoSpotAt(k);
		if(Dist2(me, s) > 30.0f * 30.0f) continue;
		char t[24];
		if(DodoRun(k) && flying) snprintf(t, sizeof(t), "IN THE AIR");
		else Price(DodoRun(k) ? FLARE_PRICE : DODO_PRICE, t, sizeof(t));
		GamePickupText(V3{ s.x, s.y, s.z + DODO_MODEL_Z }, t, 255, (uint8_t)(DodoRun(k) ? 110 : 220), 30);
	}
}

// ---- beside the save: <save>.completionist ----
static void
DodoSaved(const char *save)
{
	char path[300];
	snprintf(path, sizeof(path), "%s.completionist", save);
	FILE *f = fopen(path, "w");
	if(!f){ Log("dodo: could not write %s", path); return; }
	fprintf(f, "dodo %d\nreached %d\n", (int)dodo.bought, (int)dodo.reached);
	for(const Flare &fl : dodo.flares)
		if(fl.on) fprintf(f, "flare %d %d %.2f %.2f %.2f %d\n", fl.item.kind, fl.item.index, fl.item.at.x, fl.item.at.y, fl.item.at.z, (int)fl.zFixed);
	fclose(f);
	Log("dodo: kept beside the save: flights %s", dodo.bought ? "bought" : "not bought");
}
static void
DodoLoaded(const char *save)
{
	DodoReset();
	char path[300], line[200];
	snprintf(path, sizeof(path), "%s.completionist", save);
	FILE *f = fopen(path, "r");
	if(!f){ Log("dodo: nothing beside this save: no flights"); return; }
	int n = 0;
	uint32_t now = GameMs();
	while(fgets(line, sizeof(line), f)){
		int b, kind, index, fixed;
		float x, y, z;
		if(sscanf(line, "dodo %d", &b) == 1) dodo.bought = b != 0;
		else if(sscanf(line, "reached %d", &b) == 1) dodo.reached = b != 0;
		else if(n < DODO_FLARES && sscanf(line, "flare %d %d %f %f %f %d", &kind, &index, &x, &y, &z, &fixed) == 6){
			Flare &fl = dodo.flares[n++];
			fl.on = true;
			fl.zFixed = fixed != 0;
			fl.item = DodoItem{ (uint8_t)kind, (int16_t)index, V3{ x, y, z }, fixed != 0 };
			fl.droppedAt = now - 60000;	// on the ground already
		}
	}
	fclose(f);
	Log("dodo: from beside the save: flights %s, %d flares", dodo.bought ? "bought" : "not bought", n);
}

// ---- co-op: our block's part: flags, the plane, DODO_SLOTS flare slots a block (all eight in turn; the game's file may set
// fewer before the include, to keep its block in COOP_PLUGIN_BLOCK_MAX) ----
#ifndef DODO_SLOTS
#define DODO_SLOTS 2
#endif
enum { DODO_BLOCK = 1 + 7 + DODO_SLOTS * 8 };
static void
DodoFill(uint8_t *o)
{
	static int next;
	o[0] = (dodo.bought ? 1 : 0) | (dodo.flying && dodo.started ? 2 : 0) | (dodo.reached ? 4 : 0);
	int16_t p[3] = { (int16_t)dodo.at.x, (int16_t)dodo.at.y, (int16_t)dodo.at.z };
	memcpy(o + 1, p, 6);
	o[7] = (uint8_t)(int)(atan2f(dodo.dir.y, dodo.dir.x) * 128.0f / 3.14159265f);
	for(int j = 0; j < DODO_SLOTS; j++){
		int i = next;
		next = (next + 1) % DODO_FLARES;
		const Flare &f = dodo.flares[i];
		uint8_t *s = o + 8 + j * 8;
		s[0] = (uint8_t)(i | (f.on ? 0x80 : 0));
		int16_t q[3] = { (int16_t)f.item.at.x, (int16_t)f.item.at.y, (int16_t)f.item.at.z };
		memcpy(s + 1, q, 6);
		uint32_t age = (GameMs() - f.droppedAt) / 100;
		s[7] = (uint8_t)(age > 255 ? 255 : age);
	}
}
static void
DodoApply(const uint8_t *o)
{
	if(!dodo.live) DodoReset();
	bool bought = o[0] & 1;
	if(bought != dodo.hostBought) Log("dodo: from the host: flights %s", bought ? "bought" : "not bought");
	dodo.hostBought = bought;
	dodo.hostFlying = (o[0] & 2) != 0;
	dodo.hostReached = (o[0] & 4) != 0;
	int16_t p[3];
	memcpy(p, o + 1, 6);
	dodo.hostAt = V3{ (float)p[0], (float)p[1], (float)p[2] };
	float a = (int8_t)o[7] * 3.14159265f / 128.0f;
	dodo.hostDir = V2{ cosf(a), sinf(a) };
	dodo.hostAtMs = GameMs();
	for(int j = 0; j < DODO_SLOTS; j++){
		const uint8_t *s = o + 8 + j * 8;
		Flare &f = dodo.host[s[0] & 7];
		int16_t q[3];
		memcpy(q, s + 1, 6);
		bool on = (s[0] & 0x80) != 0;
		bool same = f.on && on && (int16_t)f.item.at.x == q[0] && (int16_t)f.item.at.y == q[1];
		if(!same){
			f.on = on;
			f.zFixed = false;
			f.item.at = V3{ (float)q[0], (float)q[1], (float)q[2] };
			f.droppedAt = GameMs() - s[7] * 100u;
		}
	}
}
static void DodoHostLost(void) { dodo.hostBought = dodo.hostReached = dodo.hostFlying = false; for(Flare &f : dodo.host) f.on = false; }
