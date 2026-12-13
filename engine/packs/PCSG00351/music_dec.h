/* Modified for PSO2-Nova on 2026-12-12 (a fork of Phantasy Star Nova Recomp 0.1.0 Beta 4): see CHANGES.md. */
/* Your Music's decoder and folders (music_mf.c), for the player (music.c). Paths are UTF-8. */
#ifndef PSN_MUSIC_DEC_H
#define PSN_MUSIC_DEC_H
#include <stdio.h>
typedef struct MusicDec MusicDec;
void mdec_thread_init(void);   /* once, on the thread that decodes */
MusicDec *mdec_open(const char *path, int *rate, int *channels);   /* NULL: not a file it can play */
int mdec_read(MusicDec *d, const float **data, int *frames);   /* interleaved float frames, valid until the next call: 1, 0 the end, -1 an error */
void mdec_close(MusicDec *d);
int mdec_list(const char *dir, void (*each)(const char *path, int is_dir, void *user), void *user);   /* 0: no such folder */
int mdec_make_dir(const char *dir);
int mdec_full_path(const char *path, char *out, int n);
void mdec_open_folder(const char *dir);   /* in Explorer */
#endif
