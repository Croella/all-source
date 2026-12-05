#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Randomised, animated sky + fog lighting ("volumetric_vary*" / "volumetric_lightning*" worldspawn
// keys): passing clouds dim the sun (shafts, fog scattering, flare, glare) and darken the sky and a
// little of the scene, the fog's density and colour slowly wander, and lightning strobes the sky,
// the scene and the fog. The baked lightmaps can't change, so this only drives the post passes.
// Header-only, so iw4r_mapload.dll (no core library) and the editor share the same curves.
namespace skyvary {

struct Params {
    bool on = false;            // clouds + fog drift
    float speed = 1;            // time scale (1: a cloud passes in roughly 20-40 s)
    float clouds = 0.6f;        // 0..1: how much a passing cloud dims the sun
    float sky = 0.35f;          // 0..1: how much it darkens the sky
    float world = 0.15f;        // 0..1: how much it dims the whole scene
    float cover = 0.5f;         // 0..1: share of the time the sun is behind a cloud
    float fog = 0.4f;           // 0..1: fog density wander (density x 1 +- this)
    float fogColor = 0.15f;     // 0..1: fog colour wander (warm/cool + brightness)
    float lightning = 0;        // flashes per minute (0 = none; works without "on")
    float lightningIntensity = 1;
    float lightningColor[3] = {0.75f, 0.8f, 1.0f};
    uint32_t seed = 0;          // 0: a different sequence every run
    bool active() const { return on || lightning > 0; }
};

struct State {
    float sun = 1;                        // x the sun's light (shafts, fog scattering, flare, glare veil)
    float sky = 1;                        // x the sky's colour
    float world = 1;                      // x the scene (not the sky)
    float fogDensity = 1;                 // x the fog density
    float fogTint[3] = {1, 1, 1};         // x the fog's ambient colour
    float flash = 0;                      // lightning 0..1 (already x intensity)
    float skyAdd[3] = {0, 0, 0};          // added to the sky (lightning)
    float worldFlash[3] = {0, 0, 0};      // scene x (1 + this) (lightning)
    float fogAdd[3] = {0, 0, 0};          // added to the fog's ambient colour (lightning)
};

inline float hash01(uint32_t n, uint32_t seed) {
    uint32_t h = n * 0x9E3779B1u ^ (seed * 0x85EBCA77u + 0x632BE5ABu);
    h ^= h >> 16, h *= 0x7FEB352Du, h ^= h >> 15, h *= 0x846CA68Bu, h ^= h >> 16;
    return static_cast<float>(h >> 8) * (1.0f / 16777216.0f);
}

// Smooth 1D value noise, 0..1.
inline float noise(double t, uint32_t seed) {
    const double fl = std::floor(t);
    const float f = static_cast<float>(t - fl), u = f * f * (3 - 2 * f);
    const uint32_t i = static_cast<uint32_t>(static_cast<int64_t>(fl));
    const float a = hash01(i, seed), b = hash01(i + 1, seed);
    return a + (b - a) * u;
}

// Three octaves, 0..1 (centred on 0.5).
inline float fbm(double t, uint32_t seed) {
    return 0.55f * noise(t, seed) + 0.3f * noise(t * 2.03 + 17.1, seed + 1) + 0.15f * noise(t * 4.11 + 31.7, seed + 2);
}

inline float smooth(float e0, float e1, float x) {
    const float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

// Lightning, 0..1: time is cut into slots of 60/rate seconds; most slots get one strike at a random
// moment, each strike 1-3 quick pulses that decay over ~0.6 s.
inline float lightningAt(const Params& p, double secs) {
    if (p.lightning <= 0) return 0;
    const double slot = std::max(1.5, 60.0 / std::min(p.lightning, 40.0f));
    const int64_t k = static_cast<int64_t>(std::floor(secs / slot));
    float best = 0;
    for (int64_t s = k - 1; s <= k; s++) {  // a strike late in the last slot can still be fading
        const uint32_t id = static_cast<uint32_t>(s) * 3u + 0x51u;
        if (hash01(id, p.seed) > 0.8f) continue;  // 1 in 5 slots stays quiet
        const double start = s * slot + hash01(id + 1, p.seed) * (slot - 0.9);
        const double tau = secs - start;
        if (tau < 0 || tau > 1.2) continue;
        const int pulses = 1 + static_cast<int>(hash01(id + 2, p.seed) * 2.999f);
        float v = 0;
        double at = 0;
        for (int i = 0; i < pulses; i++) {
            const double dt = tau - at;
            const float amp = i == 0 ? 1.0f : 0.5f + 0.5f * hash01(id + 10 + i, p.seed);
            if (dt >= 0) v = std::max(v, amp * static_cast<float>(std::exp(-dt / (i + 1 == pulses ? 0.18 : 0.06))));
            at += 0.07 + 0.15 * hash01(id + 20 + i, p.seed);
        }
        best = std::max(best, v);
    }
    return std::min(best, 1.0f);
}

inline State evaluate(const Params& p, double secs) {
    State s;
    if (p.on) {
        const double t = secs * std::max(0.0f, p.speed) / 20.0;
        // cloudiness 0..1: a band around the cover threshold so clouds drift in and out
        // (cover 0: never clouded, 1: always overcast)
        const float c = fbm(t, p.seed), thr = 1.12f - 1.24f * std::clamp(p.cover, 0.0f, 1.0f);
        const float cloud = smooth(thr - 0.12f, thr + 0.12f, c);
        s.sun = 1 - std::clamp(p.clouds, 0.0f, 1.0f) * cloud;
        s.sky = 1 - std::clamp(p.sky, 0.0f, 1.0f) * cloud;
        s.world = 1 - std::clamp(p.world, 0.0f, 1.0f) * cloud;
        const float fd = 2 * fbm(t * 0.6 + 101.3, p.seed + 7) - 1;
        s.fogDensity = std::max(0.0f, 1 + std::clamp(p.fog, 0.0f, 1.0f) * fd * 1.6f);
        const float fc = std::clamp(p.fogColor, 0.0f, 1.0f);
        const float warm = (2 * fbm(t * 0.4 + 203.9, p.seed + 11) - 1) * 1.6f * fc;
        const float bright = 1 + (2 * fbm(t * 0.5 + 307.1, p.seed + 13) - 1) * 1.2f * fc;
        const float shade = 1 - 0.5f * (1 - s.sky);  // the fog's ambient follows the sky a little
        s.fogTint[0] = std::max(0.0f, (1 + 0.5f * warm) * bright * shade);
        s.fogTint[1] = std::max(0.0f, bright * shade);
        s.fogTint[2] = std::max(0.0f, (1 - 0.5f * warm) * bright * shade);
    }
    const float f = lightningAt(p, secs) * std::max(0.0f, p.lightningIntensity);
    s.flash = f;
    for (int k = 0; k < 3; k++) {
        s.skyAdd[k] = p.lightningColor[k] * f * 0.8f;
        s.worldFlash[k] = p.lightningColor[k] * f * 0.45f;
        s.fogAdd[k] = p.lightningColor[k] * f * 0.6f;
    }
    return s;
}

}  // namespace skyvary
