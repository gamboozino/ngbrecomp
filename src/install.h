#ifndef NGB_INSTALL_H
#define NGB_INSTALL_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve the game directory into out (see install.c): the argument (a game
 * folder, disc image or archive -- installed on first use), NGB_GAME_DIR,
 * <save_dir>/game, or <exe_dir>game, else the setup window (ngb-setup) or a
 * file dialog. 0 on success. */
void ngb_remember_game(const char *save_dir, const char *dir);   /* the folder found next start */
int ngb_find_game(const char *arg, const char *save_dir, const char *exe_dir,
                  char *out, size_t n);

/* Install src (a disc image, an archive, a game folder or its default.xbe)
 * into installed, or use a folder in place; the game folder goes to out.
 * 0 on success, else -1 with the reason in ngb_install_error(). */
int ngb_install(const char *src, const char *installed, char *out, size_t n);
const char *ngb_install_error(void);

/* Called as files are extracted: bytes done of total (total 0 while an
 * archive is being unpacked, which has no measure). From the installing
 * thread. */
typedef void (*ngb_progress_fn)(uint64_t done, uint64_t total, void *ud);
void ngb_install_set_progress(ngb_progress_fn fn, void *ud);
/* Stop an install in progress (from another thread): it fails, "Cancelled". */
void ngb_install_cancel(void);

/* The setup without a window (src/prepare.c): the game in src, a disc image, an archive or a folder of extracted
 * files, installed into installed -- a folder is copied there, not used in place. 0 on success, 1 when a whole
 * install was there already (src may be NULL then), else -1 with the reason in ngb_install_error(). */
int ngb_install_whole(const char *src, const char *installed);

/* 0 when dir/default.xbe is the one this build was recompiled from. */
int ngb_check_xbe(const char *dir);

/* Fast check of all retail game files (existence, size, first+last 4 KB hash).
 * 0 when all match, else the count of missing/damaged files (summary in msg). */
int ngb_check_files(const char *dir, char *msg, size_t n);

/* A folder this program made, with all in it; a link in it goes, never what it points to. */
void ngb_remove_tree(const char *path);
int ngb_is_link(const char *path);   /* a link (Windows: a junction too), wherever it leads */

/* One setup at a time in a save folder, or the second would delete what the first is writing: -1 when another is
 * running, else what ngb_setup_unlock takes (the end of the program does too). */
intptr_t ngb_setup_lock(const char *save_dir);
void ngb_setup_unlock(intptr_t lock);

/* The first start with a launcher's folder: older saves and settings brought into it (src/launcher_data.c). */
enum {
    NGB_BRING_PORTABLE = 1,       /* the old place is the program's own folder */
    NGB_BRING_SAVE_NAMED = 2,     /* the save folder, the settings' folder: named in env.txt, so there unless its drive is not */
    NGB_BRING_CONFIG_NAMED = 4,
};
int ngb_launcher_data_bring(const char *old_save, const char *old_config, const char *old_env, int flags,
                            const char *data);
const char *ngb_launcher_data_said(void);

/* --prepare [--game=<path>] (src/prepare.c): the program's exit code. save_dir NULL: ngb_launcher_data_bring failed. */
int ngb_prepare_main(int argc, char **argv, const char *save_dir);

/* Portable mode (src/main.c): where the program is -- beside the AppImage on Linux -- and the file there
 * that turns it on. 1 on success. */
int ngb_portable_base(char *dir, size_t n);
int ngb_portable_enable(void);

#ifdef __cplusplus
}
#endif
#endif
