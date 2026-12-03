/*
 * Android: which Vulkan driver the game draws with. The phone's own, or Turnip -- Mesa's open driver for Qualcomm's
 * Adreno GPUs, built from Mesa's source and shipped in the APK (packaging/android/build.sh) -- loaded through
 * libadrenotools, which has the system's Vulkan loader load it for this app alone. Many Adreno 6xx phones' own
 * drivers stop at Vulkan 1.1 without the dynamic rendering and synchronization2 the renderer needs (#87); Turnip
 * has them.
 *
 * Turnip only on an Adreno whose own driver lacks those -- found by a look at the system's driver first, an
 * instance made and let go (NGB_GPU_DRIVER=system|turnip forces one, for testing). There is no setting: a choice of
 * the system's driver on such a phone kept the game from starting, the menu to change it back with included (#151). Turnip finding no GPU it knows (an Adreno too new or too old for it) falls back to the
 * system's. The GPU emulation asks here before it starts Vulkan (xboxrecomp's instance.c, nv2a_vk_custom_loader).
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
 * and *qualcomm when the first is an Adreno. The extensions listed and their features on (as instance.c turns
 * them on): a driver may list them and not have them. */
static int usable_device(PFN_vkGetInstanceProcAddr gipa, int *qualcomm, int *made)
{
    if (made)
        *made = 0;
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
    if (!usable_device(gipa, NULL, NULL)) {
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

PFN_vkGetInstanceProcAddr nv2a_vk_custom_loader(void)
{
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
        int qualcomm = 0, made = 0, ok = gipa ? usable_device(gipa, &qualcomm, &made) : 0;
        /* (no device from the system's at all: an Adreno's broken driver as likely as not -- Turnip tried, it
         * falls back by itself; an Adreno has its kernel driver's node) */
        if (!made)
            qualcomm = access("/dev/kgsl-3d0", F_OK) == 0;
        if (ok || !qualcomm) {
            fprintf(stderr, "[GPU] the system's driver%s\n", ok ? "" : " (not an Adreno: Turnip cannot help)");
            return NULL;
        }
    }
    char dir[1024];
    if (!native_dir(dir, sizeof dir))
        return NULL;
    void *vk = adrenotools_open_libvulkan(RTLD_NOW, ADRENOTOOLS_DRIVER_CUSTOM, NULL, dir, dir, TURNIP_LIB, NULL, NULL);
    PFN_vkGetInstanceProcAddr gipa = vk ? (PFN_vkGetInstanceProcAddr)dlsym(vk, "vkGetInstanceProcAddr") : NULL;
    if (!gipa || !usable_device(gipa, NULL, NULL)) {
        fprintf(stderr, "[GPU] Turnip could not be used here: the system's driver\n");
        return NULL;
    }
    fprintf(stderr, "[GPU] Turnip (Mesa's driver for Adreno)\n");
    return gipa;
}
