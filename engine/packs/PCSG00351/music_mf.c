/* Modified for PSO2-Nova on 2026-12-12 (a fork of Phantasy Star Nova Recomp 0.1.0 Beta 4): see CHANGES.md. */
/*
 * Your Music's decoder and folder access (2026-12-12; music.c is the player). On Windows: Media Foundation, part of Windows
 * itself, decodes MP3, FLAC, M4A / AAC and WAV into 32-bit float samples at the file's own rate (SDL's stream converts them
 * for the speakers); folders are listed with the wide-character calls, so any file name works. Kept apart from the
 * runtime's headers: windows.h and the recompiled code's don't mix. Elsewhere: no decoder (music.c then plays nothing).
 */
#include <stdlib.h>
#include <string.h>
#include "music_dec.h"

#ifdef _WIN32
#undef _WIN32_WINNT   /* (win32_compat.h, force-included, brought mingw's default: Windows 7) */
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <shellapi.h>

struct MusicDec { IMFSourceReader *r; IMFSample *s; IMFMediaBuffer *b; int ch; };

void mdec_thread_init(void) {
	CoInitializeEx(NULL, COINIT_MULTITHREADED);
	MFStartup(MF_VERSION, MFSTARTUP_LITE);
}
static int wide(const char *s, wchar_t *w, int n) { return MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n) > 0; }
static void let_go(MusicDec *d) {
	if (d->b) { IMFMediaBuffer_Unlock(d->b); IMFMediaBuffer_Release(d->b); d->b = NULL; }
	if (d->s) { IMFSample_Release(d->s); d->s = NULL; }
}
MusicDec *mdec_open(const char *path, int *rate, int *channels) {
	wchar_t w[2048]; if (!wide(path, w, 2048)) return NULL;
	IMFSourceReader *r = NULL;
	if (FAILED(MFCreateSourceReaderFromURL(w, NULL, &r))) return NULL;
	const DWORD audio = (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM;
	IMFSourceReader_SetStreamSelection(r, (DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);   /* (an album cover in the file: not decoded) */
	IMFSourceReader_SetStreamSelection(r, audio, TRUE);
	IMFMediaType *t = NULL; HRESULT hr = MFCreateMediaType(&t);
	if (SUCCEEDED(hr)) {
		IMFMediaType_SetGUID(t, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
		IMFMediaType_SetGUID(t, &MF_MT_SUBTYPE, &MFAudioFormat_Float);
		hr = IMFSourceReader_SetCurrentMediaType(r, audio, NULL, t);
		IMFMediaType_Release(t);
	}
	IMFMediaType *cur = NULL; UINT32 sr = 0, nc = 0;
	if (SUCCEEDED(hr)) hr = IMFSourceReader_GetCurrentMediaType(r, audio, &cur);
	if (SUCCEEDED(hr)) { IMFMediaType_GetUINT32(cur, &MF_MT_AUDIO_SAMPLES_PER_SECOND, &sr); IMFMediaType_GetUINT32(cur, &MF_MT_AUDIO_NUM_CHANNELS, &nc); IMFMediaType_Release(cur); }
	if (FAILED(hr) || !sr || !nc || nc > 8) { IMFSourceReader_Release(r); return NULL; }
	MusicDec *d = calloc(1, sizeof *d);
	if (!d) { IMFSourceReader_Release(r); return NULL; }
	d->r = r; d->ch = (int)nc; *rate = (int)sr; *channels = (int)nc;
	return d;
}
int mdec_read(MusicDec *d, const float **data, int *frames) {
	let_go(d);
	for (int tries = 0; tries < 64; tries++) {
		DWORD flags = 0; IMFSample *s = NULL;
		if (FAILED(IMFSourceReader_ReadSample(d->r, (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &flags, NULL, &s))) return -1;
		if (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR)) { if (s) IMFSample_Release(s); return flags & MF_SOURCE_READERF_ERROR ? -1 : 0; }
		if (!s) continue;   /* (a gap in the stream: read on) */
		IMFMediaBuffer *b = NULL; BYTE *p = NULL; DWORD len = 0;
		if (FAILED(IMFSample_ConvertToContiguousBuffer(s, &b))) { IMFSample_Release(s); return -1; }
		if (FAILED(IMFMediaBuffer_Lock(b, &p, NULL, &len))) { IMFMediaBuffer_Release(b); IMFSample_Release(s); return -1; }
		d->s = s; d->b = b;
		*data = (const float *)p; *frames = (int)(len / (4u * (unsigned)d->ch));
		if (*frames > 0) return 1;
		let_go(d);
	}
	return -1;
}
void mdec_close(MusicDec *d) { if (!d) return; let_go(d); IMFSourceReader_Release(d->r); free(d); }

int mdec_list(const char *dir, void (*each)(const char *path, int is_dir, void *user), void *user) {
	char pat[2048]; snprintf(pat, sizeof pat, "%s\\*", dir);
	wchar_t w[2048]; if (!wide(pat, w, 2048)) return 0;
	WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW(w, &f);
	if (h == INVALID_HANDLE_VALUE) return 0;
	do {
		if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..") || (f.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)) continue;
		char name[1024]; if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, name, sizeof name, NULL, NULL)) continue;
		char full[2048]; snprintf(full, sizeof full, "%s\\%s", dir, name);
		each(full, (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, user);
	} while (FindNextFileW(h, &f));
	FindClose(h);
	return 1;
}
int mdec_make_dir(const char *dir) { wchar_t w[2048]; return wide(dir, w, 2048) && (CreateDirectoryW(w, NULL) || GetLastError() == ERROR_ALREADY_EXISTS); }
int mdec_full_path(const char *path, char *out, int n) {
	wchar_t w[2048], f[2048]; if (!wide(path, w, 2048) || !GetFullPathNameW(w, 2048, f, NULL)) return 0;
	return WideCharToMultiByte(CP_UTF8, 0, f, -1, out, n, NULL, NULL) > 0;
}
void mdec_open_folder(const char *dir) { wchar_t w[2048]; if (wide(dir, w, 2048)) ShellExecuteW(NULL, L"open", w, NULL, NULL, SW_SHOWNORMAL); }

#else   /* (no decoder here: the player stays silent) */
void mdec_thread_init(void) {}
MusicDec *mdec_open(const char *path, int *rate, int *channels) { (void)path; (void)rate; (void)channels; return NULL; }
int mdec_read(MusicDec *d, const float **data, int *frames) { (void)d; (void)data; (void)frames; return -1; }
void mdec_close(MusicDec *d) { (void)d; }
int mdec_list(const char *dir, void (*each)(const char *, int, void *), void *user) { (void)dir; (void)each; (void)user; return 0; }
int mdec_make_dir(const char *dir) { (void)dir; return 0; }
int mdec_full_path(const char *path, char *out, int n) { (void)path; (void)out; (void)n; return 0; }
void mdec_open_folder(const char *dir) { (void)dir; }
#endif
