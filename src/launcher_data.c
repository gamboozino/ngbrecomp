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
 * failed later on, is old by the next: JOURNAL has each one's name, where it is from and the sum of what is in it, written before it is
 * put in its place, and those go first -- while they are still what was copied, and what they were copied from is still
 * there; saves put there since, by hand or from the launcher's backup, are the player's. THEIRS is the settings.ini the launcher had written, put back then. REST
 * is there while what is not saves or settings is still to come, for a start cut short in it.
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
#define THEIRS "brought-over.settings"
#define DEEPEST 24   /* folders in folders: a link back up is not followed for ever */

static char s_said[2048];
static char s_at[4400];   /* the file or folder a copy failed at */
static int s_sync;        /* copies on the disk before going on (saves and settings: BROUGHT must not outlive them) */
static int s_resume;       /* at what a start cut short left to bring */
static const char *s_from; /* the old folder being copied from, for the journal */
static const char *s_data; /* the new folder, while what is put there goes into its journal; else NULL */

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

/* A copy being made (bring), or one cut short */
static int is_partial(const char *n)
{
    size_t len = strlen(n);
    return len > 8 && !strcmp(n + len - 8, ".partial");
}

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
        if (dots(e->d_name) || is_partial(e->d_name))
            continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        found = is_there(p, 1) ? depth >= DEEPEST || has_files(p, depth + 1) : 1;
    }
    closedir(d);
    return found;
}

/* Folders with nothing but empty folders in them, gone (rmdir takes nothing else); a link stays, and what is in it. */
static void drop_empty(const char *dir, int depth)
{
    DIR *d = ngb_is_link(dir) ? NULL : opendir(dir);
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

static uint64_t fnv(uint64_t h, const void *data, size_t n)
{
    for (const unsigned char *p = data; n--; p++)
        h = (h ^ *p) * 0x100000001B3ull;
    return h;
}

/* The files at path, their names and what is in them, in one number whatever order a folder gives them in. -1 when
 * something cannot be read. */
static int sum_of(const char *path, uint64_t name, int depth, uint64_t *sum)
{
    static unsigned char buf[1 << 16];
    int err = 0;
    if (!is_there(path, 1)) {
        size_t got;
        FILE *f = fopen(path, "rb");
        if (!f)
            return -1;
        while ((got = fread(buf, 1, sizeof buf, f)) > 0)
            name = fnv(name, buf, got);
        err = ferror(f);
        fclose(f);
        *sum += name ^ name >> 31;
        return err ? -1 : 0;
    }
    DIR *d = depth > DEEPEST ? NULL : opendir(path);
    if (!d)
        return -1;
    while (!err) {
        char p[4400];
        errno = 0;
        struct dirent *e = readdir(d);
        if (!e) {
            err = errno;
            break;
        }
        if (dots(e->d_name))
            continue;
        err = snprintf(p, sizeof p, "%s/%s", path, e->d_name) >= (int)sizeof p ||
              sum_of(p, fnv(name, e->d_name, strlen(e->d_name) + 1), depth + 1, sum) != 0;
    }
    closedir(d);
    return err ? -1 : 0;
}

#define NO_NAME 0xCBF29CE484222325ull

static uint64_t place(const char *dir) { return fnv(NO_NAME, dir, strlen(dir)); }

/* A line of the journal, on the disk before the copy at part is put at to. */
static int note(const char *part, const char *to)
{
    char path[4300];
    uint64_t sum = 0;
    if (!s_data)
        return 0;
    snprintf(path, sizeof path, "%s/" JOURNAL, s_data);
    FILE *f = sum_of(part, NO_NAME, 0, &sum) == 0 ? fopen(path, "a") : NULL;
    if (!f)
        return -1;
    int bad = fprintf(f, "%016llx %016llx %s\n", (unsigned long long)sum, (unsigned long long)place(s_from),
                      to + strlen(s_data) + 1) < 0 || on_disk(f) != 0;
    return fclose(f) != 0 || bad ? -1 : 0;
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
    if (!wanted(from_dir, to_dir, name) && !(s_resume && dir && is_there(to, 1) && ngb_is_link(to)))
        return 0;
    if (is_there(to, 1))
        drop_empty(to, 0);
    if (dir && is_there(to, 1)) {   /* a link, or one in it (the player's folder on another drive, say): into it */
        DIR *d = opendir(from);
        struct dirent *e;
        int n = 0, rc = 0, err = d ? 0 : errno;
        while (rc >= 0 && !err) {
            errno = 0;
            if (!(e = readdir(d))) {
                err = errno;
                break;
            }
            if (!dots(e->d_name))
                n |= (rc = bring(from, to, e->d_name, move)) > 0;
        }
        if (err)
            say("Could not read %s: %s\n", from, strerror(err));
        if (d)
            closedir(d);
        return rc < 0 || err ? -1 : n;
    }
    if (move && rename(from, to) == 0) {
        if (dir ? has_files(to, 0) : is_there(to, 0))
            return 1;
        if (rename(to, from) != 0)   /* a link that led somewhere only from there: back, and what it leads to copied */
            return -1;
    }
    wipe(part);   /* (a start cut short left it) */
    s_at[0] = 0;
    if (copy_tree(from, part, 0) != 0 || note(part, to) != 0 || rename(part, to) != 0) {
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

/* rename, over a file that is there. */
static int replace(const char *from, const char *to)
{
#if defined(_WIN32)
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
#else
    return rename(from, to);
#endif
}

/* settings.ini: the launcher may have written one before this, with what was chosen on the game's page and the
 * "defaults" number. What it says stays; the rest is the old one's, its "defaults" too (or its having none), which says how
 * to read the old values (src/launcher.c). */
static int bring_settings(const char *from_dir, const char *to_dir)
{
    char from[4300], to[4300], part[4400], theirs[4300], line[512];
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
    snprintf(theirs, sizeof theirs, "%s/" THEIRS, to_dir);
    if (!bad)
        bad = copy_file(to, theirs) != 0 || note(part, to) != 0 || replace(part, to) != 0;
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

/* The copies the journal names, gone from the new folder, and then the journal; one changed since is not a copy any more
 * and stays, as does one whose old one is gone, or that is from another old place than this one. -1 when one cannot be told or taken away (a file in use, on Windows): the journal stays too, for the next
 * start. */
static int undo(const char *data, const char *old_save, const char *old_config)
{
    char path[4300], theirs[4300], item[4300], from[8800], part[4400], line[4400];
    int stays = 0;
    FILE *f;
    snprintf(path, sizeof path, "%s/" JOURNAL, data);
    snprintf(theirs, sizeof theirs, "%s/" THEIRS, data);
    if (is_absent(path)) {
        remove(theirs);
        return 0;
    }
    if (!(f = fopen(path, "r")))
        return -1;
    while (fgets(line, sizeof line, f)) {
        char *name;
        uint64_t was = strtoull(line, &name, 16), sum = 0, source = strtoull(name, &name, 16);
        size_t n = strcspn(name, "\r\n");
        if (name != line + 33 || *name != ' ' || !name[n])
            continue;   /* (cut short: nothing was put there yet) */
        name[n] = 0;
        name++;
        if (!*name || *name == '/' || strpbrk(name, "\\:") || strstr(name, ".."))
            continue;
        snprintf(item, sizeof item, "%s/%s", data, name);
        if (is_absent(item))
            continue;
        if (sum_of(item, NO_NAME, 0, &sum) != 0) {
            stays = 1;
            continue;
        }
        if (sum != was)
            continue;
        const char *old = strstr(name, ".ini") ? old_config : old_save;
        snprintf(from, sizeof from, "%s/%s", old ? old : "", name);
        if (!old || place(old) != source || is_absent(from) || (is_there(from, 1) && !has_files(from, 0)))
            continue;
        if (sum_of(from, NO_NAME, 0, &sum) != 0) {
            stays = 1;
            continue;
        }
        if (!strcmp(name, "settings.ini") && !is_absent(theirs)) {
            stays |= replace(theirs, item) != 0;
            continue;
        }
        snprintf(part, sizeof part, "%s.partial", item);   /* (at once: half of one left would look like the player's) */
        wipe(part);
        if (rename(item, part) != 0)
            stays = 1;
        else
            wipe(part);
    }
    fclose(f);
    if (!stays) {
        remove(path);
        remove(theirs);
    }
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
    char mark[4300], new_mark[4300], journal[4300], rest[4300], theirs[4300], text[4600], was[4300];
    int n = 0, rc = 0, saves = 0, kept;

    snprintf(mark, sizeof mark, "%s/" BROUGHT, data);
    snprintf(new_mark, sizeof new_mark, "%s/" BROUGHT ".partial", data);
    snprintf(journal, sizeof journal, "%s/" JOURNAL, data);
    snprintf(rest, sizeof rest, "%s/" REST, data);
    snprintf(theirs, sizeof theirs, "%s/" THEIRS, data);
    if (!is_absent(mark)) {   /* (done, and maybe played on since: a journal still there says nothing any more) */
        remove(journal);
        remove(theirs);
        s_resume = 1;
        if (!is_absent(rest) && bring_rest(old_save, old_env, portable, data))
            say("The rest brought over from %s\n", old_save ? old_save : old_env);
        return 0;
    }
    for (int i = 0; i < 2; i++) {   /* a link to a drive that is not there now, or a folder on one that env.txt names */
        const char *old = i ? old_config : old_save;
        const int named = flags & (i ? NGB_BRING_CONFIG_NAMED : NGB_BRING_SAVE_NAMED);
        if (old && (named || !is_absent(old)) && !is_there(old, 1)) {
            say("Could not read %s\n", old);
            return -1;
        }
    }
    if (undo(data, old_save, old_config) != 0) {
        say("Could not take back an earlier copy in %s\n", data);
        return -1;
    }
    for (int i = 0; i < MUST; i++) {   /* the same in the new one: not taken for having nothing, or something, there */
        snprintf(was, sizeof was, "%s/%s", data, must[i].name);
        if (!is_absent(was) && !is_there(was, 0) && !is_there(was, 1)) {
            say("Could not read %s\n", was);
            return -1;
        }
    }
    if (write_down(rest, "") != 0) {
        say("Could not write in %s: %s\n", data, strerror(errno));
        return -1;
    }
    snprintf(was, sizeof was, "%s/UserData", old_save ? old_save : "");
    kept = old_save && is_there(was, 1) && has_files(was, 0) && !wanted(old_save, data, "UserData");
    s_data = data;
    s_sync = 1;
    for (int i = 0; i < MUST && rc >= 0; i++) {
        const char *old = must[i].config ? old_config : old_save;
        if ((s_from = old))
            n += (rc = bring(old, data, must[i].name, 0)) > 0;
        if (!i)
            saves = rc > 0;
    }
    if (rc >= 0) {
        if (kept)
            snprintf(text, sizeof text, "The saves that were here already were kept. The older ones are still in %s.\n",
                     old_save);
        else if (!saves && (n || (old_config && has_settings(old_config))))
            snprintf(text, sizeof text, "Settings were copied here from %s. The old ones are still there.\n",
                     old_config ? old_config : old_save);
        else if (saves)
            snprintf(text, sizeof text, "Saves and settings were copied here from %s. The old ones are still there.\n",
                     old_save ? old_save : old_config);
        else
            snprintf(text, sizeof text, "There were no older saves or settings to copy here.\n");
        if ((rc = write_down(new_mark, text)) != 0)
            say("Could not write in %s: %s\n", data, strerror(errno));
    }
    if (rc >= 0 && (s_from = old_config))
        rc = bring_settings(old_config, data);
    s_sync = 0;
    s_data = NULL;
    if (rc >= 0) {
        n += rc;
        if ((rc = rename(new_mark, mark)) != 0)
            say("Could not write in %s: %s\n", data, strerror(errno));
    }
    if (rc < 0) {
        remove(new_mark);
        remove(rest);
        undo(data, old_save, old_config);
        return -1;
    }
    remove(journal);
    remove(theirs);
    n += bring_rest(old_save, old_env, portable, data);
    if (kept)
        say("The saves already in %s were kept; the older ones are still in %s\n", data, old_save);
    if (saves)
        say("Saves and settings brought over from %s\n", old_save);
    else if (n)
        say("Settings and other files brought over from %s\n", old_config ? old_config : old_save);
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
