/*
 * launcher_data.c -- the first start with RecompLauncher's folder (src/main.c launcher_init): what the game had kept
 * where it was until then brought over, or an update of the launcher's copy would seem to have lost the player's saves.
 *
 * From the "userdata" folder beside the program when that was in use (portable.txt), else from the save and settings
 * folders of the user's profile. Saves, settings and the small files are copied, the old ones left alone; mods, texture
 * packs and the installed game are moved from a portable folder, which is the launcher's copy's own (copied when they
 * cannot be, the game excepted: the setup installs it), and copied from the profile, which another copy of the game may
 * be using (the game excepted again). Nothing already in the new folder is replaced. Once: BROUGHT, in the new folder,
 * says it was done, or that there was nothing to bring.
 *
 * Until BROUGHT is written the game is played in the old place, so a copy left by a start cut short, or by one that
 * failed later on, is old by the next: JOURNAL names what is being placed, before it is, and those go first. REST is
 * there while what is not saves or settings is still to come, for a start cut short in it.
 */
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>
#if defined(_WIN32)
#include <io.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#include "install.h"
#include "port.h"

#define BROUGHT "brought-over.txt"
#define JOURNAL "brought-over.journal"
#define REST "brought-over.rest"
#define DEEPEST 24   /* folders in folders: a link back up is not followed for ever */

static char s_said[2048];
static char s_at[4400];   /* the file or folder a copy failed at */
static int s_sync;        /* copies on the disk before going on (saves and settings: BROUGHT must not outlive them) */

/* What was done, for the log once it is open ("" when nothing). */
const char *ngb_launcher_data_said(void) { return s_said; }

static void say(const char *fmt, ...)
{
    size_t used = strlen(s_said);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_said + used, sizeof s_said - used, fmt, ap);
    va_end(ap);
}

static int is_there(const char *p, int dir)
{
    struct stat st;
    return stat(p, &st) == 0 && (dir ? S_ISDIR(st.st_mode) : S_ISREG(st.st_mode));
}

/* Nothing of that name: not a link that leads nowhere now (a drive not mounted), nor something that cannot be read. */
static int is_absent(const char *p)
{
#if defined(_WIN32)
    if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES)
        return 0;
    DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
#else
    struct stat st;
    return lstat(p, &st) != 0 && (errno == ENOENT || errno == ENOTDIR);
#endif
}

static int dots(const char *n) { return !strcmp(n, ".") || !strcmp(n, ".."); }

/* A file anywhere under dir (the game makes its empty folders itself). A folder that cannot be read counts as one. */
static int has_files(const char *dir, int depth)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    int found = 0;
    if (!d)
        return errno != ENOENT;
    while (!found) {
        char p[4400];
        errno = 0;
        if (!(e = readdir(d))) {
            found = errno != 0;
            break;
        }
        if (dots(e->d_name))
            continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        found = is_there(p, 1) ? depth >= DEEPEST || has_files(p, depth + 1) : 1;
    }
    closedir(d);
    return found;
}

/* Folders with nothing but empty folders in them, gone (rmdir takes nothing else). */
static void drop_empty(const char *dir, int depth)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d)
        return;
    while ((e = readdir(d))) {
        char p[4400];
        if (dots(e->d_name))
            continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (depth < DEEPEST && is_there(p, 1))
            drop_empty(p, depth + 1);
    }
    closedir(d);
    rmdir(dir);
}

static int on_disk(FILE *f)
{
    if (fflush(f) != 0)
        return -1;
#if defined(_WIN32)
    return _commit(_fileno(f));
#else
    return fsync(fileno(f));
#endif
}

/* The files' times kept: of two saves of one number the newer is shown (src/save_slots.c). */
static int copy_file(const char *from, const char *to)
{
    static unsigned char buf[1 << 20];
    struct stat st;
    size_t got;
    int bad = 0;
    FILE *in = fopen(from, "rb"), *out;
    if (!in)
        return -1;
    if (!(out = fopen(to, "wb"))) {
        int e = errno;
        fclose(in);
        errno = e;
        return -1;
    }
    errno = 0;
    while (!bad && (got = fread(buf, 1, sizeof buf, in)) > 0)
        bad = fwrite(buf, 1, got, out) != got;
    bad = bad || ferror(in) != 0 || (s_sync && on_disk(out) != 0);
    int e = errno;
    fclose(in);
    if (fclose(out) != 0) {
        if (!bad)
            e = errno;
        bad = 1;
    }
    if (!bad && stat(from, &st) == 0) {
        struct utimbuf t = { .actime = st.st_atime, .modtime = st.st_mtime };
        utime(to, &t);
    }
    errno = e ? e : EIO;
    return bad ? -1 : 0;
}

/* Whole, or -1: a file or folder that cannot be read fails it (a pipe or the like is left out). */
static int copy_tree(const char *from, const char *to, int depth)
{
    struct stat st, sub;
    int err = 0;
    DIR *d;
    if (stat(from, &st) != 0)
        return -1;
    if (S_ISREG(st.st_mode))
        return copy_file(from, to);
    if (depth > DEEPEST) {
        errno = ELOOP;
        return -1;
    }
    if (ngb_mkdir(to) != 0 && !is_there(to, 1))
        return -1;
    if (!(d = opendir(from)))
        return -1;
    while (!err) {
        char a[4400], b[4400];
        errno = 0;
        struct dirent *e = readdir(d);
        if (!e) {
            err = errno;
            break;
        }
        if (dots(e->d_name))
            continue;
        if (snprintf(a, sizeof a, "%s/%s", from, e->d_name) >= (int)sizeof a ||
            snprintf(b, sizeof b, "%s/%s", to, e->d_name) >= (int)sizeof b)
            err = ENAMETOOLONG;
        else if (stat(a, &sub) != 0 ||
                 ((S_ISDIR(sub.st_mode) || S_ISREG(sub.st_mode)) && copy_tree(a, b, depth + 1) != 0))
            err = errno ? errno : EIO;
        if (err && !s_at[0])
            snprintf(s_at, sizeof s_at, "%s", a);
    }
    closedir(d);
    if (!err) {
        struct utimbuf t = { .actime = st.st_atime, .modtime = st.st_mtime };
        utime(to, &t);   /* (a folder's: not on Windows) */
    }
    errno = err;
    return err ? -1 : 0;
}

/* A copy this file made (never the player's own): a folder or a file. */
static void wipe(const char *path)
{
    if (is_there(path, 1))
        ngb_remove_tree(path);
    else
        remove(path);
}

/* Whether bring has something to do: something there in the old place (or something that cannot be read: bring fails on
 * it), and nothing in the new one. */
static int wanted(const char *from_dir, const char *to_dir, const char *name)
{
    char from[4300], to[4300];
    snprintf(from, sizeof from, "%s/%s", from_dir, name);
    snprintf(to, sizeof to, "%s/%s", to_dir, name);
    if (is_absent(from) || (is_there(from, 1) && !has_files(from, 0)))
        return 0;
    return is_absent(to) || (is_there(to, 1) && !has_files(to, 0));
}

/* One file or folder of the old place into the new one: whole, or not at all (made beside its place first). 1 brought,
 * 0 nothing to bring or there already, -1 failed. */
static int bring(const char *from_dir, const char *to_dir, const char *name, int move)
{
    char from[4300], to[4300], part[4400];
    snprintf(from, sizeof from, "%s/%s", from_dir, name);
    snprintf(to, sizeof to, "%s/%s", to_dir, name);
    snprintf(part, sizeof part, "%s.partial", to);
    int dir = is_there(from, 1);
    if (!wanted(from_dir, to_dir, name))
        return 0;
    if (is_there(to, 1))
        drop_empty(to, 0);
    if (move && rename(from, to) == 0) {
        if (dir ? has_files(to, 0) : is_there(to, 0))
            return 1;
        if (rename(to, from) != 0)   /* a link that led somewhere only from there: back, and what it leads to copied */
            return -1;
    }
    wipe(part);   /* (a start cut short left it) */
    s_at[0] = 0;
    if (copy_tree(from, part, 0) != 0 || rename(part, to) != 0) {
        int e = errno;
        wipe(part);
        say("Could not copy %s to %s: %s\n", s_at[0] ? s_at : from, to, strerror(e));
        return -1;
    }
    return 1;
}

/* A line of settings.ini's name, its length; 0 none (a comment, an empty line). */
static size_t key_of(const char *line, const char **key)
{
    while (*line == ' ' || *line == '\t')
        line++;
    const char *eq = strchr(line, '=');
    if (!eq || *line == '#' || *line == ';')
        return 0;
    size_t n = (size_t)(eq - line);
    while (n && (line[n - 1] == ' ' || line[n - 1] == '\t'))
        n--;
    *key = line;
    return n;
}

static int has_key(const char *path, const char *key, size_t n)
{
    char line[512];
    int found = 0;
    FILE *f = fopen(path, "r");
    while (f && !found && fgets(line, sizeof line, f)) {
        const char *k;
        found = key_of(line, &k) == n && !memcmp(k, key, n);
    }
    if (f)
        fclose(f);
    return found;
}

/* settings.ini: the launcher may have written one before this, with what was chosen on the game's page and the
 * "defaults" number. What it says stays; the rest is the old one's, its "defaults" too (or its having none), which says how
 * to read the old values (src/launcher.c). */
static int bring_settings(const char *from_dir, const char *to_dir)
{
    char from[4300], to[4300], part[4400], line[512];
    snprintf(from, sizeof from, "%s/settings.ini", from_dir);
    snprintf(to, sizeof to, "%s/settings.ini", to_dir);
    if (is_absent(from))
        return 0;
    if (!is_there(to, 0))
        return bring(from_dir, to_dir, "settings.ini", 0);
    snprintf(part, sizeof part, "%s.partial", to);
    FILE *out = fopen(part, "w"), *in;
    int bad = !out;
    for (int pass = 0; !bad && pass < 2; pass++) {   /* the old one's, then the launcher's */
        if (!(in = fopen(pass ? to : from, "r"))) {
            bad = 1;
            break;
        }
        while (fgets(line, sizeof line, in)) {
            const char *k;
            size_t n = key_of(line, &k);
            if (!n)
                continue;
            int defaults = n == 8 && !memcmp(k, "defaults", 8);
            if (pass ? defaults : !defaults && has_key(to, k, n))
                continue;
            line[strcspn(line, "\r\n")] = 0;
            bad |= fprintf(out, "%s\n", line) < 0;
        }
        bad |= ferror(in) != 0;
        fclose(in);
    }
    if (out && on_disk(out) != 0)
        bad = 1;
    if (out && fclose(out) != 0)
        bad = 1;
#if defined(_WIN32)
    if (!bad && !MoveFileExA(part, to, MOVEFILE_REPLACE_EXISTING))   /* (its rename replaces nothing) */
        bad = 1;
#else
    if (!bad && rename(part, to) != 0)
        bad = 1;
#endif
    if (bad) {
        say("Could not bring %s over: %s\n", from, strerror(errno));
        remove(part);
        return -1;
    }
    return 1;
}

/* A small file written whole and on the disk before anything that counts on it; 0, or -1. */
static int write_down(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return -1;
    int bad = fputs(text, f) < 0 || on_disk(f) != 0;
    bad |= fclose(f) != 0;
    if (bad)
        remove(path);
    return bad ? -1 : 0;
}

/* What the journal names, copies all of them, gone from the new folder, and then the journal. -1 when one stays (a file
 * in use, on Windows): the journal too, for the next start. */
static int undo(const char *data)
{
    char path[4300], item[4300], line[256];
    int stays = 0;
    FILE *f;
    snprintf(path, sizeof path, "%s/" JOURNAL, data);
    if (is_absent(path))
        return 0;
    if (!(f = fopen(path, "r")))
        return -1;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || dots(line) || strpbrk(line, "/\\:"))
            continue;
        snprintf(item, sizeof item, "%s/%s", data, line);
        wipe(item);
        stays |= !is_absent(item);
    }
    fclose(f);
    if (!stays)
        remove(path);
    return stays ? -1 : 0;
}

static int has_settings(const char *dir)
{
    char p[4300];
    snprintf(p, sizeof p, "%s/settings.ini", dir);
    return !is_absent(p);
}

/* What is not saves or settings: the new folder is the one played in by now, so a failure is only said. */
static int bring_rest(const char *old_save, const char *old_env, int portable, const char *data)
{
    char from[4300], to[4300], rest[4300];
    int n = bring(old_env, data, "env.txt", 0) > 0;
    if (old_save) {
        n += bring(old_save, data, "save-backup", 0) > 0;
        n += bring(old_save, data, "saves-not-shown", 0) > 0;
        n += bring(old_save, data, "mods", portable) > 0;
        n += bring(old_save, data, "textures", portable) > 0;
        snprintf(from, sizeof from, "%s/game", old_save);
        snprintf(to, sizeof to, "%s/game", data);
        if (portable && is_there(from, 1) && is_absent(to))   /* moved or left: about 6 GB, and the setup installs it */
            n += rename(from, to) == 0;
    }
    snprintf(rest, sizeof rest, "%s/" REST, data);
    remove(rest);
    return n;
}

static int bring_all(const char *old_save, const char *old_config, const char *old_env, int flags, const char *data)
{
    static const struct { const char *name; int config; } must[] = {
        { "UserData", 0 }, { "TitleData", 0 }, { "SystemData", 0 }, { "controls.ini", 1 }, { "touch.ini", 1 },
    };
    enum { MUST = sizeof must / sizeof *must };
    const int portable = flags & NGB_BRING_PORTABLE;
    char mark[4300], new_mark[4300], journal[4300], rest[4300], text[4600] = "";
    int n = 0, rc = 0;

    snprintf(mark, sizeof mark, "%s/" BROUGHT, data);
    snprintf(new_mark, sizeof new_mark, "%s/" BROUGHT ".partial", data);
    snprintf(journal, sizeof journal, "%s/" JOURNAL, data);
    snprintf(rest, sizeof rest, "%s/" REST, data);
    if (!is_absent(mark)) {   /* (done, and maybe played on since: a journal still there says nothing any more) */
        remove(journal);
        if (!is_absent(rest) && bring_rest(old_save, old_env, portable, data))
            say("The rest brought over from %s\n", old_save ? old_save : old_env);
        return 0;
    }
    if (undo(data) != 0) {
        say("Could not take back an earlier copy in %s\n", data);
        return -1;
    }
    for (int i = 0; i < 2; i++) {   /* a link to a drive that is not there now, or a folder on one that env.txt names */
        const char *old = i ? old_config : old_save;
        const int named = flags & (i ? NGB_BRING_CONFIG_NAMED : NGB_BRING_SAVE_NAMED);
        if (old && (named || !is_absent(old)) && !is_there(old, 1)) {
            say("Could not read %s\n", old);
            return -1;
        }
    }
    for (int i = 0; i < MUST; i++) {
        const char *old = must[i].config ? old_config : old_save;
        if (old && wanted(old, data, must[i].name)) {
            strcat(text, must[i].name);
            strcat(text, "\n");
        }
    }
    if ((text[0] && write_down(journal, text) != 0) || write_down(rest, "") != 0) {
        say("Could not write in %s: %s\n", data, strerror(errno));
        undo(data);
        return -1;
    }
    s_sync = 1;
    for (int i = 0; i < MUST && rc >= 0; i++) {
        const char *old = must[i].config ? old_config : old_save;
        if (old)
            n += (rc = bring(old, data, must[i].name, 0)) > 0;
    }
    if (rc >= 0) {
        if (n || (old_config && has_settings(old_config)))
            snprintf(text, sizeof text, "Saves and settings were copied here from %s. The old ones are still there.\n",
                     old_save ? old_save : old_config);
        else
            snprintf(text, sizeof text, "There were no older saves or settings to copy here.\n");
        if ((rc = write_down(new_mark, text)) != 0)
            say("Could not write in %s: %s\n", data, strerror(errno));
    }
    if (rc >= 0 && old_config)
        rc = bring_settings(old_config, data);
    s_sync = 0;
    if (rc >= 0) {
        n += rc;
        if ((rc = rename(new_mark, mark)) != 0)
            say("Could not write in %s: %s\n", data, strerror(errno));
    }
    if (rc < 0) {
        remove(new_mark);
        remove(rest);
        undo(data);
        return -1;
    }
    remove(journal);
    n += bring_rest(old_save, old_env, portable, data);
    if (n)
        say("Saves and settings brought over from %s\n", old_save ? old_save : old_config);
    return 0;
}

/* old_save, old_config: where the game kept its files until now, NULL for one that stays where it is; old_env: where
 * its env.txt is; flags: NGB_BRING_*. data: the new one. 0 when all that matters is there; -1 when saves or settings
 * could not be copied: the game goes on from the old place, as it was, and a later start tries again. Never -1 once it
 * was done: what was played since is in the new one. One at a time: a second start waits until the saves are there. */
int ngb_launcher_data_bring(const char *old_save, const char *old_config, const char *old_env, int flags,
                            const char *data)
{
    char path[4300], mark[4300], rest[4300];
    int rc = -1;
    if (old_save && !strcmp(old_save, data))
        return 0;
    snprintf(mark, sizeof mark, "%s/" BROUGHT, data);
    snprintf(rest, sizeof rest, "%s/" REST, data);
    if (!is_absent(mark) && is_absent(rest))
        return 0;
    snprintf(path, sizeof path, "%s/brought-over.lock", data);
#if defined(_WIN32)
    HANDLE h;
    while ((h = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)) ==
           INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION) {
        if (!is_absent(mark))
            return 0;   /* (the other start is at the rest) */
        Sleep(100);
    }
    if (h != INVALID_HANDLE_VALUE) {
        rc = bring_all(old_save, old_config, old_env, flags, data);
        CloseHandle(h);
    }
#else
    int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd >= 0) {
        while (flock(fd, LOCK_EX | LOCK_NB) != 0 && (errno == EWOULDBLOCK || errno == EINTR)) {
            if (!is_absent(mark)) {
                close(fd);
                return 0;   /* (the other start is at the rest) */
            }
            usleep(100000);
        }
        rc = bring_all(old_save, old_config, old_env, flags, data);
        close(fd);
    }
#endif
    else
        say("Could not write in %s\n", data);
    return is_absent(mark) ? rc : 0;
}
