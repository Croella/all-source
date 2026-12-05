#include "zone/soundalias.h"

#include <cstdio>
#include <cstring>
#include <sstream>

namespace sound {
namespace {

std::string quote(const std::string& s) { return "\"" + s + "\""; }
std::string hex(const std::vector<uint8_t>& b) {
    std::string out;
    char t[3];
    for (uint8_t c : b) std::snprintf(t, sizeof t, "%02x", c), out += t;
    return out.empty() ? "-" : out;
}
std::vector<uint8_t> unhex(const std::string& s) {
    std::vector<uint8_t> out;
    if (s == "-") return out;
    for (size_t i = 0; i + 1 < s.size(); i += 2) out.push_back(static_cast<uint8_t>(std::strtoul(s.substr(i, 2).c_str(), nullptr, 16)));
    return out;
}
std::string num(float v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}
// Tokens of a line: words, or "quoted strings" (may be empty).
std::vector<std::string> tokens(const std::string& line) {
    std::vector<std::string> out;
    size_t i = 0;
    while (i < line.size()) {
        const char c = line[i];
        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
        } else if (c == '"') {
            const size_t e = line.find('"', i + 1);
            out.push_back(line.substr(i + 1, (e == std::string::npos ? line.size() : e) - i - 1));
            i = e == std::string::npos ? line.size() : e + 1;
        } else if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') {
            break;
        } else {
            const size_t s = i;
            while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') i++;
            out.push_back(line.substr(s, i - s));
        }
    }
    return out;
}
uint32_t rd32(const std::vector<uint8_t>& b, size_t at) {
    uint32_t v = 0;
    if (at + 4 <= b.size()) std::memcpy(&v, &b[at], 4);
    return v;
}

}  // namespace

std::string format(const AliasList& list) {
    std::ostringstream o;
    o << "// iw4-radiant sound alias list: one block per variant (the game picks one per play)\n";
    o << "soundalias " << quote(list.name) << "\n";
    for (const Alias& a : list.aliases) {
        o << "{\n";
        o << "\tname " << quote(a.name) << "\n";
        if (!a.subtitle.empty()) o << "\tsubtitle " << quote(a.subtitle) << "\n";
        if (!a.secondary.empty()) o << "\tsecondary " << quote(a.secondary) << "\n";
        if (!a.chain.empty()) o << "\tchain " << quote(a.chain) << "\n";
        if (!a.mixerGroup.empty()) o << "\tmixergroup " << quote(a.mixerGroup) << "\n";
        if (a.fileType == 1) o << "\tfile loaded " << quote(a.loaded) << (a.fileExists ? "" : " missing") << "\n";
        else if (a.fileType == 2) o << "\tfile streamed " << quote(a.streamDir) << " " << quote(a.streamName) << (a.fileExists ? "" : " missing") << "\n";
        o << "\tvolume " << num(a.volMin) << " " << num(a.volMax) << "\n";
        o << "\tpitch " << num(a.pitchMin) << " " << num(a.pitchMax) << "\n";
        o << "\tdistance " << num(a.distMin) << " " << num(a.distMax) << "\n";
        o << "\tsequence " << a.sequence << "\n";
        char f[16];
        std::snprintf(f, sizeof f, "0x%x", static_cast<unsigned>(a.flags));
        o << "\tflags " << f << "\n";
        o << "\tvelocityMin " << num(a.velocityMin) << "\n";
        o << "\tslavePercentage " << num(a.slavePercentage) << "\n";
        o << "\tprobability " << num(a.probability) << "\n";
        o << "\tlfePercentage " << num(a.lfePercentage) << "\n";
        o << "\tcenterPercentage " << num(a.centerPercentage) << "\n";
        o << "\tstartDelay " << a.startDelay << "\n";
        o << "\tenvelope " << num(a.envelopMin) << " " << num(a.envelopMax) << " " << num(a.envelopPercentage) << "\n";
        if (!a.curve.empty()) o << "\tcurve " << quote(a.curve) << "\n";
        if (a.hasSpeakerMap) {
            o << "\tspeakermap " << quote(a.speakerMap.name) << " " << (a.speakerMap.isDefault ? 1 : 0);
            for (const auto& m : a.speakerMap.maps) o << " " << hex(m);
            o << "\n";
        }
        o << "\tmss " << hex(a.mssExtra) << "\n";
        o << "}\n";
    }
    return o.str();
}

bool parse(const std::string& text, AliasList& out, std::string& error) {
    out = AliasList{};
    std::istringstream in(text);
    std::string line;
    Alias* a = nullptr;
    int lineNo = 0;
    auto f = [](const std::vector<std::string>& t, size_t i) { return i < t.size() ? std::strtof(t[i].c_str(), nullptr) : 0.0f; };
    while (std::getline(in, line)) {
        lineNo++;
        const std::vector<std::string> t = tokens(line);
        if (t.empty()) continue;
        const std::string& k = t[0];
        if (k == "soundalias") {
            out.name = t.size() > 1 ? t[1] : "";
        } else if (k == "{") {
            out.aliases.emplace_back();
            a = &out.aliases.back();
        } else if (k == "}") {
            a = nullptr;
        } else if (!a) {
            error = "line " + std::to_string(lineNo) + ": '" + k + "' outside an alias block";
            return false;
        } else if (k == "name") a->name = t.size() > 1 ? t[1] : "";
        else if (k == "subtitle") a->subtitle = t.size() > 1 ? t[1] : "";
        else if (k == "secondary") a->secondary = t.size() > 1 ? t[1] : "";
        else if (k == "chain") a->chain = t.size() > 1 ? t[1] : "";
        else if (k == "mixergroup") a->mixerGroup = t.size() > 1 ? t[1] : "";
        else if (k == "file" && t.size() >= 3) {
            if (t[1] == "loaded") {
                a->fileType = 1;
                a->loaded = t[2];
                a->fileExists = !(t.size() > 3 && t[3] == "missing");
            } else if (t[1] == "streamed" && t.size() >= 4) {
                a->fileType = 2;
                a->streamDir = t[2];
                a->streamName = t[3];
                a->fileExists = !(t.size() > 4 && t[4] == "missing");
            }
        } else if (k == "volume") a->volMin = f(t, 1), a->volMax = f(t, 2);
        else if (k == "pitch") a->pitchMin = f(t, 1), a->pitchMax = f(t, 2);
        else if (k == "distance") a->distMin = f(t, 1), a->distMax = f(t, 2);
        else if (k == "sequence") a->sequence = static_cast<int32_t>(f(t, 1));
        else if (k == "flags") a->flags = static_cast<int32_t>(std::strtoul(t.size() > 1 ? t[1].c_str() : "0", nullptr, 0));
        else if (k == "velocityMin") a->velocityMin = f(t, 1);
        else if (k == "slavePercentage") a->slavePercentage = f(t, 1);
        else if (k == "probability") a->probability = f(t, 1);
        else if (k == "lfePercentage") a->lfePercentage = f(t, 1);
        else if (k == "centerPercentage") a->centerPercentage = f(t, 1);
        else if (k == "startDelay") a->startDelay = static_cast<int32_t>(f(t, 1));
        else if (k == "envelope") a->envelopMin = f(t, 1), a->envelopMax = f(t, 2), a->envelopPercentage = f(t, 3);
        else if (k == "curve") a->curve = t.size() > 1 ? t[1] : "";
        else if (k == "speakermap" && t.size() >= 7) {
            a->hasSpeakerMap = true;
            a->speakerMap.name = t[1];
            a->speakerMap.isDefault = t[2] == "1";
            for (int m = 0; m < 4; m++) a->speakerMap.maps[m] = unhex(t[3 + m]);
        } else if (k == "mss" && t.size() > 1) {
            a->mssExtra = unhex(t[1]);
            a->mssExtra.resize(8);
        }
    }
    if (out.name.empty() || out.aliases.empty()) {
        error = "no 'soundalias' name or no alias blocks";
        return false;
    }
    return true;
}

std::vector<uint8_t> toWav(const Wave& w) {
    uint16_t tag;
    std::memcpy(&tag, w.format, 2);
    const bool pcm = tag == 1;
    std::vector<uint8_t> o;
    auto put = [&](const void* p, size_t n) { o.insert(o.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n); };
    auto u32 = [&](uint32_t v) { put(&v, 4); };
    auto u16 = [&](uint16_t v) { put(&v, 2); };
    const uint32_t fmtSize = pcm ? 16 : 20;
    put("RIFF", 4);
    u32(static_cast<uint32_t>(4 + 8 + fmtSize + 8 + w.data.size()));
    put("WAVE", 4);
    put("fmt ", 4);
    u32(fmtSize);
    put(w.format, 16);
    if (!pcm) {  // ADPCM: cbSize + samples per block
        uint16_t channels, align;
        std::memcpy(&channels, w.format + 2, 2);
        std::memcpy(&align, w.format + 12, 2);
        u16(2);
        u16(static_cast<uint16_t>(channels ? (align - 4 * channels) * 8 / (4 * channels) + 1 : 0));
    }
    put("data", 4);
    u32(static_cast<uint32_t>(w.data.size()));
    put(w.data.data(), w.data.size());
    if (w.data.size() & 1) o.push_back(0);
    return o;
}

bool fromWav(const std::vector<uint8_t>& file, Wave& out, std::string& error) {
    out = Wave{};
    if (file.size() < 12 || std::memcmp(file.data(), "RIFF", 4) != 0 || std::memcmp(file.data() + 8, "WAVE", 4) != 0) {
        error = "not a RIFF/WAVE file";
        return false;
    }
    bool fmt = false, data = false;
    for (size_t at = 12; at + 8 <= file.size();) {
        const uint32_t size = rd32(file, at + 4);
        const size_t body = at + 8;
        if (body + size > file.size()) break;
        if (std::memcmp(&file[at], "fmt ", 4) == 0 && size >= 16) {
            std::memcpy(out.format, &file[body], 16);
            fmt = true;
        } else if (std::memcmp(&file[at], "data", 4) == 0) {
            out.data.assign(file.begin() + static_cast<std::ptrdiff_t>(body), file.begin() + static_cast<std::ptrdiff_t>(body + size));
            data = true;
        }
        at = body + size + (size & 1);
    }
    if (!fmt || !data) {
        error = "no fmt or data chunk";
        return false;
    }
    return true;
}

}  // namespace sound
