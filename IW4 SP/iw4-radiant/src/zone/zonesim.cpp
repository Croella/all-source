#include "zonesim.h"
#include <cstring>
#include <deque>
#include <malloc.h>
#include <stdexcept>
#include "iw4.h"
#include "zonewriter.h"

namespace zone {

struct SimulatedZone::Owned {
    struct Aligned {
        void* p = nullptr;
        explicit Aligned(size_t n) : p(_aligned_malloc(n ? n : 1, 4096)) { std::memset(p, 0, n ? n : 1); }
        ~Aligned() { _aligned_free(p); }
        Aligned(const Aligned&) = delete;
        Aligned& operator=(const Aligned&) = delete;
    };
    std::deque<Aligned> chunks;  // blocks, then pooled asset structs
};

const void* SimulatedZone::find(uint32_t type) const {
    for (const LoadedAsset& a : assets)
        if (a.type == type && !a.reference) return a.header;
    return nullptr;
}

size_t SimulatedZone::count(uint32_t type, bool references) const {
    size_t n = 0;
    for (const LoadedAsset& a : assets) n += a.type == type && a.reference == references;
    return n;
}

namespace {

constexpr uint64_t kFollow = ~0ull, kInsert = ~1ull;

struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};

class Loader {
public:
    Loader(const std::vector<uint8_t>& img, SimulatedZone& z) : img_(img), z_(z) {}

    void run() {
        if (img_.size() < sizeof(iw4::XFile) + sizeof(iw4::XAssetList)) throw Fail("zone image too small");
        iw4::XFile xf;
        std::memcpy(&xf, img_.data(), sizeof(xf));
        if (xf.size != img_.size() - sizeof(xf)) throw Fail("XFile.size != image size - 40");
        rpos_ = sizeof(xf);
        z_.memory = std::make_shared<SimulatedZone::Owned>();
        for (int b = 0; b < BLOCK_COUNT; b++) {
            z_.blockSize[b] = xf.blockSize[b];
            z_.memory->chunks.emplace_back(xf.blockSize[b]);
            base_[b] = static_cast<uint8_t*>(z_.memory->chunks.back().p);
        }

        // DB_LoadXFile (0x117d40): the XAssetList is read directly, not through a block.
        iw4::XAssetList list;
        readFile(&list, sizeof(list));

        push(BLOCK_VIRTUAL);  // Load_ScriptStringList (0x11e930)
        if (list.stringList.strings) {
            auto* arr = static_cast<uint64_t*>(stream(alloc(kAlign4), 8ull * list.stringList.count));
            for (int i = 0; i < list.stringList.count; i++) {
                if (arr[i] == kFollow) {
                    arr[i] = reinterpret_cast<uint64_t>(xstringData());
                    z_.scriptStrings.push_back(reinterpret_cast<const char*>(arr[i]));
                } else if (arr[i]) {
                    arr[i] = reinterpret_cast<uint64_t>(offsetToPointer(arr[i]));
                    z_.scriptStrings.push_back(reinterpret_cast<const char*>(arr[i]));
                } else {
                    z_.scriptStrings.emplace_back();
                }
            }
        }
        pop();

        push(BLOCK_VIRTUAL);
        if (list.assets) {
            auto* arr = static_cast<iw4::XAsset*>(stream(alloc(kAlign4), 16ull * list.assetCount));
            for (int i = 0; i < list.assetCount; i++) loadXAsset(arr[i]);
        }
        pop();
        for (int b = 0; b < BLOCK_COUNT; b++) z_.blockBase[b] = base_[b];
        if (!stack_.empty()) throw Fail("stream stack not empty at end");
        if (rpos_ != img_.size())
            throw Fail("unconsumed file bytes: read " + std::to_string(rpos_) + " of " + std::to_string(img_.size()));
        for (int b = 0; b < BLOCK_COUNT; b++) z_.blockUsed[b] = high_[b];
    }

    // Like run(), but stops (without failing) at the first asset it can't load.
    void runPrefix(size_t& loaded, std::string& stoppedAt) {
        loaded = 0;
        if (img_.size() < sizeof(iw4::XFile) + sizeof(iw4::XAssetList)) throw Fail("zone image too small");
        iw4::XFile xf;
        std::memcpy(&xf, img_.data(), sizeof(xf));
        rpos_ = sizeof(xf);
        z_.memory = std::make_shared<SimulatedZone::Owned>();
        for (int b = 0; b < BLOCK_COUNT; b++) {
            z_.blockSize[b] = xf.blockSize[b];
            z_.memory->chunks.emplace_back(xf.blockSize[b]);
            base_[b] = static_cast<uint8_t*>(z_.memory->chunks.back().p);
            z_.blockBase[b] = base_[b];
        }
        iw4::XAssetList list;
        readFile(&list, sizeof(list));
        push(BLOCK_VIRTUAL);  // script strings, as in run()
        if (list.stringList.strings) {
            auto* arr = static_cast<uint64_t*>(stream(alloc(kAlign4), 8ull * list.stringList.count));
            for (int i = 0; i < list.stringList.count; i++) {
                if (arr[i] == kFollow) arr[i] = reinterpret_cast<uint64_t>(xstringData());
                else if (arr[i]) arr[i] = 0;  // back-references aren't resolved in prefix mode
                z_.scriptStrings.push_back(arr[i] ? reinterpret_cast<const char*>(arr[i]) : "");
            }
        }
        pop();
        push(BLOCK_VIRTUAL);
        if (list.assets) {
            auto* arr = static_cast<iw4::XAsset*>(stream(alloc(kAlign4), 16ull * list.assetCount));
            for (int i = 0; i < list.assetCount; i++) {
                try {
                    loadXAsset(arr[i]);
                } catch (const Fail& e) {
                    stoppedAt = "asset " + std::to_string(i) + " (type " + std::to_string(arr[i].type) + "): " + e.what();
                    break;
                }
                loaded++;
            }
        }
        for (int b = 0; b < BLOCK_COUNT; b++) z_.blockUsed[b] = high_[b];
    }

private:
    // ---- stream primitives (DB_PushStreamPos / Pop / AllocStreamPos / Load_Stream) ----
    void push(int b) {
        stack_.push_back({cur_, 0});
        cur_ = b;
        stack_.back().pos = pos_[cur_];
    }
    void pop() {
        if (stack_.empty()) throw Fail("stream stack underflow");
        auto s = stack_.back();
        stack_.pop_back();
        if (cur_ == BLOCK_TEMP) pos_[BLOCK_TEMP] = s.pos;
        cur_ = s.block;
    }
    uint8_t* alloc(uint32_t mask) {
        pos_[cur_] = (pos_[cur_] + mask) & ~mask;
        return base_[cur_] + pos_[cur_];
    }
    void advance(size_t n) {
        if (pos_[cur_] + n > z_.blockSize[cur_])
            throw Fail("block " + std::to_string(cur_) + " overrun: need " + std::to_string(pos_[cur_] + n) +
                       ", blockSize " + std::to_string(z_.blockSize[cur_]));
        pos_[cur_] += static_cast<uint32_t>(n);
        if (pos_[cur_] > high_[cur_]) high_[cur_] = pos_[cur_];
    }
    void readFile(void* dst, size_t n) {
        if (rpos_ + n > img_.size()) throw Fail("read past end of zone image");
        std::memcpy(dst, img_.data() + rpos_, n);
        rpos_ += n;
    }
    // Load_Stream(true, p, n): p must be the current position.
    void* stream(uint8_t* p, size_t n) {
        if (p != base_[cur_] + pos_[cur_]) throw Fail("Load_Stream not at the stream position");
        size_t at = pos_[cur_];
        advance(n);
        if (cur_ == BLOCK_RUNTIME)
            std::memset(base_[cur_] + at, 0, n);
        else
            readFile(base_[cur_] + at, n);
        return p;
    }
    uint8_t* insertPointer() {  // DB_InsertPointer (0x132080)
        int prev = cur_;
        cur_ = BLOCK_VIRTUAL;
        uint8_t* slot = alloc(kAlign8);
        advance(8);
        cur_ = prev;
        return slot;
    }
    void* offsetToPointer(uint64_t p) {  // DB_ConvertOffsetToPointer (0x132270)
        uint64_t v = p - 1;
        uint64_t block = v >> 28, off = v & 0x0FFFFFFF;
        if (block >= BLOCK_COUNT || off >= z_.blockSize[block])
            throw Fail("back-reference out of range: block " + std::to_string(block) + " offset " + std::to_string(off));
        // Partial loads: earlier assets weren't loaded, so their memory is zero (null asset
        // pointers through insert slots, empty strings) rather than an error.
        if (off >= high_[block] && !lenient_) throw Fail("back-reference to data not loaded yet");
        return base_[block] + off;
    }
    // Partial loads: force the VIRTUAL position where a known array is about to be allocated.
    void applyAnchor() {
        if (!anchorPending_) return;
        anchorPending_ = false;
        pos_[BLOCK_VIRTUAL] = anchorValue_;
        if (anchorValue_ > high_[BLOCK_VIRTUAL]) high_[BLOCK_VIRTUAL] = anchorValue_;
    }

public:
    void runPartial(const std::vector<PartialAsset>& assets, std::vector<PartialResult>& results) {
        iw4::XFile xf;
        if (img_.size() < sizeof(xf)) throw Fail("zone image too small");
        std::memcpy(&xf, img_.data(), sizeof(xf));
        z_.memory = std::make_shared<SimulatedZone::Owned>();
        for (int b = 0; b < BLOCK_COUNT; b++) {
            z_.blockSize[b] = xf.blockSize[b];
            z_.memory->chunks.emplace_back(xf.blockSize[b]);
            base_[b] = static_cast<uint8_t*>(z_.memory->chunks.back().p);
        }
        lenient_ = true;
        for (const PartialAsset& a : assets) {
            rpos_ = a.fileOffset;
            anchorPending_ = a.hasAnchor;
            anchorValue_ = a.anchor;
            stopped_.clear();
            rawRefs_.clear();
            mapEntsAt_ = 0;
            iw4::XAsset x{};
            x.type = static_cast<iw4::XAssetType>(a.type);
            x.header.data = reinterpret_cast<void*>(static_cast<uintptr_t>(kFollow));
            push(BLOCK_VIRTUAL);
            loadXAsset(x);
            pop();
            PartialResult r;
            r.endOffset = rpos_;
            r.stopped = stopped_;
            r.rawRefs = rawRefs_;
            r.mapEntsOffset = mapEntsAt_;
            results.push_back(std::move(r));
        }
        for (int b = 0; b < BLOCK_COUNT; b++) z_.blockUsed[b] = high_[b];
    }

private:
    // Load_XString (0x1322f0 / 0x132380): byte-aligned, NUL-terminated.
    const char* xstringData() {
        uint8_t* p = alloc(kAlign1);
        size_t n = 0;
        do {
            stream(p + n, 1);
        } while (p[n++] != 0);
        return reinterpret_cast<const char*>(p);
    }
    template <class T>
    void xstring(T*& field) {
        uint64_t raw = reinterpret_cast<uint64_t>(field);
        if (!raw) return;
        if (raw == kFollow)
            field = reinterpret_cast<T*>(const_cast<char*>(xstringData()));
        else
            field = reinterpret_cast<T*>(offsetToPointer(raw));
    }
    // An array pointer the loader loads whenever it is non-null.
    template <class T>
    T* array(T*& field, size_t count, uint32_t mask) {
        if (!field) return nullptr;
        field = static_cast<T*>(stream(alloc(mask), sizeof(T) * count));
        return field;
    }
    // A pointer that is -1 (load `count` elements inline) or else a back-reference.
    template <class T>
    T* inlineOrRef(T*& field, size_t count, uint32_t mask) {
        uint64_t raw = reinterpret_cast<uint64_t>(field);
        if (!raw) return nullptr;
        if (raw == kFollow)
            field = static_cast<T*>(stream(alloc(mask), sizeof(T) * count));
        else
            field = static_cast<T*>(offsetToPointer(raw));
        return field;
    }
    void requireNull(const void* p, const char* what) {
        if (p) throw Fail(std::string("zonesim: unsupported non-null ") + what);
    }

    // ---- asset pointers ----
    // Load_<Asset>Ptr: push TEMP; -1/-2 load inline (+insert slot for -2) and DB_Add; else the
    // value is a back-reference to an insert slot holding the asset pointer.
    template <class T, class Body>
    void assetPtr(T*& slot, uint32_t type, Body body) {
        push(BLOCK_TEMP);
        uint64_t raw = reinterpret_cast<uint64_t>(slot);
        if (raw) {
            if (raw == kFollow || raw == kInsert) {
                uint8_t* at = alloc(kAlign4);
                uint8_t* ins = raw == kInsert ? insertPointer() : nullptr;
                T* s = static_cast<T*>(stream(at, sizeof(T)));
                body(*s);
                z_.memory->chunks.emplace_back(sizeof(T));  // DB_Add*: copy out of TEMP
                T* added = static_cast<T*>(z_.memory->chunks.back().p);
                std::memcpy(added, s, sizeof(T));
                // Every asset struct starts with (or, for GfxImage, holds) its name; a leading ','
                // makes DB_AddXAsset (0x12e700) look the asset up instead of adding it.
                const char* nm = assetName(type, added);
                z_.assets.push_back({type, added, nm && nm[0] == ','});
                slot = added;
                if (ins) std::memcpy(ins, &added, 8);
            } else {
                slot = *static_cast<T**>(offsetToPointer(raw));
            }
        }
        pop();
    }

    void loadXAsset(iw4::XAsset& a) {  // Load_XAsset (0x122df0) -> switch at 0x122e30
        switch (a.type) {
            case 16: assetPtr(a.header.comWorld, a.type, [&](iw4::ComWorld& c) { comWorld(c); }); break;
            case 17: assetPtr(a.header.gameWorldSp, a.type, [&](iw4::GameWorldSp& g) { gameWorldSp(g); }); break;
            case 18: assetPtr(a.header.gameWorldMp, a.type, [&](iw4::GameWorldMp& g) { gameWorldMp(g); }); break;
            case 19: assetPtr(a.header.mapEnts, a.type, [&](iw4::MapEnts& m) { mapEnts(m); }); break;
            case 20: assetPtr(a.header.fxWorld, a.type, [&](iw4::FxWorld& f) { fxWorld(f); }); break;
            case 21: assetPtr(a.header.gfxWorld, a.type, [&](iw4::GfxWorld& g) { gfxWorld(g); }); break;
            case 14:
            case 15: assetPtr(a.header.clipMap, a.type, [&](iw4::clipMap_t& c) { clipMap(c); }); break;
            case 36: assetPtr(a.header.rawfile, a.type, [&](iw4::RawFile& r) { rawFile(r); }); break;
            case 5: materialPtr(a.header.material); break;
            case 0: physPresetPtr(a.header.physPreset); break;
            case 3: xmodelSurfsPtr(a.header.modelSurfs, 0); break;
            case 4: xmodelPtr(a.header.model); break;
            case 2: xanimPartsPtr(a.header.parts); break;
            case 28: {
                auto* w = reinterpret_cast<WeaponCompleteRaw*>(a.header.data);
                weaponPtr(w);
                a.header.data = w;
                break;
            }
            case 42: assetPtr(a.header.addonMapEnts, a.type, [&](iw4::AddonMapEnts& m) { addonMapEnts(m); }); break;
            case 30: {
                uint8_t* f = reinterpret_cast<uint8_t*>(&a.header.data);
                fxPtrAt(f);
                break;
            }
            case 27: {  // Load_LocalizeEntryPtr (0x11cac0) -> 0x11c9d0: struct 16 {value, name}
                uint8_t* f = reinterpret_cast<uint8_t*>(&a.header.data);
                rawAssetPtr(f, 27, 16, [&](uint8_t* s) {
                    push(BLOCK_VIRTUAL);
                    rawXString(s);
                    rawXString(s + 8);
                    pop();
                });
                break;
            }
            case 37: {  // Load_StringTablePtr (0x11f3f0) -> 0x11f280: struct 24 {name, columns, rows,
                        // values: 16 each {string, hash}, align 4}
                uint8_t* f = reinterpret_cast<uint8_t*>(&a.header.data);
                rawAssetPtr(f, 37, 24, [&](uint8_t* s) {
                    push(BLOCK_VIRTUAL);
                    rawXString(s);
                    int32_t cols, rows;
                    std::memcpy(&cols, s + 8, 4);
                    std::memcpy(&rows, s + 12, 4);
                    const size_t cells = static_cast<size_t>(std::max(0, cols)) * static_cast<size_t>(std::max(0, rows));
                    if (rd64(s + 16)) {
                        uint8_t* v = static_cast<uint8_t*>(stream(alloc(kAlign4), 16 * cells));
                        wr64(s + 16, v);
                        for (size_t i = 0; i < cells; i++) rawXString(v + 16 * i);
                    }
                    pop();
                });
                break;
            }
            case 9: techsetPtr(reinterpret_cast<uint8_t*>(&a.header.techniqueSet)); break;
            case 1: physCollmapAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 11: soundAliasListAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 12: sndCurveAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 13: loadedSoundAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 25: menuListAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 26: menuAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 40: tracerAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 22: lightDefAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 31: impactFxAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 41: vehicleAt(reinterpret_cast<uint8_t*>(&a.header.data)); break;
            case 10: imagePtr(a.header.image); break;
            default: throw Fail("zonesim: unsupported asset type " + std::to_string(a.type));
        }
    }

    static const char* assetName(uint32_t type, const void* header) {
        if (type == 10) return static_cast<const iw4::GfxImage*>(header)->name;  // name at +0x20
        const char* n;
        std::memcpy(&n, header, sizeof(n));  // every other asset type: name pointer at +0
        return n;
    }

    void comWorld(iw4::ComWorld& c) {  // 0x1188a0
        push(BLOCK_VIRTUAL);
        xstring(c.name);
        if (auto* l = array(c.primaryLights, c.primaryLightCount, kAlign4))
            for (unsigned i = 0; i < c.primaryLightCount; i++) xstring(l[i].defName);
        pop();
    }

    // Load_GfxImagePtr (0x11a860) / Load_GfxImage (0x11a7b0) / Load_GfxImageLoadDefPtr (0x11ad80).
    void imagePtr(iw4::GfxImage*& slot) {
        assetPtr(slot, 10, [&](iw4::GfxImage& im) {
            push(BLOCK_VIRTUAL);
            xstring(im.name);
            push(BLOCK_TEMP);
            uint64_t raw = reinterpret_cast<uint64_t>(im.texture.loadDef);
            if (raw == kFollow || raw == kInsert) {
                uint8_t* at = alloc(kAlign4);
                uint8_t* ins = raw == kInsert ? insertPointer() : nullptr;
                stream(at, 16);
                uint32_t size;
                std::memcpy(&size, at + 12, 4);
                stream(at + 16, size);
                // Image_LoadFromData (0x37b00) uploads the pixels; keep a copy for inspection.
                z_.memory->chunks.emplace_back(16 + size);
                std::memcpy(z_.memory->chunks.back().p, at, 16 + size);
                im.texture.loadDef = static_cast<iw4::GfxImageLoadDef*>(z_.memory->chunks.back().p);
                if (ins) std::memcpy(ins, &im.texture.loadDef, 8);
            } else if (raw) {
                im.texture.loadDef = *static_cast<iw4::GfxImageLoadDef**>(offsetToPointer(raw));
            }
            pop();
            pop();
        });
    }
    // Load_MaterialHandle (0x11d120) / Load_Material (0x11cf00). Only by-name stubs are supported:
    // techset, texture/constant/stateBits tables must be null.
    void materialPtr(iw4::Material*& slot) {
        assetPtr(slot, 5, [&](iw4::Material& m) {
            uint8_t* s = reinterpret_cast<uint8_t*>(&m);
            push(BLOCK_VIRTUAL);
            xstring(m.info.name);  // Load_MaterialInfo (0x11d2e0)
            techsetPtr(s + 88);    // Load_MaterialTechniqueSetPtr (0x11d8b0)
            // textureTable: 16-byte MaterialTextureDef; semantic (+7) 11 = water_t at +8, else image.
            if (uint8_t* tt = rawInlineOrRef(s + 96, 16ull * s[80], kAlign4))
                for (int k = 0; k < s[80]; k++) {
                    uint8_t* e = tt + 16 * k;
                    if (e[7] == 11) {
                        if (uint8_t* w = rawInlineOrRef(e + 8, 0x60, kAlign4)) {  // Load_water_t (0x126980)
                            int32_t wm, wn;
                            std::memcpy(&wm, w + 32, 4);
                            std::memcpy(&wn, w + 36, 4);
                            for (int a = 0; a < 3; a++) rawArray(w + 8 + 8 * a, 4ull * static_cast<uint32_t>(wm) * static_cast<uint32_t>(wn), kAlign4);
                            imagePtr(*reinterpret_cast<iw4::GfxImage**>(w + 88));
                        }
                    } else {
                        imagePtr(*reinterpret_cast<iw4::GfxImage**>(e + 8));
                    }
                }
            rawInlineOrRef(s + 104, 32ull * s[81], kAlign16);  // constantTable
            rawInlineOrRef(s + 112, 8ull * s[82], kAlign4);    // stateBitsTable
            pop();
        });
    }

    // ---- raw-offset helpers for structs whose header layout we don't rely on ----
    static uint64_t rd64(const uint8_t* p) {
        uint64_t v;
        std::memcpy(&v, p, 8);
        return v;
    }
    static void wr64(uint8_t* p, const void* v) { std::memcpy(p, &v, 8); }
    // -1: load `bytes` inline (returns the data, freshly loaded); other non-zero: back-reference
    // (field resolved, returns nullptr so callers don't walk shared data twice); 0: nullptr.
    uint8_t* rawInlineOrRef(uint8_t* field, size_t bytes, uint32_t mask) {
        uint64_t raw = rd64(field);
        if (!raw) return nullptr;
        if (raw == kFollow) {
            uint8_t* p = static_cast<uint8_t*>(stream(alloc(mask), bytes));
            wr64(field, p);
            return p;
        }
        wr64(field, offsetToPointer(raw));
        return nullptr;
    }
    // Load_<X>Ptr by raw offset (same protocol as assetPtr).
    template <class Body>
    void rawAssetPtr(uint8_t* field, uint32_t type, size_t structSize, Body body) {
        push(BLOCK_TEMP);
        uint64_t raw = rd64(field);
        if (raw) {
            if (raw == kFollow || raw == kInsert) {
                uint8_t* at = alloc(kAlign4);
                uint8_t* ins = raw == kInsert ? insertPointer() : nullptr;
                uint8_t* s = static_cast<uint8_t*>(stream(at, structSize));
                body(s);
                z_.memory->chunks.emplace_back(structSize);
                uint8_t* added = static_cast<uint8_t*>(z_.memory->chunks.back().p);
                std::memcpy(added, s, structSize);
                const char* nm = reinterpret_cast<const char*>(rd64(added));
                z_.assets.push_back({type, added, nm && nm[0] == ','});
                wr64(field, added);
                if (ins) wr64(ins, added);
            } else {
                wr64(field, reinterpret_cast<void*>(rd64(static_cast<uint8_t*>(offsetToPointer(raw)))));
            }
        }
        pop();
    }
    void rawXString(uint8_t* field) {
        const char* p = reinterpret_cast<const char*>(rd64(field));
        xstring(p);
        wr64(field, p);
    }
    // Vertex/pixel shader (0x11daf0 / 0x11d4c0): struct 0x20; name; program at +16, its size in
    // dwords (u16) at +24.
    void shaderPtr(uint8_t* field, uint32_t type) {
        rawAssetPtr(field, type, 0x20, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            uint16_t dwords;
            std::memcpy(&dwords, s + 24, 2);
            rawArray(s + 16, 4ull * dwords, kAlign4);
            pop();
        });
    }
    // Technique set (0x11d790): struct 0x198; name; 48 technique pointers at +24. A technique
    // (0x11d6b0) is a 16-byte header + passCount (u16 @+10) 40-byte passes, then its name.
    void techsetPtr(uint8_t* field) {
        rawAssetPtr(field, 9, 0x198, [&](uint8_t* ts) {
            push(BLOCK_VIRTUAL);
            rawXString(ts);
            for (int t = 0; t < 48; t++) {
                uint8_t* f = ts + 24 + 8 * t;
                uint64_t raw = rd64(f);
                if (!raw) continue;
                if (raw != kFollow) {
                    wr64(f, offsetToPointer(raw));
                    continue;
                }
                uint8_t* tech = alloc(kAlign4);
                stream(tech, 16);
                uint16_t passes;
                std::memcpy(&passes, tech + 10, 2);
                stream(tech + 16, 40ull * passes);
                wr64(f, tech);
                for (uint16_t k = 0; k < passes; k++) {  // Load_MaterialPass (0x11d360)
                    uint8_t* pass = tech + 16 + 40 * k;
                    rawAssetPtr(pass + 0, 8, 0xB0, [&](uint8_t* vd) {  // vertex decl (0x11d970)
                        push(BLOCK_VIRTUAL);
                        rawXString(vd);
                        pop();
                    });
                    shaderPtr(pass + 8, 7);
                    shaderPtr(pass + 16, 6);
                    size_t argc = static_cast<size_t>(pass[24]) + pass[25] + pass[26];
                    rawArray(pass + 32, 16 * argc, kAlign4);  // any non-null value loads inline
                    if (uint8_t* args = reinterpret_cast<uint8_t*>(rd64(pass + 32)))
                        for (size_t a = 0; a < argc; a++) {
                            uint16_t type;
                            std::memcpy(&type, args + 16 * a, 2);
                            if (type == 1 || type == 7) rawInlineOrRef(args + 16 * a + 8, 16, kAlign4);  // literal
                        }
                }
                rawXString(tech);
            }
            pop();
        });
    }
    // A pointer field addressed by raw offset: loaded whenever non-null.
    void rawArray(uint8_t* field, size_t bytes, uint32_t mask) {
        uint64_t raw;
        std::memcpy(&raw, field, 8);
        if (!raw) return;
        void* p = stream(alloc(mask), bytes);
        std::memcpy(field, &p, 8);
    }
    // RUNTIME arrays inside a push(RUNTIME)/pop.
    template <class T>
    void runtime(T*& field, size_t bytes, uint32_t mask) {
        push(BLOCK_RUNTIME);
        if (field) field = static_cast<T*>(stream(alloc(mask), bytes));
        pop();
    }

    void gfxWorld(iw4::GfxWorld& g) {  // Load_GfxWorld (0x11ae60), in its exact order
        push(BLOCK_VIRTUAL);
        xstring(g.name);
        xstring(g.baseName);
        if (auto* s = array(g.skies, g.skyCount, kAlign4))
            for (int i = 0; i < g.skyCount; i++) {
                array(s[i].skyStartSurfs, s[i].skySurfCount, kAlign4);
                imagePtr(s[i].skyImage);
            }
        // dpvsPlanes (0x11ba20)
        if (reinterpret_cast<uint64_t>(g.dpvsPlanes.planes) == kFollow) applyAnchor();
        inlineOrRef(g.dpvsPlanes.planes, g.planeCount, kAlign4);
        array(g.dpvsPlanes.nodes, g.nodeCount, kAlign2);
        runtime(g.dpvsPlanes.sceneEntCellBits, static_cast<size_t>(g.dpvsPlanes.cellCount) << 11, kAlign4);
        const int cells = g.dpvsPlanes.cellCount;
        array(g.aabbTreeCounts, cells, kAlign4);
        if (auto* ct = array(g.aabbTrees, cells, 127))  // 0x11a690 per cell
            for (int c = 0; c < cells; c++)
                if (auto* t = array(ct[c].aabbTree, g.aabbTreeCounts[c].aabbTreeCount, kAlign4))
                    for (int k = 0; k < g.aabbTreeCounts[c].aabbTreeCount; k++)
                        inlineOrRef(t[k].smodelIndexes, t[k].smodelIndexCount, kAlign2);
        if (auto* cl = array(g.cells, cells, kAlign4))  // 0x11a550
            for (int c = 0; c < cells; c++) {
                if (auto* p = reinterpret_cast<uint8_t*>(array(cl[c].portals, cl[c].portalCount, kAlign4)))
                    for (int k = 0; k < cl[c].portalCount; k++)  // 80-byte GfxPortal: verts @+40, count u8 @+50
                        rawArray(p + 80 * k + 40, 12ull * p[80 * k + 50], kAlign4);
                array(cl[c].reflectionProbes, static_cast<unsigned char>(cl[c].reflectionProbeCount), kAlign1);
            }
        // draw (0x11bfd0)
        iw4::GfxWorldDraw& d = g.draw;
        if (auto* rp = array(d.reflectionProbes, d.reflectionProbeCount, kAlign4))
            for (unsigned i = 0; i < d.reflectionProbeCount; i++) imagePtr(rp[i]);
        array(d.reflectionProbeOrigins, d.reflectionProbeCount, kAlign4);
        runtime(d.reflectionProbeTextures, 8ull * d.reflectionProbeCount, kAlign4);
        if (auto* lm = array(d.lightmaps, d.lightmapCount, kAlign4))
            for (int i = 0; i < d.lightmapCount; i++) {
                imagePtr(lm[i].primary);
                imagePtr(lm[i].secondary);
            }
        runtime(d.lightmapPrimaryTextures, 8ull * d.lightmapCount, kAlign4);
        runtime(d.lightmapSecondaryTextures, 8ull * d.lightmapCount, kAlign4);
        imagePtr(d.lightmapOverridePrimary);
        imagePtr(d.lightmapOverrideSecondary);
        array(d.vd.vertices, d.vertexCount, kAlign4);  // 0x11c3d0 (+ D3D buffer from it)
        if (d.vld.data)                                // 0x11c470
            d.vld.data = static_cast<char*>(stream(alloc(kAlign1), d.vertexLayerDataSize));
        array(d.indices, d.indexCount, kAlign2);
        // lightGrid (0x11aaa0)
        iw4::GfxLightGrid& lg = g.lightGrid;
        if (lg.rowDataStart) {
            size_t n = static_cast<size_t>(lg.maxs[lg.rowAxis] - lg.mins[lg.rowAxis]) + 1;
            lg.rowDataStart = static_cast<unsigned short*>(stream(alloc(kAlign2), 2 * n));
        }
        if (lg.rawRowData) lg.rawRowData = static_cast<char*>(stream(alloc(kAlign1), lg.rawRowDataSize));
        array(lg.entries, lg.entryCount, kAlign4);
        array(lg.colors, lg.colorCount, kAlign4);
        array(g.models, g.modelCount, kAlign4);
        if (auto* mm = array(g.materialMemory, g.materialMemoryCount, kAlign4))
            for (int i = 0; i < g.materialMemoryCount; i++) materialPtr(mm[i].material);
        materialPtr(g.sun.spriteMaterial);
        materialPtr(g.sun.flareMaterial);
        imagePtr(g.outdoorImage);
        const unsigned cells32 = (static_cast<unsigned>(cells) + 31) >> 5;
        const unsigned nonSun = g.primaryLightCount - g.lastSunPrimaryLightIndex - 1;
        runtime(g.cellCasterBits, 4ull * cells * cells32, kAlign4);
        runtime(g.cellHasSunLitSurfsBits, 4ull * cells32, kAlign4);
        runtime(g.sceneDynModel, 6ull * g.dpvsDyn.dynEntClientCount[0], kAlign4);
        runtime(g.sceneDynBrush, 4ull * g.dpvsDyn.dynEntClientCount[1], kAlign4);
        runtime(g.primaryLightEntityShadowVis, static_cast<size_t>(nonSun) << 15, kAlign4);
        runtime(g.primaryLightDynEntShadowVis[0], 4ull * g.dpvsDyn.dynEntClientCount[0] * nonSun, kAlign4);
        runtime(g.primaryLightDynEntShadowVis[1], 4ull * g.dpvsDyn.dynEntClientCount[1] * nonSun, kAlign4);
        runtime(g.nonSunPrimaryLightForModelDynEnt, g.dpvsDyn.dynEntClientCount[0], kAlign1);
        if (auto* sg = array(g.shadowGeom, g.primaryLightCount, kAlign4))  // 0x11acd0
            for (unsigned i = 0; i < g.primaryLightCount; i++) {
                array(sg[i].sortedSurfIndex, sg[i].surfaceCount, kAlign2);
                array(sg[i].smodelIndex, sg[i].smodelCount, kAlign2);
            }
        if (auto* lr = array(g.lightRegion, g.primaryLightCount, kAlign4))  // 0x11abe0
            for (unsigned i = 0; i < g.primaryLightCount; i++)
                if (auto* hl = reinterpret_cast<uint8_t*>(array(lr[i].hulls, lr[i].hullCount, kAlign4)))
                    for (unsigned k = 0; k < lr[i].hullCount; k++) {  // 88-byte hull: axis @+80, count @+72
                        uint32_t n;
                        std::memcpy(&n, hl + 88 * k + 72, 4);
                        rawArray(hl + 88 * k + 80, 20ull * n, kAlign4);
                    }
        // dpvs (0x11bb30)
        iw4::GfxWorldDpvsStatic& v = g.dpvs;
        for (int k = 0; k < 3; k++) runtime(v.smodelVisData[k], v.smodelCount, kAlign1);
        for (int k = 0; k < 3; k++) runtime(v.surfaceVisData[k], v.staticSurfaceCount, kAlign1);
        array(v.sortedSurfIndex, static_cast<size_t>(v.staticSurfaceCount) + v.staticSurfaceCountNoDecal, kAlign2);
        array(v.smodelInsts, v.smodelCount, kAlign4);
        if (auto* s = array(v.surfaces, g.surfaceCount, kAlign4))
            for (unsigned i = 0; i < g.surfaceCount; i++) materialPtr(s[i].material);
        array(v.surfacesBounds, g.surfaceCount, kAlign4);
        // smodelDrawInsts (88 each on x64, align 4), then each one's XModel (Load_XModelPtr). Stock map
        // zones carry inline XModels here that may use features this port doesn't load: partial
        // loads stop at the first one that fails (the instance array itself is already read).
        if (auto* di = array(v.smodelDrawInsts, v.smodelCount, kAlign4)) {
            const size_t depth = stack_.size();
            for (unsigned i = 0; i < v.smodelCount; i++) {
                try {
                    xmodelPtr(di[i].model);
                } catch (const Fail& e) {
                    if (!lenient_) throw;
                    while (stack_.size() > depth) pop();
                    stopped_ = std::string("GfxWorld.dpvs.smodelDrawInsts[") + std::to_string(i) + "].model: " + e.what();
                    for (unsigned k = i; k < v.smodelCount; k++) di[k].model = nullptr;
                    smodelsStopped_ = true;
                    pop();
                    return;
                }
            }
        }
        runtime(v.surfaceMaterials, 8ull * g.surfaceCount, kAlign8);
        runtime(v.surfaceCastsSunShadow, 4ull * v.surfaceVisDataCount, 127);
        // dpvsDyn (0x11b760)
        iw4::GfxWorldDpvsDynamic& dy = g.dpvsDyn;
        runtime(dy.dynEntCellBits[0], 4ull * dy.dynEntClientWordCount[0] * cells, kAlign4);
        runtime(dy.dynEntCellBits[1], 4ull * dy.dynEntClientWordCount[1] * cells, kAlign4);
        for (int j = 0; j < 3; j++) {
            runtime(dy.dynEntVisData[0][j], 32ull * dy.dynEntClientWordCount[0], kAlign16);
            runtime(dy.dynEntVisData[1][j], 32ull * dy.dynEntClientWordCount[1], kAlign16);
        }
        array(g.heroOnlyLights, g.heroOnlyLightCount, kAlign4);
        pop();
    }
    void gameWorldMp(iw4::GameWorldMp& g) {  // 0x11a1e0
        push(BLOCK_VIRTUAL);
        xstring(g.name);
        if (auto* gd = array(g.g_glassData, 1, kAlign4)) glassData(reinterpret_cast<uint8_t*>(gd));
        pop();
    }
    void gameWorldSp(iw4::GameWorldSp& g) {  // 0x11a360 (SP 0xddd70)
        push(BLOCK_VIRTUAL);
        xstring(g.name);
        pathData(g.path);
        requireNull(g.vehicleTrack.segments, "GameWorldSp.vehicleTrack.segments");
        if (auto* gd = array(g.g_glassData, 1, kAlign4)) glassData(reinterpret_cast<uint8_t*>(gd));  // SP 0xdda40
        pop();
    }
    // Load_G_GlassData (MP 0x11a030): 144: glassPieces (+0, 12 * count u32 +8); glassNames (+24,
    // count +16) of 24 {name, pieceIndices (+16, u16 * count u16 +10)}.
    void glassData(uint8_t* gd) {
        uint32_t n;
        std::memcpy(&n, gd + 8, 4);
        rawArray(gd, 12ull * n, kAlign4);
        std::memcpy(&n, gd + 16, 4);
        if (rd(gd + 24)) {
            uint8_t* names = static_cast<uint8_t*>(stream(alloc(kAlign4), 24ull * n));
            wr(gd + 24, names);
            for (uint32_t i = 0; i < n; i++) {
                uint8_t* gn = names + 24 * i;
                rawXString(gn);
                uint16_t c;
                std::memcpy(&c, gn + 10, 2);
                rawArray(gn + 16, 2ull * c, kAlign2);
            }
        }
    }
    // Load_PathData (0x11e110): nodes (+ per node pathnode_t 0x1261f0: 5 script strings, links),
    // basenodes in RUNTIME, chain arrays (sized by nodeCount), pathVis, nodeTree (0x126330).
    void pathData(iw4::PathData& p) {
        const size_t n = p.nodeCount;
        if (auto* nodes = array(p.nodes, n, kAlign4)) {
            for (size_t i = 0; i < n; i++) {
                iw4::pathnode_constant_t& c = nodes[i].constant;
                for (uint16_t s : {c.targetname, c.script_linkName, c.script_noteworthy, c.target, c.animscript})
                    if (s > z_.scriptStrings.size()) throw Fail("zonesim: path node script string out of range");
                array(c.Links, c.totalLinkCount, kAlign4);
                for (unsigned l = 0; c.Links && l < c.totalLinkCount; l++)
                    if (c.Links[l].nodeNum >= n) throw Fail("zonesim: path link to a node out of range");
            }
        }
        runtime(p.basenodes, 16 * n, kAlign16);
        array(p.chainNodeForNode, n, kAlign2);
        array(p.nodeForChainNode, n, kAlign2);
        if (p.pathVis && static_cast<size_t>(p.visBytes) * 8 < n * (n ? n - 1 : 0))
            throw Fail("zonesim: pathVis smaller than nodeCount * (nodeCount - 1) bits");
        array(p.pathVis, static_cast<size_t>(p.visBytes), kAlign1);
        if (auto* t = array(p.nodeTree, static_cast<size_t>(p.nodeTreeCount), kAlign4))
            for (int i = 0; i < p.nodeTreeCount; i++) pathTree(t[i], n, t, p.nodeTreeCount);
    }
    void pathTree(iw4::pathnode_tree_t& t, size_t nodeCount, iw4::pathnode_tree_t* base, int count) {
        if (t.axis < 0) {
            if (auto* ids = array(t.u.s.nodes, static_cast<size_t>(t.u.s.nodeCount), kAlign2))
                for (int k = 0; k < t.u.s.nodeCount; k++)
                    if (ids[k] >= nodeCount) throw Fail("zonesim: path tree leaf lists a node out of range");
            return;
        }
        for (auto*& c : t.u.child) {
            uint64_t raw = reinterpret_cast<uint64_t>(c);
            if (!raw) continue;
            if (raw == kFollow) {
                c = static_cast<iw4::pathnode_tree_t*>(stream(alloc(kAlign4), sizeof(iw4::pathnode_tree_t)));
                pathTree(*c, nodeCount, base, count);
            } else {
                c = static_cast<iw4::pathnode_tree_t*>(offsetToPointer(raw));
                if (c < base || c >= base + count) throw Fail("zonesim: path tree child outside the tree array");
            }
        }
    }
    void fxWorld(iw4::FxWorld& f) {  // 0x119ed0 + Load_FxGlassSystem 0x119740
        push(BLOCK_VIRTUAL);
        xstring(f.name);
        // Load_FxGlassSystem (0x119740), counts are u32s in the glass system (168 bytes, inline):
        // defs (+48, count +8, 48 each: material +24/+32, physPreset +40); RUNTIME arrays +56..+120;
        // then VIRTUAL +128 (u16 * count +20), +136 (52 * count +20), +144 (u32 * count +44).
        uint8_t* gs = reinterpret_cast<uint8_t*>(&f.glassSys);
        auto u32At = [&](size_t off) { uint32_t v; std::memcpy(&v, gs + off, 4); return static_cast<size_t>(v); };
        if (rd(gs + 48)) {
            const size_t n = u32At(8);
            uint8_t* defs = static_cast<uint8_t*>(stream(alloc(kAlign4), 48 * n));
            wr(gs + 48, defs);
            for (size_t i = 0; i < n; i++) {
                uint8_t* d = defs + 48 * i;
                iw4::PhysPreset* pp = reinterpret_cast<iw4::PhysPreset*>(rd(d + 40));
                physPresetPtr(pp);
                wr(d + 40, pp);
                materialPtrAt(d + 24);
                materialPtrAt(d + 32);
            }
        }
        const size_t pieces = u32At(12);
        auto rt = [&](size_t off, size_t bytes, uint32_t mask) {
            push(BLOCK_RUNTIME);
            if (rd(gs + off)) wr(gs + off, stream(alloc(mask), bytes));
            pop();
        };
        rt(56, 32 * pieces, kAlign4);
        rt(64, 32 * pieces, kAlign4);
        rt(72, 48 * pieces, kAlign4);
        rt(80, 4 * u32At(36), kAlign4);
        rt(88, 4 * u32At(16), kAlign4);
        rt(96, 4 * u32At(16) * u32At(24), kAlign4);
        rt(104, (pieces + 15) & ~size_t(15), kAlign16);
        rt(112, 12 * pieces, kAlign4);
        rt(120, 4 * ((pieces + 3) & ~size_t(3)), kAlign16);
        rawArray(gs + 128, 2 * u32At(20), kAlign2);
        rawArray(gs + 136, 52 * u32At(20), kAlign4);
        rawArray(gs + 144, 4 * u32At(44), kAlign4);
        pop();
    }
    void mapEnts(iw4::MapEnts& m) {  // 0x11cb80
        push(BLOCK_VIRTUAL);
        xstring(m.name);
        if (m.entityString)
            m.entityString = static_cast<char*>(stream(alloc(kAlign1), static_cast<size_t>(m.numEntityChars)));
        // Load_MapTriggers (0x11ce10): models 8, hulls 32, slabs 20 bytes each; then stages (24
        // bytes, name at +0), stageCount u8.
        uint8_t* t = reinterpret_cast<uint8_t*>(&m.trigger);
        uint32_t models, hulls, slabs;
        std::memcpy(&models, t + 0, 4);
        std::memcpy(&hulls, t + 16, 4);
        std::memcpy(&slabs, t + 32, 4);
        rawArray(t + 8, 8ull * models, kAlign4);
        rawArray(t + 24, 32ull * hulls, kAlign4);
        rawArray(t + 40, 20ull * slabs, kAlign4);
        uint8_t* me = reinterpret_cast<uint8_t*>(&m);
        const unsigned stages = me[0x50];  // stageCount (u8) at +0x50, stages pointer at +0x48
        rawArray(me + 0x48, 24ull * stages, kAlign4);
        if (uint8_t* st = reinterpret_cast<uint8_t*>(rd64(me + 0x48)))
            for (unsigned i = 0; i < stages; i++) rawXString(st + 24 * i);
        pop();
    }
    // Load_XAnimPartsPtr (0x122d30) -> Load_XAnimParts (0x1229e0): struct 136 (VIRTUAL): name;
    // names (u16 script strings x boneCount[9], align 2); notify (8 each, align 4); deltaPart
    // (24, align 4: trans / quat2 / quat tracks, 0x1223f0); dataByte (a1); dataShort (a2);
    // dataInt (a4); randomDataShort (a2); randomDataByte (a1); randomDataInt (a4); indices
    // (u16 a2 when numframes >= 256, else u8 a1; 0x1228b0).
    void xanimPartsPtr(iw4::XAnimParts*& slot) {
        assetPtr(slot, 2, [&](iw4::XAnimParts& a) {
            uint8_t* s = reinterpret_cast<uint8_t*>(&a);
            const bool wide = a.numframes >= 256;
            push(BLOCK_VIRTUAL);
            xstring(a.name);
            rawArray(s + 56, 2ull * a.boneCount[9], kAlign2);
            rawArray(s + 120, 8ull * a.notifyCount, kAlign4);
            if (rd64(s + 128)) {
                uint8_t* dp = static_cast<uint8_t*>(stream(alloc(kAlign4), 24));
                wr64(s + 128, dp);
                auto indexList = [&](uint16_t size) { stream(alloc(kAlign1), wide ? 2ull * size + 2 : size + 1ull); };
                if (rd64(dp)) {  // XAnimPartTrans (0x122950)
                    uint8_t* t = static_cast<uint8_t*>(stream(alloc(kAlign4), 8));
                    wr64(dp, t);
                    uint16_t size;
                    std::memcpy(&size, t, 2);
                    if (size) {
                        stream(t + 8, 32);  // mins, size, frames ptr
                        indexList(size);
                        if (rd64(t + 32)) {
                            const bool small = t[2] != 0;
                            void* f = stream(alloc(small ? kAlign1 : kAlign4), (small ? 3ull : 6ull) * (size + 1));
                            wr64(t + 32, f);
                        }
                    } else {
                        stream(t + 8, 12);  // frame0
                    }
                }
                for (int q = 0; q < 2; q++) {  // quat2 (0x122530), quat (0x1225d0)
                    if (!rd64(dp + 8 + 8 * q)) continue;
                    uint8_t* h = static_cast<uint8_t*>(stream(alloc(kAlign4), 8));
                    wr64(dp + 8 + 8 * q, h);
                    uint16_t size;
                    std::memcpy(&size, h, 2);
                    const size_t key = q ? 8 : 4;
                    if (size) {
                        stream(h + 8, 8);  // frames ptr
                        indexList(size);
                        if (rd64(h + 8)) wr64(h + 8, stream(alloc(kAlign4), key * (size + 1)));
                    } else {
                        stream(h + 8, key);  // frame0
                    }
                }
            }
            rawArray(s + 64, a.dataByteCount, kAlign1);
            rawArray(s + 72, 2ull * a.dataShortCount, kAlign2);
            rawArray(s + 80, 4ull * a.dataIntCount, kAlign4);
            rawArray(s + 88, 2ull * a.randomDataShortCount, kAlign2);
            rawArray(s + 96, a.randomDataByteCount, kAlign1);
            rawArray(s + 104, 4ull * a.randomDataIntCount, kAlign4);
            rawArray(s + 112, (wide ? 2ull : 1ull) * a.indexCount, wide ? kAlign2 : kAlign1);
            pop();
        });
    }
    // ---- weapons (Load_WeaponCompleteDefPtr 0x120b70) ----
    struct WeaponCompleteRaw { uint8_t b[160]; };
    struct WeaponDefRaw { uint8_t b[2192]; };
    struct FxRaw { uint8_t b[40]; };
    static uint64_t rd(const uint8_t* p) { uint64_t v; std::memcpy(&v, p, 8); return v; }
    static void wr(uint8_t* p, const void* v) { std::memcpy(p, &v, 8); }
    void xstringAt(uint8_t* field) {
        const char* f = reinterpret_cast<const char*>(rd(field));
        xstring(f);
        wr(field, f);
    }
    // Load_FxEffectDefHandle (0x119000) -> 0x118f30: 40 bytes, VIRTUAL, name, elemDefs (288 each,
    // align 4, count = looping + oneShot + emission at +20/+24/+28) -> 0x1191c0 per element.
    void fxPtrAt(uint8_t* field) {
        FxRaw* slot = reinterpret_cast<FxRaw*>(rd(field));
        assetPtr(slot, 30, [&](FxRaw& fx) {
            push(BLOCK_VIRTUAL);
            xstringAt(fx.b);
            if (rd(fx.b + 32)) {
                int32_t c[3];
                std::memcpy(c, fx.b + 20, 12);
                if (c[0] < 0 || c[1] < 0 || c[2] < 0 || c[0] + c[1] + c[2] > 256) throw Fail("zonesim: FxEffectDef elem counts");
                const int n = c[0] + c[1] + c[2];
                uint8_t* e = static_cast<uint8_t*>(stream(alloc(kAlign4), 288ull * n));
                wr(fx.b + 32, e);
                for (int i = 0; i < n; i++) fxElemDef(e + 288 * i);
            }
            pop();
        });
        wr(field, slot);
    }
    // An effect-def reference inside an element (impact/death/emitted, runner visual): the name
    // as an XString (-1 inline, else a back-reference), resolved by name at load (0x130550).
    void fxNameRefAt(uint8_t* field) { xstringAt(field); }
    // Load_FxElemDef (body of 0x1191c0): velSamples (96 * (velIntervalCount + 1)), visSamples
    // (48 * (visStateIntervalCount + 1)), visuals (0x119460), effectOnImpact/Death/Emitted (+232/
    // 240/248), extended (+272: trail 0x30 for type 3, spark fountain 0x34 for type 6, else 1 byte).
    void fxElemDef(uint8_t* e) {
        const uint8_t type = e[176], visualCount = e[177], velN = e[178], visN = e[179];
        if (type > 12) throw Fail("zonesim: FxElemDef elemType " + std::to_string(type));
        rawArray(e + 184, 96ull * (velN + 1), kAlign4);
        rawArray(e + 192, 48ull * (visN + 1), kAlign4);
        uint8_t* vis = e + 200;  // FxElemDefVisuals
        if (type == 11) {        // decal: markArray of visualCount {material, material}
            if (rd(vis)) {
                uint8_t* m = static_cast<uint8_t*>(stream(alloc(kAlign4), 16ull * visualCount));
                wr(vis, m);
                for (int i = 0; i < 2 * visualCount; i++) materialPtrAt(m + 8 * i);
            }
        } else if (visualCount > 1) {
            if (rd(vis)) {
                uint8_t* a = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * visualCount));
                wr(vis, a);
                for (int i = 0; i < visualCount; i++) fxVisualAt(type, a + 8 * i);
            }
        } else {
            fxVisualAt(type, vis);
        }
        fxNameRefAt(e + 232);
        fxNameRefAt(e + 240);
        fxNameRefAt(e + 248);
        uint8_t* ext = e + 272;
        if (rd(ext)) {
            if (type == 3) {
                uint8_t* t = static_cast<uint8_t*>(stream(alloc(kAlign4), 0x30));
                wr(ext, t);
                int32_t verts, inds;
                std::memcpy(&verts, t + 20, 4);
                std::memcpy(&inds, t + 32, 4);
                rawArray(t + 24, 20ull * static_cast<uint32_t>(verts), kAlign4);
                rawArray(t + 40, 2ull * static_cast<uint32_t>(inds), kAlign2);
            } else if (type == 6) {
                wr(ext, stream(alloc(kAlign4), 0x34));
            } else {
                wr(ext, stream(alloc(kAlign1), 1));
            }
        }
    }
    // One FxElemVisuals (0x1196a0): model (7), sound name (10), runner effect name (12), nothing
    // for lights (8, 9), else a material handle.
    void fxVisualAt(uint8_t type, uint8_t* field) {
        switch (type) {
            case 7: xmodelPtrAt(field); break;
            case 8:
            case 9: break;
            case 10:
            case 12: xstringAt(field); break;
            default: materialPtrAt(field); break;
        }
    }
    void xmodelPtrAt(uint8_t* field) {
        iw4::XModel* m = reinterpret_cast<iw4::XModel*>(rd(field));
        xmodelPtr(m);
        wr(field, m);
    }
    void materialPtrAt(uint8_t* field) {
        iw4::Material* m = reinterpret_cast<iw4::Material*>(rd(field));
        materialPtr(m);
        wr(field, m);
    }

    // ---- stock zone types (Special Ops packs, level zones), from iw4mp_2013 ----
    // Load_PhysCollmapPtr (0x11e4c0) -> 0x11e370: struct 88 (VIRTUAL): name; geoms (+16, count u32
    // +8): 72 each, brushWrapper (+0) non-null -> 0x118800: struct 88; its brush (+24, 0x123f80):
    // sides (+8, count u16 +24+0) 16 each with plane (+0, -1 -> 20 bytes inline, else ref),
    // baseAdjacentSide (+16, align 1, totalEdgeCount u32 at wrapper+72 bytes); planes (+80, -1 ->
    // 20 * numsides inline, else ref).
    void physCollmapAt(uint8_t* field) {
        rawAssetPtr(field, 1, 88, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            if (rd(s + 16)) {
                uint32_t n;
                std::memcpy(&n, s + 8, 4);
                uint8_t* g = static_cast<uint8_t*>(stream(alloc(kAlign4), 72ull * n));
                wr(s + 16, g);
                for (uint32_t i = 0; i < n; i++) {
                    uint8_t* gi = g + 72 * i;
                    if (!rd(gi)) continue;
                    uint8_t* bw = static_cast<uint8_t*>(stream(alloc(kAlign4), 88));
                    wr(gi, bw);
                    uint16_t sides;
                    std::memcpy(&sides, bw + 24, 2);
                    if (rd(bw + 24 + 8)) {
                        uint8_t* sd = static_cast<uint8_t*>(stream(alloc(kAlign4), 16ull * sides));
                        wr(bw + 24 + 8, sd);
                        for (uint16_t k = 0; k < sides; k++) rawInlineOrRef(sd + 16 * k, 20, kAlign4);
                    }
                    if (rd(bw + 24 + 16)) {
                        uint32_t edges;
                        std::memcpy(&edges, bw + 72, 4);
                        rawArray(bw + 24 + 16, edges, kAlign1);
                    }
                    rawInlineOrRef(bw + 80, 20ull * sides, kAlign4);
                }
            }
            pop();
        });
    }
    // Load_SndCurvePtr (0x11eba0) -> 0x11eb10: struct 144 (VIRTUAL): name.
    void sndCurveAt(uint8_t* field) {
        rawAssetPtr(field, 12, 144, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            pop();
        });
    }
    // Load_LoadedSoundPtr (0x11c910) -> 0x11c870: struct 64 (VIRTUAL): name; sound (+8, MssSound 56,
    // 0x1231a0): its data (+48) is loaded in TEMP (align 1, size u32 at +24) under the asset-pointer
    // protocol (-1/-2 inline, -2 also an insert slot; else an inserted reference), then copied out.
    void loadedSoundAt(uint8_t* field) {
        rawAssetPtr(field, 13, 64, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            uint8_t* mss = s + 8;
            push(BLOCK_TEMP);
            const uint64_t raw = rd(mss + 48);
            if (raw == kFollow || raw == kInsert) {
                uint32_t size;
                std::memcpy(&size, mss + 24, 4);
                uint8_t* at = alloc(kAlign1);
                uint8_t* ins = raw == kInsert ? insertPointer() : nullptr;
                stream(at, size);
                z_.memory->chunks.emplace_back(size ? size : 1);
                uint8_t* copy = static_cast<uint8_t*>(z_.memory->chunks.back().p);
                std::memcpy(copy, at, size);
                wr(mss + 48, copy);
                if (ins) wr(ins, copy);
            } else if (raw) {
                wr(mss + 48, reinterpret_cast<void*>(rd(static_cast<uint8_t*>(offsetToPointer(raw)))));
            }
            pop();
            pop();
        });
    }
    // Load_snd_alias_list_ptr (0x126490) -> 0x126550: struct 24 (VIRTUAL): aliasName; head (+8, -1 ->
    // count u32 +16 aliases of 136, else ref) -> 0x126630 each: aliasName, subtitle, secondaryAliasName,
    // chainAliasName, mixerGroup (+0..+32 strings); soundFile (+40, -1 -> 24 inline, 0x11ec60: type
    // byte +0 == 1 -> loaded sound (+8), else streamed {dir, name} strings (+8, +16)); volumeFalloffCurve
    // (+104, SndCurve ptr); speakerMap (+128, -1 -> 80 inline, 0x11ece0: name +8; channelMaps +16:
    // 2x2 of 16 {u8 entryCount, speakers (+8) 8 each}).
    void soundAliasListAt(uint8_t* field) {
        rawAssetPtr(field, 11, 24, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            uint32_t n;
            std::memcpy(&n, s + 16, 4);
            if (uint8_t* head = rawInlineOrRef(s + 8, 136ull * n, kAlign4))
                for (uint32_t i = 0; i < n; i++) {
                    uint8_t* a = head + 136 * i;
                    for (int k = 0; k < 5; k++) rawXString(a + 8 * k);
                    if (uint8_t* sf = rawInlineOrRef(a + 40, 24, kAlign4)) {
                        if (sf[0] == 1) {
                            loadedSoundAt(sf + 8);
                        } else {
                            rawXString(sf + 8);
                            rawXString(sf + 16);
                        }
                    }
                    sndCurveAt(a + 104);
                    if (uint8_t* sm = rawInlineOrRef(a + 128, 80, kAlign4)) {
                        rawXString(sm + 8);
                        for (int c = 0; c < 4; c++) {
                            uint8_t* cm = sm + 16 + 16 * c;
                            rawArray(cm + 8, 8ull * cm[0], kAlign4);
                        }
                    }
                }
            pop();
        });
    }
    // Load_TracerDefPtr (0x11fae0) -> 0x11fa40: struct 120 (VIRTUAL): name; material (+8).
    void tracerAt(uint8_t* field) {
        rawAssetPtr(field, 40, 120, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            materialPtrAt(s + 8);
            pop();
        });
    }


    // Load_GfxLightDefPtr (0x11a9e0) -> 0x11a920: struct 32 (VIRTUAL): name; attenuation image (+8,
    // GfxImage ptr).
    void lightDefAt(uint8_t* field) {
        rawAssetPtr(field, 22, 32, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            iw4::GfxImage* im = reinterpret_cast<iw4::GfxImage*>(rd(s + 8));
            imagePtr(im);
            wr(s + 8, im);
            pop();
        });
    }
    // Load_FxImpactTablePtr (0x119d60) -> 0x119c10: struct 16 (VIRTUAL): name; table (+8, 15 entries of
    // 280: 31 effects then 4 effects at +248).
    void impactFxAt(uint8_t* field) {
        rawAssetPtr(field, 31, 16, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            if (rd(s + 8)) {
                uint8_t* t = static_cast<uint8_t*>(stream(alloc(kAlign4), 4200));
                wr(s + 8, t);
                for (int e = 0; e < 15; e++)
                    for (int k = 0; k < 35; k++) fxPtrAt(t + 280 * e + 8 * k);
            }
            pop();
        });
    }
    // Load_VehicleDefPtr (0x1201e0) -> 0x11fc40: struct 1008 (VIRTUAL): name, type string (+16);
    // vehiclePhysDef inline (+184, 200: two strings +8/+24 around a physPreset +16); string +448;
    // turret weapon (+456); sounds; 4 script strings inline (+524); materials +536/+544; sounds;
    // string +736; 31 surface sounds inline (+744).
    void vehicleAt(uint8_t* field) {
        rawAssetPtr(field, 41, 1008, [&](uint8_t* v) {
            push(BLOCK_VIRTUAL);
            rawXString(v);
            rawXString(v + 16);
            rawXString(v + 184 + 8);
            iw4::PhysPreset* pp = reinterpret_cast<iw4::PhysPreset*>(rd(v + 184 + 16));
            physPresetPtr(pp);
            wr(v + 184 + 16, pp);
            rawXString(v + 184 + 24);
            rawXString(v + 448);
            WeaponCompleteRaw* w = reinterpret_cast<WeaponCompleteRaw*>(rd(v + 456));
            weaponPtr(w);
            wr(v + 456, w);
            soundAt(v + 488);
            soundAt(v + 496);
            materialPtrAt(v + 536);
            materialPtrAt(v + 544);
            for (int off : {560, 568, 576, 584, 600, 616, 624, 632, 640, 656, 672, 688, 704, 720}) soundAt(v + off);
            rawXString(v + 736);
            for (int k = 0; k < 31; k++) soundAt(v + 744 + 8 * k);
            pop();
        });
    }

    // ---- menus (Load_MenuListPtr 0x11e050, Load_menuDef_ptr 0x125880) ----
    // Statement_s (0x11ee70): 48: entries (+8, count u32 +0) 24 each {type u32; data (+8)}: an operand
    // (type != 0) {dataType u32, value (+8)}: 2 -> string, 3 -> a function Statement (-1 inline, else
    // ref); then supportingData (+16, -1 -> ExpressionSupportingData inline, else ref).
    void statementBody(uint8_t* st) {
        uint32_t n;
        std::memcpy(&n, st, 4);
        if (rd(st + 8)) {
            uint8_t* e = static_cast<uint8_t*>(stream(alloc(kAlign4), 24ull * n));
            wr(st + 8, e);
            for (uint32_t i = 0; i < n; i++) {
                uint8_t* en = e + 24 * i;
                uint32_t type, dataType;
                std::memcpy(&type, en, 4);
                if (!type) continue;
                std::memcpy(&dataType, en + 8, 4);
                if (dataType == 2) rawXString(en + 16);
                else if (dataType == 3) statementAt(en + 16);
            }
        }
        if (uint8_t* sd = rawInlineOrRef(st + 16, 48, kAlign4)) supportingData(sd);
    }
    void statementAt(uint8_t* field) {  // -1 -> inline, else a reference
        if (uint8_t* st = rawInlineOrRef(field, 48, kAlign4)) statementBody(st);
    }
    // ExpressionSupportingData (0x118ca0): 48: uifunctions {count u32, Statement* list (+8), each
    // -1/ref}; staticDvarList (+16) {count, list (+8) of non-null 16-byte {dvar, dvarName (+8)}};
    // uiStrings (+32) {count, strings (+8)}.
    void supportingData(uint8_t* d) {
        uint32_t n;
        std::memcpy(&n, d, 4);
        if (rd(d + 8)) {
            uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
            wr(d + 8, l);
            for (uint32_t i = 0; i < n; i++) statementAt(l + 8 * i);
        }
        std::memcpy(&n, d + 16, 4);
        if (rd(d + 24)) {
            uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
            wr(d + 24, l);
            for (uint32_t i = 0; i < n; i++) {
                if (!rd(l + 8 * i)) continue;
                uint8_t* sv = static_cast<uint8_t*>(stream(alloc(kAlign4), 16));
                wr(l + 8 * i, sv);
                rawXString(sv + 8);
            }
        }
        std::memcpy(&n, d + 32, 4);
        if (rd(d + 40)) {
            uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
            wr(d + 40, l);
            for (uint32_t i = 0; i < n; i++) rawXString(l + 8 * i);
        }
    }
    // MenuEventHandlerSet (0x11dce0), loaded whenever its pointer is non-null: 16: handlers (+8,
    // count u32 +0), each non-null -> 16 {data, type u8 (+8)}: 0 script string; 1 conditional (non-null
    // -> 16: expression (+8, -1/ref) then handler set (+0)); 2 else handler set; 3..6 set-local-var
    // (non-null -> 16: name string, expression (+8)).
    void handlerSetAt(uint8_t* field) {
        if (!rd(field)) return;
        uint8_t* hs = static_cast<uint8_t*>(stream(alloc(kAlign4), 16));
        wr(field, hs);
        uint32_t n;
        std::memcpy(&n, hs, 4);
        if (!rd(hs + 8)) return;
        uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
        wr(hs + 8, l);
        for (uint32_t i = 0; i < n; i++) {
            if (!rd(l + 8 * i)) continue;
            uint8_t* h = static_cast<uint8_t*>(stream(alloc(kAlign4), 16));
            wr(l + 8 * i, h);
            const uint8_t type = h[8];
            if (type == 0) {
                rawXString(h);
            } else if (type == 1) {
                if (!rd(h)) continue;
                uint8_t* c = static_cast<uint8_t*>(stream(alloc(kAlign4), 16));
                wr(h, c);
                statementAt(c + 8);
                handlerSetAt(c);
            } else if (type == 2) {
                handlerSetAt(h);
            } else if (type >= 3 && type <= 6) {
                if (!rd(h)) continue;
                uint8_t* v = static_cast<uint8_t*>(stream(alloc(kAlign4), 16));
                wr(h, v);
                rawXString(v);
                statementAt(v + 8);
            }
        }
    }
    // ItemKeyHandler chain (0x11c500): 24 {key, action handler set (+8), next (+16)}.
    void keyHandlersAt(uint8_t* field) {
        while (rd(field)) {
            uint8_t* k = static_cast<uint8_t*>(stream(alloc(kAlign4), 24));
            wr(field, k);
            handlerSetAt(k + 8);
            field = k + 16;
        }
    }
    // windowDef_t (0x126a90), inline: 176: name, group (+48), background material (+168).
    void windowDef(uint8_t* w) {
        rawXString(w);
        rawXString(w + 48);
        materialPtrAt(w + 168);
    }
    // itemDef_s (0x125070): 488: window (0); text (+240); 8 handler sets (+264..+320); strings +328,
    // +336; key handlers (+344); strings +352, +360; focusSound (+376, alias list); typeData (+392 by
    // type u32 +196); floatExpressions (+408, count +404, 16 each, statement +8); statements +416..+440.
    void itemDef(uint8_t* it) {
        windowDef(it);
        rawXString(it + 240);
        for (int k = 0; k < 8; k++) handlerSetAt(it + 264 + 8 * k);
        rawXString(it + 328);
        rawXString(it + 336);
        keyHandlersAt(it + 344);
        rawXString(it + 352);
        rawXString(it + 360);
        soundAliasListAt(it + 376);
        uint32_t type;
        std::memcpy(&type, it + 196, 4);
        uint8_t* td = it + 392;
        if (type == 6) {  // listBox: 336, onDoubleClick (+288), selectIcon (+328)
            if (rd(td)) {
                uint8_t* lb = static_cast<uint8_t*>(stream(alloc(kAlign4), 336));
                wr(td, lb);
                handlerSetAt(lb + 288);
                materialPtrAt(lb + 328);
            }
        } else if (type <= 23 && ((0xC74E11u >> type) & 1)) {  // editField
            rawArray(td, 32, kAlign4);
        } else if (type == 12) {  // multi: 648, 32 dvarList + 32 dvarStr strings
            if (rd(td)) {
                uint8_t* m = static_cast<uint8_t*>(stream(alloc(kAlign4), 648));
                wr(td, m);
                for (int k = 0; k < 64; k++) rawXString(m + 8 * k);
            }
        } else if (type == 13) {  // enumDvarName
            rawXString(td);
        } else if (type == 20) {  // newsTicker
            rawArray(td, 28, kAlign4);
        } else if (type == 21) {  // textScroll
            rawArray(td, 4, kAlign4);
        }
        uint32_t nf;
        std::memcpy(&nf, it + 404, 4);
        if (rd(it + 408)) {
            uint8_t* f = static_cast<uint8_t*>(stream(alloc(kAlign4), 16ull * nf));
            wr(it + 408, f);
            for (uint32_t i = 0; i < nf; i++) statementAt(f + 16 * i + 8);
        }
        for (int off : {416, 424, 432, 440}) statementAt(it + off);
    }
    // menuDef_t (0x125940): 488 (VIRTUAL): expressionData (+480, -1/ref) first; window (0); font
    // (+176); handler sets +224, +240, +232, +248 (that order); key handlers (+256); visibleExp
    // (+264); allowedBinding (+272), soundLoop (+280) strings; rect statements +312..+352; items
    // (+360, count u32 +188), each non-null itemDef.
    void menuAt(uint8_t* field) {
        rawAssetPtr(field, 26, 488, [&](uint8_t* m) {
            push(BLOCK_VIRTUAL);
            if (uint8_t* sd = rawInlineOrRef(m + 480, 48, kAlign4)) supportingData(sd);
            windowDef(m);
            rawXString(m + 176);
            for (int off : {224, 240, 232, 248}) handlerSetAt(m + off);
            keyHandlersAt(m + 256);
            statementAt(m + 264);
            rawXString(m + 272);
            rawXString(m + 280);
            for (int off : {312, 320, 328, 336, 344, 352}) statementAt(m + off);
            uint32_t n;
            std::memcpy(&n, m + 188, 4);
            if (rd(m + 360)) {
                uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
                wr(m + 360, l);
                for (uint32_t i = 0; i < n; i++) {
                    if (!rd(l + 8 * i)) continue;
                    uint8_t* it = static_cast<uint8_t*>(stream(alloc(kAlign4), 488));
                    wr(l + 8 * i, it);
                    itemDef(it);
                }
            }
            pop();
        });
    }
    // MenuList (0x11df40): 24 (VIRTUAL): name; menus (+16, count u32 +8), each a menuDef_t pointer.
    void menuListAt(uint8_t* field) {
        rawAssetPtr(field, 25, 24, [&](uint8_t* s) {
            push(BLOCK_VIRTUAL);
            rawXString(s);
            uint32_t n;
            std::memcpy(&n, s + 8, 4);
            if (rd(s + 16)) {
                uint8_t* l = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
                wr(s + 16, l);
                for (uint32_t i = 0; i < n; i++) menuAt(l + 8 * i);
            }
            pop();
        });
    }

    // weapon sound (0x280b30 -> 0x123b50 -> 0x123a40): -1 -> align 4, 8-byte name slot, name.
    void soundAt(uint8_t* field) {
        uint64_t v = rd(field);
        if (!v) return;
        if (v != kFollow) {
            wr(field, offsetToPointer(v));  // shared with an earlier weapon: the same name slot
            return;
        }
        uint8_t* slot = static_cast<uint8_t*>(stream(alloc(kAlign4), 8));
        wr(field, slot);
        xstringAt(slot);
    }
    void stringArrayAt(uint8_t* field, int n) {
        if (!rd(field)) return;
        if (rd(field) != kFollow) {  // shared with an earlier weapon (stock zones)
            wr(field, offsetToPointer(rd(field)));
            return;
        }
        uint8_t* a = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
        wr(field, a);
        for (int i = 0; i < n; i++) xstringAt(a + 8 * i);
    }
    void xmodelArrayAt(uint8_t* field, int n) {
        if (!rd(field)) return;
        if (rd(field) != kFollow) {  // shared with an earlier weapon (stock zones)
            wr(field, offsetToPointer(rd(field)));
            return;
        }
        uint8_t* a = static_cast<uint8_t*>(stream(alloc(kAlign4), 8ull * n));
        wr(field, a);
        for (int i = 0; i < n; i++) xmodelPtrAt(a + 8 * i);
    }
    void scriptStringsAt(uint8_t* field, int n) {
        if (!rd(field)) return;
        if (rd(field) != kFollow) {  // shared with an earlier weapon (stock zones)
            wr(field, offsetToPointer(rd(field)));
            return;
        }
        uint8_t* a = static_cast<uint8_t*>(stream(alloc(kAlign2), 2ull * n));
        wr(field, a);
        for (int i = 0; i < n; i++) {
            uint16_t idx;
            std::memcpy(&idx, a + 2 * i, 2);
            if (idx && idx > z_.scriptStrings.size()) throw Fail("zonesim: weapon script string out of range (" + std::to_string(idx) + " of " + std::to_string(z_.scriptStrings.size()) + ", entry " + std::to_string(i) + "/" + std::to_string(n) + ")");
        }
    }
    static uint16_t u16At(const uint8_t* p) { uint16_t v; std::memcpy(&v, p, 2); return v; }
    void weaponDef(uint8_t* d, uint8_t* c) {  // 0x120c30 (no push of its own); c = its WeaponCompleteDef
        xstringAt(d + 0);
        xmodelArrayAt(d + 8, 16);
        xmodelPtrAt(d + 16);
        stringArrayAt(d + 24, 37);
        stringArrayAt(d + 32, 37);
        xstringAt(d + 40);
        for (int k = 0; k < 4; k++) scriptStringsAt(d + 48 + 8 * k, 16);
        fxPtrAt(d + 112);
        fxPtrAt(d + 120);
        for (int off = 128; off < 504; off += 8) soundAt(d + off);
        if (uint8_t* a = rawInlineOrRef(d + 504, 248, kAlign4))  // bounce sounds (-1 inline, else shared)
            for (int i = 0; i < 31; i++) soundAt(a + 8 * i);
        for (int off : {512, 520, 528, 536}) fxPtrAt(d + off);
        materialPtrAt(d + 544);
        materialPtrAt(d + 552);
        xmodelArrayAt(d + 736, 16);
        for (int off : {744, 752, 760, 768}) xmodelPtrAt(d + off);
        for (int off : {776, 792, 808}) materialPtrAt(d + off);
        for (int off : {832, 848, 872}) xstringAt(d + off);
        for (int off : {1104, 1112, 1120, 1128}) materialPtrAt(d + off);
        physCollmapAt(d + 1312);
        xmodelPtrAt(d + 1408);
        fxPtrAt(d + 1424);
        fxPtrAt(d + 1432);
        soundAt(d + 1440);
        soundAt(d + 1448);
        rawInlineOrRef(d + 1472, 124, kAlign4);
        rawInlineOrRef(d + 1480, 124, kAlign4);
        fxPtrAt(d + 1488);
        fxPtrAt(d + 1496);
        fxPtrAt(d + 1528);
        soundAt(d + 1536);
        xstringAt(d + 1696);
        rawInlineOrRef(d + 1712, 8ull * u16At(c + 132), kAlign4);  // accuracy graph knots (counts in the complete def)
        xstringAt(d + 1704);
        rawInlineOrRef(d + 1720, 8ull * u16At(c + 134), kAlign4);
        for (int off : {1808, 1816, 1856}) xstringAt(d + off);
        rawInlineOrRef(d + 1904, 80, kAlign4);
        xstringAt(d + 1912);
        xstringAt(d + 1920);
        tracerAt(d + 1928);
        soundAt(d + 1960);
        fxPtrAt(d + 1968);
        xstringAt(d + 1976);
        soundAt(d + 2000);
        for (int k = 0; k < 4; k++) soundAt(d + 2008 + 8 * k);
        for (int k = 0; k < 4; k++) soundAt(d + 2040 + 8 * k);
        soundAt(d + 2072);
        soundAt(d + 2080);
    }
    void weaponPtr(WeaponCompleteRaw*& slot) {
        assetPtr(slot, 28, [&](WeaponCompleteRaw& w) {
            uint8_t* c = w.b;
            push(BLOCK_VIRTUAL);
            xstringAt(c + 0);
            if (rd(c + 8)) {
                if (rd(c + 8) != kFollow) {  // shared with an earlier weapon (alt modes, stock zones)
                    wr(c + 8, offsetToPointer(rd(c + 8)));
                } else {
                    uint8_t* d = static_cast<uint8_t*>(stream(alloc(kAlign4), 2192));
                    wr(c + 8, d);
                    weaponDef(d, c);
                }
            }
            xstringAt(c + 16);
            scriptStringsAt(c + 24, 32);
            stringArrayAt(c + 32, 37);
            xstringAt(c + 80);
            materialPtrAt(c + 96);
            materialPtrAt(c + 104);
            rawInlineOrRef(c + 136, 8ull * u16At(c + 132), kAlign4);  // accuracy graph knots
            rawInlineOrRef(c + 144, 8ull * u16At(c + 134), kAlign4);
            pop();
        });
    }
    // Load_PhysPresetPtr (0x11e670) -> Load_PhysPreset (0x11e580): struct 56; push VIRTUAL; name;
    // sndAliasPrefix (+32); pop.
    void physPresetPtr(iw4::PhysPreset*& slot) {
        assetPtr(slot, 0, [&](iw4::PhysPreset& p) {
            uint8_t* s = reinterpret_cast<uint8_t*>(&p);
            push(BLOCK_VIRTUAL);
            rawXString(s);
            rawXString(s + 32);
            pop();
        });
    }
    // Load_XModelPtr (0x123700) -> Load_XModel (0x123260), in its exact order (struct 408, VIRTUAL):
    // name; boneNames (u16 script strings, align 2); parentList (numBones - numRootBones, align 1);
    // quats (8 each, align 2); trans (12 each, align 4); partClassification (numBones);
    // baseMat (32 each, align 4); materialHandles (align 4, Load_MaterialHandle each); lodInfo[4]
    // inline, each modelSurfs -> Load_XModelSurfsPtr with the lod's numsurfs; collSurfs (48 each,
    // + collTris 48 each); boneInfo (28 each); physPreset; physCollmap.
    void xmodelPtr(iw4::XModel*& slot) {
        assetPtr(slot, 4, [&](iw4::XModel& m) {
            push(BLOCK_VIRTUAL);
            xstring(m.name);
            const size_t nb = m.numBones, nr = m.numRootBones, nonRoot = nb >= nr ? nb - nr : 0;
            inlineOrRef(m.boneNames, nb, kAlign2);
            inlineOrRef(m.parentList, nonRoot, kAlign1);
            inlineOrRef(m.quats, 4 * nonRoot, kAlign2);
            inlineOrRef(m.trans, 3 * nonRoot, kAlign4);
            inlineOrRef(m.partClassification, nb, kAlign1);
            inlineOrRef(m.baseMat, nb, kAlign4);
            if (m.materialHandles) {
                m.materialHandles = static_cast<iw4::Material**>(stream(alloc(kAlign4), 8ull * m.numsurfs));
                for (int i = 0; i < m.numsurfs; i++) materialPtr(m.materialHandles[i]);
            }
            for (int l = 0; l < 4; l++) xmodelSurfsPtr(m.lodInfo[l].modelSurfs, m.lodInfo[l].numsurfs);
            if (auto* cs = array(m.collSurfs, static_cast<size_t>(std::max(0, m.numCollSurfs)), kAlign4))
                for (int i = 0; i < m.numCollSurfs; i++)
                    array(cs[i].collTris, static_cast<size_t>(std::max(0, cs[i].numCollTris)), kAlign4);
            array(m.boneInfo, nb, kAlign4);
            physPresetPtr(m.physPreset);
            physCollmapAt(reinterpret_cast<uint8_t*>(&m.physCollmap));
            pop();
        });
    }
    // Load_XModelSurfsPtr (0x123980) -> Load_XModelSurfs (0x1238c0): struct 48 (VIRTUAL); name;
    // surfs (88 each, align 4; count = the referencing lod's numsurfs) -> Load_XSurface each
    // (0x123bb0): vertInfo.vertsBlend (align 2), verts0 in VERTEX (align 16), vertList (16 each)
    // with each collisionTree (56; nodes 16 each align 16, leafs 2 each align 2), triIndices in
    // INDEX (align 16).
    void xmodelSurfsPtr(iw4::XModelSurfs*& slot, size_t lodSurfs) {
        assetPtr(slot, 3, [&](iw4::XModelSurfs& ms) {
            push(BLOCK_VIRTUAL);
            xstring(ms.name);
            if (ms.surfs) {
                ms.surfs = static_cast<iw4::XSurface*>(stream(alloc(kAlign4), 88ull * lodSurfs));
                for (size_t i = 0; i < lodSurfs; i++) {
                    iw4::XSurface& s = ms.surfs[i];
                    const auto& vc = s.vertInfo.vertCount;
                    inlineOrRef(s.vertInfo.vertsBlend,
                                static_cast<size_t>(vc[0] + 3 * vc[1] + 5 * vc[2] + 7 * vc[3]), kAlign2);
                    push(BLOCK_VERTEX);
                    inlineOrRef(s.verts0, s.vertCount, kAlign16);
                    pop();
                    if (auto* vl = inlineOrRef(s.vertList, s.vertListCount, kAlign4))
                        for (unsigned v = 0; v < s.vertListCount; v++)
                            if (auto* ct = inlineOrRef(vl[v].collisionTree, 1, kAlign4)) {
                                array(ct->nodes, ct->nodeCount, kAlign16);
                                array(ct->leafs, ct->leafCount, kAlign2);
                            }
                    push(BLOCK_INDEX);
                    inlineOrRef(s.triIndices, 3ull * s.triCount, kAlign16);
                    pop();
                }
            }
            pop();
        });
    }
    void addonMapEnts(iw4::AddonMapEnts& m) {  // MapEnts without stages
        push(BLOCK_VIRTUAL);
        xstring(m.name);
        if (m.entityString)
            m.entityString = static_cast<char*>(stream(alloc(kAlign1), static_cast<size_t>(m.numEntityChars)));
        uint8_t* t = reinterpret_cast<uint8_t*>(&m.trigger);
        uint32_t models, hulls, slabs;
        std::memcpy(&models, t + 0, 4);
        std::memcpy(&hulls, t + 16, 4);
        std::memcpy(&slabs, t + 32, 4);
        rawArray(t + 8, 8ull * models, kAlign4);
        rawArray(t + 24, 32ull * hulls, kAlign4);
        rawArray(t + 40, 20ull * slabs, kAlign4);
        pop();
    }
    void rawFile(iw4::RawFile& r) {  // 0x11e730
        push(BLOCK_VIRTUAL);
        xstring(r.name);
        if (r.buffer) {
            size_t n = r.compressedLen ? static_cast<size_t>(r.compressedLen) : static_cast<size_t>(r.len) + 1;
            r.buffer = static_cast<const char*>(stream(alloc(kAlign1), n));
        }
        pop();
    }
    void plane1(iw4::cplane_s*& p) { inlineOrRef(p, 1, kAlign4); }

    void clipMap(iw4::clipMap_t& c) {  // Load_clipMap_t (0x1242b0), in its exact order
        push(BLOCK_VIRTUAL);
        xstring(c.name);
        inlineOrRef(c.planes, c.planeCount, kAlign4);
        // Static models: 80 bytes, XModel pointer at +0 (Load_XModelPtr 0x123700). Only
        // back-references (models loaded earlier in the zone) are supported.
        if (auto* sm = reinterpret_cast<uint8_t*>(array(c.staticModelList, c.numStaticModels, kAlign4)))
            for (unsigned i = 0; i < c.numStaticModels; i++)
                rawAssetPtr(sm + 80 * i, 4, 0, [&](uint8_t*) { throw Fail("zonesim: unsupported inline XModel"); });
        if (auto* m = array(c.materials, c.numMaterials, kAlign4))
            for (unsigned i = 0; i < c.numMaterials; i++) xstring(m[i].name);
        if (c.brushsides) applyAnchor();
        if (auto* s = array(c.brushsides, c.numBrushSides, kAlign4))  // 0x124140
            for (unsigned i = 0; i < c.numBrushSides; i++) plane1(s[i].plane);
        array(c.brushEdges, c.numBrushEdges, kAlign1);
        if (auto* n = array(c.nodes, c.numNodes, kAlign4))
            for (unsigned i = 0; i < c.numNodes; i++) plane1(n[i].plane);
        array(c.leafs, c.numLeafs, kAlign4);
        array(c.leafbrushes, c.numLeafBrushes, kAlign2);
        if (auto* n = array(c.leafbrushNodes, c.leafbrushNodesCount, kAlign4))
            for (unsigned i = 0; i < c.leafbrushNodesCount; i++)
                if (n[i].leafBrushCount > 0)
                    inlineOrRef(n[i].data.leaf.brushes, static_cast<size_t>(n[i].leafBrushCount), kAlign2);
        array(c.leafsurfaces, c.numLeafSurfaces, kAlign4);
        array(c.verts, c.vertCount, kAlign4);
        array(c.triIndices, 3ull * c.triCount, kAlign2);
        if (c.triEdgeIsWalkable)
            c.triEdgeIsWalkable = static_cast<unsigned char*>(
                stream(alloc(kAlign1), ((3 * c.triCount + 31) >> 3) & ~3u));
        array(c.borders, c.borderCount, kAlign4);
        if (auto* p = array(c.partitions, c.partitionCount, kAlign4))
            for (unsigned i = 0; i < c.partitionCount; i++) inlineOrRef(p[i].borders, 1, kAlign4);
        array(c.aabbTrees, c.aabbTreeCount, kAlign16);
        array(c.cmodels, c.numSubModels, kAlign4);
        if (auto* b = array(c.brushes, c.numBrushes, 127)) {
            for (unsigned i = 0; i < c.numBrushes; i++) {  // Load_cbrush_t 0x124020
                uint64_t raw = reinterpret_cast<uint64_t>(b[i].sides);
                if (raw == kFollow) {  // one side inline (0x1240d0), with its plane
                    b[i].sides = static_cast<iw4::cbrushside_t*>(stream(alloc(kAlign4), sizeof(iw4::cbrushside_t)));
                    plane1(b[i].sides->plane);
                } else if (raw) {
                    if (lenient_) rawRefs_.push_back(raw);
                    b[i].sides = static_cast<iw4::cbrushside_t*>(offsetToPointer(raw));
                }
                inlineOrRef(b[i].baseAdjacentSide, 1, kAlign1);
            }
        }
        array(c.brushBounds, c.numBrushes, 127);
        array(c.brushContents, c.numBrushes, kAlign4);
        array(c.smodelNodes, c.smodelNodeCount, kAlign4);
        if (c.mapEnts) mapEntsAt_ = rpos_;  // its struct is the next thing read
        assetPtr(c.mapEnts, 19, [&](iw4::MapEnts& m) { mapEnts(m); });  // Load_MapEntsPtr 0x11cd50
        if (lenient_ && (c.dynEntDefList[0] || c.dynEntDefList[1])) {
            // DynEntityDefs reference models/fx/physpresets this port doesn't load.
            stopped_ = "clipMap.dynEntDefList";
            pop();
            return;
        }
        // DynEntityDef lists (0x118b70): 112 each, xmodel (+32), destroyFx (+48), physPreset (+56).
        for (int k = 0; k < 2; k++) {
            if (!c.dynEntDefList[k]) continue;
            uint8_t* d = static_cast<uint8_t*>(stream(alloc(kAlign4), 112ull * c.dynEntCount[k]));
            c.dynEntDefList[k] = reinterpret_cast<iw4::DynEntityDef*>(d);
            for (unsigned i = 0; i < c.dynEntCount[k]; i++) {
                uint8_t* e = d + 112 * i;
                xmodelPtrAt(e + 32);
                fxPtrAt(e + 48);
                iw4::PhysPreset* pp = reinterpret_cast<iw4::PhysPreset*>(rd(e + 56));
                physPresetPtr(pp);
                wr(e + 56, pp);
            }
        }
        for (int k = 0; k < 2; k++) {
            push(BLOCK_RUNTIME);
            array(c.dynEntPoseList[k], c.dynEntCount[k], kAlign4);
            pop();
        }
        for (int k = 0; k < 2; k++) {
            push(BLOCK_RUNTIME);
            array(c.dynEntClientList[k], c.dynEntCount[k], kAlign4);
            pop();
        }
        for (int k = 0; k < 2; k++) {
            push(BLOCK_RUNTIME);
            array(c.dynEntCollList[k], c.dynEntCount[k], kAlign4);
            pop();
        }
        pop();
    }

    struct Saved {
        int block;
        uint32_t pos;
    };
    const std::vector<uint8_t>& img_;
    SimulatedZone& z_;
    size_t rpos_ = 0;
    uint8_t* base_[BLOCK_COUNT] = {};
    uint32_t pos_[BLOCK_COUNT] = {};
    uint32_t high_[BLOCK_COUNT] = {};
    int cur_ = BLOCK_TEMP;
    std::vector<Saved> stack_;
    // partial loads
    bool lenient_ = false;
    bool smodelsStopped_ = false;
    bool anchorPending_ = false;
    uint32_t anchorValue_ = 0;
    std::string stopped_;
    std::vector<uint64_t> rawRefs_;
    size_t mapEntsAt_ = 0;
};

}  // namespace

const uint8_t* SimulatedZone::resolve(uint64_t ref) const {
    if (!ref) return nullptr;
    uint64_t v = ref - 1, block = v >> 28, off = v & 0x0FFFFFFF;
    if (block >= 8 || !blockBase[block] || off >= blockUsed[block]) return nullptr;
    return blockBase[block] + off;
}

bool simulatePrefix(const std::vector<uint8_t>& zoneImage, SimulatedZone& out, size_t& loadedAssets,
                    std::string& stoppedAt) {
    out = SimulatedZone{};
    try {
        Loader(zoneImage, out).runPrefix(loadedAssets, stoppedAt);
        return true;
    } catch (const Fail& e) {
        stoppedAt = e.what();
        return false;
    } catch (const std::bad_alloc&) {
        stoppedAt = "zonesim: out of memory";
        return false;
    }
}

bool simulateLoad(const std::vector<uint8_t>& zoneImage, SimulatedZone& out, std::string& error) {
    out = SimulatedZone{};
    try {
        Loader(zoneImage, out).run();
        return true;
    } catch (const Fail& e) {
        error = e.what();
        return false;
    } catch (const std::bad_alloc&) {
        error = "zonesim: out of memory (bogus blockSize?)";
        return false;
    }
}

}  // namespace zone

namespace zone {
bool simulatePartial(const std::vector<uint8_t>& zoneImage, const std::vector<PartialAsset>& assets,
                     SimulatedZone& out, std::vector<PartialResult>& results, std::string& error) {
    out = SimulatedZone{};
    results.clear();
    try {
        Loader(zoneImage, out).runPartial(assets, results);
        return true;
    } catch (const Fail& e) {
        error = e.what();
        return false;
    } catch (const std::bad_alloc&) {
        error = "zonesim: out of memory";
        return false;
    }
}
}  // namespace zone
