#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Sound aliases in zone_source: zone_source/sounds/**/<alias>.sound (text, one block per alias
// variant) + the .wav files their loaded sounds come from (zone_source/sounds/<loaded name>, e.g.
// sounds/weapons/m240/fire.wav). Compiled into snd_alias_list_t assets (x64, from the loader:
// iw4mp 0x126550 / 0x126630): 24 {name, head, count}; aliases of 136:
//   0 aliasName, 8 subtitle, 16 secondaryAliasName, 24 chainAliasName, 32 mixerGroup (strings)
//   40 soundFile -> 24 {type u8 (1 loaded, 2 streamed), exists u8, +8 LoadedSound* | dir, +16 name}
//   48 sequence, 52 volMin, 56 volMax, 60 pitchMin, 64 pitchMax, 68 distMin, 72 distMax,
//   76 velocityMin, 80 flags, 84 slavePercentage, 88 probability, 92 lfePercentage,
//   96 centerPercentage, 100 startDelay, 104 volumeFalloffCurve (SndCurve*), 112 envelopMin,
//   116 envelopMax, 120 envelopPercentage, 128 speakerMap (80: isDefault u8, name +8, 2x2 channel
//   maps of 16 {entryCount u8, speakers (+8) 8 bytes each})
// LoadedSound (64): name; MssSound (56): WAVEFORMATEX (16, no cbSize) +0, 8 bytes +16, data size
// u32 +24, data +48 (loaded in TEMP, align 1).
namespace sound {

struct SpeakerMap {
    std::string name;
    bool isDefault = false;
    std::vector<uint8_t> maps[4];  // per channel map: 8 bytes per speaker entry
};

struct Alias {
    std::string name, subtitle, secondary, chain, mixerGroup;
    int fileType = 0;              // 0 none, 1 loaded (wav), 2 streamed (game's own sound files)
    bool fileExists = true;
    std::string loaded;            // loaded sound asset name (= its wav path under zone_source/sounds)
    std::string streamDir, streamName;
    int32_t sequence = 0, flags = 0, startDelay = 0;
    float volMin = 1, volMax = 1, pitchMin = 1, pitchMax = 1, distMin = 120, distMax = 1000, velocityMin = 0;
    float slavePercentage = 0, probability = 1, lfePercentage = 0, centerPercentage = 0;
    float envelopMin = 0, envelopMax = 0, envelopPercentage = 0;
    std::string curve;             // volumeFalloffCurve by name ("" = none)
    bool hasSpeakerMap = false;
    SpeakerMap speakerMap;
    std::vector<uint8_t> mssExtra = std::vector<uint8_t>(8);  // MssSound +16..24 as stock has it
};

struct AliasList {
    std::string name;
    std::vector<Alias> aliases;
};

std::string format(const AliasList& list);
bool parse(const std::string& text, AliasList& out, std::string& error);

// WAV <-> the loaded sound's WAVEFORMATEX (16 bytes) + sample data.
struct Wave {
    uint8_t format[16] = {};
    std::vector<uint8_t> data;
};
std::vector<uint8_t> toWav(const Wave& w);
bool fromWav(const std::vector<uint8_t>& file, Wave& out, std::string& error);

}  // namespace sound
