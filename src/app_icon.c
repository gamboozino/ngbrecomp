/*
 * app_icon.c -- the program's icon: the README banner's first N with its glow (tools/make_icon.py), the .ico the
 * Windows program carries (packaging/windows/ngb.ico), built in here too (CMakeLists.txt: ngb_icon_data.c) and
 * read from its PNG entries, 256 down to 16 px, each drawn for its size.
 *
 * Used for the window's icon (Windows' taskbar, X11's) and, on Linux, written as the desktop's icon
 * (hicolor/<size>/apps/ninja-gaiden-black.png under XDG_DATA_HOME, again when ninja-gaiden-black.version beside
 * the largest names another ICON_VERSION): a menu entry naming that icon (the AppImage's own entry does) shows
 * it, and Wayland's compositors match the window to that entry by its app id (ngb_app_id_setup). No entry is
 * written: the player's, or an AppImage tool's, is theirs. The settings screen's window gets this icon too
 * (src/launcher.c).
 */
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "port.h"

#define APP_ID "ninja-gaiden-black"
#define ICON_VERSION 4         /* raised whenever the icon changes: the desktop's files written again */

int stbi_write_png(const char *filename, int w, int h, int comp, const void *data, int stride_in_bytes);
unsigned char *stbi_load_from_memory(const unsigned char *buf, int len, int *x, int *y, int *comp, int req);
void stbi_image_free(void *p);

extern const uint8_t ngb_icon_ico[];          /* (the build's ngb_icon_data.c) */
extern const uint32_t ngb_icon_ico_size;

/* The icon at size x size (one of the .ico's: 256, 128, 64, 48, 32, 16) into out (RGBA); 0 when not there */
int ngb_app_icon_make(int size, uint8_t *out)
{
    const uint8_t *d = ngb_icon_ico;
    if (ngb_icon_ico_size < 6)
        return 0;
    int n = d[4] | d[5] << 8;
    for (int i = 0; i < n && 6 + 16 * (uint32_t)(i + 1) <= ngb_icon_ico_size; i++) {
        const uint8_t *e = d + 6 + 16 * i;
        int w = e[0] ? e[0] : 256;
        uint32_t len = e[8] | e[9] << 8 | e[10] << 16 | (uint32_t)e[11] << 24;
        uint32_t at = e[12] | e[13] << 8 | e[14] << 16 | (uint32_t)e[15] << 24;
        if (w != size || at > ngb_icon_ico_size || len > ngb_icon_ico_size - at)
            continue;
        int x, y, c;
        uint8_t *px = stbi_load_from_memory(d + at, (int)len, &x, &y, &c, 4);
        int ok = px && x == size && y == size;
        if (ok)
            memcpy(out, px, (size_t)size * size * 4);
        if (px)
            stbi_image_free(px);
        return ok;
    }
    return 0;
}

static uint8_t *s_icon;            /* 256 x 256, made once (NULL: not yet, or not to be had) */
static int s_tried;

static const uint8_t *icon256(void)
{
    if (!s_tried) {
        s_tried = 1;
        s_icon = malloc(256 * 256 * 4);
        if (s_icon && !ngb_app_icon_make(256, s_icon)) {
            free(s_icon);
            s_icon = NULL;
        }
    }
    return s_icon;
}

/* The window's icon (a window of ours just made): Windows' taskbar and title bar, X11's. */
void ngb_app_icon_window(void *sdl_window)
{
#ifndef __ANDROID__
    const uint8_t *px = sdl_window ? icon256() : NULL;
    if (!px)
        return;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom((void *)px, 256, 256, 32, 256 * 4, SDL_PIXELFORMAT_RGBA32);
    if (s) {
        SDL_SetWindowIcon((SDL_Window *)sdl_window, s);
        SDL_FreeSurface(s);
    }
#else
    (void)sdl_window;
#endif
}

#if defined(__linux__) && !defined(__ANDROID__)
static void mkdirs(char *path)     /* every folder of the path (not its last part, a file) */
{
    for (char *p = path + 1; *p; p++)
        if (*p == '/') {
            *p = 0;
            mkdir(path, 0755);
            *p = '/';
        }
}

#endif

/* Once the game's folder is known (src/main.c). On Linux the desktop's icon files, written when they are not there
 * or are of another ICON_VERSION (NGB_ICON_REFRESH=1: again). */
void ngb_app_icon_setup(const char *game_dir)
{
    (void)game_dir;   /* (the icon is built in: the folder no longer matters) */
    const char *dump = getenv("NGB_ICON_DUMP");       /* testing: <prefix>_<size>.png */
    if (dump && *dump) {
        static const int sizes[] = { 256, 128, 64, 48, 32, 16 };
        for (int i = 0; i < 6; i++) {
            char path[4200];
            uint8_t *px = malloc((size_t)sizes[i] * sizes[i] * 4);
            snprintf(path, sizeof path, "%s_%d.png", dump, sizes[i]);
            if (px && ngb_app_icon_make(sizes[i], px))
                stbi_write_png(path, sizes[i], sizes[i], 4, px, sizes[i] * 4);
            free(px);
        }
    }
#if defined(__linux__) && !defined(__ANDROID__)
    if (getenv("NGB_NO_ICON") || getenv("NGB_TEST_HIDDEN"))
        return;
    const char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    char base[4200], path[4400];
    if (xdg && *xdg)
        snprintf(base, sizeof base, "%s", xdg);
    else if (home && *home)
        snprintf(base, sizeof base, "%s/.local/share", home);
    else
        return;
    char stamp[4400], want[32], have[32] = "";
    snprintf(stamp, sizeof stamp, "%s/icons/hicolor/256x256/apps/" APP_ID ".version", base);
    snprintf(want, sizeof want, "%d\n", ICON_VERSION);
    FILE *f = fopen(stamp, "r");
    if (f) {
        if (!fgets(have, sizeof have, f))
            have[0] = 0;
        fclose(f);
    }
    snprintf(path, sizeof path, "%s/icons/hicolor/256x256/apps/" APP_ID ".png", base);
    struct stat st;
    if (stat(path, &st) == 0 && !strcmp(have, want) && !getenv("NGB_ICON_REFRESH"))
        return;
    static const int sizes[] = { 256, 64, 48, 32 };
    for (int i = 0; i < 4; i++) {
        uint8_t *px = malloc((size_t)sizes[i] * sizes[i] * 4);
        snprintf(path, sizeof path, "%s/icons/hicolor/%dx%d/apps/" APP_ID ".png", base, sizes[i], sizes[i]);
        int made = px && ngb_app_icon_make(sizes[i], px);
        if (made) {
            mkdirs(path);
            stbi_write_png(path, sizes[i], sizes[i], 4, px, sizes[i] * 4);
        }
        free(px);
        if (!made)
            return;
    }
    if ((f = fopen(stamp, "w"))) {
        fputs(want, f);
        fclose(f);
    }
    fprintf(stderr, "icon: written under %s/icons/hicolor\n", base);
#endif
}

/* Before SDL's video starts (src/main.c): the windows' app id, the desktop entry's name (its StartupWMClass,
 * packaging/appimage/build.sh), so Wayland's compositors and X11's task bars give them that entry's icon. SDL2
 * reads it from these variables when it makes a window (SDL3, under sdl2-compat, from SDL_APP_ID); one the
 * player set stays. */
void ngb_app_id_setup(void)
{
#if defined(__linux__) && !defined(__ANDROID__)
    setenv("SDL_VIDEO_WAYLAND_WMCLASS", APP_ID, 0);
    setenv("SDL_VIDEO_X11_WMCLASS", APP_ID, 0);
    setenv("SDL_APP_ID", APP_ID, 0);
#endif
}

/* (xboxrecomp's present_sdl.c: the game window, just made) */
void nv2a_window_made(void *sdl_window)
{
    ngb_app_icon_window(sdl_window);
}
