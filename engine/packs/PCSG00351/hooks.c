/* Modified for PSO2-Nova on 2026-12-10, 2026-12-11, 2026-12-12 and 2026-12-14 (a fork of Phantasy Star Nova Recomp 0.1.0 Beta 4): see CHANGES.md. */
/*
 * Phantasy Star Nova (PCSG00351): its hooks, built into this game alone (runtime/build.py RECOMP_PACK_SOURCES);
 * packs/PCSG00351/pack.toml's HOOKS= / IHOOKS= place them (1.05 addresses). What every game's hooks share is
 * runtime/core/hooks.h.
 */
#include "hooks.h"

/*
 * Diagnostics for the input thread (RECOMP_PSN_INPUT_TRACE=1), 2026-11-18. The game's controller is read by an Aska
 * worker whose job, fn_81a1f276, loops "while not quit: for each of 3 device slots (+0x18): slot->update() (vtable
 * +0x24); sleep 8 ms". The pad device's update (fn_81b1cd18 -> fn_81b1c958) reads sceCtrlPeekBufferPositive -- yet in
 * play that read happened once, at frame 0, and buttons never reached the game. psn_input_slot (after the slot load at
 * 0x81a1f284): which device each slot holds, as the loop sees it; psn_pad_update (fn_81b1c958's entry): how often the
 * pad's update runs and with what lock state.
 */
static int psn_trace(void) { static int v = -1; if (v < 0) v = getenv("RECOMP_PSN_INPUT_TRACE") != 0; return v; }
void recomp_ihook_psn_input_slot(Cpu *c, int reg) {
	if (!psn_trace()) return;
	static unsigned n;
	if (n++ < 24 || n % 2000 == 0) {
		uint32_t dev = c->r[0], vt = dev ? RD32(dev) : 0, upd = vt ? RD32(vt + 0x24) : 0;
		fprintf(stderr, "    psn input: pass %u slot %#x -> device %#x vtable %#x update %#x quit %u (frame %llu)\n",
		        n, c->r[4], dev, vt, upd, RD8(c->r[5] + 0x24), (unsigned long long)display_frames());
	}
}
void recomp_hook_psn_pad_update(Cpu *c) {
	if (!psn_trace()) return;
	static unsigned n;
	uint32_t o = c->r[0];
	if (n++ < 12 || n % 500 == 0)
		fprintf(stderr, "    psn pad update #%u: device %#x lock %#x waiters %#x (frame %llu)\n", n, o, o ? RD32(o + 4) : 0, o ? RD32(o + 8) : 0,
		        (unsigned long long)display_frames());
}

/*
 * Confirm with Cross (settings.ini confirm_button = cross; the F10 Controls page, Nova only). Nova is a Japanese game:
 * its menus and prompts confirm with Circle and go back with Cross, and it ignores the Vita's enter-button setting.
 * Every button the game reacts to is an action, with a list of buttons (a map from the action's number). Two paths ask
 * about one: fn_8196b440 (r1 = the number, r2 = held 1 / pressed 2 / repeated 4; 224 call sites) and fn_8196b874 (the
 * actions listeners registered: the title menu's); both end in fn_8196b232 with r1 = the action's button list. The
 * menus' Confirm is action 0x16 (Circle) and their Back 0x17 (Cross); the title, the main menu, Yes/No prompts and
 * dialogs all use these two (RECOMP_PSN_ACT_TRACE=1 lists each action asked for, 2026-12-06). Gameplay has actions of
 * its own, from Button Settings: 1 move, 3 Attack 1 (Square), 4 Attack 2 (Triangle), 5 Jump (Cross), 6 and 0xf Dodge
 * (Circle), 9 and 0xa the weapon palette, 7 and 0xb L and R.
 * psn_action (fn_8196b440's entry) notes when 0x16 or 0x17 is asked for; psn_buttons_check (fn_8196b232's entry) then
 * learns that action's list from the call (lr 0x8196b5dd, inside fn_8196b440), and with the option on gives every
 * check of one list the other: Cross confirms and Circle goes back in every menu, and no gameplay action moves.
 */
static int psn_confirm_cross(void) {
	static int v = -1; static uint64_t at = ~0ull;
	const uint64_t f = display_frames();
	if (f != at) { at = f; char s[16]; v = !strcmp(settings_str("confirm_button", "circle", s, sizeof s), "cross"); }
	return v;
}
static void psn_act_trace(Cpu *c);
static __thread uint32_t psn_asked;          /* this thread's fn_8196b440 is asking about 0x16 / 0x17 (0: another) */
static uint32_t psn_confirm_list[2];         /* the button lists of 0x16 (Confirm) and 0x17 (Back) */
static volatile uint64_t psn_play_frame;   /* the last frame Attack 1's buttons were checked (psn_slot_pos) */
static uint32_t psn_attack_list;            /* Attack 1's (action 3's) button list */
static volatile uint64_t psn_menu_frame;    /* the last frame the menus' Confirm or Back buttons were checked */
void recomp_hook_psn_action(Cpu *c) {
	psn_asked = c->r[1] == 0x16 || c->r[1] == 0x17 || c->r[1] == 3 ? c->r[1] : 0;
	psn_act_trace(c);
}
static __thread uint32_t psn_trace_id = ~0u;   /* RECOMP_PSN_ACT_TRACE: the action this thread's fn_8196b440 asks about */
/*
 * The item cursor (issue 10, 2026-12-09). On the field Nova's L does two things at once: it locks on, and it shows and
 * steps a highlight down the Subpalette's slots (the first press shows it on the first slot, each press after moves it
 * on; switching Subpalettes is the D-pad's left and right, actions 0xd and 0xe). Both come from the game: lock-on reads
 * L through its actions (action 7, button 13; fn_8196b232), and the Subpalette cursor reads the pad itself: fn_815920de
 * calls sceCtrlReadBufferPositive2(0, buf, 1) every frame and takes 0x100 (L, a PS TV pad's L2), 0x200 (R, R2), 2 (L3)
 * and 4 (R3) from its buttons (`ldr.w lr, [sp, #0x20]` at 0x81592122). On a PC the right mouse button and a controller's
 * LT are L, so every lock-on also moved the cursor (both reporters of issue 10).
 * With item_cursor = own (the F10 Controls page): psn_cursor_pad, an IHOOK after that load, gives that read L's bit
 * from the cursor's own input instead (window_item_cursor_held: the mouse wheel, the Item cursor key, a controller's left
 * stick click); the actions still see L, so it only locks on. "own" is the default (12-09: both reporters asked for
 * it, and nothing found uses the cursor outside the PS TV layout); "l" is the game's own L.
 * (Found by elimination, 12-09: dropping L's events in the player's input handler fn_818939e2, or answering "up" to
 * every action check of L's list, still showed the cursor; with no L at all it never showed.)
 */
extern int window_item_cursor_offered;        /* window.c: the Controls page offers the setting and its key */
int window_item_cursor_held(void);
void recomp_ihook_psn_cursor_pad(Cpu *c, int reg) {
	/* PSO2-Nova, 2026-12-11: the highlight's step (this read's 0x100, the PS TV's L2) is only ever PSO2-Nova's Item Cursor Left
	 * and Right, from the F10 Controls page's bindings (window.c binds_apply, window_item_cursor_held); L (0x400 here) never
	 * steps it. The item_cursor setting ("own" / "l") is gone. */
	const uint32_t was = c->r[reg], now = (was & ~0x100u) | (window_item_cursor_held() ? 0x100u : 0);
	static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_L_TRACE") != 0;
	static uint32_t last; if (tr && (now ^ last) & 0x100) fprintf(stderr, "    psn cursor pad: L %s -> cursor %s (frame %llu)\n", was & 0x400 ? "down" : "up", now & 0x100 ? "down" : "up", (unsigned long long)display_frames());
	last = now; c->r[reg] = now;
}
static void psn_cursor_frame(void) { window_item_cursor_offered = 1; }
void recomp_hook_psn_buttons_check(Cpu *c) {
	if (psn_trace_id != ~0u && c->r[14] == 0x8196b5ddu && c->r[1]) {   /* each action's button list once: count byte, then words */
		static uint32_t done[64]; static int nd; const uint32_t key = psn_trace_id << 24 ^ c->r[1]; int i;
		for (i = 0; i < nd && done[i] != key; i++) {}
		if (i == nd && nd < 64) { done[nd++] = key; char b[96]; int k = 0; const unsigned n = RD8(c->r[1]);
			for (unsigned j = 0; j < n && j < 8; j++) k += snprintf(b + k, sizeof b - k, " %u", RD32(c->r[1] + 4 + 4 * j));
			b[k] = 0; fprintf(stderr, "    psn action %#x's buttons (list %#x):%s\n", psn_trace_id, c->r[1], b); }
	}
	psn_trace_id = ~0u;
	if (psn_asked == 3 && c->r[14] == 0x8196b5ddu) psn_attack_list = c->r[1];
	if (c->r[1] == psn_attack_list && psn_attack_list) psn_play_frame = display_frames();
	if (c->r[1] && (c->r[1] == psn_confirm_list[0] || c->r[1] == psn_confirm_list[1])) psn_menu_frame = display_frames();
	if (psn_asked && psn_asked != 3 && c->r[14] == 0x8196b5ddu) {
		uint32_t *l = &psn_confirm_list[psn_asked - 0x16];
		if (*l != c->r[1]) { *l = c->r[1]; fprintf(stderr, "    psn confirm: action %#x's buttons at %#x (frame %llu)\n", psn_asked, *l, (unsigned long long)display_frames()); }
	}
	psn_asked = 0;
	{	/* RECOMP_PSN_LIST_COUNT=1: each second, how often each button list was checked, and from where (the two paths' lr) */
		static int on = -1; if (on < 0) on = getenv("RECOMP_PSN_LIST_COUNT") != 0;
		static uint32_t key[32]; static unsigned cnt[32]; static int n; static uint64_t sec;
		if (on) { const uint64_t f = display_frames() / 60;
			if (f != sec) { char b[1200]; int k = 0; for (int i = 0; i < n && k < 1100; i++) k += snprintf(b + k, sizeof b - k, " %x/%x:%u", key[i] >> 8 << 8 >> 8, key[i] & 0xff, cnt[i]);
				b[k] = 0; fprintf(stderr, "    psn lists second %llu (confirm %#x back %#x attack %#x):%s\n", (unsigned long long)sec, psn_confirm_list[0], psn_confirm_list[1], psn_attack_list, b); n = 0; sec = f; }
			const uint32_t kk = (c->r[1] & 0xffffff) << 8 | (c->r[14] & 0xff); int i;
			for (i = 0; i < n && key[i] != kk; i++) {}
			if (i == n && n < 32) { key[n] = kk; cnt[n++] = 0; }
			if (i < n) cnt[i]++; } }
	const uint32_t a = psn_confirm_list[0], b = psn_confirm_list[1];
	if (!a || !b || (c->r[1] != a && c->r[1] != b) || !psn_confirm_cross()) return;
	c->r[1] = c->r[1] == a ? b : a;
}

/*
 * Keys for the item slots (the F10 Controls page's Item slot 1-10, keys 1-9 and 0 by default; window.c window_slot_pos).
 * Nova uses an item or a skill when you touch its icon on the Subpalette (its tutorials: "Touch an icon to use the item
 * or skill assigned to it"): five slots down the right edge, five along the bottom, three Subpalettes switched with
 * buttons. Each key taps its slot: 1-5 the right column top to bottom (the first holds the Monomate the game starts you
 * with), 6-0 the bottom row left to right. The slots were measured on the HUD at 960x544 (right column x 929, y 190 245
 * 300 357 412; bottom row y 512, x 598 653 708 763 818); taps are in the panel's points (twice that).
 * A tap is taken only while you play: Attack 1's buttons (action 3's list, learned in psn_buttons_check) are checked every
 * frame the field is up, and the menus' Confirm and Back buttons are checked every frame a menu or prompt is up and never
 * in the field (RECOMP_PSN_LIST_COUNT=1, 2026-12-07). A key pressed outside play does nothing.
 */
extern int (*window_slot_pos)(int slot, int *x, int *y);
static int psn_in_play(void) { const uint64_t f = display_frames(); return f - psn_play_frame <= 4 && f - psn_menu_frame > 4; }
/* slot 10 is the map (the F10 Controls page's Map Zoom, 2026-12-12): Nova zooms it in and out when it is touched. Its
 * place: the HUD's top right (880, 75 at 960x544; works, tested 12-12). */
static int psn_slot_pos(int slot, int *x, int *y) {
	static const short sx[11] = {1858, 1858, 1858, 1858, 1858, 1196, 1306, 1416, 1526, 1636, 1760};
	static const short sy[11] = {380, 490, 600, 714, 824, 1024, 1024, 1024, 1024, 1024, 150};
	if (slot < 0 || slot > 10) return 0;
	*x = sx[slot]; *y = sy[slot];
	return psn_in_play();
}
/*
 * Mouse look (2026-12-12): the mouse turns the field camera directly, no stick in between. The right stick reaches the
 * camera as action 2: fn_8196b232 reads the merged right stick (fn_81af5aac / fn_81af5b58, the input manager at
 * *0x82494078) and the camera's listener fn_81884294 keeps it at +0x1a0 / +0x1a4 (the game's invert options applied).
 * fn_8188385e(camera, s0 = the frame's dt) turns it into a turn speed at +0x230 / +0x234 that eases toward stick x the
 * Camera Speed setting's top speed (accelerating at +0x240 / +0x244, slowing at +0x250 / +0x254) and adds that speed to
 * the yaw +0x180 and pitch +0x184 (radians; fn_81882bca then holds the pitch between +0x298 and +0x29c). That easing is
 * why a mouse through the stick felt capped and late. psn_mouse_look, at fn_8188385e's entry, adds the mouse's counts
 * since the last frame to the yaw and pitch itself (window_mouse_delta: none unless the mouse is captured, so the right
 * stick's stand-in in window.c steps aside while this takes the motion). RECOMP_PSN_LOOK_TRACE=1 logs each second.
 */
void recomp_hook_psn_mouse_look(Cpu *c) {
	const uint32_t cam = c->r[0];
	float dx, dy;
	if (!cam || !window_mouse_delta(&dx, &dy)) return;
	static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_LOOK_TRACE") != 0;
	const float k = window_mouse_sens() * 0.0025f;   /* radians a count at sensitivity 1 (~0.14 degrees) */
	const float yaw = rdf(cam + 0x180) + dx * k, pitch = rdf(cam + 0x184) + dy * k * (window_mouse_invert() ? -1.0f : 1.0f);
	wrf(cam + 0x180, yaw); wrf(cam + 0x184, pitch);
	if (tr) { static uint64_t sec; const uint64_t s = display_frames() / 60;
		if (s != sec) { sec = s; fprintf(stderr, "    psn look: camera %#x yaw %.3f pitch %.3f (limits %.3f..%.3f) last dx %.1f dy %.1f\n", cam, yaw, pitch, rdf(cam + 0x298), rdf(cam + 0x29c), dx, dy); } }
}

/*
 * Camera distance and field of view (2026-12-12). fn_81882bca (camera, ..., s0 dt) places the field camera: the eye is the
 * look-at point plus the direction of yaw +0x180 / pitch +0x184 times the distance at +0x1d0, and +0x1cc is copied to
 * +0x60 (the field of view). Two IHOOKS change only the values it just loaded, never the camera's own fields:
 * psn_cam_distance after `vldr s5, [r4, #0x1d0]` (0x8188303e) multiplies s5 by window_cam_distance (Camera Zoom In /
 * Out, settings "cam_distance"); psn_cam_fov after `vldr s8, [r4, #0x1cc]` (0x81883042) widens s8 by the shared "fov"
 * setting (fov_scale; radians, or degrees if the value is over pi). RECOMP_PSN_CAM_TRACE=1 logs both each second.
 */
void recomp_ihook_psn_cam_distance(Cpu *c, int reg) {
	(void)reg;
	const float k = window_cam_distance(), d = c->vfp.f[5];
	if (k != 1.0f && d > 0) c->vfp.f[5] = d * k;
	static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_CAM_TRACE") != 0;
	if (tr) { static uint64_t sec; const uint64_t s = display_frames() / 60; if (s != sec) { sec = s; fprintf(stderr, "    psn cam: distance %.3f x %.2f\n", d, k); } }
}
void recomp_ihook_psn_cam_fov(Cpu *c, int reg) {
	(void)reg;
	const float f = c->vfp.f[8];
	const int deg = f > 3.2f && f < 180.0f;
	const double r = deg ? f * (M_PI / 180.0) : f, s = fov_scale(r);
	if (s > 0) c->vfp.f[8] = (float)(deg ? s * (180.0 / M_PI) : s);
	static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_CAM_TRACE") != 0;
	if (tr) { static uint64_t sec; const uint64_t t = display_frames() / 60; if (t != sec) { sec = t; fprintf(stderr, "    psn cam: fov %.4f -> %.4f\n", f, c->vfp.f[8]); } }
}

/* in play or not (psn_slot_pos's test), each second: the slot keys' trace */
static void psn_slot_frame(void) {
	window_slot_pos = psn_slot_pos;
	static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_SLOT_TRACE") != 0;
	const uint64_t f = display_frames();
	if (tr && f % 60 == 0) fprintf(stderr, "    psn slot: frame %llu %s\n", (unsigned long long)f, psn_in_play() ? "in play" : "not in play");
}

/*
 * The texture heap (2026-12-09). fn_81a24ab4 makes the engine's 'Aska_CDRAM' heap (*0x8249c564: textures, render targets,
 * some sound banks) at 96 MB, a constant it loads four times: the memory block, sceGxmMapMemory, the heap's bookkeeping and
 * its init. After the prologue's last cutscene a player's copy froze on the loading screen every time, at 30 and at 60 fps:
 * 94.1 MB in use by that scene's cast and the player's outfit, 1.9 MB free in pieces of 64 KB at most, and a 256x256 target
 * (0x40000 bytes) asked for. The allocator (fn_81a16222) calls the heap's out-of-memory handler (fn_8139ea0c), which clears
 * the retry count, and tries again for ever on the main thread. The console's limit isn't the host's: psn_cdram_size, after
 * each of the four loads, gives the heap 160 MB (RECOMP_PSN_CDRAM_MB=96..256; 96 is the game's own).
 * psn_heap_full, at the handler's entry (r1: the heap, size, alignment), says in the log what didn't fit.
 */
static uint32_t psn_cdram_bytes(void) {
	static uint32_t v;
	if (!v) { const char *s = getenv("RECOMP_PSN_CDRAM_MB"); long mb = s && *s ? atol(s) : 160; if (mb < 96) mb = 96; if (mb > 256) mb = 256; v = (uint32_t)mb << 20; }
	return v;
}
void recomp_ihook_psn_cdram_size(Cpu *c, int reg) { if (reg >= 0 && c->r[reg] == 0x6000000u) c->r[reg] = psn_cdram_bytes(); }
void recomp_hook_psn_heap_full(Cpu *c) {
	static unsigned n; const uint32_t a = c->r[1], i = __atomic_fetch_add(&n, 1, __ATOMIC_RELAXED);
	if (i < 8 && a) fprintf(stderr, "    psn heap full: %#x bytes (align %#x) don't fit in heap %#x%s (frame %llu)\n", RD32(a + 4), RD32(a + 8), RD32(a),
	                        RD32(a) == RD32(0x8249c564u) ? ", the texture heap" : "", (unsigned long long)display_frames());
}

/*
 * My Sets (PSO2-Nova 2026-12-14). The Equipment menu's top list (widgetequip.lua's EquipTop; the English overlay adds a
 * fifth entry, "My Sets", message 40001) is answered by fn_814e4190: r1 = the list's event, +0x94 set when an entry was
 * chosen, +0x20 its position. 0 opens WeaponSelect, 1 AttackPalletSlot, 2 ArmorSelect, 3 SubPalletSelect; any other
 * position falls through and the game does nothing. psn_mysets_menu, at its entry, opens the My Sets pop-up for
 * position 4 (overlay.cpp) and logs each choice.
 */
typedef struct {   /* overlay.h */
	int (*describe)(int set, char *name, size_t nn, char *msg, size_t n);
	void (*save)(int set, char *msg, size_t n);
	void (*load)(int set, char *msg, size_t n);
	void (*set_name)(int set, const char *name, char *msg, size_t n);
	void (*erase)(int set, char *msg, size_t n);
} OverlayMySets;
void overlay_mysets_open(const OverlayMySets *ops);
int overlay_mysets_showing(void);
#include <time.h>
uint32_t guest_call(Cpu *parent, uint32_t fn, uint32_t a0, uint32_t a1);   /* main.c (hle.h) */
static uint32_t psn_mysets_menu_obj;   /* the Equipment menu whose My Sets entry was chosen, until the pop-up closes */
#ifdef _WIN32
#include <direct.h>
#define psn_mkdir(p) _mkdir(p)
#else
#include <sys/stat.h>
#define psn_mkdir(p) mkdir(p, 0755)
#endif
/*
 * Where the equipment is (found by comparing the game's memory before and after each change, then by watching what
 * writes it):
 * - the player object *0x82493f9c: +0x458, six weapon slots of 0x28 bytes -- the weapon's kind (+0x00, +0x04), its own
 *   number (+0x08; 0: empty), then its attack and three arts or techniques (+0x10..+0x1c, Pa.csv's ids: 306301 Samegid);
 *   +0x6d4 the shield's number (the game calls it armor).
 * - the save *0x82493eac: +0x30, everything the player carries, 200 entries of 0x2c bytes -- the number, then the kind as
 *   four 16-bit words: category (1 a weapon, 5 a shield), class, 0, which one. +0x3a068 what is equipped: the shield's
 *   number, then six slots of 0x2c bytes (+0x00 the weapon's number, +0x04/+0x0c/+0x14/+0x1c its arts).
 * Writing those isn't equipping: the equip object *0x82493fc0 holds reference-counted items it makes itself. So Load
 * writes what is equipped into the save's copy and runs the game's own routines: fn_81429e3e (no arguments), which equips
 * the six slots from it as after loading a save, and fn_818f6c94(equip object), which the game runs next; then, for the
 * shield, fn_812dc40c (no arguments), as the Shield page does once it has written the number (fn_812cc644).
 * fn_81429e3e skips a weapon the player doesn't carry but still gives its arts to whatever is in the slot, and leaves the
 * save's copy wrong: so a set loads only when all of it is carried (psn_set_missing), and otherwise nothing is touched.
 * Costumes aren't items in this game, and the sub palettes hold item counts: neither is in a set.
 * MySets/sets.bin: "NOVASET3", then six PsnSet (the test builds' "NOVASET1" and "NOVASET2" had shorter ones, read too:
 * 256 bytes without the shield's kind, 272 without the name).
 */
#define PSN_PLAYER 0x82493f9cu
#define PSN_SLOTS 0x458u
#define PSN_SLOT 0x28u
#define PSN_SLOTS_SIZE 0xf0u
#define PSN_SHIELD 0x6d4u
#define PSN_SAVE 0x82493eacu
#define PSN_SAVE_ITEMS 0x30u
#define PSN_SAVE_ITEM 0x2cu
#define PSN_SAVE_GEAR 0x3a068u
#define PSN_SAVE_SLOT 0x2cu
#define PSN_EQUIP 0x82493fc0u
#define PSN_OTHER_GEAR 0x82493fbcu   /* its +0x210 set: the game uses gear kept there instead of the save's */
typedef struct { uint32_t used, shield; int64_t time; uint8_t slots[PSN_SLOTS_SIZE]; uint32_t shield_kind[2], spare[2]; char name[96]; } PsnSet;   /* (name: UTF-8; empty: "Set <n>") */
static PsnSet psn_sets[6];
static int psn_sets_loaded;
static volatile int psn_set_pending = -1;   /* a set to load on the game's thread, */
static PsnSet psn_set_loading;              /* as it was when Load was pressed */
static void psn_sets_read(void) {
	if (psn_sets_loaded) return;
	psn_sets_loaded = 1;
	FILE *f = fopen("MySets/sets.bin", "rb"); char magic[8];
	if (!f) return;
	int ok = fread(magic, 1, 8, f) == 8;
	const size_t size = !ok ? 0 : !memcmp(magic, "NOVASET3", 8) ? sizeof(PsnSet) : !memcmp(magic, "NOVASET2", 8) ? 272 : !memcmp(magic, "NOVASET1", 8) ? 256 : 0;
	ok = size != 0;
	for (int i = 0; i < 6 && ok; i++) { ok = fread(&psn_sets[i], size, 1, f) == 1; psn_sets[i].name[sizeof psn_sets[i].name - 1] = 0; }
	if (!ok) { memset(psn_sets, 0, sizeof psn_sets); fprintf(stderr, "    my sets: MySets/sets.bin isn't a sets file; starting empty\n"); }
	fclose(f);
}
static int psn_sets_write(void) {
	psn_mkdir("MySets");
	FILE *f = fopen("MySets/sets.new", "wb");
	if (!f) return 0;
	const int ok = fwrite("NOVASET3", 1, 8, f) == 8 && fwrite(psn_sets, sizeof psn_sets, 1, f) == 1;
	if (fclose(f) || !ok) return 0;
	remove("MySets/sets.bin");
	return rename("MySets/sets.new", "MySets/sets.bin") == 0;
}
static uint32_t psn_object(uint32_t global) {
	const uint32_t p = RD32(global);
	return p >= 0x10000000u && p < 0x80000000u ? p : 0;
}
static uint32_t psn_player(void) {
	const uint32_t p = psn_object(PSN_PLAYER);
	/* (a player object: its first slot's weapon type a small number) */
	return p && RD32(p + PSN_SLOTS) < 64 ? p : 0;
}
/* the save's copy of what is equipped, only when it matches the player object right now: a wrong address is never written */
static uint32_t psn_save_gear(uint32_t p) {
	const uint32_t s = psn_object(PSN_SAVE), other = psn_object(PSN_OTHER_GEAR);
	if (!p || !s || !other || RD8(other + 0x210)) return 0;
	const uint32_t g = s + PSN_SAVE_GEAR;
	if (RD32(g) != RD32(p + PSN_SHIELD)) return 0;
	for (uint32_t k = 0; k < 6; k++) {
		const uint32_t o = p + PSN_SLOTS + k * PSN_SLOT, c = g + 4 + k * PSN_SAVE_SLOT;
		if (RD32(c) != RD32(o + 0x08) || RD32(c + 0x04) != RD32(o + 0x10) || RD32(c + 0x0c) != RD32(o + 0x14) ||
		    RD32(c + 0x14) != RD32(o + 0x18) || RD32(c + 0x1c) != RD32(o + 0x1c)) return 0;
	}
	return g;
}
/* the carried item of that number: its kind as the player object has it (kind[0] its +0x00, kind[1] its +0x04) */
static int psn_carried(uint32_t number, uint32_t kind[2]) {
	const uint32_t s = psn_object(PSN_SAVE);
	if (!s || !number) return 0;
	for (uint32_t i = 0; i < 200; i++) {
		const uint32_t e = s + PSN_SAVE_ITEMS + i * PSN_SAVE_ITEM;
		if (RD32(e) != number) continue;
		const uint32_t a = RD32(e + 4), b = RD32(e + 8);
		kind[0] = b << 16 | b >> 16; kind[1] = a << 16 | a >> 16;
		return 1;
	}
	return 0;
}
/* what of a set the player doesn't carry: the number of weapons (one in several slots counts once), and the shield */
static int psn_set_missing(const PsnSet *s, int *shield) {
	int weapons = 0; uint32_t had[6], kind[2];
	for (int k = 0; k < 6; k++) {
		uint32_t w[3]; memcpy(w, s->slots + k * PSN_SLOT, sizeof w);   /* (the kind's two words, the number) */
		had[k] = w[2];
		int again = !w[2];
		for (int j = 0; j < k; j++) if (had[j] == w[2]) again = 1;
		if (!again && !(psn_carried(w[2], kind) && kind[0] == w[0] && kind[1] == w[1])) weapons++;
	}
	*shield = 0;
	if (s->shield) {
		if (!psn_carried(s->shield, kind) || kind[1] >> 16 != 5) *shield = 1;
		else if (s->shield_kind[1] && (kind[0] != s->shield_kind[0] || kind[1] != s->shield_kind[1])) *shield = 1;
	}
	return weapons;
}
static int psn_missing_text(const PsnSet *s, char *t, size_t n) {
	int shield; const int w = psn_set_missing(s, &shield);
	if (!w && !shield) return 0;
	if (!w) snprintf(t, n, "shield");
	else snprintf(t, n, "%d weapon%s%s", w, w == 1 ? "" : "s", shield ? " and shield" : "");
	return 1;
}
static const char *psn_set_label(int i, char *t, size_t n) {   /* its own name, or "Set <n>" */
	if (psn_sets[i].used && psn_sets[i].name[0]) snprintf(t, n, "%s", psn_sets[i].name); else snprintf(t, n, "Set %d", i + 1);
	return t;
}
static int psn_set_describe(int i, char *name, size_t nn, char *msg, size_t n) {   /* 0: empty; 1: can be loaded; 2: some of it isn't carried */
	psn_sets_read();
	if (i < 0 || i >= 6 || !psn_sets[i].used) return 0;
	snprintf(name, nn, "%s", psn_sets[i].name);
	time_t at = (time_t)psn_sets[i].time; struct tm tm; char when[32] = "";
#ifdef _WIN32
	if (!localtime_s(&tm, &at)) strftime(when, sizeof when, "%d %b %H:%M", &tm);
#else
	if (localtime_r(&at, &tm)) strftime(when, sizeof when, "%d %b %H:%M", &tm);
#endif
	char t[48]; const int missing = psn_missing_text(&psn_sets[i], t, sizeof t);
	snprintf(msg, n, "saved %s%s%s", when, missing ? "  \xc2\xb7  missing " : "", missing ? t : "");
	return missing ? 2 : 1;
}
static void psn_set_save(int i, char *msg, size_t n) {
	psn_sets_read();
	const uint32_t p = psn_player();
	if (!psn_save_gear(p)) { snprintf(msg, n, "Couldn't read your equipment; set %d not saved.", i + 1); return; }
	PsnSet s = {0};
	s.used = 1; s.shield = RD32(p + PSN_SHIELD); s.time = (int64_t)time(NULL);
	memcpy(s.slots, G(p + PSN_SLOTS), PSN_SLOTS_SIZE);
	if (s.shield) psn_carried(s.shield, s.shield_kind);
	const PsnSet old = psn_sets[i];
	if (old.used) memcpy(s.name, old.name, sizeof s.name);   /* (saving over a named set keeps its name) */
	psn_sets[i] = s;
	if (!psn_sets_write()) { psn_sets[i] = old; snprintf(msg, n, "Couldn't write MySets\\sets.bin."); return; }
	char l[112]; snprintf(msg, n, "%s saved.", psn_set_label(i, l, sizeof l));
	fprintf(stderr, "    my sets: set %d saved (shield %u, slot 1 weapon %u)\n", i + 1, s.shield, RD32(p + PSN_SLOTS + 8));
}
static void psn_set_load(int i, char *msg, size_t n) {
	psn_sets_read();
	if (!psn_sets[i].used) { snprintf(msg, n, "Set %d is empty.", i + 1); return; }
	char t[48], l[112]; psn_set_label(i, l, sizeof l);
	if (psn_missing_text(&psn_sets[i], t, sizeof t)) { snprintf(msg, n, "%s not loaded: you're missing %s.", l, t); return; }
	if (!psn_save_gear(psn_player())) { snprintf(msg, n, "Couldn't read your equipment; %s not loaded.", l); return; }
	if (psn_set_pending >= 0) return;   /* (the one before still waits for the game's next frame) */
	psn_set_loading = psn_sets[i];
	__atomic_store_n(&psn_set_pending, i, __ATOMIC_RELEASE);
	snprintf(msg, n, "%s loaded.", l);
}
static void psn_set_rename(int i, const char *name, char *msg, size_t n) {
	psn_sets_read();
	if (!psn_sets[i].used) return;
	const PsnSet old = psn_sets[i];
	char *to = psn_sets[i].name; const size_t max = sizeof psn_sets[i].name;
	while (*name == ' ') name++;
	size_t len = strlen(name);
	while (len && name[len - 1] == ' ') len--;
	if (len >= max) { len = max - 1; while (len && ((unsigned char)name[len] & 0xc0) == 0x80) len--; }   /* (never half a character) */
	memset(to, 0, max); memcpy(to, name, len);
	if (!memcmp(to, old.name, max)) { msg[0] = 0; return; }
	if (!psn_sets_write()) { psn_sets[i] = old; snprintf(msg, n, "Couldn't write MySets\\sets.bin."); return; }
	if (len) snprintf(msg, n, "Set %d is now called %s.", i + 1, to); else snprintf(msg, n, "Set %d has no name of its own now.", i + 1);
	fprintf(stderr, "    my sets: set %d renamed\n", i + 1);
}
static void psn_set_remove(int i, char *msg, size_t n) {
	psn_sets_read();
	if (!psn_sets[i].used) return;
	const PsnSet old = psn_sets[i]; char l[112]; psn_set_label(i, l, sizeof l);
	memset(&psn_sets[i], 0, sizeof psn_sets[i]);
	if (!psn_sets_write()) { psn_sets[i] = old; snprintf(msg, n, "Couldn't write MySets\\sets.bin."); return; }
	snprintf(msg, n, "%s deleted.", l);
	fprintf(stderr, "    my sets: set %d deleted\n", i + 1);
}
static void psn_set_apply(Cpu *cpu) {
	const int i = __atomic_load_n(&psn_set_pending, __ATOMIC_ACQUIRE);
	if (i < 0) return;
	const PsnSet set = psn_set_loading, *s = &set; char t[48];
	__atomic_store_n(&psn_set_pending, -1, __ATOMIC_RELEASE);
	const uint32_t p = psn_player(), g = psn_save_gear(p);
	if (!g || !psn_object(PSN_EQUIP) || psn_missing_text(s, t, sizeof t)) {
		fprintf(stderr, "    my sets: set %d not loaded: %s\n", i + 1, g ? "not all of it is carried" : "the save's copy of the gear doesn't match the player's");
		return;
	}
	for (uint32_t k = 0; k < 6; k++) {
		uint32_t w[8]; memcpy(w, s->slots + k * PSN_SLOT, sizeof w);
		const uint32_t c = g + 4 + k * PSN_SAVE_SLOT;
		WR32(c, w[2]); WR32(c + 0x04, w[4]); WR32(c + 0x0c, w[5]); WR32(c + 0x14, w[6]); WR32(c + 0x1c, w[7]);
	}
	guest_call(cpu, 0x81429e3eu, 0, 0);
	guest_call(cpu, 0x818f6c94u, RD32(PSN_EQUIP), 0);
	WR32(g, s->shield);
	guest_call(cpu, 0x812dc40cu, 0, 0);
	fprintf(stderr, "    my sets: set %d loaded (frame %llu): shield %u, player's %u; weapons", i + 1, (unsigned long long)display_frames(),
	        s->shield, RD32(p + PSN_SHIELD));
	for (uint32_t k = 0; k < 6; k++) fprintf(stderr, " %u", RD32(p + PSN_SLOTS + k * PSN_SLOT + 8));
	fprintf(stderr, "%s\n", psn_save_gear(p) ? "" : " -- the save's copy doesn't match the player's");
}
static const OverlayMySets psn_mysets_ops = { psn_set_describe, psn_set_save, psn_set_load, psn_set_rename, psn_set_remove };

void recomp_hook_psn_mysets_menu(Cpu *c) {
	/* a choice counts once: not again on the next frame (in case the game asks while the flag stays set) */
	static int was = -1; static uint64_t at;
	const uint32_t ev = c->r[1];
	const uint64_t f = display_frames();
	const int chosen = ev && RD8(ev + 0x94), pos = chosen ? (int)RD32(ev + 0x20) : -1;
	const int again = pos == was && f - at <= 1;
	if (chosen) { was = pos; at = f; }
	if (!chosen || again) return;
	fprintf(stderr, "    my sets: Equipment menu entry %d chosen (frame %llu)\n", pos, (unsigned long long)f);
	if (pos == 4) { psn_mysets_menu_obj = c->r[0]; overlay_mysets_open(&psn_mysets_ops); }
}
/* Once the pop-up has closed: the top list locks itself when an entry is chosen and waits for that entry's page, and
 * My Sets has none -- the first test left the player stuck in the menu. fn_814e474e(menu) is the game's own way back
 * to the top list (as from a page: fn_814e1620(menu, 1), then the page "EquipTop"), run here on the game's thread from
 * the per-frame task (psn_frame_rate). */
static void psn_mysets_frame(Cpu *c) {
	psn_set_apply(c);
	const uint32_t m = psn_mysets_menu_obj;
	if (!m || overlay_mysets_showing()) return;
	psn_mysets_menu_obj = 0;
	fprintf(stderr, "    my sets: pop-up closed, back to the Equipment menu's top list (menu %#x, frame %llu)\n", m, (unsigned long long)display_frames());
	guest_call(c, 0x814e474eu, m, 0);
}

/*
 * 60 fps (2026-11-19; docs/psnova/60fps-sites.md, docs/psnova/frame-rate.md). The engine is built for 60: its vsync
 * object T = *0x82474314 is constructed with T+0xcc = 60 (fn_81a242bc), and the frame limiter fn_81a24692 waits
 * uidiv(60, T+0xcc) vblanks. One boot-time function, fn_8178c3e4, sets this game to 30 (`movs r1,#0x1e; str.w r1,
 * [r0,#0xcc]` at 0x8178c5f2) and its cloth/physics step 0x82474334 to 1/31 (0x3d042108; the data default is 0.016,
 * 0x3c83126f). Game time comes from measured vblanks (T+0x8c, 1/count, seconds), so nothing runs double speed.
 * psn_frame_rate, at the entry of the per-frame task fn_81a7756c (the limiter's only caller, at 0x81a775b6): with the
 * frame_rate setting at 60 it writes 60 and 0.016; switched back to 30, it restores the game's own 30 and 1/31. It reads
 * the setting every frame, so the F10 menu (or RECOMP_FRAME_RATE / RECOMP_FRAME_RATE_FROM) applies at once. At 30, until
 * a switch, it writes nothing: the game's own code runs untouched.
 */
void psn_icons_frame(void);   /* buttons.c */
void recomp_hook_psn_frame_rate(Cpu *c) {
	psn_mysets_frame(c);
	psn_icons_frame();
	psn_slot_frame();
	psn_cursor_frame();
	static int last = 30;
	const int want = display_frame_rate_60() ? 60 : 30;
	{	/* RECOMP_PSN_FPS_TRACE=1: every 300th frame, what the game's clock measured for the frame before (T+0x8c vblanks, T+0xb0 seconds) */
		static int tr = -1; if (tr < 0) tr = getenv("RECOMP_PSN_FPS_TRACE") != 0;
		static unsigned n; const uint32_t t0 = RD32(0x82474314u);
		if (tr && t0 && n++ % 300 == 0) { uint32_t s = RD32(t0 + 0xb0); float f; memcpy(&f, &s, 4);
			fprintf(stderr, "    psn clock: frame %llu target %u fps, last frame %u vblanks = %.4f s\n", (unsigned long long)display_frames(), RD32(t0 + 0xcc), RD16(t0 + 0x8c), f); }
	}
	if (want == 30 && last == 30) return;
	const uint32_t t = RD32(0x82474314u);
	if (!t) return;
	WR32(t + 0xcc, (uint32_t)want);
	static uint32_t step60 = 0;   /* RECOMP_PSN_60_STEP=<hex float bits>: the step written at 60 instead of 0.016 (a test switch: 0x3d042108 keeps the game's 1/31) */
	if (!step60) { const char *e = getenv("RECOMP_PSN_60_STEP"); step60 = e && *e ? (uint32_t)strtoul(e, 0, 16) : 0x3c83126fu; if (!step60) step60 = 0x3c83126fu; }
	WR32(0x82474334u, want == 60 ? step60 : 0x3d042108u);   /* 0.016 (the data default) / 1/31 (the game's 30 fps value) */
	if (want != last) fprintf(stderr, "    psn frame rate: %d fps (frame %llu)\n", want, (unsigned long long)display_frames());
	last = want;
}

/*
 * The abort after "Start the Game" (2026-11-18): an Aska worker calls fn_81b2a8bc, a std::map/set insert (MS STL:
 * "if (size >= max_size) _Xlength_error"; max_size 0x071c71c6 = 36-byte nodes), on a tree whose size field (+8) reads
 * >= 0x071c71c6, so the game aborts. psn_tree_insert (its entry) prints the tree and its caller when the size is that
 * large -- which call site (lr), the caller's callee-saved registers (the object the tree belongs to) and the memory
 * around the tree -- then the native chain. Costs one guest read per insert; prints only on the bad one.
 */
void recomp_hook_psn_tree_insert(Cpu *c) {
	uint32_t t = c->r[0];
	if (!t || RD32(t + 8) < 0x071c71c6u) return;
	static int shown;
	if (shown++ >= 2) return;
	fprintf(stderr, "    psn tree insert: tree %#x head %#x size %#x  r1 %#x r2 %#x [sp+0]=%#x lr %#x (frame %llu)\n", t, RD32(t + 4),
	        RD32(t + 8), c->r[1], c->r[2], RD32(c->r[13]), c->r[14], (unsigned long long)display_frames());
	fprintf(stderr, "    psn tree insert: r4 %#x r5 %#x r6 %#x r7 %#x r8 %#x r9 %#x r10 %#x r11 %#x sp %#x\n", c->r[4], c->r[5], c->r[6],
	        c->r[7], c->r[8], c->r[9], c->r[10], c->r[11], c->r[13]);
	for (int k = -0x40; k < 0x40; k += 16)
		fprintf(stderr, "    psn tree insert: %08x: %08x %08x %08x %08x\n", t + k, RD32(t + k), RD32(t + k + 4), RD32(t + k + 8), RD32(t + k + 12));
	plat_backtrace(stderr);
}


/*
 * Arabic right alignment (localization session, 2026-11-19; docs/psnova/right-alignment-research.md). Every UI text box
 * has an alignment at box+0x94 (0 left, 1 centre, 2 right) that the line-placement routine fn_81905ae0 reads at
 * 0x81905b10 (x = 0 / (box - line) / 2 / box - line); most boxes have no Align in their .crbpj and stay left. Our encoder
 * starts every Arabic message with the control code 0x8095 (bytes 95 80), a no-op in all five text decoders.
 * psn_rtl_mark (entry of the message layouts fn_817e850e / fn_817e882e): remember, per text-output block (RD32(sp) =
 * box+0xa4), whether the message laid out there starts with 95 80 -- every layout rewrites it, so a box that later shows a
 * non-Arabic message is cleared. psn_rtl_align (after 0x81905b10 ldr r2,[r5,#0x94], r5 = the box): a marked box's
 * "left" becomes "right"; centred and right-aligned boxes are left alone; guest memory is never written.
 * Without the mark (Japanese / English text) nothing changes.
 */
#define PSN_RTL_N 2048
static uint32_t psn_rtl_key[PSN_RTL_N]; static volatile uint8_t psn_rtl_val[PSN_RTL_N];
static int psn_rtl_slot(uint32_t k, int add) {   /* open addressing; keys are box addresses (never 0) */
	unsigned h = (k >> 2) * 2654435761u % PSN_RTL_N;
	for (int i = 0; i < PSN_RTL_N; i++, h = (h + 1) % PSN_RTL_N) {
		uint32_t cur = __atomic_load_n(&psn_rtl_key[h], __ATOMIC_ACQUIRE);
		if (cur == k) return (int)h;
		if (!cur) {
			if (!add) return -1;
			uint32_t z = 0;
			if (__atomic_compare_exchange_n(&psn_rtl_key[h], &z, k, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE) || z == k) return (int)h;
		}
	}
	return -1;
}
void recomp_hook_psn_rtl_mark(Cpu *c) {
	uint32_t out = RD32(c->r[13]), obj = c->r[1];
	if (!out) return;
	uint32_t hdr = obj ? RD32(obj) : 0, base = obj ? RD32(obj + 8) : 0;
	uint32_t p = (hdr && base) ? base + RD32(hdr + 8) : 0;
	int rtl = p && RD8(p) == 0x95 && RD8(p + 1) == 0x80;
	int s = psn_rtl_slot(out, rtl);
	if (s >= 0) psn_rtl_val[s] = (uint8_t)rtl;
	if (rtl && getenv("RECOMP_PSN_RTL_TRACE")) {
		static unsigned n; if (n++ < 40) fprintf(stderr, "    psn rtl: Arabic message at %#x laid out in box block %#x (frame %llu)\n", p, out, (unsigned long long)display_frames());
	}
}
void recomp_ihook_psn_rtl_align(Cpu *c, int reg) {
	if (reg != 2 || c->r[2] != 0) return;
	int s = psn_rtl_slot(c->r[5] + 0xa4, 0);
	if (s >= 0 && psn_rtl_val[s]) c->r[2] = 2;
}

/* RECOMP_PSN_ACT_TRACE=1: each action the game asks about (once per action and call site): its number, the caller, how
 * (1 held, 2 pressed, 4 repeated) and its buttons (the button list's numbers: 3 and 4 the sticks, 5-8 the D-pad, 9 Circle,
 * 10 Cross, 11 Square, 12 Triangle, 13 L, 14 R; table 0x823b9034 gives each its pad bit) */
static void psn_act_trace(Cpu *c) {
	{	/* RECOMP_PSN_ACT_COUNT=1: how often each action 0..0x3f was asked about in each second */
		static int on = -1; if (on < 0) on = getenv("RECOMP_PSN_ACT_COUNT") != 0;
		static unsigned cnt[64]; static uint64_t sec;
		if (on) { const uint64_t f = display_frames() / 60; if (f != sec) { char b[600]; int k = 0;
			for (int i = 0; i < 64; i++) if (cnt[i]) k += snprintf(b + k, sizeof b - k, " %x:%u", i, cnt[i]);
			b[k] = 0; fprintf(stderr, "    psn actions second %llu:%s\n", (unsigned long long)sec, b); memset(cnt, 0, sizeof cnt); sec = f; }
			if (c->r[1] < 64) cnt[c->r[1]]++; } }
	static int on = -1; if (on < 0) on = getenv("RECOMP_PSN_ACT_TRACE") != 0;
	if (!on) return;
	psn_trace_id = c->r[1];
	static uint32_t seen[512]; static int ns;
	const uint32_t id = c->r[1], lr = c->r[14], key = id ^ lr * 31;
	for (int i = 0; i < ns; i++) if (seen[i] == key) return;
	if (ns < 512) seen[ns++] = key;
	fprintf(stderr, "    psn action %#x: how %u, from %#x (frame %llu)\n", id, c->r[2], lr, (unsigned long long)display_frames());
}

/*
 * Job workers that poll without sleeping (2026-12-09). Two of Nova's Aska job workers run fn_81fe3fd0: take the queue's
 * lock (spin 512 times, then wait on its semaphore), ask the queue for a job (fn_81fe45c8, through the vtable at
 * +0xc), run it, and when there is none release the lock and start over at once. On the Vita each worker owns a core
 * and the spinning costs nothing. On a PC that shares cores with other programs it does: with the game on 4 cores and
 * two busy programs on the same cores, these two workers took 25-30% each and the threads that make a frame waited a
 * whole Windows time slice (31-34 ms) to run, so the base fell to 43-46 fps and the field to 40 (60 with the same
 * load on other cores; raising the game's priority raised the pollers too and did not help).
 * psn_job_empty runs on the no-job path (after the ldr at 0x81fe4110, the lock still held) and only marks it;
 * psn_job_idle runs after the lock is released (after 0x81fe410a, on the way back to the loop's top) and yields when
 * the pass found nothing: a thread waiting for this core gets it, and with nothing waiting the yield returns at once.
 * Yielding with the lock still held (the first try) made every other taker wait on it: loading under the same load
 * took frames of 1-7 s. RECOMP_PSN_JOB_IDLE=0: no yield, as before.
 */
#include <sched.h>
static _Thread_local int psn_job_was_empty;
static int psn_job_idle_on(void) { static int on = -1; if (on < 0) { const char *e = getenv("RECOMP_PSN_JOB_IDLE"); on = !(e && *e == '0'); } return on; }
void recomp_ihook_psn_job_empty(Cpu *c, int reg) { (void)c; (void)reg; psn_job_was_empty = 1; }
void recomp_ihook_psn_job_idle(Cpu *c, int reg) {
	(void)c; (void)reg;
	if (!psn_job_was_empty) return;
	psn_job_was_empty = 0;
	if (psn_job_idle_on()) sched_yield();
}

/*
 * The wait for the job workers (2026-12-09). fn_81a7859e is how the main thread waits for its job workers: it walks
 * the workers (count at +0x24, each at +0x10 + 4n) until every active one (+0x32) shows done (+0x30), calling
 * fn_81b1dd98 between passes -- an empty function (bx lr) here, so the wait is a pure spin. On the Vita the workers own
 * their cores; on a PC with every core shared (4 busy programs on the game's 4 cores) the main thread spun through its
 * time slices while the workers it waited for sat queued: 21-25 fps even with the game at AboveNormal and the
 * workers' own polling fixed (the sampler: 313 of 484 samples of the busiest thread in fn_81a7859e). fn_81b1dd98
 * has about 1200 callers, so the yield goes on these two call sites only (after 0x81a785da and 0x81a7860e: the
 * barrier's two loops). RECOMP_PSN_JOB_IDLE=0 turns it off with the workers' yield.
 */
#include <time.h>
static uint64_t psn_now_us(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)(ts.tv_nsec / 1000); }
/* yielding at once lost the main thread a whole time slice to another program on medium load (4 cores, 2 busy: 59.7
 * fps -> 46-48), where the workers had cores of their own and the wait was short; so a wait spins as before for its
 * first millisecond and yields only once it has gone on longer (the workers queued behind other programs). A pass
 * more than 2 ms after the last one starts a new wait. */
static _Thread_local uint64_t psn_barrier_since, psn_barrier_last;
void recomp_ihook_psn_barrier_wait(Cpu *c, int reg) {
	(void)c; (void)reg;
	if (!psn_job_idle_on()) return;
	uint64_t t = psn_now_us();
	if (t - psn_barrier_last > 2000) psn_barrier_since = t;
	psn_barrier_last = t;
	if (t - psn_barrier_since >= 1000) sched_yield();
}
