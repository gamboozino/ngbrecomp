/*
 * Android: which Vulkan driver the game draws with. The phone's own, or Turnip -- Mesa's open driver for Qualcomm's
 * Adreno GPUs, built from Mesa's source and shipped in the APK (packaging/android/build.sh) -- loaded through
 * libadrenotools, which has the system's Vulkan loader load it for this app alone. Many Adreno 6xx phones' own
 * drivers stop at Vulkan 1.1 without the dynamic rendering and synchronization2 the renderer needs (#87); Turnip
 * has them.
 *
 * Turnip on an Adreno whose own driver lacks those -- found by a look at the system's driver first, an instance made
 * and let go. Turnip finding no GPU it knows (an Adreno too new or too old for it) falls back to the system's. The
 * GPU emulation asks here before it starts Vulkan (xboxrecomp's instance.c, nv2a_vk_custom_loader).
 *
 * Graphics > GPU Driver (setting 35, settings.ini gpu_driver = phone|turnip; Phone by default, at the next start)
 * is offered only on an Adreno where both work: the phone's own driver passes the renderer's checks and Turnip, looked
 * at too, loads and passes them as well. Anywhere else the row is not shown and the choice is made as above: a
 * setting there could only pick a driver that keeps the game from starting, with the menu to change it back (#151).
 * Where both work, a choice of Turnip that still fails cannot lock the player out: a start with it writes
 * gpu-turnip-start.txt in the save folder before Vulkan starts and removes it once the game has drawn 300 frames and
 * the screen been handed 300 pictures; found at the next start, that start never got there, so the phone's driver is
 * used and the setting set back (the log says so). The look at Turnip beside a working driver is new to such phones,
 * so gpu-turnip-probe.txt is there while it runs (no look without it): left behind by a crash, Turnip is not looked
 * at again by that version (and the row not offered) until it is deleted or the app updated.
 *
 * In order: NGB_GPU_DRIVER_FILE (below) when it loads and works, then NGB_GPU_DRIVER=system|turnip from env.txt (for
 * testing; the row is not offered), then the above. NGB_TEST_GPU_BOTH=1 (testing) takes a phone's own driver that
 * does not work for one that does, to show the row where only Turnip works; there Phone still starts with Turnip.
 *
 * A driver of the player's own (#324, #326: a newer Turnip, PanVK on a Mali): NGB_GPU_DRIVER_FILE in env.txt names a
 * .so in the drivers folder beside the saves (or gives a full path). Android loads no code from shared storage, so it
 * is copied into the app's own storage first, then loaded as Turnip is, on any GPU. One that does not load or lacks
 * what the renderer needs leaves the choice to the rest (the log says why): a wrong file cannot keep the game from
 * starting, and taking the line out goes back.
 */
#include <dlfcn.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include <adrenotools/driver.h>
#include <SDL.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>


#define TURNIP_LIB "libvulkan_freedreno.so"

/* The folder this library was loaded from: the app's native libraries (libadrenotools' hooks and Turnip) */
static int native_dir(char *out, size_t n)
{
    Dl_info info;
    if (!dladdr((void *)native_dir, &info) || !info.dli_fname)
        return 0;
    snprintf(out, n, "%s", info.dli_fname);
    char *slash = strrchr(out, '/');
    if (!slash)
        return 0;
    slash[1] = 0;
    return 1;
}

/* A device the renderer can use through gipa: 1 one it can; 0 none (or no instance or device at all: *made 0);
 * and *qualcomm when the first is an Adreno, its name in name (VK_MAX_PHYSICAL_DEVICE_NAME_SIZE). The extensions
 * listed and their features on (as instance.c turns them on): a driver may list them and not have them. */
static int usable_device(PFN_vkGetInstanceProcAddr gipa, int *qualcomm, int *made, char *name)
{
    if (made)
        *made = 0;
    if (name)
        *name = 0;
    PFN_vkCreateInstance create = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
    if (!create)
        return 0;
    VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1 };
    VkInstanceCreateInfo ci = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
    VkInstance inst;
    if (create(&ci, NULL, &inst) != VK_SUCCESS)
        return 0;
    PFN_vkDestroyInstance destroy = (PFN_vkDestroyInstance)gipa(inst, "vkDestroyInstance");
    PFN_vkEnumeratePhysicalDevices devices =
        (PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices");
    PFN_vkGetPhysicalDeviceProperties props =
        (PFN_vkGetPhysicalDeviceProperties)gipa(inst, "vkGetPhysicalDeviceProperties");
    PFN_vkEnumerateDeviceExtensionProperties exts =
        (PFN_vkEnumerateDeviceExtensionProperties)gipa(inst, "vkEnumerateDeviceExtensionProperties");
    PFN_vkGetPhysicalDeviceFeatures2 features =
        (PFN_vkGetPhysicalDeviceFeatures2)gipa(inst, "vkGetPhysicalDeviceFeatures2");
    int ok = 0;
    uint32_t n = 1;
    VkPhysicalDevice dev;
    if (devices && props && exts && devices(inst, &n, &dev) >= 0 && n >= 1) {
        VkPhysicalDeviceProperties p;
        props(dev, &p);
        if (made)
            *made = 1;
        if (qualcomm)
            *qualcomm = p.vendorID == 0x5143;
        if (name)
            snprintf(name, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE, "%s", p.deviceName);
        uint32_t k = 0;
        exts(dev, NULL, &k, NULL);
        VkExtensionProperties *e = calloc(k ? k : 1, sizeof *e);
        int dyn = p.apiVersion >= VK_API_VERSION_1_3, sync2 = dyn, push = 0;
        if (e && exts(dev, NULL, &k, e) >= 0)
            for (uint32_t i = 0; i < k; i++) {
                dyn |= !strcmp(e[i].extensionName, "VK_KHR_dynamic_rendering");
                sync2 |= !strcmp(e[i].extensionName, "VK_KHR_synchronization2");
                push |= !strcmp(e[i].extensionName, "VK_KHR_push_descriptor");
            }
        free(e);
        if (dyn && sync2 && features) {   /* (on, not only listed) */
            VkPhysicalDeviceDynamicRenderingFeaturesKHR d = {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR };
            VkPhysicalDeviceSynchronization2FeaturesKHR s = {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR, .pNext = &d };
            VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &s };
            features(dev, &f2);
            dyn = d.dynamicRendering;
            sync2 = s.synchronization2;
        }
        /* (push descriptors not needed -- the renderer binds a set per draw without them, #159 -- but on an Adreno
         * still a reason to take Turnip, which has them) */
        /* (Vulkan 1.1: the least the NV2A model takes) */
        ok = p.apiVersion >= VK_API_VERSION_1_1 && dyn && sync2 && (push || p.vendorID != 0x5143);
        fprintf(stderr, "[GPU] %s: Vulkan %u.%u, %s%s\n", p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion),
                VK_API_VERSION_MINOR(p.apiVersion), ok ? "has what the renderer needs" : "lacks what the renderer needs",
                ok && !push ? " (no push descriptors)" : "");
    }
    if (destroy)
        destroy(inst, NULL);
    return ok;
}

/* The player's driver (NGB_GPU_DRIVER_FILE) copied to dir/name in the app's own storage: 1 when done */
static int own_driver_copy(const char *file, char *dir, size_t dn, char *name, size_t nn)
{
    char from[1024];
    const char *base = getenv("NGB_SAVE_DIR"), *internal = SDL_AndroidGetInternalStoragePath();
    if (file[0] == '/')
        snprintf(from, sizeof from, "%s", file);
    else
        snprintf(from, sizeof from, "%s/drivers/%s", base ? base : ".", file);
    const char *slash = strrchr(from, '/');
    snprintf(name, nn, "%s", slash ? slash + 1 : from);
    if (!*name) {
        fprintf(stderr, "[GPU] own driver: \"%s\" names no file\n", file);
        return 0;
    }
    if (!internal) {
        fprintf(stderr, "[GPU] own driver: no app storage to copy it to\n");
        return 0;
    }
    snprintf(dir, dn, "%s/gpu_driver/", internal);
    if (mkdir(dir, 0700) != 0 && errno != EEXIST) {
        fprintf(stderr, "[GPU] own driver: %s not made (%s)\n", dir, strerror(errno));
        return 0;
    }
    char to[1200];
    snprintf(to, sizeof to, "%s%s", dir, name);
    FILE *in = fopen(from, "rb");
    if (!in) {
        fprintf(stderr, "[GPU] own driver: %s not opened (%s)\n", from, strerror(errno));
        return 0;
    }
    FILE *out = fopen(to, "wb");
    int ok = out != NULL;
    if (!out)
        fprintf(stderr, "[GPU] own driver: %s not made (%s)\n", to, strerror(errno));
    char buf[1 << 16];
    size_t n;
    while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
        ok = fwrite(buf, 1, n, out) == n;
    ok = ok && !ferror(in);
    fclose(in);
    if (out && fclose(out) != 0)
        ok = 0;
    if (!ok)
        fprintf(stderr, "[GPU] own driver: copying %s to %s failed\n", from, to);
    return ok;
}

/* Whether dir+name is loaded in this process (/proc/self/maps) */
static int mapped(const char *dir, const char *name)
{
    char want[1200], line[1600];
    (void)dir;   /* (the end of the path only: the maps give the real one, /data/data for /data/user/0) */
    snprintf(want, sizeof want, "/gpu_driver/%s", name);
    FILE *f = fopen("/proc/self/maps", "r");
    int found = 0;
    while (f && !found && fgets(line, sizeof line, f))
        found = strstr(line, want) != NULL;
    if (f)
        fclose(f);
    return found;
}

/* An Adreno without multiview in hardware (605, 610: #192) has Turnip say Vulkan 1.0 unless told not to keep to the
 * conformance rules, and its only rule kept back is multiview, which neither renderer uses (a Turnip of the player's
 * too; other drivers do not read it). Set once at the start: a setenv while other threads run one too freed the
 * environment twice. */
void ngb_gpu_env_early(void)   /* src/android_main.c, before any thread: setenv is not thread-safe (the audio's) */
{
    const char *tu = getenv("TU_DEBUG");
    char tu_debug[256];
    snprintf(tu_debug, sizeof tu_debug, "%s%snoconform", tu && *tu ? tu : "", tu && *tu ? "," : "");
    setenv("TU_DEBUG", tu_debug, 1);
}

/* The player's driver loaded, or NULL (the log says why) */
static PFN_vkGetInstanceProcAddr own_driver(const char *file)
{
    char hooks[1024], dir[1024], name[256];
    if (!native_dir(hooks, sizeof hooks) || !own_driver_copy(file, dir, sizeof dir, name, sizeof name))
        return NULL;
    void *vk = adrenotools_open_libvulkan(RTLD_NOW, ADRENOTOOLS_DRIVER_CUSTOM, NULL, hooks, dir, name, NULL, NULL);
    PFN_vkGetInstanceProcAddr gipa = vk ? (PFN_vkGetInstanceProcAddr)dlsym(vk, "vkGetInstanceProcAddr") : NULL;
    if (!gipa) {
        const char *e = dlerror();
        fprintf(stderr, "[GPU] own driver %s: %s%s%s\n", name, vk ? "no entry point" : "libadrenotools could not load it",
                e ? ": " : "", e ? e : "");
        return NULL;
    }
    if (!usable_device(gipa, NULL, NULL, NULL)) {
        fprintf(stderr, "[GPU] own driver %s: no device the renderer can use\n", name);
        return NULL;
    }
    /* (libadrenotools falls back to the phone's driver when the file does not load: the device found may be the
     * phone's -- ours only when the copy is in the process) */
    if (!mapped(dir, name)) {
        fprintf(stderr, "[GPU] own driver %s: did not load (the phone's driver answered instead)\n", name);
        return NULL;
    }
    fprintf(stderr, "[GPU] own driver %s\n", name);
    return gipa;
}

/* ---- Graphics > GPU Driver, where both drivers work ---- */

int ngb_pc_setting(int which);                   /* src/ingame_menu.c: 35 GPU Driver, 0 the phone's, 1 Turnip */
void ngb_pc_set_setting(int which, int value);
#pragma weak ngb_pc_setting                      /* (the arcade's programs have no settings: the phone's driver) */
#pragma weak ngb_pc_set_setting

#define START_MARKER "gpu-turnip-start.txt"      /* in the save folder, beside log.txt and env.txt */
#define PROBE_MARKER "gpu-turnip-probe.txt"
#define START_FRAMES 300                         /* the game's frames that prove a Turnip start (5 s at 60) */

static int s_offered;                            /* both work here: the row shown (ngb_gpu_choice_offered) */
static char s_marker[1024];                      /* this start's marker, until START_FRAMES (ngb_gpu_frame) */

static PFN_vkGetInstanceProcAddr choose(void);
static pthread_once_t s_once = PTHREAD_ONCE_INIT;
static PFN_vkGetInstanceProcAddr s_choice;
static void decide(void)
{
    s_choice = choose();
}

/* Graphics > GPU Driver shown (src/pc_menu.c, src/pause_tab.c, as the game's thread makes the menus): the choice
 * made here if the GPU's thread has not made it yet, or waited for */
int ngb_gpu_choice_offered(void)
{
    pthread_once(&s_once, decide);
    return s_offered;
}

/* The path of a file in the save folder: 0 when there is none */
static int save_file(char *out, size_t n, const char *name)
{
    const char *base = getenv("NGB_SAVE_DIR");
    if (!base || !*base)
        return 0;
    snprintf(out, n, "%s/%s", base, name);
    return 1;
}

static int marker_write(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return 0;
    int ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}

unsigned nv2a_present_count(void);   /* xboxrecomp's present_sdl.c: pictures the window was handed */

/* Each frame the game draws (src/android_main.c's ngb_android_frame): after START_FRAMES, and as many pictures
 * handed to the screen (the game's frames alone go on with a GPU thread stuck in the driver), the Turnip start
 * chosen in GPU Driver has shown the game, its marker goes */
void ngb_gpu_frame(void)
{
    static int frames;
    if (!s_marker[0] || ++frames < START_FRAMES || nv2a_present_count() < START_FRAMES)
        return;
    if (remove(s_marker) != 0 && errno != ENOENT)
        fprintf(stderr, "[GPU] %s not removed (%s)\n", s_marker, strerror(errno));
    else
        fprintf(stderr, "[GPU] Turnip showed the game: its start marker removed\n");
    s_marker[0] = 0;
}

/* The bundled Turnip loaded and finding a device the renderer can use, or NULL; that device's name in name */
static PFN_vkGetInstanceProcAddr turnip_load(char *name)
{
    char dir[1024];
    if (!native_dir(dir, sizeof dir))
        return NULL;
    void *vk = adrenotools_open_libvulkan(RTLD_NOW, ADRENOTOOLS_DRIVER_CUSTOM, NULL, dir, dir, TURNIP_LIB, NULL, NULL);
    PFN_vkGetInstanceProcAddr gipa = vk ? (PFN_vkGetInstanceProcAddr)dlsym(vk, "vkGetInstanceProcAddr") : NULL;
    return gipa && usable_device(gipa, NULL, NULL, name) ? gipa : NULL;
}

/* Turnip, looked at beside a phone's own driver that works: its loader when it works too, else NULL. Until now
 * such a phone never loaded it, so a look that never ends (Turnip crashing on an Adreno it does not know) is
 * remembered by PROBE_MARKER, left behind: not tried again while it is there (deleting it tries again). */
static PFN_vkGetInstanceProcAddr turnip_probe(void)
{
    char marker[1024], name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE], seen[64] = "";
    /* the marker names the version that left it: a newer one (another Turnip, perhaps) tries again */
    static const char note[] = NGB_VERSION ": a look at Turnip beside the phone's own Vulkan driver did not finish: "
                               "while this file is here it is not tried again by this version (no Graphics > GPU "
                               "Driver). Delete it to try again.\n";
    if (!save_file(marker, sizeof marker, PROBE_MARKER)) {
        fprintf(stderr, "[GPU] no save folder for the look at Turnip's marker: Turnip not looked at\n");
        return NULL;
    }
    FILE *old = fopen(marker, "r");
    if (old) {
        if (!fgets(seen, sizeof seen, old))
            seen[0] = 0;
        fclose(old);
        if (!strncmp(seen, NGB_VERSION ":", strlen(NGB_VERSION ":"))) {
            fprintf(stderr, "[GPU] a look at Turnip did not finish before (%s there): not tried again\n", PROBE_MARKER);
            return NULL;
        }
    }
    if (!marker_write(marker, note)) {   /* (unprotected, a look that crashed would crash every start) */
        fprintf(stderr, "[GPU] %s could not be written: Turnip not looked at\n", PROBE_MARKER);
        return NULL;
    }
    PFN_vkGetInstanceProcAddr gipa = turnip_load(name);
    remove(marker);
    /* (libadrenotools falls back to the phone's driver when Turnip does not load: Turnip's devices are named so) */
    if (gipa && strncmp(name, "Turnip", 6)) {
        fprintf(stderr, "[GPU] Turnip did not load (the phone's driver answered instead)\n");
        return NULL;
    }
    return gipa;
}

/* Both drivers work: GPU Driver's choice. A Turnip start leaves START_MARKER until the game has drawn START_FRAMES;
 * found at the next start (choose), that start never got there and the phone's driver is used. */
static PFN_vkGetInstanceProcAddr chosen(PFN_vkGetInstanceProcAddr turnip, int pretend)
{
    s_offered = 1;
    if (!ngb_pc_setting || ngb_pc_setting(35) != 1) {
        if (pretend) {   /* (NGB_TEST_GPU_BOTH: the phone's would not start the game) */
            fprintf(stderr, "[GPU] GPU Driver: Phone; test: it lacks what the renderer needs, Turnip all the same\n");
            return turnip;
        }
        fprintf(stderr, "[GPU] the system's driver (GPU Driver: Phone; Turnip works here too)\n");
        return NULL;
    }
    char marker[1024];
    if (!save_file(marker, sizeof marker, START_MARKER) ||
        !marker_write(marker, "A start with Turnip (Graphics > GPU Driver) that has not yet shown the game. Found at "
                              "the next start, the phone's own driver is used and GPU Driver set back to Phone.\n")) {
        fprintf(stderr, "[GPU] GPU Driver: Turnip, but no start marker could be written: the system's driver\n");
        return pretend ? turnip : NULL;
    }
    snprintf(s_marker, sizeof s_marker, "%s", marker);
    fprintf(stderr, "[GPU] Turnip (GPU Driver: Turnip; the phone's driver works too)\n");
    return turnip;
}

/* The loader the GPU emulation starts Vulkan with (xboxrecomp's instance.c), NULL the system's: made once */
PFN_vkGetInstanceProcAddr nv2a_vk_custom_loader(void)
{
    pthread_once(&s_once, decide);
    return s_choice;
}

/* The driver, in order:
 * NGB_GPU_DRIVER_FILE when it loads and works; NGB_GPU_DRIVER=system|turnip; then the system's driver when it works
 * and is not an Adreno's, Turnip when the system's does not work, and where both work GPU Driver's choice. The row is
 * offered only in that last case. */
static PFN_vkGetInstanceProcAddr choose(void)
{
    char marker[1024];
    if (ngb_pc_set_setting && save_file(marker, sizeof marker, START_MARKER) && access(marker, F_OK) == 0) {
        fprintf(stderr, "[GPU] the last start with Turnip (GPU Driver) did not get to show the game: GPU Driver set "
                        "back to Phone\n");
        remove(marker);
        ngb_pc_set_setting(35, 0);
    }
    const char *own = getenv("NGB_GPU_DRIVER_FILE");
    if (own && *own) {
        PFN_vkGetInstanceProcAddr gipa = own_driver(own);
        if (gipa)
            return gipa;
        fprintf(stderr, "[GPU] own driver not used: the usual choice\n");
    }
    int mode = 0;   /* 0 Auto, 1 System, 2 Turnip */
    const char *env = getenv("NGB_GPU_DRIVER");
    if (env && !strcmp(env, "system"))
        mode = 1;
    else if (env && !strcmp(env, "turnip"))
        mode = 2;
    if (mode == 1)
        return NULL;
    if (mode == 0) {   /* Auto: the system's driver first */
        void *sys = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        PFN_vkGetInstanceProcAddr gipa = sys ? (PFN_vkGetInstanceProcAddr)dlsym(sys, "vkGetInstanceProcAddr") : NULL;
        int qualcomm = 0, made = 0, ok = gipa ? usable_device(gipa, &qualcomm, &made, NULL) : 0;
        /* (no device from the system's at all: an Adreno's broken driver as likely as not -- Turnip tried, it
         * falls back by itself; an Adreno has its kernel driver's node) */
        if (!made)
            qualcomm = access("/dev/kgsl-3d0", F_OK) == 0;
        /* NGB_TEST_GPU_BOTH=1 (testing): the system's taken for working, to see GPU Driver on a phone where only
         * Turnip works; its Phone still starts with Turnip */
        const char *test = getenv("NGB_TEST_GPU_BOTH");
        int pretend = !ok && qualcomm && test && *test == '1';
        if (!qualcomm) {
            fprintf(stderr, "[GPU] the system's driver%s\n", ok ? "" : " (not an Adreno: Turnip cannot help)");
            return NULL;
        }
        if (ok || pretend) {   /* an Adreno whose own driver works: Turnip looked at too, for GPU Driver */
            PFN_vkGetInstanceProcAddr turnip = turnip_probe();
            if (turnip)
                return chosen(turnip, pretend);
            if (ok) {
                fprintf(stderr, "[GPU] the system's driver (Turnip does not work here)\n");
                return NULL;
            }
        }
    }
    char name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE];
    PFN_vkGetInstanceProcAddr gipa = turnip_load(name);
    if (!gipa) {
        fprintf(stderr, "[GPU] Turnip could not be used here: the system's driver\n");
        return NULL;
    }
    fprintf(stderr, "[GPU] Turnip (Mesa's driver for Adreno)\n");
    return gipa;
}
