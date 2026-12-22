#pragma once
// Texture pack picture decoding and background loader (split from backend.cpp).

#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>
#include <vector>

#include "gpu/texture.h"
#include "texpack.h"

namespace gpu::vk_internal {

void DecodeBC(Host h, const uint8_t* src, uint32_t w, uint32_t h_, std::vector<uint8_t>& out);

// A texture pack's picture (#258), as the GPU takes it: BGRA, or DXT or BC7 blocks as a .dds has them (decoded to
// BGRA on a GPU without BC formats). levels: the chain given (a .dds's), or 1 (a .png: its chain made on upload).
struct PackPic {
    bool ok = false;
    Host host = Host::BGRA8;
    uint32_t w = 0, h = 0, levels = 1;
    bool opaque = true;
    std::vector<uint8_t> bytes;   // the levels one after another
    std::vector<size_t> off;      // each level's start in bytes
    static size_t LevelBytes(Host h, uint32_t w, uint32_t ht) {
        return h == Host::BGRA8 ? size_t(w) * ht * 4 : size_t((w + 3) / 4) * ((ht + 3) / 4) * (h == Host::BC1 ? 8 : 16);
    }
};

bool ParseDds(const uint8_t* f, size_t n, PackPic& p);

// Texture pack pictures read and decoded on a thread of their own, kept in memory after (#258): the first use of
// one draws the game's own texture until it is ready, instead of the frame waiting on a PNG's decoding (a big pack
// stuttered as each area's textures came in), and an area seen again, or a texture made again after its eviction,
// takes the picture from memory. NGB_TEXPACK_CACHE_MB (1024 by default) is how much is kept, the least recently
// used going first; NGB_TEXPACK_SYNC=1 reads each one on first use, as before.
class PackLoader {
public:
    PackLoader(bool bc, size_t budget) : bc_(bc), budget_(budget), thread_([this] { Run(); }) {}
    ~PackLoader() {
        {
            std::lock_guard l(m_);
            stop_ = true;
        }
        cv_.notify_all();
        thread_.join();
    }
    // The picture when ready; else null, and it is queued (now: read here and then, as a run-time replacement is)
    std::shared_ptr<const PackPic> Get(uint64_t id, bool now) {
        {
            std::lock_guard l(m_);
            auto it = done_.find(id);
            if (it != done_.end()) {
                it->second.used = ++clock_;
                return it->second.pic;
            }
            if (!now) {
                if (queued_.insert(id).second) {
                    q_.push_back(id);
                    cv_.notify_one();
                }
                return nullptr;
            }
        }
        auto pic = Load(id);
        Keep(id, pic);
        return pic;
    }
    // Ready to be drawn; one let go of (the memory's least recently used) before it was, read again
    bool Ready(uint64_t id) {
        std::lock_guard l(m_);
        if (done_.count(id)) return true;
        if (queued_.insert(id).second) {
            q_.push_back(id);
            cv_.notify_one();
        }
        return false;
    }

private:
    struct Kept {
        std::shared_ptr<const PackPic> pic;
        uint64_t used = 0;
    };
    std::shared_ptr<const PackPic> Load(uint64_t id) const {
        auto p = Read(id);
        if (p->w > 8192 || p->h > 8192) {   // never drawn (past any GPU's size here): its size kept, for the log
            p->bytes.clear();
            p->bytes.shrink_to_fit();
            p->off.clear();
        }
        return p;
    }
    std::shared_ptr<PackPic> Read(uint64_t id) const {
        auto p = std::make_shared<PackPic>();
        if (pgraph_vk_texpack_kind(id) == 2) {
            size_t n = 0;
            uint8_t* f = pgraph_vk_texpack_read(id, &n);
            if (f && !ParseDds(f, n, *p)) std::fprintf(stderr, "[D3D] texture pack: %016llx.dds is not DXT1/3/5, BC7 nor 32-bit\n", (unsigned long long)id);
            if (f) pgraph_vk_texpack_free_read(f);
            if (p->ok && p->host != Host::BGRA8 && !bc_) {   // no BC formats on this GPU: each level to BGRA
                PackPic b;
                b.ok = true;
                b.w = p->w;
                b.h = p->h;
                b.levels = p->levels;
                b.opaque = true;
                for (uint32_t l = 0; l < p->levels; l++) {
                    std::vector<uint8_t> out;
                    DecodeBC(p->host, p->bytes.data() + p->off[l], std::max(p->w >> l, 1u), std::max(p->h >> l, 1u), out);
                    b.off.push_back(b.bytes.size());
                    if (l == 0)
                        for (size_t i = 3; i < out.size() && b.opaque; i += 4) b.opaque = out[i] == 0xFF;
                    b.bytes.insert(b.bytes.end(), out.begin(), out.end());
                }
                *p = std::move(b);
            }
            return p;
        }
        int w = 0, h = 0;
        uint8_t* px = pgraph_vk_texpack_load(id, &w, &h);
        if (px && w > 0 && h > 0) {
            p->w = uint32_t(w);
            p->h = uint32_t(h);
            p->bytes.resize(size_t(w) * size_t(h) * 4);
            p->off.push_back(0);
            for (size_t i = 0; i < p->bytes.size(); i += 4) {   // RGBA to BGRA
                p->bytes[i] = px[i + 2];
                p->bytes[i + 1] = px[i + 1];
                p->bytes[i + 2] = px[i];
                p->bytes[i + 3] = px[i + 3];
                p->opaque = p->opaque && px[i + 3] == 0xFF;
            }
            p->ok = true;
        }
        if (px) pgraph_vk_texpack_free(px);
        return p;
    }
    void Keep(uint64_t id, std::shared_ptr<const PackPic> pic) {
        std::lock_guard l(m_);
        queued_.erase(id);
        auto& k = done_[id];
        if (k.pic) bytes_ -= k.pic->bytes.size();
        k.pic = std::move(pic);
        k.used = ++clock_;
        bytes_ += k.pic->bytes.size();
        while (bytes_ > budget_ && done_.size() > 1) {   // the least recently used go (drawn already: uploaded)
            auto old = done_.end();
            for (auto it = done_.begin(); it != done_.end(); ++it)
                if (it->first != id && (old == done_.end() || it->second.used < old->second.used)) old = it;
            if (old == done_.end()) break;
            bytes_ -= old->second.pic->bytes.size();
            done_.erase(old);
        }
    }
    void Run() {
        for (;;) {
            uint64_t id;
            {
                std::unique_lock l(m_);
                cv_.wait(l, [&] { return stop_ || !q_.empty(); });
                if (stop_) return;
                id = q_.front();
                q_.pop_front();
            }
            Keep(id, Load(id));
        }
    }
    const bool bc_;
    const size_t budget_;
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<uint64_t> q_;
    std::set<uint64_t> queued_;
    std::unordered_map<uint64_t, Kept> done_;
    size_t bytes_ = 0;
    uint64_t clock_ = 0;
    bool stop_ = false;
    std::thread thread_;   // (last: started once the rest is made)
};

}  // namespace gpu::vk_internal
