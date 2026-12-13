/* Modified for PSO2-Nova on 2026-12-12 (a fork of Phantasy Star Nova Recomp 0.1.0 Beta 4): see CHANGES.md. */
/*
 * Your Music (2026-12-12): the player's own songs during quests, where Nova plays none outside its battles.
 *
 * Where: the Music folder beside the game (../../Music from the game's folder NovaData/Player; settings "music_folder"
 * another). Its songs (MP3, FLAC, M4A / AAC, WAV, WMA; music_mf.c decodes them), in any folder below it, play shuffled.
 * With settings "music_mode" = quest, a quest plays the songs of its own folder, Music/Quests/<quest number> (any name
 * after the number: "10010 First Landing Battle"), and all of them when its folder has none.
 *
 * When: once a quest has started, through its battles, and never over the game's own music otherwise. All of it comes
 * from the game's archive (NOVA_FileList_Vita.cpk), read through io.c's watch: its file list says where each file lies.
 * A quest's own files (region01_field_01_pop_q10010.csv and the like) are read as it loads: the quest whose files are
 * read most in that burst of reads is the quest now. The game's music is 46 ATRAC9 tracks in BGM_streamfiles.awb, named
 * by BGM.acb (Bgm_Battle_Region_01, Bgm_Battle_ET_01, Bgm_Base...): each read of it says which track went where in the
 * game's memory, and ngs.c's ATRAC9 player asks, for each voice, about the buffer it plays from -- so this knows which
 * track each voice plays the moment it plays it, and when it stops. Battle tracks (settings "music_game_battles":
 * bosses, the default, keeps the bosses', Gigantes' and Emergency Trials' own; all keeps
 * every one) are silenced while your songs play, and your songs go on through the fight. Any other track of the game's
 * (the camp, an Emergency Trial, the results, cutscenes; a movie) fades your songs out while it sounds; they come back
 * where they stopped (the decoder stays open). Your Music On / Off (window.c: N, or the Item Slot Macro Button with
 * Start) stops and starts them, and gives the game its battle music back; the F10 Game page has the rest.
 *
 * RECOMP_PSN_MUSIC_TRACE=1 logs the archive reads it sees and what it decides.
 */
#include "hooks.h"
#include <SDL3/SDL.h>
#include <ctype.h>
#include <fcntl.h>
#include <strings.h>
#include <unistd.h>
#include "music_dec.h"
#ifndef O_BINARY
#define O_BINARY 0
#endif

extern int (*io_watch_open)(const char *host_path);
extern void (*io_watch_read)(int tag, uint64_t offset, int64_t bytes, uint32_t guest_buffer);
extern float (*ngs_at9_gain)(int voice, uint32_t data);
extern void (*window_music_toggle)(void);
extern const char *(*window_music_status)(char *buf, int n);
extern void (*window_music_open_folder)(void);
void overlay_toast(const char *msg, double seconds);

static int trace(void) { static int v = -1; if (v < 0) v = getenv("RECOMP_PSN_MUSIC_TRACE") != 0; return v; }
static uint64_t now_ms(void) { return SDL_GetTicks(); }

/* ---- the archive's file list: a CPK's @UTF tables (big-endian; the table itself xor-scrambled in some archives) */
static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint64_t be64(const uint8_t *p) { return (uint64_t)be32(p) << 32 | be32(p + 4); }
typedef struct { const uint8_t *t; uint32_t size, rows, strs, data; int ncols, rowlen, nrows; int typ[64], pos[64], konst[64]; uint32_t name[64]; } Utf;
static int tsize(int typ) { static const signed char s[12] = {1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8}; return typ < 12 ? s[typ] : -1; }
static int utf_open(Utf *u, const uint8_t *buf, size_t n) {
	memset(u, 0, sizeof *u);
	if (n < 32 || memcmp(buf, "@UTF", 4)) return 0;
	u->size = be32(buf + 4); if ((uint64_t)u->size + 8 > n || u->size < 24) return 0;
	const uint8_t *t = u->t = buf + 8;
	u->rows = be16(t + 2); u->strs = be32(t + 4); u->data = be32(t + 8); u->ncols = (int)be16(t + 16); u->rowlen = (int)be16(t + 18); u->nrows = (int)be32(t + 20);
	if (u->ncols > 64 || u->strs >= u->size) return 0;
	uint32_t p = 24; int rowpos = 0;
	for (int i = 0; i < u->ncols; i++) {
		if (p + 5 > u->size) return 0;
		const int flags = t[p], storage = flags & 0xf0; u->typ[i] = flags & 0x0f; u->name[i] = be32(t + p + 1); p += 5;
		const int sz = tsize(u->typ[i]); if (sz < 0) return 0;
		u->pos[i] = -1; u->konst[i] = -1;
		if (storage == 0x30) { u->konst[i] = (int)p; p += (uint32_t)sz; }
		else if (storage == 0x50) { u->pos[i] = rowpos; rowpos += sz; }
	}
	return (uint64_t)u->rows + (uint64_t)u->nrows * (uint64_t)u->rowlen <= u->size;
}
static const char *utf_str(const Utf *u, uint32_t o) { return u->strs + o < u->size ? (const char *)u->t + u->strs + o : ""; }
static int utf_col(const Utf *u, const char *name) { for (int i = 0; i < u->ncols; i++) if (!strcmp(utf_str(u, u->name[i]), name)) return i; return -1; }
static const uint8_t *utf_cell(const Utf *u, int row, int col) {
	if (col < 0) return NULL;
	if (u->konst[col] >= 0) return u->t + u->konst[col];
	if (u->pos[col] < 0) return NULL;
	return u->t + u->rows + (uint32_t)row * (uint32_t)u->rowlen + (uint32_t)u->pos[col];
}
static uint64_t utf_uint(const Utf *u, int row, int col) {
	const uint8_t *p = utf_cell(u, row, col); if (!p) return 0;
	switch (tsize(u->typ[col])) { case 1: return p[0]; case 2: return be16(p); case 4: return be32(p); case 8: return be64(p); default: return 0; }
}
static const char *utf_text(const Utf *u, int row, int col) { const uint8_t *p = utf_cell(u, row, col); return p && u->typ[col] == 0xa ? utf_str(u, be32(p)) : ""; }
static uint8_t *cpk_chunk(int fd, uint64_t off, size_t *n) {   /* a table's chunk: tag, flags, size (little-endian), 0, then the table */
	uint8_t h[16];
	if (pread(fd, h, 16, (off_t)off) != 16) return NULL;
	const uint32_t size = (uint32_t)h[8] | (uint32_t)h[9] << 8 | (uint32_t)h[10] << 16 | (uint32_t)h[11] << 24;
	if (size < 32 || size > (256u << 20)) return NULL;
	uint8_t *b = malloc(size); if (!b) return NULL;
	if (pread(fd, b, size, (off_t)(off + 16)) != (ssize_t)size) { free(b); return NULL; }
	if (memcmp(b, "@UTF", 4)) { uint32_t m = 0x655f; for (uint32_t i = 0; i < size; i++) { b[i] ^= (uint8_t)m; m *= 0x4115; } }
	*n = size; return b;
}

typedef struct { uint64_t off, end; int quest; } QFile;
static QFile *qf; static int nqf;                       /* a quest's own files, by place in the archive */
/* the game's music: each named track of BGM_streamfiles.awb, and the other music streams (the story scenes', whole) */
enum { CLS_OTHER, CLS_FIELD, CLS_BURST, CLS_BOSS, CLS_GIGA, CLS_ET };
typedef struct { uint64_t lo, hi; int cls; char name[40]; } Track;
static Track trk[160]; static int ntrk;
static int classify(const char *n) {
	if (!strncmp(n, "Bgm_Battle_Region", 17)) return CLS_FIELD;
	if (!strncmp(n, "Bgm_Battle_Gran_Burst", 21)) return CLS_BURST;
	if (!strncmp(n, "Bgm_Battle_Boss", 15)) return CLS_BOSS;
	if (!strncmp(n, "Bgm_Battle_Giga", 15)) return CLS_GIGA;
	if (!strncmp(n, "Bgm_Battle_ET", 13)) return CLS_ET;
	return CLS_OTHER;
}
static int track_at(uint64_t off) { for (int i = 0; i < ntrk; i++) if (off >= trk[i].lo && off < trk[i].hi) return i; return -1; }
static const uint8_t *utf_blob(const Utf *u, int row, int col, uint32_t *n) {   /* a data cell: its bytes in the table */
	const uint8_t *p = utf_cell(u, row, col);
	if (!p || u->typ[col] != 0xb) return NULL;
	const uint32_t o = be32(p), len = be32(p + 4);
	if ((uint64_t)u->data + o + len > u->size) return NULL;
	*n = len; return u->t + u->data + o;
}
static int sub_table(const Utf *top, const char *col, Utf *out) { uint32_t n; const uint8_t *b = utf_blob(top, 0, utf_col(top, col), &n); return b && utf_open(out, b, n); }
/* BGM.acb (a cue sheet, one @UTF table) names the tracks: cue name -> cue -> synth (a synth may point to another) ->
 * waveform -> its id in the AWB, whose AFS2 header gives each id's bytes */
static void index_tracks(int fd, uint64_t acb_at, uint32_t acb_len, uint64_t awb_at) {
	uint8_t *acb = malloc(acb_len), h[16];
	if (!acb || pread(fd, acb, acb_len, (off_t)acb_at) != (ssize_t)acb_len || pread(fd, h, 16, (off_t)awb_at) != 16 || memcmp(h, "AFS2", 4)) { free(acb); return; }
	const int osz = h[5], idsz = h[6]; const uint32_t count = (uint32_t)h[8] | (uint32_t)h[9] << 8 | (uint32_t)h[10] << 16 | (uint32_t)h[11] << 24, align = (uint32_t)h[12] | (uint32_t)h[13] << 8;
	if (count == 0 || count > 4096 || (osz != 2 && osz != 4) || (idsz != 2 && idsz != 4) || !align) { free(acb); return; }
	const size_t hl = 16 + (size_t)count * (size_t)idsz + (size_t)(count + 1) * (size_t)osz;
	uint8_t *ah = malloc(hl);
	if (!ah || pread(fd, ah, hl, (off_t)awb_at) != (ssize_t)hl) { free(ah); free(acb); return; }
	#define LE(p, n) ((n) == 2 ? (uint32_t)(p)[0] | (uint32_t)(p)[1] << 8 : (uint32_t)(p)[0] | (uint32_t)(p)[1] << 8 | (uint32_t)(p)[2] << 16 | (uint32_t)(p)[3] << 24)
	Utf top, names, cues, synths, waves;
	if (utf_open(&top, acb, acb_len) && sub_table(&top, "CueNameTable", &names) && sub_table(&top, "CueTable", &cues) &&
	    sub_table(&top, "SynthTable", &synths) && sub_table(&top, "WaveformTable", &waves)) {
		const int cname = utf_col(&names, "CueName"), cidx = utf_col(&names, "CueIndex"), rtype = utf_col(&cues, "ReferenceType"),
		          rindex = utf_col(&cues, "ReferenceIndex"), items = utf_col(&synths, "ReferenceItems"), wid = utf_col(&waves, "Id");
		for (int i = 0; i < names.nrows && ntrk < 120; i++) {
			const int ci = (int)utf_uint(&names, i, cidx);
			if (ci >= cues.nrows || utf_uint(&cues, ci, rtype) != 2) continue;
			int s = (int)utf_uint(&cues, ci, rindex), w = -1;
			for (int depth = 0; depth < 8 && s >= 0 && s < synths.nrows; depth++) {
				uint32_t n; const uint8_t *r = utf_blob(&synths, s, items, &n);
				if (!r || n < 4) break;
				const int ty = (int)be16(r), ix = (int)be16(r + 2);
				if (ty == 1) { w = ix; break; }
				if (ty != 2) break;
				s = ix;
			}
			if (w < 0 || w >= waves.nrows) continue;
			const uint32_t id = (uint32_t)utf_uint(&waves, w, wid);
			for (uint32_t k = 0; k < count; k++) if (LE(ah + 16 + k * (uint32_t)idsz, idsz) == id) {
				uint32_t a = LE(ah + 16 + count * (uint32_t)idsz + k * (uint32_t)osz, osz), b = LE(ah + 16 + count * (uint32_t)idsz + (k + 1) * (uint32_t)osz, osz);
				a = (a + align - 1) / align * align;
				Track *t = &trk[ntrk++]; t->lo = awb_at + a; t->hi = awb_at + b;
				snprintf(t->name, sizeof t->name, "%s", utf_text(&names, i, cname)); t->cls = classify(t->name);
				break;
			}
		}
	}
	#undef LE
	free(ah); free(acb);
}
static int qf_cmp(const void *a, const void *b) { const QFile *x = a, *y = b; return x->off < y->off ? -1 : x->off > y->off; }
static int ends_with(const char *s, const char *tail) { const size_t a = strlen(s), b = strlen(tail); return a >= b && !strcasecmp(s + a - b, tail); }
static int quest_of_name(const char *name) {   /* ..._q10010.csv -> 10010 (0: not a quest's file) */
	const char *q = strstr(name, "_q"); if (!q) return 0;
	for (const char *r; (r = strstr(q + 2, "_q")); ) q = r;
	char *e; const long v = strtol(q + 2, &e, 10);
	return e > q + 2 && !strcasecmp(e, ".csv") && v > 0 && v < 10000000 ? (int)v : 0;
}
static void index_archive(const char *path) {
	const int fd = open(path, O_RDONLY | O_BINARY);
	if (fd < 0) return;
	size_t n; uint8_t *b = cpk_chunk(fd, 0, &n); Utf u;
	uint64_t toc = 0;
	if (b && utf_open(&u, b, n) && u.nrows > 0) toc = utf_uint(&u, 0, utf_col(&u, "TocOffset"));
	free(b);
	uint64_t acb_at = 0, awb_at = 0; uint32_t acb_len = 0; int others = 0;
	if (toc && (b = cpk_chunk(fd, toc, &n)) && utf_open(&u, b, n)) {
		const int cn = utf_col(&u, "FileName"), co = utf_col(&u, "FileOffset"), cs = utf_col(&u, "FileSize"), ce = utf_col(&u, "ExtractSize");
		qf = calloc((size_t)u.nrows, sizeof *qf);
		for (int i = 0; qf && i < u.nrows; i++) {
			const char *name = utf_text(&u, i, cn); const uint64_t o = utf_uint(&u, i, co) + toc, s = utf_uint(&u, i, cs);
			int q;
			if (!strcasecmp(name, "BGM.acb") && s == utf_uint(&u, i, ce) && s < (1u << 20)) { acb_at = o; acb_len = (uint32_t)s; }   /* (stored as is) */
			else if (!strcasecmp(name, "BGM_streamfiles.awb")) awb_at = o;
			else if (ends_with(name, "BGM_streamfiles.awb") && ntrk < 120) { Track *t = &trk[ntrk++]; t->lo = o; t->hi = o + s; t->cls = CLS_OTHER; snprintf(t->name, sizeof t->name, "%.39s", name); others++; }
			else if ((q = quest_of_name(name))) { qf[nqf].off = o; qf[nqf].end = o + s; qf[nqf].quest = q; nqf++; }
		}
		if (qf) qsort(qf, (size_t)nqf, sizeof *qf, qf_cmp);
	}
	free(b);
	if (acb_at && awb_at) index_tracks(fd, acb_at, acb_len, awb_at);
	close(fd);
	fprintf(stderr, "    music: the game's music: %d named tracks, %d story scenes' streams; quest files %d\n", ntrk - others, others, nqf);
}

/* ---- what the game is doing, from its reads (the game's threads) */
static volatile uint64_t game_music_ms, movie_ms;   /* the last read of the game's music, of a movie */
static volatile int quest_now;                       /* the quest last loaded (0: none yet) */
static pthread_mutex_t burst_mx = PTHREAD_MUTEX_INITIALIZER;
static int burst_id[32], burst_n[32], burst_k; static uint64_t burst_last;
static void burst_end_locked(void) {   /* the burst of quest reads over: its quest is the one read most */
	int best = -1; for (int i = 0; i < burst_k; i++) if (best < 0 || burst_n[i] > burst_n[best]) best = i;
	if (best >= 0 && burst_id[best] != quest_now) { quest_now = burst_id[best]; fprintf(stderr, "    music: quest %d\n", quest_now); }
	burst_k = 0;
}
static void burst_note(int q, uint64_t t) {
	pthread_mutex_lock(&burst_mx);
	if (burst_k && t - burst_last > 3000) burst_end_locked();
	int i = 0; while (i < burst_k && burst_id[i] != q) i++;
	if (i == burst_k && burst_k < 32) { burst_id[burst_k] = q; burst_n[burst_k++] = 0; }
	if (i < burst_k) burst_n[i]++;
	burst_last = t;
	pthread_mutex_unlock(&burst_mx);
}
static void burst_poll(uint64_t t) { pthread_mutex_lock(&burst_mx); if (burst_k && t - burst_last > 3000) burst_end_locked(); pthread_mutex_unlock(&burst_mx); }
enum { TAG_MAIN = 1, TAG_MOVIE = 2 };
static int watch_open(const char *hp) {
	if (ends_with(hp, "/NOVA_FileList_Vita.cpk")) { static int done; if (!done) { done = 1; index_archive(hp); } return TAG_MAIN; }
	if (ends_with(hp, "/NOVA_FileList_Vita_movie.cpk")) return TAG_MOVIE;
	return 0;
}
/* where in the game's memory each recent read of its music went: [a, a+n) holds track t */
typedef struct { uint32_t a, n; int t; } Region;
static Region reg[128]; static int nreg;
static pthread_mutex_t reg_mx = PTHREAD_MUTEX_INITIALIZER;
static void regions_note(uint32_t a, uint32_t n, int t) {   /* (t < 0: that memory holds something else now) */
	pthread_mutex_lock(&reg_mx);
	for (int i = 0; i < nreg; ) if (reg[i].a < a + n && a < reg[i].a + reg[i].n) reg[i] = reg[--nreg]; else i++;
	if (t >= 0) { if (nreg == 128) memmove(reg, reg + 1, sizeof reg[0] * --nreg); reg[nreg].a = a; reg[nreg].n = n; reg[nreg].t = t; nreg++; }
	pthread_mutex_unlock(&reg_mx);
}
static int region_track(uint32_t a) {
	int t = -1; pthread_mutex_lock(&reg_mx);
	for (int i = nreg - 1; i >= 0; i--) if (a >= reg[i].a && a - reg[i].a < reg[i].n) { t = reg[i].t; break; }
	pthread_mutex_unlock(&reg_mx); return t;
}
/* the bytes of the music's recent reads, kept here: the game copies its music elsewhere before its voices play it
 * (tested 12-12: no voice played from a read's own memory), so a voice's buffer is found by its bytes instead */
#define CHUNK 32768
#define NCHUNK 128   /* (4 MB: a few minutes of the game's music) */
typedef struct { int t, n; uint8_t b[CHUNK]; } Chunk;
static Chunk *chunk; static int chunk_next;
static pthread_mutex_t chunk_mx = PTHREAD_MUTEX_INITIALIZER;
static void chunks_note(uint32_t buf, int64_t n, int t) {
	pthread_mutex_lock(&chunk_mx);
	if (!chunk) chunk = calloc(NCHUNK, sizeof *chunk);
	for (int64_t at = 0; chunk && at < n && at < 8 * CHUNK; at += CHUNK) {
		Chunk *c = &chunk[chunk_next]; chunk_next = (chunk_next + 1) % NCHUNK;
		c->n = (int)(n - at < CHUNK ? n - at : CHUNK); c->t = t; memcpy(c->b, G(buf + (uint32_t)at), (size_t)c->n);
	}
	pthread_mutex_unlock(&chunk_mx);
}
static int chunks_find(const uint8_t *k, int kn) {   /* the track whose read held these bytes (the newest read first) */
	int t = -1; pthread_mutex_lock(&chunk_mx);
	for (int j = 1; chunk && j <= NCHUNK && t < 0; j++) {
		const Chunk *c = &chunk[(chunk_next - j + NCHUNK) % NCHUNK];
		if (c->n < kn) continue;
		const uint8_t *p = c->b, *e = c->b + c->n - kn;
		while (p <= e && (p = memchr(p, k[0], (size_t)(e - p + 1)))) { if (!memcmp(p, k, (size_t)kn)) { t = c->t; break; } p++; }
	}
	pthread_mutex_unlock(&chunk_mx); return t;
}
static void watch_read(int tag, uint64_t off, int64_t n, uint32_t buf) {
	const uint64_t t = now_ms(), end = off + (uint64_t)n;
	if (tag == TAG_MOVIE) { movie_ms = t; return; }
	const int tr = track_at(off);
	if (buf && n < (16 << 20)) regions_note(buf, (uint32_t)n, tr);
	if (buf && tr >= 0) chunks_note(buf, n, tr);
	if (tr >= 0) {
		if (trace() || t - game_music_ms > 1500) fprintf(stderr, "    music: the game's music read (%s at %#llx, %lld bytes, %llu ms since the last)\n", trk[tr].name, (unsigned long long)off, (long long)n, (unsigned long long)(t - game_music_ms));
		game_music_ms = t; return;
	}
	if (!nqf || n > (1 << 20)) return;
	int lo = 0, hi = nqf;   /* the first quest file ending after the read's start */
	while (lo < hi) { const int m = (lo + hi) / 2; if (qf[m].end <= off) lo = m + 1; else hi = m; }
	int seen[8], ns = 0;
	for (int i = lo; i < nqf && qf[i].off < end; i++) {
		int k = 0; while (k < ns && seen[k] != qf[i].quest) k++;
		if (k == ns && ns < 8) { seen[ns++] = qf[i].quest; burst_note(qf[i].quest, t); }
	}
	if (ns && trace()) fprintf(stderr, "    music: quest files read at %#llx, %lld bytes: quest %d%s\n", (unsigned long long)off, (long long)n, seen[0], ns > 1 ? " and others" : "");
}

/* ---- the game's music as it sounds (ngs.c's audio thread, each voice each granule) */
static volatile int yours_on;            /* your songs are in charge now: the battle tracks chosen are silenced */
static volatile int keep_mask = 1 << CLS_ET;   /* the battle classes the game keeps (settings "music_game_battles") */
static volatile uint64_t kept_ms;         /* the last time a track of the game's own sounded (not one silenced) */
static volatile int heard_any;            /* a voice has played a track read here: the reads alone needn't be trusted */
static int voice_track[512];
typedef struct { uint32_t data; uint8_t key[32]; int t; } VoiceSeen;
static VoiceSeen voice_seen[512];   /* (the audio thread's own: each voice's buffer as last looked up) */
static int diag_left = 12;
static float at9_gain(int voice, uint32_t data) {
	if (voice < 0 || voice >= 512 || !data) return 1.0f;
	VoiceSeen *vs = &voice_seen[voice];
	const uint8_t *k = G(data);
	if (vs->data != data || memcmp(vs->key, k, sizeof vs->key)) {   /* a new buffer, or new bytes in the old one */
		vs->data = data; memcpy(vs->key, k, sizeof vs->key);
		int t = region_track(data);
		if (t < 0) t = chunks_find(k, (int)sizeof vs->key);
		vs->t = t;
		static uint8_t diag_done[512];
		if (t < 0 && diag_left > 0 && !diag_done[voice] && !heard_any && now_ms() - game_music_ms < 30000) {   /* (if the music is never matched: what its voices hold) */
			diag_left--; diag_done[voice] = 1;
			fprintf(stderr, "    music: voice %d plays %#x (%02x %02x %02x %02x %02x %02x %02x %02x): not a read of the music\n", voice, data, k[0], k[1], k[2], k[3], k[4], k[5], k[6], k[7]);
		}
	}
	const int t = vs->t;
	if (t < 0) return 1.0f;
	const int cls = trk[t].cls, silenced = cls != CLS_OTHER && !(keep_mask >> cls & 1) && yours_on;
	heard_any = 1;
	if (!silenced) kept_ms = now_ms();
	if (voice >= 0 && voice < 512 && voice_track[voice] != t + 1) {
		voice_track[voice] = t + 1;
		fprintf(stderr, "    music: the game plays %s (voice %d)%s\n", trk[t].name, voice, silenced ? ": silenced, your songs play on" : "");
	}
	return silenced ? 0.0f : 1.0f;
}

/* ---- the songs */
static char folder[1024];
static int is_song(const char *p) {
	static const char *const ext[] = {".mp3", ".flac", ".m4a", ".aac", ".wav", ".wma", ".mp4"};
	for (size_t i = 0; i < sizeof ext / sizeof *ext; i++) if (ends_with(p, ext[i])) return 1;
	return 0;
}
typedef struct { char **p; int n, cap; } List;
static void list_free(List *l) { for (int i = 0; i < l->n; i++) free(l->p[i]); free(l->p); memset(l, 0, sizeof *l); }
static void list_add(List *l, const char *s) {
	if (l->n == l->cap) { const int c = l->cap ? l->cap * 2 : 64; char **np = realloc(l->p, (size_t)c * sizeof *np); if (!np) return; l->p = np; l->cap = c; }
	if ((l->p[l->n] = strdup(s))) l->n++;
}
static void scan_each(const char *path, int is_dir, void *user) {
	List *l = user;
	if (is_dir) { if (l->n < 20000) mdec_list(path, scan_each, l); }
	else if (is_song(path)) list_add(l, path);
}
static void scan_loose(const char *path, int is_dir, void *user) {   /* the Music folder's songs, its Quests folder left out */
	const char *base = strrchr(path, '\\'); base = base ? base + 1 : path;
	if (is_dir && !strcasecmp(base, "Quests")) return;
	scan_each(path, is_dir, user);
}
typedef struct { int quest; char path[1024]; } FindQ;
static void find_each(const char *path, int is_dir, void *user) {
	FindQ *f = user; if (!is_dir || f->path[0]) return;
	const char *base = strrchr(path, '\\'); base = base ? base + 1 : path;
	char *e; const long v = strtol(base, &e, 10);
	if (e > base && v == f->quest && !isdigit((unsigned char)*e)) snprintf(f->path, sizeof f->path, "%s", path);
}
static void quest_folder(int quest, char *out, size_t n) {   /* Music/Quests/<quest> ...: made when missing */
	char qd[1100]; snprintf(qd, sizeof qd, "%s\\Quests", folder); mdec_make_dir(qd);
	FindQ f = {quest, ""}; mdec_list(qd, find_each, &f);
	if (!f.path[0]) { snprintf(f.path, sizeof f.path, "%s\\%06d", qd, quest); mdec_make_dir(f.path); }   /* (six digits: sorts with the rest) */
	snprintf(out, n, "%s", f.path);
}
static void shuffle(List *l) { for (int i = l->n - 1; i > 0; i--) { const int j = (int)(SDL_rand(i + 1)); char *t = l->p[i]; l->p[i] = l->p[j]; l->p[j] = t; } }
static void songs_for(int quest, int per_quest, List *l) {
	list_free(l);
	if (per_quest && quest > 0) { char qd[1024]; quest_folder(quest, qd, sizeof qd); mdec_list(qd, scan_each, l); }
	if (!l->n && per_quest) mdec_list(folder, scan_loose, l);   /* none for this quest: the songs outside Quests */
	if (!l->n) mdec_list(folder, scan_each, l);    /* (and with none there either: every song, the quests' too) */
	shuffle(l);
}
static void folder_init(void) {
	char want[1024]; settings_str("music_folder", "", want, sizeof want);
	if (!want[0]) {   /* beside the game: the build's folder when this runs in NovaData/Player, else here */
		List probe = {0}; const int portable = mdec_list("..\\..\\NovaData", scan_each, &probe); list_free(&probe);
		snprintf(want, sizeof want, "%s", portable ? "..\\..\\Music" : "Music");
	}
	if (!mdec_full_path(want, folder, sizeof folder)) snprintf(folder, sizeof folder, "%s", want);
	mdec_make_dir(folder);
	char qd[1100]; snprintf(qd, sizeof qd, "%s\\Quests", folder); mdec_make_dir(qd);
	fprintf(stderr, "    music: songs from %s\n", folder);
}

/* ---- the player (its own thread) */
/* after the game's music was last read: still its music (RECOMP_PSN_MUSIC_HOLD_MS). The game reads its music about
 * 20 s ahead, 32 KB at a time, then reads nothing until that runs low: 13 to 19.7 s between those refills while one plays
 * (tested 12-12, a quest's battles and its camp). 4 s let the songs back in between them. */
#define PSN_HOLD_MS 22000
static volatile int user_off;   /* Your Music On / Off: off until pressed again (this run only) */
static pthread_mutex_t st_mx = PTHREAD_MUTEX_INITIALIZER;
static char now_playing[256]; static int song_count = -1; static volatile int playing_audible;
static void toggle(void) {
	user_off = !user_off;
	overlay_toast(user_off ? "Your music: off" : "Your music: on", 1.5);
	fprintf(stderr, "    music: %s (Your Music On / Off)\n", user_off ? "off" : "on");
}
static const char *status(char *buf, int n) {
	pthread_mutex_lock(&st_mx);
	if (song_count == 0) snprintf(buf, (size_t)n, "No songs yet: put MP3, FLAC, M4A or WAV files in the Music folder.");
	else if (user_off) snprintf(buf, (size_t)n, "Off (Your Music On / Off)");
	else if (playing_audible && now_playing[0]) snprintf(buf, (size_t)n, "Playing %s", now_playing);
	else if (now_playing[0]) snprintf(buf, (size_t)n, "Waiting (the game's music, or not in a quest): %s next", now_playing);
	else snprintf(buf, (size_t)n, "Waiting for a quest");
	pthread_mutex_unlock(&st_mx);
	return buf;
}
static void open_folder(void) { if (folder[0]) mdec_open_folder(folder); }
static const char *base_name(const char *p, char *out, size_t n) {
	const char *b = strrchr(p, '\\'); b = b ? b + 1 : p;
	snprintf(out, n, "%s", b); char *dot = strrchr(out, '.'); if (dot) *dot = 0;
	return out;
}
static void *player(void *arg) {
	(void)arg;
	while (!SDL_WasInit(SDL_INIT_AUDIO)) SDL_Delay(200);
	mdec_thread_init();
	folder_init();
	const char *h = getenv("RECOMP_PSN_MUSIC_HOLD_MS"); const uint64_t hold = h && *h ? (uint64_t)atoll(h) : PSN_HOLD_MS;
	SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, 48000};
	SDL_AudioStream *st = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
	if (!st) { fprintf(stderr, "    music: no audio stream (%s)\n", SDL_GetError()); return NULL; }
	SDL_ResumeAudioStreamDevice(st);
	List songs = {0}; int pos = 0, list_key = -1, list_mode = -1;
	MusicDec *dec = NULL; int rate = 48000, ch = 2;
	float gain = 0, applied = -1, vol = 0.2f; int enabled = 1, per_quest = 0, switching = 0, announced = 0;
	uint64_t last = now_ms(), settings_at = 0, retry_at = 0, scan_at = 0;
	int fails = 0, got = 0;   /* songs in a row that played nothing; this song has played something */
	for (;;) {
		SDL_Delay(15);
		const uint64_t t = now_ms(); const float dt = (float)(t - last) / 1000.0f; last = t;
		burst_poll(t);
		if (t - settings_at > 250) {
			settings_at = t; char m[16];
			enabled = settings_int("music_on", 1) != 0;
			per_quest = !strcmp(settings_str("music_mode", "random", m, sizeof m), "quest");
			vol = (float)(settings_float("music_volume", 0.2) * settings_float("volume", 1.0));   /* (20% first: songs are mastered loud) */
			const char *kb = settings_str("music_game_battles", "bosses", m, sizeof m);   /* (an older "emergency" counts as bosses) */
			keep_mask = !strcmp(kb, "all") ? 0x3e : 1 << CLS_ET | 1 << CLS_BOSS | 1 << CLS_GIGA;
		}
		const int q = quest_now, key = per_quest ? q : 0;
		int have; pthread_mutex_lock(&st_mx); have = song_count != 0; pthread_mutex_unlock(&st_mx);
		yours_on = enabled && !user_off && q > 0 && have;
		/* the game's own music: as the voices play it (kept_ms) once any has; the reads alone (PSN_HOLD_MS) before that */
		const int game_music = (heard_any ? t - kept_ms < 400 : t - game_music_ms < hold) || t - movie_ms < 2000;
		const int want = enabled && !user_off && q > 0 && !game_music;
		{ static int was = -1; if (game_music != was) { was = game_music; fprintf(stderr, "    music: the game's music %s (quest %d)\n", game_music ? "playing: yours fades out" : "stopped: yours may play", q); } }
		if (q > 0 && (key != list_key || per_quest != list_mode)) {   /* another quest's songs: the current one fades out first */
			if (dec && gain > 0.001f) switching = 1;
			else {
				if (dec) { mdec_close(dec); dec = NULL; }
				songs_for(q, per_quest, &songs); pos = 0; list_key = key; list_mode = per_quest; switching = 0;
				pthread_mutex_lock(&st_mx); song_count = songs.n; now_playing[0] = 0; pthread_mutex_unlock(&st_mx);
				SDL_ClearAudioStream(st);
				if (trace()) fprintf(stderr, "    music: %d songs for %s\n", songs.n, per_quest ? "this quest" : "every quest");
			}
		}
		if (want && !songs.n && list_key >= 0 && t - scan_at > 5000) {   /* none yet: songs put in the folder while the game runs */
			scan_at = t; songs_for(q, per_quest, &songs); pos = 0;
			pthread_mutex_lock(&st_mx); song_count = songs.n; pthread_mutex_unlock(&st_mx);
		}
		const float target = want && !switching ? 1.0f : 0.0f;
		if (gain < target) { gain += dt / 2.0f; if (gain > target) gain = target; }   /* in over 2 s, out over 1.5 s */
		else if (gain > target) { gain -= dt / 1.5f; if (gain < target) gain = target; }
		if ((target > 0 || gain > 0) && t >= retry_at) {   /* keep a quarter second queued */
			int guard = 0;
			while (SDL_GetAudioStreamQueued(st) < rate * ch * 4 / 4 && guard++ < 64) {
				if (!dec) {
					if (!songs.n) break;
					if (fails > songs.n) { fails = 0; retry_at = t + 10000; fprintf(stderr, "    music: none of the songs would play; trying again in 10 s\n"); break; }
					if (pos >= songs.n) { songs_for(q, per_quest, &songs); pos = 0; pthread_mutex_lock(&st_mx); song_count = songs.n; pthread_mutex_unlock(&st_mx); if (!songs.n) break; }
					const char *p = songs.p[pos++];
					if (!(dec = mdec_open(p, &rate, &ch))) { fails++; fprintf(stderr, "    music: can't play %s\n", p); continue; }
					got = 0;
					SDL_AudioSpec src = {SDL_AUDIO_F32, ch, rate}; SDL_SetAudioStreamFormat(st, &src, NULL);
					pthread_mutex_lock(&st_mx); base_name(p, now_playing, sizeof now_playing); pthread_mutex_unlock(&st_mx);
					announced = 0;
					fprintf(stderr, "    music: playing %s (%d Hz, %d channels)\n", p, rate, ch);
				}
				const float *data; int frames; const int r = mdec_read(dec, &data, &frames);
				if (r <= 0) { mdec_close(dec); dec = NULL; if (!got) fails++; if (r < 0) fprintf(stderr, "    music: a song stopped on an error\n"); continue; }
				SDL_PutAudioStreamData(st, data, frames * ch * 4);
				if (!got) { got = 1; fails = 0; }
			}
		} else if (SDL_GetAudioStreamQueued(st) > 0) SDL_ClearAudioStream(st);   /* (silent: nothing waits in the queue) */
		if (gain == 0 && switching) { switching = 0; list_key = -1; }   /* faded out: the next turn takes the new songs */
		playing_audible = gain > 0.5f;
		if (!announced && target > 0 && gain > 0 && dec) {
			announced = 1; char b[300]; pthread_mutex_lock(&st_mx); snprintf(b, sizeof b, "Now playing: %s", now_playing); pthread_mutex_unlock(&st_mx);
			overlay_toast(b, 3.0);
		}
		const float g = gain * gain * vol;   /* (squared: a fade the ear hears as even) */
		if (g != applied) { SDL_SetAudioStreamGain(st, g); applied = g; }
		if (trace()) { static uint64_t sec; if (t / 2000 != sec) { sec = t / 2000; fprintf(stderr, "    music: quest %d, game's music %s, want %d, gain %.2f\n", q, game_music ? "on" : "off", want, gain); } }
	}
	return NULL;
}

__attribute__((constructor)) static void psn_music_init(void) {
	if (getenv("RECOMP_HEADLESS")) return;
	io_watch_open = watch_open; io_watch_read = watch_read; ngs_at9_gain = at9_gain;
	window_music_toggle = toggle; window_music_status = status; window_music_open_folder = open_folder;
	pthread_t th; if (!pthread_create(&th, NULL, player, NULL)) pthread_detach(th);
}
