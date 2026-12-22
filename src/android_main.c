/*
 * The Android entry: SDL's activity calls SDL_main in libmain.so. The game's own main() takes its folders from
 * the environment as on Linux, so they are set here first, all under the app's folder on shared storage
 * (Android/data/io.github.gamboozino.ngbrecomp/files, which adb can reach): the saves there, with game/ the
 * installed game files in it as on the desktop (the first start installs them: src/android_install.c),
 * config/ the settings, cache/ the shaders. The log goes to log.txt there and to logcat. An env.txt
 * there (KEY=value lines) sets more, as the environment does on the desktop (NV2A_FPS_LOG=1, NGB_CHEATS=...),
 * and a settings.ini put there replaces the game's settings at the next start (then it is taken away).
 *
 * The arcade's programs (src/trilogy/main.c: libtrilogy.so, libtomoe.so) start here too, their log in
 * log-trilogy.txt; the app's process starts again from one to the other (ngb_android_relaunch, src/launch.c).
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE   /* cpu_set_t, sched_setaffinity */
#endif
#include <android/api-level.h>
#include <android/log.h>
#include <dirent.h>
#include <dlfcn.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <time.h>
#include <unistd.h>

#include <jni.h>
#include <SDL.h>
#include <SDL_system.h>
#undef main   /* (SDL_main.h renames main to SDL_main: this one is the game's) */

int main(int argc, char **argv);   /* src/main.c */

static int s_log_pipe[2];

/* The clocks. The game's threads take turns on one virtual CPU, each waiting on the others, so no core looks
 * busy and the CPU governor keeps them slow: a 60 Hz frame took 50 ms on a Pixel 9a, and 18 ms with the clocks
 * held up. Android's performance hints (13 and later) let the app say how long each frame took against the
 * 16.7 ms it should take, and the system raises the clocks of the threads named. Each frame the game ends
 * (ngb_frame_tick) reports the time since the last; the threads are the process's, renamed every few seconds
 * as they come and go. Some phones refuse a session of them all (37 to 50 threads; the MediaTek and Xiaomi phones of
 * #155 #159, whose frame rate then sagged whenever the screen was not touched -- a touch raises the clocks for a
 * moment): then the eight busiest, by the CPU time each has used, picked again as they are renamed. On MediaTek's
 * chips the eight from the start: their power service keeps the threads named in a list of fixed size, and 46 overran
 * it, the service dying of it (#362, an MT6897). NGB_PERF_HINT=0 leaves it out (comparing). */
typedef struct APerformanceHintManager APerformanceHintManager;
typedef struct APerformanceHintSession APerformanceHintSession;
static APerformanceHintSession *s_hint;
static int s_hint_few;   /* the session holds the busiest threads only */
static int (*s_hint_report)(APerformanceHintSession *, int64_t);
static int (*s_hint_threads)(APerformanceHintSession *, const pid_t *, size_t);

/* A MediaTek chip: the SoC's maker (Android 12 and later), or a board or hardware named for one (mt6897, mtk...;
 * "mt" then a digit, so a device codename that merely starts with "mt" is not taken for one) */
static int mediatek(void)
{
    static const char *const prop[] = { "ro.soc.manufacturer", "ro.board.platform", "ro.hardware" };
    for (size_t i = 0; i < sizeof prop / sizeof *prop; i++) {
        char v[PROP_VALUE_MAX] = "";
        __system_property_get(prop[i], v);
        if (!strncasecmp(v, "mediatek", 8) || !strncasecmp(v, "mtk", 3) ||
            (!strncasecmp(v, "mt", 2) && v[2] >= '0' && v[2] <= '9'))
            return 1;
    }
    return 0;
}

static size_t own_threads(pid_t *tids, size_t max)
{
    size_t n = 0;
    DIR *d = opendir("/proc/self/task");
    struct dirent *e;
    while (d && n < max && (e = readdir(d)))
        if (e->d_name[0] != '.')
            tids[n++] = (pid_t)atoi(e->d_name);
    if (d)
        closedir(d);
    return n;
}

/* The k busiest of the process's threads into tids, by the CPU time each has used since the last call
 * (/proc/self/task/N/stat's utime + stime, after the name's closing parenthesis): by their totals, a thread busy only
 * at the start -- the shader prewarm's 10 to 25 s -- would stay "busiest" long after */
static size_t busiest_threads(pid_t *tids, size_t k)
{
    static pid_t seen[256];
    static unsigned long long seen_used[256];
    static size_t seen_n;
    pid_t all[256];
    unsigned long long used[256], now[256];
    size_t n = own_threads(all, 256);
    for (size_t i = 0; i < n; i++) {
        char path[64], buf[512];
        snprintf(path, sizeof path, "/proc/self/task/%d/stat", (int)all[i]);
        used[i] = now[i] = 0;
        FILE *f = fopen(path, "r");
        if (!f)
            continue;
        size_t got = fread(buf, 1, sizeof buf - 1, f);
        fclose(f);
        buf[got] = 0;
        const char *p = strrchr(buf, ')');
        unsigned long long ut = 0, st = 0;
        /* (after the name: state, then fields 4..13, utime 14, stime 15) */
        if (p && sscanf(p + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu", &ut, &st) == 2)
            now[i] = ut + st;
        used[i] = now[i];
        for (size_t j = 0; j < seen_n; j++)
            if (seen[j] == all[i]) {
                used[i] = now[i] >= seen_used[j] ? now[i] - seen_used[j] : 0;
                break;
            }
    }
    for (size_t i = 0; i < n; i++) {
        seen[i] = all[i];
        seen_used[i] = now[i];
    }
    seen_n = n;
    size_t m = 0;
    for (; m < k && m < n; m++) {   /* (a few picks from a few dozen: a selection, not a sort) */
        size_t best = m;
        for (size_t i = m + 1; i < n; i++)
            if (used[i] > used[best])
                best = i;
        pid_t tt = all[m]; all[m] = all[best]; all[best] = tt;
        unsigned long long tu = used[m]; used[m] = used[best]; used[best] = tu;
        tids[m] = all[m];
    }
    return m;
}

/* Without hints (#155 #159: the phone has none, or refuses every session): the busiest threads kept on the fast cores,
 * those of at least half the fastest one's capacity (/sys/devices/system/cpu/cpuN/cpu_capacity). The scheduler
 * otherwise lets them drift over the slow cores, none busy for long, and their clocks stay low. Every other thread
 * is set back to all the cores each time: one busy no longer, and one started by a pinned thread (which inherits its
 * mask), are let go, and a mask the system narrowed while the app was in the background is put right. NGB_PIN=0
 * leaves it out; with NGB_PERF_HINT=0 (comparing) it takes NGB_PIN=1. */
static void pin_busiest(void)
{
    static cpu_set_t fast, every;
    static int tried, have;
    if (!tried) {
        tried = 1;
        int cap[64] = {0}, best = 0, n = 0;
        for (int c = 0; c < 64; c++) {
            char path[96];
            snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpu_capacity", c);
            FILE *f = fopen(path, "r");
            if (!f)
                continue;   /* (cores numbered with a gap: the ones past it counted too) */
            if (fscanf(f, "%d", &cap[c]) != 1)
                cap[c] = 0;
            fclose(f);
            if (cap[c] > best)
                best = cap[c];
            n = c + 1;
        }
        CPU_ZERO(&fast);
        CPU_ZERO(&every);
        for (int c = 0; c < n; c++)
            CPU_SET(c, &every);
        for (int c = 0; c < n; c++)
            if (best > 0 && cap[c] * 2 >= best) {
                CPU_SET(c, &fast);
                have++;
            }
        fprintf(stderr, "[ANDROID] busiest threads on %d fast core%s of %d\n", have, have == 1 ? "" : "s", n);
        if (have == n)
            have = 0;   /* (all alike: nothing to gain) */
    }
    if (!have)
        return;
    pid_t tids[8], all[256];
    size_t k = busiest_threads(tids, 4), n = own_threads(all, 256);
    for (size_t i = 0; i < n; i++) {
        int busy = 0;
        for (size_t j = 0; j < k; j++)
            busy |= all[i] == tids[j];
        sched_setaffinity(all[i], sizeof fast, busy ? &fast : &every);
    }
}

static int64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

void ngb_gpu_frame(void);   /* src/android_gpu.c: a start with Turnip chosen, proven */

void ngb_android_frame(void)
{
    static int tried;
    static int64_t last, renamed;
    int64_t t = now_ns();
    ngb_gpu_frame();
    if (!tried) {
        tried = 1;
        const char *off = getenv("NGB_PERF_HINT");
        void *lib = dlopen("libandroid.so", RTLD_NOW);
        APerformanceHintManager *(*get)(void) = lib ? dlsym(lib, "APerformanceHint_getManager") : NULL;
        APerformanceHintSession *(*create)(APerformanceHintManager *, const int32_t *, size_t, int64_t) =
            lib ? dlsym(lib, "APerformanceHint_createSession") : NULL;
        s_hint_report = lib ? dlsym(lib, "APerformanceHint_reportActualWorkDuration") : NULL;
        s_hint_threads = lib ? dlsym(lib, "APerformanceHint_setThreads") : NULL;
        int64_t (*rate)(APerformanceHintManager *) = lib ? dlsym(lib, "APerformanceHint_getPreferredUpdateRateNanos") : NULL;
        APerformanceHintManager *m = get && !(off && *off == '0') ? get() : NULL;
        pid_t tids[256];
        size_t n = 0;
        int mtk = mediatek();
        if (m && create && s_hint_report && !mtk) {
            n = own_threads(tids, 256);
            s_hint = create(m, (const int32_t *)tids, n, 16666667);
        }
        if (!s_hint && m && create && s_hint_report) {
            n = busiest_threads(tids, 8);
            s_hint = create(m, (const int32_t *)tids, n, 16666667);
            s_hint_few = s_hint != NULL;
        }
        if (s_hint)
            fprintf(stderr, "[ANDROID] performance hints: on (%zu %sthreads%s)\n", n, s_hint_few ? "busiest " : "",
                    mtk ? ", MediaTek: not all" : "");
        else
            fprintf(stderr, "[ANDROID] performance hints: not available (%s; Android API %d%s)\n",
                    off && *off == '0' ? "NGB_PERF_HINT=0" : !get ? "no such call" : !m ? "no manager"
                    : rate && rate(m) < 0 ? "not supported by this phone" : "a session refused",
                    android_get_device_api_level(), mtk ? ", MediaTek" : "");
        renamed = t;
    }
    if (s_hint && last)
        s_hint_report(s_hint, t - last);
    if (!s_hint && t - renamed > 5000000000LL) {
        const char *pin = getenv("NGB_PIN"), *hint = getenv("NGB_PERF_HINT");
        if (pin ? *pin != '0' : !(hint && *hint == '0'))
            pin_busiest();
        renamed = t;
    }
    if (s_hint && s_hint_threads && t - renamed > 5000000000LL) {   /* (setThreads: Android 14) */
        pid_t tids[256];
        size_t n = s_hint_few ? busiest_threads(tids, 8) : own_threads(tids, 256);
        s_hint_threads(s_hint, tids, n);
        renamed = t;
    }
    last = t;
}

/* Copies what the game writes to stderr into logcat, line by line. */
static void *log_pump(void *arg)
{
    FILE *in = fdopen(s_log_pipe[0], "r");
    FILE *file = arg;
    char line[1024];
    while (in && fgets(line, sizeof line, in)) {
        __android_log_write(ANDROID_LOG_INFO, "NGB", line);
        if (file) {
            fputs(line, file);
            fflush(file);
        }
    }
    return NULL;
}

void ngb_gpu_env_early(void);   /* src/android_gpu.c */

static void read_env(const char *base)
{
    char path[1024], line[1024];
    snprintf(path, sizeof path, "%s/env.txt", base);
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *eq = strchr(line, '=');
        if (line[0] == '#' || !eq || eq == line)
            continue;
        *eq = 0;
        setenv(line, eq + 1, 1);
    }
    fclose(f);
}

static void take_settings(const char *base)
{
    char from[1024], dir[1024], to[1100];
    snprintf(from, sizeof from, "%s/settings.ini", base);
    snprintf(dir, sizeof dir, "%s/config/NinjaGaidenBlack", base);
    snprintf(to, sizeof to, "%s/settings.ini", dir);
    FILE *in = fopen(from, "rb");
    if (!in)
        return;
    mkdir(dir, 0700);
    FILE *out = fopen(to, "wb");
    char buf[4096];
    size_t n;
    while (out && (n = fread(buf, 1, sizeof buf, in)) > 0)
        fwrite(buf, 1, n, out);
    fclose(in);
    if (out) {
        fclose(out);
        remove(from);
    }
}

static void set_dir(const char *var, const char *base, const char *sub)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", base, sub);
    mkdir(path, 0700);
    setenv(var, path, 0);
}

/* The renderer's shader seed (share/NinjaGaidenBlack/d3d-seed.bin on the desktop, src/d3d/vk/backend.cpp): in the
 * APK as libd3dseed.so, a name Android unpacks to the native libraries' folder with the rest (the APK had none
 * before, and a phone made every shader as it was first drawn: thousands of draws left out in the attract demo) */
static void seed_path(void)
{
    Dl_info info;
    char path[1024];
    if (getenv("NGB_D3D_SEED") || !dladdr((void *)seed_path, &info) || !info.dli_fname)
        return;
    snprintf(path, sizeof path, "%s", info.dli_fname);
    char *slash = strrchr(path, '/');
    if (!slash)
        return;
    snprintf(slash + 1, sizeof path - (size_t)(slash + 1 - path), "libd3dseed.so");
    if (access(path, R_OK) == 0)
        setenv("NGB_D3D_SEED", path, 0);
}

/* The app's process started again into another of its libraries (lib: "main", "trilogy", "tomoe"), with the variables
 * named (those set), as an exec would pass them on (NgbActivity.relaunch: "NAME=value" each, ended by a 0 byte, in
 * UTF-8 as they are -- a JNI string would want modified UTF-8). Returns only when it could not ask. */
struct relaunch { const char *lib; const char *const *names; };
static int relaunch_call(const struct relaunch *r)
{
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject act = SDL_AndroidGetActivity();
    if (!env || !act) {
        fprintf(stderr, "[LAUNCH] relaunch: no %s\n", !env ? "JNI" : "activity");
        return 0;
    }
    static char blob[16384];
    size_t len = 0;
    for (int i = 0; r->names[i]; i++) {
        const char *v = getenv(r->names[i]);
        size_t need = v ? strlen(r->names[i]) + strlen(v) + 2 : 0;
        if (!v || len + need > sizeof blob)
            continue;
        len += (size_t)snprintf(blob + len, sizeof blob - len, "%s=%s", r->names[i], v) + 1;
    }
    int ok = 0;
    jclass cls = (*env)->GetObjectClass(env, act);
    jmethodID m = (*env)->GetMethodID(env, cls, "relaunch", "(Ljava/lang/String;[B)V");
    jstring name = (*env)->NewStringUTF(env, r->lib);
    jbyteArray vars = (*env)->NewByteArray(env, (jsize)len);
    if (vars)
        (*env)->SetByteArrayRegion(env, vars, 0, (jsize)len, (const jbyte *)blob);
    if (m && vars && name) {
        (*env)->CallVoidMethod(env, act, m, name, vars);
        ok = !(*env)->ExceptionCheck(env);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);   /* (into logcat) */
        (*env)->ExceptionClear(env);
    }
    if (!ok)
        fprintf(stderr, "[LAUNCH] relaunch: %s\n", !m ? "no NgbActivity.relaunch" : !vars || !name ? "out of memory"
                                                    : "NgbActivity.relaunch failed (logcat)");
    if (name)
        (*env)->DeleteLocalRef(env, name);
    if (vars)
        (*env)->DeleteLocalRef(env, vars);
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
    return ok;
}

/* (on a thread of its own: the caller is the game's, which the virtual CPU's signals and guest registers are
 * about, and JNI attaches a thread for good) */
static void *relaunch_thread(void *r)
{
    return (void *)(intptr_t)relaunch_call(r);
}

int ngb_android_relaunch(const char *lib, const char *const *names)
{
    struct relaunch r = { lib, names };
    pthread_t t;
    void *ok = NULL;
    if (pthread_create(&t, NULL, relaunch_thread, &r) != 0 || pthread_join(t, &ok) != 0)
        return 0;
    return (int)(intptr_t)ok;
}

int SDL_main(int argc, char **argv)
{
    (void)argc;
    const char *base = SDL_AndroidGetExternalStoragePath();
    if (!base)
        base = SDL_AndroidGetInternalStoragePath();
    if (base) {
        read_env(base);
        setenv("HOME", base, 0);
        setenv("NGB_SAVE_DIR", base, 0);
        set_dir("XDG_CONFIG_HOME", base, "config");
        set_dir("XDG_CACHE_HOME", base, "cache");
        set_dir("XDG_DATA_HOME", base, "data");
        take_settings(base);
    }
    ngb_gpu_env_early();   /* (after env.txt: its TU_DEBUG kept) */
    seed_path();
    char log_path[1024];
#ifdef TRILOGY_XBE   /* (the arcade's: the game's log.txt kept) */
    snprintf(log_path, sizeof log_path, "%s/log-trilogy.txt", base ? base : ".");
#else
    snprintf(log_path, sizeof log_path, "%s/log.txt", base ? base : ".");
#endif
    FILE *log = fopen(log_path, "w");
    if (pipe(s_log_pipe) == 0) {
        setvbuf(stdout, NULL, _IOLBF, 0);
        setvbuf(stderr, NULL, _IONBF, 0);
        dup2(s_log_pipe[1], 1);
        dup2(s_log_pipe[1], 2);
        pthread_t t;
        pthread_create(&t, NULL, log_pump, log);
        pthread_detach(t);
    }
    fprintf(stderr, "[ANDROID] folders under %s%s\n", base ? base : "(none)", getenv("NV2A_FPS_LOG") ? " (env.txt read)" : "");
    /* Landscape either way up: SDL sets the activity's orientation from this when it makes the window (the
     * manifest's alone is overridden) */
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");   /* touches are the touch controls' (src/touch_pad.c), not a mouse */
    char *args[] = { argv && argv[0] ? argv[0] : "NinjaGaidenBlack", NULL };
    /* Ended here, not returned: SDL keeps the process after SDL_main, and a second start would run the game
     * again over the first one's state */
    int rc = main(1, args);
    fflush(NULL);
    _exit(rc);
}
