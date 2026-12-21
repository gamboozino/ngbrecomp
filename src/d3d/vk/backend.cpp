// The renderer on Vulkan (docs/renderer.md): the state the title handed Direct3D (gpu/state.h)
// drawn with shaders gpu/shaders.cpp writes. Modelled on SCDA-XBERecomp's gpu/d3d12.cpp (see
// NOTICE), without its Splinter Cell specifics (HDR, ambient occlusion, SMAA).
//
// Everything runs on the calling (game) thread and is submitted in one command buffer per frame,
// waited for at Present. Render targets live on the GPU, keyed by their guest memory; textures
// are decoded from guest memory and kept while their bytes are the same.
//
// NGB_D3D_DUMP=dir writes each presented frame (and NGB_D3D_DUMP_FROM=n, NGB_D3D_DUMP_COUNT=n
// choose which) as dir/frame_NNNNN.ppm.
#include "vk/backend_internal.h"

namespace gpu::vk_internal {

// This frame's draws into display-sized targets, all and 3D (src/pc_menu.c: a frame of next to no 3D is a
// 2D screen, which the game draws in its widescreen mode)
extern "C" {
int ngb_frame_draws = 0, ngb_frame_3d_draws = 0;
// the last presented frame's verdict, for the title's thread when a render thread draws (the counts above are
// then a frame the title has already moved past, part drawn): 1 a 2D screen
int ngb_frame_done_2d = 0;
// F7 (src/ingame_menu.c): record the next frames -- each a small picture, and every draw a line -- to
// ~/ngb-trace-<n>/, for a glitch that has to be caught in play
volatile int ngb_trace_request;
}
int g_step_frame = -1;

// a texture's top level to dir: DDS for DXT, PPM for BGRA8 (alpha dropped); name_or_null: tex_<addr>_<w>x<h>
void DumpTexture(const TextureDesc& d, const FormatInfo& fi, const uint8_t* guest, const uint32_t* palette,
                 const char* dir, const char* name) {
    std::vector<uint8_t> blk;
    uint32_t pitch0 = 0;
    DecodeLevel(d, 0, 0, guest, palette, blk, pitch0);
    char path[512], base[128];
    if (!name) {
        std::snprintf(base, sizeof(base), "tex_%08X_%ux%u", d.data, d.width, d.height);
        name = base;
    }
    if (fi.host == Host::BC1 || fi.host == Host::BC3 || fi.host == Host::BC2) {
        std::snprintf(path, sizeof(path), "%s/%s.dds", dir, name);
        if (FILE* f = std::fopen(path, "wb")) {
            uint32_t h[32] = {};
            h[0] = 0x20534444;  // "DDS "
            h[1] = 124;
            h[2] = 0x1007;
            h[3] = d.height;
            h[4] = d.width;
            h[5] = uint32_t(blk.size());
            h[19] = 32;
            h[20] = 4;
            h[21] = fi.host == Host::BC1 ? 0x31545844 : fi.host == Host::BC2 ? 0x33545844 : 0x35545844;
            h[27] = 0x1000;
            std::fwrite(h, 4, 32, f);
            std::fwrite(blk.data(), 1, blk.size(), f);
            std::fclose(f);
        }
    } else if (fi.host == Host::BGRA8 && blk.size() >= size_t(d.width) * d.height * 4) {
        std::snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
        if (FILE* f = std::fopen(path, "wb")) {
            std::fprintf(f, "P6\n%u %u\n255\n", d.width, d.height);
            for (uint32_t i = 0; i < d.width * d.height; i++) {
                uint8_t rgb[3] = {blk[i * 4 + 2], blk[i * 4 + 1], blk[i * 4]};
                std::fwrite(rgb, 1, 3, f);
            }
            std::fclose(f);
        }
    }
}

bool VulkanBackend::CreateInstance() {
    if (volkGetInstanceVersion() == 0 && volkInitialize() != VK_SUCCESS) return false;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Ninja Gaiden Black (Direct3D renderer)";
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
#ifdef __APPLE__
    const char *extensions[] = {VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME};
    ci.enabledExtensionCount = 1;
    ci.ppEnabledExtensionNames = extensions;
    ci.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
    VKCHECK(vkCreateInstance(&ci, nullptr, &inst_));
    // the instance functions: shared with the NV2A renderer's when it has loaded them (loader
    // trampolines, good for either instance), else ours
    if (!volkGetLoadedInstance()) volkLoadInstanceOnly(inst_);
    return true;
}

bool VulkanBackend::CreateDevice() {
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst_, &n, nullptr);
    std::vector<VkPhysicalDevice> devs(n);
    vkEnumeratePhysicalDevices(inst_, &n, devs.data());
    for (VkPhysicalDevice p : devs) {
        VkPhysicalDeviceProperties pr;
        vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.apiVersion < VK_API_VERSION_1_3) continue;
        if (!phys_ || pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) phys_ = p;
    }
    if (!phys_) {
        std::fprintf(stderr, "[D3D] vulkan: no Vulkan 1.3 device\n");
        return false;
    }
    uint32_t qn = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(phys_, &qn, nullptr);
    std::vector<VkQueueFamilyProperties> qf(qn);
    vkGetPhysicalDeviceQueueFamilyProperties(phys_, &qn, qf.data());
    for (uint32_t i = 0; i < qn; i++)
        if (qf[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            qfam_ = i;
            break;
        }
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = qfam_;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = VK_TRUE;
    f13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f13;
    f2.features.samplerAnisotropy = VK_TRUE;
    {
        VkPhysicalDeviceFeatures have;
        vkGetPhysicalDeviceFeatures(phys_, &have);
        f2.features.fillModeNonSolid = have.fillModeNonSolid;
        f2.features.textureCompressionBC = have.textureCompressionBC;
        f2.features.wideLines = have.wideLines;
        f2.features.largePoints = have.largePoints;
    }
    const char* exts[] = {VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME,
#ifdef __APPLE__
                          "VK_KHR_portability_subset",
#endif
    };
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &f2;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = sizeof(exts) / sizeof(exts[0]);
    dci.ppEnabledExtensionNames = exts;
    VKCHECK(vkCreateDevice(phys_, &dci, nullptr, &dev_));
    volkLoadDeviceTable(&d_, dev_);
    d_.vkGetDeviceQueue(dev_, qfam_, 0, &queue_);
    return FinishDevice();
}

bool VulkanBackend::AdoptDevice(const nv2a_vk_shared& sh) {
    if (volkGetInstanceVersion() == 0 && volkInitialize() != VK_SUCCESS) return false;
    inst_ = sh.instance;
    phys_ = sh.physical_device;
    dev_ = sh.device;
    api_version_ = sh.api_version ? sh.api_version : VK_API_VERSION_1_3;
    qfam_ = sh.queue_family;
    queue_ = sh.queue;
    push_ = sh.push_descriptor;
    if (!volkGetLoadedInstance()) volkLoadInstanceOnly(inst_);
    volkLoadDeviceTable(&d_, dev_);
    // a driver short of 1.3 (Adreno 6xx's): the same functions from the extensions the NV2A renderer enabled
    // (whatever it gives for the core names: they are not its to give below 1.3)
    if (api_version_ < VK_API_VERSION_1_3) {
        d_.vkCmdBeginRendering = d_.vkCmdBeginRenderingKHR;
        d_.vkCmdEndRendering = d_.vkCmdEndRenderingKHR;
        d_.vkCmdPipelineBarrier2 = d_.vkCmdPipelineBarrier2KHR;
    }
    shared_ = true;
    return FinishDevice();
}

bool VulkanBackend::FinishDevice() {
    VmaAllocatorCreateInfo ai{};
    ai.physicalDevice = phys_;
    ai.device = dev_;
    ai.instance = inst_;
    // the version the device was made for: an older driver's is below 1.3 (its 1.3 parts extensions: AdoptDevice)
    ai.vulkanApiVersion = api_version_;
    VmaVulkanFunctions fns{};
    VKCHECK(vmaImportVulkanFunctionsFromVolk(&ai, &fns));
    ai.pVulkanFunctions = &fns;
    VKCHECK(vmaCreateAllocator(&ai, &vma_));

    // 24-bit depth, as the console has, where the device has it (Nvidia); else float (AMD). 0.9.17 gave
    // Nvidia float depth too, for the shadow blotches of #29: they stayed, and second passes over a drawn
    // surface came out flickering or missing on Nvidia (#51, #53). NGB_D3D_DEPTH32=1: float, to compare.
    VkFormatProperties fp;
    bool d32 = std::getenv("NGB_D3D_DEPTH32") != nullptr;
    vkGetPhysicalDeviceFormatProperties(phys_, VK_FORMAT_D24_UNORM_S8_UINT, &fp);
    ds_format_ = !d32 && (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
                     ? VK_FORMAT_D24_UNORM_S8_UINT : VK_FORMAT_D32_SFLOAT_S8_UINT;
    std::fprintf(stderr, "[D3D] depth: %s\n", ds_format_ == VK_FORMAT_D32_SFLOAT_S8_UINT ? "32-bit float" : "24-bit");
    VkPhysicalDeviceProperties pr;
    vkGetPhysicalDeviceProperties(phys_, &pr);
    ringAlign_ = std::max<VkDeviceSize>(pr.limits.minUniformBufferOffsetAlignment, 16);
    VkPhysicalDeviceFeatures feat;
    vkGetPhysicalDeviceFeatures(phys_, &feat);   // both devices enable it when it is there
    anisotropy_ = feat.samplerAnisotropy == VK_TRUE;
    bc_ = feat.textureCompressionBC == VK_TRUE;
    if (!bc_) std::fprintf(stderr, "[D3D] no DXT on this GPU: decoded to BGRA as they are made\n");
    wide_lines_ = feat.wideLines == VK_TRUE;
    line_max_ = pr.limits.lineWidthRange[1];
    point_max_ = feat.largePoints == VK_TRUE ? pr.limits.pointSizeRange[1] : 1.0f;
    lod_bias_max_ = pr.limits.maxSamplerLodBias;
    image_max_ = pr.limits.maxImageDimension2D;
    ms_counts_ = pr.limits.framebufferColorSampleCounts & pr.limits.framebufferDepthSampleCounts &
                 pr.limits.framebufferStencilSampleCounts;
    ReadQuality();
    std::fprintf(stderr, "[D3D] vulkan: %s%s\n", pr.deviceName, shared_ ? " (the NV2A renderer's device)" : "");
    return true;
}

void VulkanBackend::ReadQuality() {
    int msaa = 1;
    nv2a_quality_get(&scale_, &aniso_level_, &shadow_, &msaa);
    while (msaa > 1 && !(ms_counts_ & uint32_t(msaa))) msaa /= 2;   // the most the device has
    msaa_ = msaa;
    // a new anti-aliasing setting: its pipelines made in the background once the startup ones are
    if (prewarm_done_ && warmed_samples_ != uint32_t(msaa)) {
        if (!warmed_samples_) {
            warmed_samples_ = uint32_t(msaa);   // the startup warm-up did this one
        } else {
            warmed_samples_ = uint32_t(msaa);
            warm_want_ = uint32_t(msaa);
            if (prewarm_.joinable()) prewarm_.join();
            prewarm_ = std::thread([this, msaa] { WarmSamples(uint32_t(msaa)); });
        }
    }
    static const char* scale_env = std::getenv("NGB_D3D_SCALE");
    static const char* flip_env = std::getenv("NGB_D3D_QUALITY_FLIP");
    if (const char* e = scale_env) scale_ = std::clamp(std::atoi(e), 1, 10);   // debugging
    if (const char* e = flip_env) {   // testing: MSAA and scale changing every n s
        static uint32_t start = presents_;
        uint32_t n = uint32_t(std::max(1, std::atoi(e)) * 60), k = (presents_ - start) / n;
        if (k & 1) {
            msaa_ = (ms_counts_ & 4) ? 4 : 1;
            scale_ = 3;
        }
    }
}

void VulkanBackend::QueueSubmit(const VkSubmitInfo& si, VkFence fence) {
    if (shared_) nv2a_vk_queue_lock();
    d_.vkQueueSubmit(queue_, 1, &si, fence);
    if (shared_) nv2a_vk_queue_unlock();
}

bool VulkanBackend::Init(uint32_t, uint32_t) {
    const char* mode = std::getenv("NGB_RENDERER");
    if (mode && !std::strcmp(mode, "d3d")) {
        nv2a_vk_shared sh{};
        int st = nv2a_vk_share(&sh);
        if (st == 0) {
            g_init_retry = true;   // the NV2A renderer is still starting
            return false;
        }
        if (st == 1 && sh.features13) {
            if (!AdoptDevice(sh)) return false;
            // the NV2A renderer keeps executing the pushbuffer (the title's fences, flips and
            // vertical blanks come from it) but no longer draws; NGB_D3D_KEEP_NV2A=1 keeps it
            // drawing (unseen) for comparisons
            if (!std::getenv("NGB_D3D_KEEP_NV2A")) nv2a_vk_set_draws_off(true);
        } else {
            ngb_renderer_fatal(st == 1 ? "The GPU's Vulkan driver has no dynamic rendering or synchronization2 "
                                         "(Vulkan 1.3's, or as extensions)."
                                       : "No Vulkan device could be used.");
        }
    }
    if (!shared_ && (!CreateInstance() || !CreateDevice())) return false;

    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = qfam_;
    VKCHECK(d_.vkCreateCommandPool(dev_, &pci, nullptr, &pool_));
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = pool_;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 2;
    VKCHECK(d_.vkAllocateCommandBuffers(dev_, &cai, cmds_));
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VKCHECK(d_.vkCreateFence(dev_, &fci, nullptr, &fences_[0]));
    VKCHECK(d_.vkCreateFence(dev_, &fci, nullptr, &fences_[1]));
    cmd_ = cmds_[0];
    fence_ = fences_[0];

    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = kRingSize;
    bci.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    // Every draw's vertices, indices and constants are copied in here (6-20 MB a frame in a busy scene). On a
    // discrete card VMA's choice is the CPU's window into video memory, written over PCIe: without Resizable BAR
    // that copy ran at 0.4 GB/s on an RTX 30-series under Windows, against 28 GB/s into cached system memory,
    // and busy scenes went to slow motion (#342). There the ring is cached system memory, which the GPU reads
    // once per draw over PCIe; it must stay coherent, the ring is never flushed. Phones and integrated GPUs keep
    // VMA's choice (system memory either way). NGB_D3D_RING=host asks for system memory on any GPU, any other
    // value keeps VMA's choice, for comparing.
    const char* ring_env = std::getenv("NGB_D3D_RING");
    VkPhysicalDeviceProperties dp;
    vkGetPhysicalDeviceProperties(phys_, &dp);
    bool ring_host = ring_env ? !std::strcmp(ring_env, "host") : dp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    if (ring_host) {
        aci.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
        aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
        aci.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        aci.preferredFlags = VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
        // (VMA does not keep a random-access, host-preferred request out of video memory: a driver listing a
        // cached window of it first would get it. Only system memory types are offered.)
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(phys_, &mp);
        for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
            if (!(mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) aci.memoryTypeBits |= 1u << i;
    }
    VmaAllocationInfo info;
    if (vmaCreateBuffer(vma_, &bci, &aci, &ring_, &ring_mem_, &info) != VK_SUCCESS) {
        aci.usage = VMA_MEMORY_USAGE_AUTO;   // (no such memory: VMA's own choice, as before)
        aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
        aci.requiredFlags = aci.preferredFlags = 0;
        aci.memoryTypeBits = 0;
        VKCHECK(vmaCreateBuffer(vma_, &bci, &aci, &ring_, &ring_mem_, &info));
    }
    ring_cpu_ = static_cast<uint8_t*>(info.pMappedData);
    {
        VkMemoryPropertyFlags mf = 0;
        vmaGetAllocationMemoryProperties(vma_, ring_mem_, &mf);
        std::fprintf(stderr, "[D3D] upload ring: memory type %u, %s%s\n", info.memoryType,
                     (mf & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) ? "video memory" : "system memory",
                     (mf & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) ? ", cached" : "");
    }

    // set 0: VC, DC, four textures, four samplers; pushed per draw
    VkDescriptorSetLayoutBinding b[10] = {};
    for (int i = 0; i < 10; i++) {
        b[i].binding = uint32_t(i);
        b[i].descriptorCount = 1;
        b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        b[i].descriptorType = i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
                              : i < 6 ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLER;
    }
    VkDescriptorSetLayoutCreateInfo lci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    if (std::getenv("NGB_D3D_NO_PUSH")) push_ = false;
    if (!push_) std::fprintf(stderr, "[D3D] no push descriptors: a descriptor set per draw\n");
    lci.flags = push_ ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR : 0;
    lci.bindingCount = 10;
    lci.pBindings = b;
    VKCHECK(d_.vkCreateDescriptorSetLayout(dev_, &lci, nullptr, &set_layout_));
    VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    plci.setLayoutCount = 1;
    plci.pSetLayouts = &set_layout_;
    VKCHECK(d_.vkCreatePipelineLayout(dev_, &plci, nullptr, &pipe_layout_));

    // stand-ins for stages without a texture, of each kind
    VkImageUsageFlags u = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (!CreateImage(null2d_, kColorFormat, 1, 1, 1, 1, false, false, u) ||
        !CreateImage(nullcube_, kColorFormat, 1, 1, 6, 1, false, true, u) ||
        !CreateImage(null3d_, kColorFormat, 1, 1, 1, 1, false, false, u))
        return false;

    stats_ = std::getenv("NGB_D3D_STATS") != nullptr;
    if (const char* e = std::getenv("NGB_D3D_DUMP")) {
        dump_dir_ = e;
        dump_from_ = std::getenv("NGB_D3D_DUMP_FROM") ? uint32_t(std::atoi(std::getenv("NGB_D3D_DUMP_FROM"))) : 0;
        dump_count_ = std::getenv("NGB_D3D_DUMP_COUNT") ? uint32_t(std::atoi(std::getenv("NGB_D3D_DUMP_COUNT"))) : 1u << 30;
    }
    VkQueryPoolCreateInfo qci{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qci.queryType = VK_QUERY_TYPE_OCCLUSION;
    qci.queryCount = kVisQueries;
    for (auto& p : vis_pool_)
        if (d_.vkCreateQueryPool(dev_, &qci, nullptr, &p) != VK_SUCCESS) p = VK_NULL_HANDLE;
    if (stats_) {
        uint32_t qn = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(phys_, &qn, nullptr);
        std::vector<VkQueueFamilyProperties> qf(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(phys_, &qn, qf.data());
        VkPhysicalDeviceProperties tp;
        vkGetPhysicalDeviceProperties(phys_, &tp);
        if (qfam_ < qn && qf[qfam_].timestampValidBits) {
            ts_period_ns_ = tp.limits.timestampPeriod;
            VkQueryPoolCreateInfo tci{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
            tci.queryType = VK_QUERY_TYPE_TIMESTAMP;
            tci.queryCount = 2;
            for (auto& p : ts_pool_)
                if (d_.vkCreateQueryPool(dev_, &tci, nullptr, &p) != VK_SUCCESS) p = VK_NULL_HANDLE;
        }
    }
    Begin();
    Barrier(null2d_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(nullcube_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(null3d_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CacheOpen();
    return true;
}

VulkanBackend::~VulkanBackend() {
    stop_ = true;
    if (prewarm_.joinable()) prewarm_.join();
    {
        std::lock_guard<std::mutex> g(job_mu_);
        job_cv_.notify_all();
    }
    if (compiler_.joinable()) compiler_.join();
    if (saver_.joinable()) saver_.join();
    CacheSavePipelines();
    if (shared_) {
        nv2a_vk_set_draws_off(false);
        held_ = nullptr;
        nv2a_present_set_external(VK_NULL_HANDLE, 0, 0);
        nv2a_vk_queue_lock();
        d_.vkDeviceWaitIdle(dev_);
        nv2a_vk_queue_unlock();
    } else if (dev_) {
        d_.vkDeviceWaitIdle(dev_);
    }
    if (dev_) {   // (the shared device outlives this backend: its query pools go with it)
        for (int i = 0; i < 2; i++) {
            if (vis_pool_[i]) d_.vkDestroyQueryPool(dev_, vis_pool_[i], nullptr);
            if (ts_pool_[i]) d_.vkDestroyQueryPool(dev_, ts_pool_[i], nullptr);
            vis_pool_[i] = ts_pool_[i] = VK_NULL_HANDLE;
        }
    }
    if (dev_) {
        for (auto& image:continuous_glow_) DestroyImage(image);
        for (auto& image:glow_soft_) DestroyImage(image);
        DestroyImage(glow_avg_);
        DestroyImage(quick_background_);
        DestroyImage(fps_layer_);
        DestroyImage(version_layer_);
        DestroyImage(crosshair_layer_);
        DestroyImage(quick_blur_);
        DestroyImage(quick_soft_);
        for (auto& image : quick_mip_) DestroyImage(image);
        DestroyImage(quick_full_);
        if (glow_soft_sampler_) d_.vkDestroySampler(dev_,glow_soft_sampler_,nullptr);
        for (auto& pools : set_pools_)
            for (VkDescriptorPool p : pools) d_.vkDestroyDescriptorPool(dev_, p, nullptr);
    }
}

// False when no set could be had (memory exhausted): the caller's draw is left out, not made with nothing bound
bool VulkanBackend::PushSet(uint32_t n, const VkWriteDescriptorSet* w) {
    if (push_) {
        d_.vkCmdPushDescriptorSetKHR(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_layout_, 0, n, w);
        return true;
    }
    constexpr uint32_t kSets = 1024;   // a pool's sets: a frame draws a few hundred; another pool past them
    auto& pools = set_pools_[slot_];
    size_t& at = set_pool_at_[slot_];
    VkDescriptorSet set = VK_NULL_HANDLE;
    for (;; at++) {
        bool fresh = at == pools.size();
        if (fresh) {
            VkDescriptorPoolSize sz[3] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 * kSets},
                                          {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4 * kSets},
                                          {VK_DESCRIPTOR_TYPE_SAMPLER, 4 * kSets}};
            VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
            ci.maxSets = kSets;
            ci.poolSizeCount = 3;
            ci.pPoolSizes = sz;
            VkDescriptorPool p = VK_NULL_HANDLE;
            if (d_.vkCreateDescriptorPool(dev_, &ci, nullptr, &p) != VK_SUCCESS) return false;
            pools.push_back(p);
        }
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pools[at];
        ai.descriptorSetCount = 1;
        ai.pSetLayouts = &set_layout_;
        VkResult r = d_.vkAllocateDescriptorSets(dev_, &ai, &set);
        if (r == VK_SUCCESS) break;
        if (fresh) return false;   // (a new pool failed too; a full one may say out of memory: the spec allows it)
    }
    VkWriteDescriptorSet c[10];
    n = std::min(n, 10u);
    for (uint32_t i = 0; i < n; i++) {
        c[i] = w[i];
        c[i].dstSet = set;
    }
    d_.vkUpdateDescriptorSets(dev_, n, c, 0, nullptr);
    d_.vkCmdBindDescriptorSets(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_layout_, 0, 1, &set, 0, nullptr);
    return true;
}

// The slot's sets let go: its commands are done with them
void VulkanBackend::ResetSets(int slot) {
    for (VkDescriptorPool p : set_pools_[slot]) d_.vkResetDescriptorPool(dev_, p, 0);
    set_pool_at_[slot] = 0;
}

void VulkanBackend::Begin() {
    if (recording_) return;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    d_.vkBeginCommandBuffer(cmd_, &bi);
    recording_ = true;
    if (vis_pool_[slot_]) d_.vkCmdResetQueryPool(cmd_, vis_pool_[slot_], 0, kVisQueries);
    if (ts_pool_[slot_]) {
        d_.vkCmdResetQueryPool(cmd_, ts_pool_[slot_], 0, 2);
        d_.vkCmdWriteTimestamp(cmd_, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, ts_pool_[slot_], 0);
        ts_written_[slot_] = true;
    }
}

// Everything recorded so far, done: the slot's commands submitted and waited for, and the other
// slot's frame too (for a caller about to destroy or read back what they used).
void VulkanBackend::Submit() {
    if (!recording_) return;
    EndRendering();
    TsEnd();
    d_.vkEndCommandBuffer(cmd_);
    auto sync_t0 = stats_ ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    d_.vkResetFences(dev_, 1, &fence_);
    SubmitWith(fence_);
    d_.vkWaitForFences(dev_, 1, &fence_, VK_TRUE, UINT64_MAX);
    if (submitted_[slot_ ^ 1]) {
        d_.vkWaitForFences(dev_, 1, &fences_[slot_ ^ 1], VK_TRUE, UINT64_MAX);
        submitted_[slot_ ^ 1] = false;
        VisResults(slot_ ^ 1);
    }
    submitted_[slot_] = false;
    VisResults(slot_);
    if (stats_) {
        syncs_++;
        sync_us_ += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - sync_t0).count());
    }
    d_.vkResetCommandBuffer(cmd_, 0);
    if (cmd_ != cmds_[slot_]) {   // split this frame: all of the slot's buffers are done, its own one goes on
        cmd_ = cmds_[slot_];
        d_.vkResetCommandBuffer(cmd_, 0);
    }
    for (size_t i = 0; i < extra_at_[slot_]; i++) d_.vkResetCommandBuffer(extra_[slot_][i], 0);
    extra_at_[slot_] = 0;
    ResetSets(slot_);
    if (!submitted_[slot_ ^ 1]) ResetSets(slot_ ^ 1);
    recording_ = false;
    ring_pos_ = 0;
    ring_epoch_++;
    Begin();
}

// The commands recorded so far ended and set aside, the rest recorded into another of the slot's buffers; all
// go to the GPU together, in order, at the next submit. Turnip (Adreno) read a picture drawn earlier in the same
// command buffer as it was before (the water's screen copy black, #234 #235) whatever the barriers; a command
// buffer boundary between the two set it right.
void VulkanBackend::SplitCommands() {
    if (!recording_) return;
    EndRendering();
    VkCommandBuffer next;
    if (extra_at_[slot_] < extra_[slot_].size()) {
        next = extra_[slot_][extra_at_[slot_]];
    } else {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool_;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1;
        if (d_.vkAllocateCommandBuffers(dev_, &cai, &next) != VK_SUCCESS) return;
        extra_[slot_].push_back(next);
    }
    extra_at_[slot_]++;
    d_.vkEndCommandBuffer(cmd_);
    pending_.push_back(cmd_);
    cmd_ = next;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    d_.vkBeginCommandBuffer(cmd_, &bi);
}

// the set-aside buffers and the one recording, in order, in one submission
void VulkanBackend::SubmitWith(VkFence fence) {
    pending_.push_back(cmd_);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = uint32_t(pending_.size());
    si.pCommandBuffers = pending_.data();
    QueueSubmit(si, fence);
    pending_.clear();
}

// The frame's commands to the GPU without waiting: the next frame records in the other slot, once
// the frame before this one (which used it) is done.
void VulkanBackend::EndFrame() {
    if (!recording_) return;
    EndRendering();
    TsEnd();
    d_.vkEndCommandBuffer(cmd_);
    d_.vkResetFences(dev_, 1, &fence_);
    SubmitWith(fence_);
    submitted_[slot_] = true;
    recording_ = false;
    slot_ ^= 1;
    cmd_ = cmds_[slot_];
    fence_ = fences_[slot_];
    if (submitted_[slot_]) {
        d_.vkWaitForFences(dev_, 1, &fence_, VK_TRUE, UINT64_MAX);
        submitted_[slot_] = false;
        VisResults(slot_);
    }
    d_.vkResetCommandBuffer(cmd_, 0);
    for (size_t i = 0; i < extra_at_[slot_]; i++) d_.vkResetCommandBuffer(extra_[slot_][i], 0);
    extra_at_[slot_] = 0;
    ResetSets(slot_);
    ring_pos_ = 0;
    ring_epoch_++;
    // what the finished frames last used
    for (size_t i = 0; i < graveyard_.size();) {
        if (graveyard_[i].frame + 2 <= frame_ + 1) {
            if (graveyard_[i].view) d_.vkDestroyImageView(dev_, graveyard_[i].view, nullptr);
            DestroyImage(graveyard_[i].img);
            graveyard_[i] = graveyard_.back();
            graveyard_.pop_back();
        } else {
            i++;
        }
    }
    if (frame_ % 60 == 0) {   // once a second: textures unused for 30 s go (EvictTextures)
        size_t gone = EvictTextures(1800 * uint32_t(hold_ ? pictures_ : 1));   // (a submit a picture)
        static const bool stats = std::getenv("NGB_D3D_TEXSTATS") != nullptr;
        if (stats) {
            uint64_t bytes = 0;
            for (const auto& t : textures_)
                bytes += uint64_t(t.second.img.w) * t.second.img.h * 4 * (t.second.gen == 1 ? 4 : 3) / 3;
            uint64_t tbytes = 0;   // the render targets: kept by guest address (EnsureTarget)
            for (const auto& t : targets_)
                tbytes += uint64_t(t.second.img.w) * t.second.img.h * 4 * std::max<uint32_t>(t.second.samples, 1);
            std::fprintf(stderr, "[TEXSTATS] frame %u: %zu textures, ~%llu MB, %zu evicted; %zu targets, ~%llu MB\n", frame_,
                         textures_.size(), (unsigned long long)(bytes >> 20), gone, targets_.size(),
                         (unsigned long long)(tbytes >> 20));
            VmaBudget bud[VK_MAX_MEMORY_HEAPS];
            vmaGetHeapBudgets(vma_, bud);
            VmaTotalStatistics ts;
            vmaCalculateStatistics(vma_, &ts);
            std::fprintf(stderr, "[TEXSTATS] heap0 usage %llu MB budget %llu MB; vma blocks %u allocs %u, %llu MB in blocks %llu MB used\n",
                         (unsigned long long)(bud[0].usage >> 20), (unsigned long long)(bud[0].budget >> 20),
                         ts.total.statistics.blockCount, ts.total.statistics.allocationCount,
                         (unsigned long long)(ts.total.statistics.blockBytes >> 20),
                         (unsigned long long)(ts.total.statistics.allocationBytes >> 20));
        }
    }
    Begin();
}

// Frame interpolation: after a frame without its replay (a cut, a load, the display too slow), the replay's colour
// targets made the game's again before the next replay, so an effect building on its last picture (motion blur)
// doesn't build on a picture from before; the replay's targets the game no longer has go.
void VulkanBackend::FreeReplayTargets() {
    std::vector<uint64_t> gone;
    for (auto& [k, t] : targets_)
        if ((k & kReplayBits) && &t != draw_rt_ && &t != bound_rt_ && &t != bound_ds_) gone.push_back(k);
    for (uint64_t k : gone) {
        Target& t = targets_[k];
        Retire(t.img);
        if (t.ms.image) Retire(t.ms);
        if (t.fb.image) Retire(t.fb);
        targets_.erase(k);
    }
    replay_stale_ = ~0u;
}

// (the current replay index's set: replay_ is set)
void VulkanBackend::SyncReplayTargets() {
    Begin();
    EndRendering();
    const uint64_t bit = ReplayKey();
    std::vector<uint64_t> gone;
    for (auto& [k, t] : targets_)
        if ((k & kReplayBits) == bit && !targets_.count(k & ~kReplayBits) &&
            !(native_tick_ && t.drawn_in && t.drawn_in + 120 >= native_tick_)) gone.push_back(k);   // (FindRead's, maybe)
    for (uint64_t k : gone) {
        Target& t = targets_[k];
        Retire(t.img);
        if (t.ms.image) Retire(t.ms);
        if (t.fb.image) Retire(t.fb);
        targets_.erase(k);
    }
    std::vector<uint64_t> keys;
    for (auto& [k, t] : targets_)
        if (!(k & kReplayBits) && !(k & 1) && t.drawn && t.img.image) keys.push_back(k);
    for (uint64_t k : keys) {
        Target& g = targets_.find(k)->second;   // (the map's elements stay where they are as it grows)
        auto it = targets_.find(k | bit);
        if (native_tick_ && it != targets_.end() && it->second.Drawn() > g.Drawn()) continue;   // (the newer one: FindRead)
        if (it != targets_.end() && (it->second.img.w != g.img.w || it->second.img.h != g.img.h ||
                                     it->second.samples != g.samples || it->second.gw != g.gw || it->second.gh != g.gh)) {
            Retire(it->second.img);
            if (it->second.ms.image) Retire(it->second.ms);
            if (it->second.fb.image) Retire(it->second.fb);
            targets_.erase(it);
            it = targets_.end();
        }
        Target* r = it != targets_.end() ? &it->second : MakeTarget(Surface{}, false, k | bit, g.gw, g.gh, g.img.w, g.img.h, g.samples);
        if (!r) continue;
        Barrier(g.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Barrier(r->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy c{};
        c.srcSubresource = c.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.extent = {g.img.w, g.img.h, 1};
        d_.vkCmdCopyImage(cmd_, g.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->img.image,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        r->drawn = true;
        r->ms_stale = r->samples > 1;
        r->stamp = g.stamp;
        r->stamped = g.stamped;
        r->drawn_in = g.Drawn();
    }
}

void VulkanBackend::Retire(Image& img, VkImageView extra) {
    graveyard_.push_back({img, extra, frame_});
    img = Image{};
}

VkDeviceSize VulkanBackend::Upload(const void* data, VkDeviceSize bytes, VkDeviceSize align) {
    const VkDeviceSize half = kRingSize / 2, base = VkDeviceSize(slot_) * half;
    VkDeviceSize at = (ring_pos_ + align - 1) & ~(align - 1);
    if (at + bytes > half) {
        Submit();
        at = 0;
    }
    if (data) std::memcpy(ring_cpu_ + base + at, data, bytes);
    ring_pos_ = at + bytes;
    return base + at;
}

VkDeviceSize VulkanBackend::UploadReused(Reuse& r, const void* data, VkDeviceSize bytes, VkDeviceSize align) {
    if (r.epoch == ring_epoch_ && r.bytes.size() == bytes && !std::memcmp(r.bytes.data(), data, size_t(bytes))) {
        reuse_hits_++;
        return r.at;
    }
    reuse_misses_++;
    r.at = Upload(data, bytes, align);
    r.epoch = ring_epoch_;   // (after: the upload may have started the ring over)
    r.bytes.assign(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + bytes);
    return r.at;
}

bool VulkanBackend::CreateImage(Image& img, VkFormat fmt, uint32_t w, uint32_t h, uint32_t layers, uint32_t levels,
                                bool depth, bool cube, VkImageUsageFlags usage, uint32_t samples, bool mutable_format) {
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.flags = (cube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0) | (mutable_format ? VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT : 0);
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = fmt;
    ci.extent = {w, h, 1};
    ci.mipLevels = levels;
    ci.arrayLayers = layers;
    ci.samples = VkSampleCountFlagBits(samples);
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    VKCHECK(vmaCreateImage(vma_, &ci, &aci, &img.image, &img.mem, nullptr));
    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image = img.image;
    vci.viewType = cube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
    vci.format = fmt;
    vci.subresourceRange = {VkImageAspectFlags(depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0,
                            levels, 0, layers};
    VKCHECK(d_.vkCreateImageView(dev_, &vci, nullptr, &img.view));
    img.format = fmt;
    img.w = w;
    img.h = h;
    img.layers = layers;
    img.levels = levels;
    img.depth = depth;
    img.samples = samples;
    img.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    return true;
}

void VulkanBackend::DestroyImage(Image& img) {
    if (img.view) d_.vkDestroyImageView(dev_, img.view, nullptr);
    if (img.image) vmaDestroyImage(vma_, img.image, img.mem);
    img = Image{};
}

void VulkanBackend::Barrier(Image& img, VkImageLayout to) {
    if (img.layout == to) return;
    // A layout change is not allowed inside a rendering pass (dynamic rendering without local read):
    // the pass ends first, the next draw begins it again. A draw sampling a render target other than
    // the one bound (the water's screen copy, the haze's) changed its layout inside the pass still
    // open from the draw before (the validation layer's VUID 09553); RADV let it through, what
    // another driver makes of it is not defined (#16).
    if (rendering_) EndRendering();
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    b.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.oldLayout = img.layout;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = img.image;
    VkImageAspectFlags aspect = img.depth ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT
                                          : VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange = {aspect, 0, img.levels, 0, img.layers};
    VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    di.imageMemoryBarrierCount = 1;
    di.pImageMemoryBarriers = &b;
    d_.vkCmdPipelineBarrier2(cmd_, &di);
    img.layout = to;
}

// targets, by guest memory and kind
Target* VulkanBackend::EnsureTarget(const Surface& s, bool depth) {
    if (!s.header || !s.data) return nullptr;
    uint32_t w, h;
    SurfaceSize(s, w, h);
    if (!w || !h) return nullptr;
    // the render scale applies to display-sized targets, and to the medium ones the screen effects draw
    // into (256x128 and up: the sword's trail, the transitions, glows), else those stayed at the console's
    // resolution, blocky at a high render scale (#37, found by HammerD72); colour and depth alike, so an
    // effect's depth buffer matches its picture. A small depth-only target is a shadow map (the title
    // renders Ryu's shadow into 128x128) at the shadow scale; other small targets (the scarf simulation
    // renders into little textures it then samples by the texel) stay 1:1. NGB_D3D_EFFECT_SCALE=0: the
    // effect targets 1:1, for comparing.
    static const bool effect_scale = [] {
        const char* e = std::getenv("NGB_D3D_EFFECT_SCALE");
        return !e || std::strcmp(e, "0") != 0;
    }();
    bool big = w >= 640 && h >= 448;
    bool effect = effect_scale && !big && w >= 256 && h >= 128;
    uint32_t scale = big ? uint32_t(scale_)
                   : effect ? std::max(1u, std::min(uint32_t(scale_), 8192u / std::max(w, h)))
                   : (depth && w <= 512 && h <= 512) ? uint32_t(shadow_) : 1;
    if (!depth && w==128 && h==128 && ContinuousGlowEnabled() && glow_targets_.count(s.data))
        scale=GlowTargetScale(uint32_t(scale_));
    uint32_t iw = w * scale, ih = h * scale;
    uint64_t key = uint64_t(s.data) << 1 | (depth ? 1 : 0) | ReplayKey();
    auto it = targets_.find(key);
    // MSAA (a quality setting) for the display-sized targets: the 3D and what is drawn over it
    uint32_t samples = big ? uint32_t(msaa_) : 1;
    if (it != targets_.end()) {
        if (it->second.gw == w && it->second.gh == h && it->second.img.w == iw && it->second.img.h == ih &&
            it->second.samples == samples)
            return &it->second;
        if (bound_rt_ == &it->second || bound_ds_ == &it->second) EndRendering();
        Target old = it->second;   // its picture goes on into the new images (a scale or MSAA change)
        targets_.erase(it);
        Target* t = MakeTarget(s, depth, key, w, h, iw, ih, samples);
        if (t && old.drawn && !depth && old.gw == w && old.gh == h) {
            Barrier(old.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            Barrier(t->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkImageBlit b{};
            b.srcSubresource = b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            b.srcOffsets[1] = {int32_t(old.img.w), int32_t(old.img.h), 1};
            b.dstOffsets[1] = {int32_t(t->img.w), int32_t(t->img.h), 1};
            d_.vkCmdBlitImage(cmd_, old.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, t->img.image,
                              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
            t->drawn = true;
            t->ms_stale = t->samples > 1;
        }
        Submit();
        if (shared_) nv2a_vk_queue_lock();
        d_.vkDeviceWaitIdle(dev_);   // the presenter may still be reading the old one
        if (shared_) nv2a_vk_queue_unlock();
        DestroyImage(old.img);
        DestroyImage(old.ms);
        DestroyImage(old.fb);
        return t;
    }
    return MakeTarget(s, depth, key, w, h, iw, ih, samples);
}

Target* VulkanBackend::MakeTarget(const Surface&, bool depth, uint64_t key, uint32_t w, uint32_t h, uint32_t iw,
                                  uint32_t ih, uint32_t samples) {
    Target t;
    t.gw = w;
    t.gh = h;
    t.samples = samples;
    t.addr = uint32_t(key >> 1);
    VkImageUsageFlags u = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                          (depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    if (!CreateImage(t.img, depth ? ds_format_ : kColorFormat, iw, ih, 1, 1, depth, false, u)) return nullptr;
    if (samples > 1 &&
        !CreateImage(t.ms, depth ? ds_format_ : kColorFormat, iw, ih, 1, 1, depth, false,
                     depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, samples)) {
        DestroyImage(t.img);
        return nullptr;
    }
    return &(targets_[key] = t);
}

void VulkanBackend::FillMs(Target& t) {
    static const uint64_t kVs = 0xF1110000F1110001ull, kPs = 0xF1110000F1110002ull;
    Module(kVs, [] {
        return std::string("struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "VO main(uint id : SV_VertexID) {\n"
                           "    VO o; float2 p = float2((id << 1) & 2, id & 2);\n"
                           "    o.uv = p; o.pos = float4(p * 2 - 1, 0, 1); return o;\n}\n");
    }, true);
    Module(kPs, [] {
        return std::string("Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n"
                           "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "float4 main(VO i) : SV_Target { return tex0.Sample(smp0, i.uv); }\n");
    }, false);
    PipeKey k;
    std::memset(&k, 0, sizeof(k));
    k.vs = kVs;
    k.ps = kPs;
    k.topo = 2;
    k.wmask = 0xF;
    k.has_rt = 1;
    k.samples = t.samples;
    VkPipeline pipe = Pipeline(k);
    if (!fill_sampler_) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = VK_FILTER_NEAREST;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        d_.vkCreateSampler(dev_, &ci, nullptr, &fill_sampler_);
    }
    if (!pipe || !fill_sampler_) return;
    Barrier(t.img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(t.ms, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = t.ms.view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {t.ms.w, t.ms.h}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = 1;
    ri.pColorAttachments = &ca;
    d_.vkCmdBeginRendering(cmd_, &ri);
    st_.passes++;
    VkViewport vpt{0, 0, float(t.ms.w), float(t.ms.h), 0, 1};
    VkRect2D sc{{0, 0}, {t.ms.w, t.ms.h}};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vpt);
    d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorImageInfo im{VK_NULL_HANDLE, t.img.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm{fill_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkWriteDescriptorSet w[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
    w[0].dstBinding = 2;
    w[0].descriptorCount = 1;
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    w[0].pImageInfo = &im;
    w[1].dstBinding = 6;
    w[1].descriptorCount = 1;
    w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
    w[1].pImageInfo = &sm;
    PushSet(2, w);
    d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
    d_.vkCmdEndRendering(cmd_);
}

}  // namespace gpu::vk_internal

namespace gpu {
std::unique_ptr<Backend> CreateBackend() { return std::make_unique<vk_internal::VulkanBackend>(); }
}  // namespace gpu
