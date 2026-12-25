/*
 * prepare.c -- the setup without a window, for a launcher or a script:
 *
 *   NinjaGaidenBlack --prepare --game=<disc image, archive or folder>
 *
 * Installs the game into <save dir>/game, where the next start finds it (ngb_install_whole, src/install.c), and
 * exits: 0 when the game is there, also when it already was (then --game can be left out), else 1. It asks nothing.
 * On its output, "progress <0-1> <text>" lines as it goes, and for a copy that is not the right one
 * "wrong-input game <reason>".
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/file.h>
#endif

#include "install.h"
#include "port.h"

static void on_progress(uint64_t done, uint64_t total, void *ud)
{
    static int last = -2;
    int percent = total ? (int)(done * 100 / total) : -1;
    (void)ud;
    if (percent == last)
        return;
    last = percent;
    if (percent < 0)
        printf("progress 0 Unpacking the archive\n");
    else   /* (1 is the end's, below) */
        printf("progress 0.%02d Installing the game, %llu of %llu MB\n", percent > 99 ? 99 : percent,
               (unsigned long long)(done >> 20), (unsigned long long)(total >> 20));
    fflush(stdout);
}

/* One setup at a time in a save folder, or the second would delete what the first is writing. The system holds the
 * lock and drops it however the program ends; the file staying behind means nothing. */
static int take_lock(const char *save_dir)
{
    char path[4200];
    snprintf(path, sizeof path, "%s/setup.lock", save_dir);
#if defined(_WIN32)
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    return h != INVALID_HANDLE_VALUE || GetLastError() != ERROR_SHARING_VIOLATION;
#else
    int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    return fd < 0 || flock(fd, LOCK_EX | LOCK_NB) == 0;
#endif
}

/* The failure is this PC's (a full disk, a folder that cannot be written, nothing to unpack an archive with), or may
 * be: not said of the copy */
static int is_local_failure(const char *why)
{
    return !strncmp(why, "Cannot write", 12) || !strncmp(why, "Cannot create", 13) || !strncmp(why, "Cannot move", 11) ||
           !strncmp(why, "Cannot unpack", 13) || strstr(why, "is not an earlier install") != NULL;
}

int ngb_prepare_main(int argc, char **argv, const char *save_dir)
{
    const char *game = NULL;
    char installed[4096];
    int rc;

#if defined(_WIN32)
    /* A GUI program: its output is there when a launcher gave it one, else it is the console it was started from */
    if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif
    for (int i = 1; i < argc; i++)
        if (!strncmp(argv[i], "--game=", 7))
            game = argv[i] + 7;
        else if (!strcmp(argv[i], "--game") && i + 1 < argc)
            game = argv[++i];

    printf("%s", ngb_launcher_data_said());   /* (older saves brought over, or why not: src/launcher_data.c) */
    if (!save_dir)
        return 1;   /* (they could not be: tried again the next time) */
    ngb_mkdir(save_dir);
    if (!take_lock(save_dir)) {
        printf("Another setup of the game is still running.\n");
        return 1;
    }
    printf("progress 0 Checking the game\n");
    fflush(stdout);
    snprintf(installed, sizeof installed, "%s/game", save_dir);
    ngb_install_set_progress(on_progress, NULL);
    rc = ngb_install_whole(game, installed);
    ngb_install_set_progress(NULL, NULL);
    if (rc >= 0) {
        printf(rc ? "progress 1 Already built\n" : "progress 1 Installed\n");
        return 0;
    }
    {   /* the reason on one line */
        char why[1024];
        snprintf(why, sizeof why, "%s", ngb_install_error());
        why[strcspn(why, "\r\n")] = 0;
        if (game && *game && !is_local_failure(why))
            printf("wrong-input game %s\n", why);
        else
            printf("%s\n", why);
    }
    return 1;
}
