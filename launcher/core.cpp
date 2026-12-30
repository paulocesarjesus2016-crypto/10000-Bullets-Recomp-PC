#include "core.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <thread>

namespace fs = std::filesystem;

namespace br {

// ===========================================================================
// Texto / codificação
// ===========================================================================
std::wstring trim(const std::wstring& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

std::wstring toLower(std::wstring s) {
    for (auto& c : s) c = (wchar_t)towlower(c);
    return s;
}

std::wstring normalizeKey(const std::wstring& s) {
    std::wstring out;
    for (wchar_t c : s) {
        if (c == L' ' || c == L'\t' || c == L'_' || c == L'-' || c == L'\r' || c == L'\n') continue;
        out += (wchar_t)towlower(c);
    }
    return out;
}

static std::string wideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

static bool utf8ToWideStrict(const std::string& s, std::wstring& w) {
    w.clear();
    if (s.empty()) return true;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return false;
    w.resize((size_t)n);
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), w.data(), n) > 0;
}

static std::wstring ansiToWide(UINT cp, const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(cp, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

static std::wstring decodeTextBytes(std::string bytes) {
    if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF && (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF)
        bytes.erase(0, 3);
    std::wstring w;
    if (utf8ToWideStrict(bytes, w)) return w;
    return ansiToWide(CP_ACP, bytes);
}

std::wstring formatBytes(std::uint64_t bytes) {
    wchar_t buf[64];
    if (bytes >= (1ull << 30)) {
        double gb = (double)bytes / (double)(1ull << 30);
        swprintf(buf, 64, L"%.2f GB", gb);
        std::wstring s = buf;
        std::replace(s.begin(), s.end(), L'.', L',');
        return s;
    }
    if (bytes >= (1ull << 20)) {
        double mb = (double)bytes / (double)(1ull << 20);
        swprintf(buf, 64, L"%.1f MB", mb);
        std::wstring s = buf;
        std::replace(s.begin(), s.end(), L'.', L',');
        return s;
    }
    if (bytes >= 1024) {
        double kb = (double)bytes / 1024.0;
        swprintf(buf, 64, L"%.1f KB", kb);
        std::wstring s = buf;
        std::replace(s.begin(), s.end(), L'.', L',');
        return s;
    }
    swprintf(buf, 64, L"%llu B", (unsigned long long)bytes);
    return buf;
}

std::wstring formatTimestamp(const std::wstring& prefix) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[96];
    swprintf(buf, 96, L"%ls-%04d%02d%02d-%02d%02d%02d", prefix.c_str(), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

// ===========================================================================
// Arquivos e caminhos
// ===========================================================================
bool fileExists(const std::wstring& path) {
    if (path.empty()) return false;
    std::error_code ec;
    return fs::is_regular_file(fs::path(path), ec);
}

bool dirExists(const std::wstring& path) {
    if (path.empty()) return false;
    std::error_code ec;
    return fs::is_directory(fs::path(path), ec);
}

// true se a pasta existe e tem ao menos um PNG (o runtime só carrega o pack se houver substituições).
bool dirHasPng(const std::wstring& path) {
    if (!dirExists(path)) return false;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(fs::path(path), ec)) {
        if (ec) break;
        if (!entry.is_regular_file()) continue;
        const std::wstring name = toLower(entry.path().filename().wstring());
        if (name.size() >= 4 && name.substr(name.size() - 4) == L".png") return true;
    }
    return false;
}

// Pack de dublagem in-game (pack\vozes_ingame): index.txt na raiz + WAVs uNNN.wav.
bool dirHasIngamePack(const std::wstring& path) {
    if (!dirExists(path)) return false;
    std::error_code ec;
    if (!fs::is_regular_file(fs::path(joinPath(path, L"index.txt")), ec)) return false;
    for (const auto& entry : fs::directory_iterator(fs::path(path), ec)) {
        if (ec) break;
        if (!entry.is_regular_file()) continue;
        const std::wstring name = toLower(entry.path().filename().wstring());
        if (name.size() >= 4 && name.substr(name.size() - 4) == L".wav") return true;
    }
    return false;
}

// Pack de dublagem (gravacoes de dubladores em pack\vozes ou TTS local em pack\tts):
// <pasta>\<bloco>\<indice>.wav (um subdiretorio por bloco de legenda).
bool dirHasTtsPack(const std::wstring& path) {
    if (!dirExists(path)) return false;
    std::error_code ec;
    for (const auto& sub : fs::directory_iterator(fs::path(path), ec)) {
        if (ec) break;
        if (!sub.is_directory()) continue;
        std::error_code ec2;
        for (const auto& entry : fs::directory_iterator(sub.path(), ec2)) {
            if (ec2) break;
            if (!entry.is_regular_file()) continue;
            const std::wstring name = toLower(entry.path().filename().wstring());
            if (name.size() >= 4 && name.substr(name.size() - 4) == L".wav") return true;
        }
    }
    return false;
}

bool ensureDir(const std::wstring& path) {
    if (path.empty()) return false;
    std::error_code ec;
    if (fs::is_directory(fs::path(path), ec)) return true;
    fs::create_directories(fs::path(path), ec);
    return fs::is_directory(fs::path(path), ec);
}

std::wstring joinPath(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (b.size() >= 2 && b[1] == L':') return b; // caminho absoluto com unidade
    if (b[0] == L'\\' || b[0] == L'/') return b;
    std::wstring out = a;
    while (!out.empty() && (out.back() == L'\\' || out.back() == L'/')) out.pop_back();
    return out + L"\\" + b;
}

std::wstring parentDir(const std::wstring& path) {
    std::wstring p = path;
    while (p.size() > 3 && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
    size_t pos = p.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return L"";
    if (pos == 2 && p[1] == L':') return p.substr(0, 3); // "E:\"
    return p.substr(0, pos);
}

std::wstring fileNameOf(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    return pos == std::wstring::npos ? path : path.substr(pos + 1);
}

std::wstring exeDirectory() {
    std::wstring buf(MAX_PATH, L'\0');
    for (;;) {
        DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
        if (n == 0) return L"";
        if (n < buf.size()) { buf.resize(n); break; }
        if (buf.size() > 32768) { buf.resize(n); break; }
        buf.resize(buf.size() * 2);
    }
    return parentDir(buf);
}

static bool readFileBytes(const std::wstring& path, std::string& bytes, std::wstring* error) {
    std::ifstream f(fs::path(path), std::ios::binary);
    if (!f) {
        if (error) *error = L"Não foi possível abrir o arquivo: " + path;
        return false;
    }
    f.seekg(0, std::ios::end);
    std::streamoff size = f.tellg();
    if (size < 0) size = 0;
    f.seekg(0, std::ios::beg);
    bytes.resize((size_t)size);
    if (size > 0) f.read(bytes.data(), size);
    if (!f && !f.eof()) {
        if (error) *error = L"Falha ao ler o arquivo: " + path;
        return false;
    }
    return true;
}

bool readFileText(const std::wstring& path, std::wstring& text, std::wstring* error) {
    std::string bytes;
    if (!readFileBytes(path, bytes, error)) return false;
    text = decodeTextBytes(std::move(bytes));
    return true;
}

bool writeFileText(const std::wstring& path, const std::wstring& text, std::wstring* error, bool utf8Bom) {
    std::string bytes;
    if (utf8Bom) bytes += "\xEF\xBB\xBF";
    bytes += wideToUtf8(text);
    std::ofstream f(fs::path(path), std::ios::binary | std::ios::trunc);
    if (!f) {
        if (error) *error = L"Não foi possível gravar o arquivo: " + path;
        return false;
    }
    f.write(bytes.data(), (std::streamsize)bytes.size());
    f.flush();
    if (!f.good()) {
        if (error) *error = L"Falha ao gravar o arquivo: " + path;
        return false;
    }
    return true;
}

// ===========================================================================
// Configuração (launcher.ini)
// ===========================================================================
Config defaultConfig() {
    return Config{};
}

static bool parseBoolValue(const std::wstring& v, bool& out) {
    std::wstring s = toLower(trim(v));
    if (s == L"1" || s == L"on" || s == L"true" || s == L"yes" || s == L"sim") { out = true; return true; }
    if (s == L"0" || s == L"off" || s == L"false" || s == L"no" || s == L"nao" || s == L"não") { out = false; return true; }
    return false;
}

static bool parseStrictInt(const std::wstring& v, int& out) {
    std::wstring s = trim(v);
    if (s.empty() || s.size() > 10) return false;
    size_t i = 0;
    if (s[0] == L'+' || s[0] == L'-') i = 1;
    if (i >= s.size()) return false;
    for (size_t k = i; k < s.size(); ++k)
        if (s[k] < L'0' || s[k] > L'9') return false;
    out = _wtoi(s.c_str());
    return true;
}

void normalizeConfig(Config& c) {
    // name: mesmo conjunto aceito por scripts/port.sh (letras, dígitos, . _ -), sem começar com ponto
    std::wstring safe;
    for (wchar_t ch : c.name) {
        bool ok = (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9') || ch == L'_' || ch == L'-' || ch == L'.';
        if (ok) safe += ch;
    }
    if (safe.empty() || safe[0] == L'.') safe = kDefaultGameName;
    c.name = safe;

    if (c.renderer != L"pcsx2" && c.renderer != L"classic") c.renderer = L"pcsx2";
    c.scale = std::clamp(c.scale, 1, 8);
    if (c.renderer == L"classic" && c.scale > 4) c.scale = 4;

    static const wchar_t* const looks[] = {L"sharp_edges", L"sharp", L"crisp", L"crisp_edges", L"soft", L"soft_edges"};
    if (std::find_if(std::begin(looks), std::end(looks), [&](const wchar_t* l) { return c.look == l; }) == std::end(looks)) c.look = L"sharp_edges";
    if (c.sharp2d != L"soft" && c.sharp2d != L"sharp" && c.sharp2d != L"sharpest") c.sharp2d = L"sharp";
    if (c.deinterlace != L"auto" && c.deinterlace != L"off" && c.deinterlace != L"blend") c.deinterlace = L"auto";
    if (c.presentMode != L"auto" && c.presentMode != L"fifo" && c.presentMode != L"mailbox" && c.presentMode != L"immediate") c.presentMode = L"auto";
    c.volume = std::clamp(c.volume, 0, 100);
    c.runAhead = std::clamp(c.runAhead, 0, 2);
    c.eeSpeed = std::clamp(c.eeSpeed, 100, 400);
    if (c.videoRate != L"pal" && c.videoRate != L"ntsc") c.videoRate = L"pal";

    if (c.hdRemaster) {
        // Preset HD REMASTER: imagem mais nitida (4x, sharp, sharpest 2D, sem desentrelacamento suave).
        c.scale = std::max(c.scale, 4);
        c.look = L"sharp";
        c.sharp2d = L"sharpest";
        c.deinterlace = L"off";
    }
    c.skillPoints = std::clamp(c.skillPoints, 0, 999999);
    c.musicTrack = std::clamp(c.musicTrack, 0, kMusicTrackCount - 1);
    if (c.playSeconds < 0) c.playSeconds = 0;
    if (c.playSeconds > 9999999999LL) c.playSeconds = 9999999999LL;
    if (c.lastPlayed < 0) c.lastPlayed = 0;
    if (c.lastPlayed > 99999999999LL) c.lastPlayed = 99999999999LL;
}

bool loadConfig(const std::wstring& path, Config& out, std::wstring* error) {
    out = defaultConfig();
    if (!fileExists(path)) return true;
    std::wstring text;
    if (!readFileText(path, text, error)) return false;

    std::map<std::wstring, std::wstring> kv;
    std::wstring section;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find(L'\n', pos);
        std::wstring line = trim(text.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos));
        if (nl == std::wstring::npos) pos = text.size() + 1; else pos = nl + 1;
        if (line.empty() || line[0] == L';' || line[0] == L'#') continue;
        if (line[0] == L'[') {
            size_t close = line.find(L']');
            if (close != std::wstring::npos) section = toLower(trim(line.substr(1, close - 1))) + L".";
            continue;
        }
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = toLower(trim(line.substr(0, eq)));
        std::wstring value = trim(line.substr(eq + 1));
        if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"') value = value.substr(1, value.size() - 2);
        kv[section + key] = value;
    }

    auto get = [&](const wchar_t* key, std::wstring& dst) {
        auto it = kv.find(key);
        if (it != kv.end()) dst = it->second;
    };
    auto getBool = [&](const wchar_t* key, bool& dst) {
        auto it = kv.find(key);
        if (it == kv.end()) return;
        bool b = dst;
        if (parseBoolValue(it->second, b)) dst = b;
    };
    auto getInt = [&](const wchar_t* key, int& dst) {
        auto it = kv.find(key);
        if (it == kv.end()) return;
        int n = 0;
        if (parseStrictInt(it->second, n)) dst = n;
    };
    auto getLongLong = [&](const wchar_t* key, long long& dst) {
        auto it = kv.find(key);
        if (it == kv.end()) return;
        const std::wstring s = trim(it->second);
        if (s.empty() || s.size() > 14) return;
        size_t i = (s[0] == L'-' || s[0] == L'+') ? 1 : 0;
        if (i >= s.size()) return;
        for (size_t k = i; k < s.size(); ++k)
            if (s[k] < L'0' || s[k] > L'9') return;
        wchar_t* end = nullptr;
        const long long v = wcstoll(s.c_str(), &end, 10);
        if (end && *end == L'\0') dst = v;
    };

    get(L"game.iso", out.iso);
    get(L"game.name", out.name);
    get(L"video.renderer", out.renderer);
    getInt(L"video.scale", out.scale);
    getBool(L"video.widescreen", out.widescreen);
    getBool(L"video.fullscreen", out.fullscreen);
    get(L"video.look", out.look);
    get(L"video.sharp_2d", out.sharp2d);
    get(L"video.deinterlace", out.deinterlace);
    get(L"video.present_mode", out.presentMode);
    getInt(L"audio.volume", out.volume);
    getBool(L"audio.mute", out.mute);
    getBool(L"audio.mute_background", out.muteBackground);
    getInt(L"advanced.run_ahead", out.runAhead);
    getInt(L"advanced.ee_speed", out.eeSpeed);
    get(L"video.rate", out.videoRate);
    getBool(L"launch.fast_load", out.fastLoad);
    getBool(L"launch.pc_mode", out.pcMode);
    getBool(L"launch.xbox_buttons", out.xboxButtons);
    getBool(L"launch.unlock_fps", out.unlockFps);
    getBool(L"launch.hd_remaster", out.hdRemaster);
    getInt(L"mods.skill_points", out.skillPoints);
    getBool(L"mods.ammo50", out.modAmmo50);
    getBool(L"mods.ammo500", out.modAmmo500);
    getBool(L"mods.fast_reload", out.modFastReload);
    getBool(L"mods.slow_gage_drain", out.modSlowGageDrain);
    getBool(L"mods.fast_gage_fill", out.modFastGageFill);
    getBool(L"mods.low_damage", out.modLowDamage);
    getBool(L"mods.fast_shoot", out.modFastShoot);
    getBool(L"mods.fixed_aim", out.modFixedAim);
    getBool(L"launcher.music", out.music);
    getInt(L"launcher.music_track", out.musicTrack);
    getBool(L"launcher.auto_update", out.autoUpdate);
    getLongLong(L"launcher.play_seconds", out.playSeconds);
    getLongLong(L"launcher.last_played", out.lastPlayed);

    out.renderer = toLower(out.renderer);
    out.look = toLower(out.look);
    out.sharp2d = toLower(out.sharp2d);
    out.deinterlace = toLower(out.deinterlace);
    out.presentMode = toLower(out.presentMode);
    out.videoRate = toLower(out.videoRate);
    out.iso = trim(out.iso);
    normalizeConfig(out);
    return true;
}

bool saveConfig(const std::wstring& path, const Config& cfgIn, std::wstring* error) {
    Config cfg = cfgIn;
    normalizeConfig(cfg);
    std::wstring t;
    t += L"; BulletsRecomp - configuracoes do launcher (10.000 Bullets, SLES-53481)\r\n";
    t += L"; Editavel pelos cartoes de opcoes do launcher ou manualmente neste arquivo.\r\n";
    t += L"[game]\r\n";
    t += L"iso=" + cfg.iso + L"\r\n";
    t += L"name=" + cfg.name + L"\r\n";
    t += L"[video]\r\n";
    t += L"renderer=" + cfg.renderer + L"\r\n";
    t += L"scale=" + std::to_wstring(cfg.scale) + L"\r\n";
    t += std::wstring(L"widescreen=") + (cfg.widescreen ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"fullscreen=") + (cfg.fullscreen ? L"on" : L"off") + L"\r\n";
    t += L"look=" + cfg.look + L"\r\n";
    t += L"sharp_2d=" + cfg.sharp2d + L"\r\n";
    t += L"deinterlace=" + cfg.deinterlace + L"\r\n";
    t += L"present_mode=" + cfg.presentMode + L"\r\n";
    t += L"rate=" + cfg.videoRate + L"\r\n";
    t += L"[audio]\r\n";
    t += L"volume=" + std::to_wstring(cfg.volume) + L"\r\n";
    t += std::wstring(L"mute=") + (cfg.mute ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"mute_background=") + (cfg.muteBackground ? L"on" : L"off") + L"\r\n";
    t += L"[advanced]\r\n";
    t += L"run_ahead=" + std::to_wstring(cfg.runAhead) + L"\r\n";
    t += L"ee_speed=" + std::to_wstring(cfg.eeSpeed) + L"\r\n";
    t += L"[launch]\r\n";
    t += std::wstring(L"fast_load=") + (cfg.fastLoad ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"pc_mode=") + (cfg.pcMode ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"xbox_buttons=") + (cfg.xboxButtons ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"unlock_fps=") + (cfg.unlockFps ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"hd_remaster=") + (cfg.hdRemaster ? L"on" : L"off") + L"\r\n";
    t += L"[mods]\r\n";
    t += L"skill_points=" + std::to_wstring(cfg.skillPoints) + L"\r\n";
    t += std::wstring(L"ammo50=") + (cfg.modAmmo50 ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"ammo500=") + (cfg.modAmmo500 ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"fast_reload=") + (cfg.modFastReload ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"slow_gage_drain=") + (cfg.modSlowGageDrain ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"fast_gage_fill=") + (cfg.modFastGageFill ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"low_damage=") + (cfg.modLowDamage ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"fast_shoot=") + (cfg.modFastShoot ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"fixed_aim=") + (cfg.modFixedAim ? L"on" : L"off") + L"\r\n";
    t += L"[launcher]\r\n";
    t += std::wstring(L"music=") + (cfg.music ? L"on" : L"off") + L"\r\n";
    t += L"music_track=" + std::to_wstring(cfg.musicTrack) + L"\r\n";
    t += std::wstring(L"auto_update=") + (cfg.autoUpdate ? L"on" : L"off") + L"\r\n";
    t += L"play_seconds=" + std::to_wstring(cfg.playSeconds) + L"\r\n";
    t += L"last_played=" + std::to_wstring(cfg.lastPlayed) + L"\r\n";
    std::wstring dir = parentDir(path);
    if (!dir.empty()) ensureDir(dir);
    return writeFileText(path, t, error, false);
}

// ===========================================================================
// saves\keys.ini
// ===========================================================================
static const wchar_t* const kKeysMarker = L"# --- opcoes aplicadas pelo BulletsRecomp launcher ---";

std::wstring managedKeysBlock(const Config& cfgIn) {
    Config cfg = cfgIn;
    normalizeConfig(cfg);
    std::wstring s = std::wstring(kKeysMarker) + L"\r\n";
    s += L"renderer = " + cfg.renderer + L"\r\n";
    s += L"scale = " + std::to_wstring(cfg.scale) + L"\r\n";
    s += std::wstring(L"widescreen = ") + (cfg.widescreen ? L"on" : L"off") + L"\r\n";
    s += L"look = " + cfg.look + L"\r\n";
    s += L"sharp_2d = " + cfg.sharp2d + L"\r\n";
    s += L"deinterlace = " + cfg.deinterlace + L"\r\n";
    s += L"volume = " + std::to_wstring(cfg.volume) + L"\r\n";
    s += std::wstring(L"mute = ") + (cfg.mute ? L"on" : L"off") + L"\r\n";
    s += std::wstring(L"mute_in_background = ") + (cfg.muteBackground ? L"on" : L"off") + L"\r\n";
    return s;
}

std::wstring buildKeysIni(const std::wstring& existing, const Config& cfg) {
    static const std::set<std::wstring> managed = {
        L"renderer", L"scale", L"widescreen", L"look", L"sharp2d", L"deinterlace", L"volume", L"mute", L"muteinbackground"};
    std::wstring text = existing;
    if (!text.empty() && text[0] == 0xFEFF) text.erase(0, 1);

    std::vector<std::wstring> kept;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find(L'\n', pos);
        std::wstring raw = text.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos);
        if (nl == std::wstring::npos) pos = text.size() + 1; else pos = nl + 1;
        if (!raw.empty() && raw.back() == L'\r') raw.pop_back();
        std::wstring t = trim(raw);
        if (t == kKeysMarker) continue;
        if (!t.empty() && t[0] != L'#' && t[0] != L';' && t[0] != L'[') {
            size_t eq = raw.find(L'=');
            if (eq != std::wstring::npos && managed.count(normalizeKey(raw.substr(0, eq)))) continue;
        }
        kept.push_back(raw);
    }
    while (!kept.empty() && trim(kept.back()).empty()) kept.pop_back();

    std::wstring out;
    for (const auto& l : kept) { out += l; out += L"\r\n"; }
    if (!kept.empty()) out += L"\r\n";
    out += managedKeysBlock(cfg);
    return out;
}

bool writeKeysIni(const std::wstring& path, const Config& cfg, std::wstring* error) {
    std::wstring existing;
    if (fileExists(path)) {
        if (!readFileText(path, existing, error)) return false;
        if (!existing.empty() && existing[0] == 0xFEFF) existing.erase(0, 1);
    }
    std::wstring text = buildKeysIni(existing, cfg);
    if (existing == text) return true;
    std::wstring dir = parentDir(path);
    if (!dir.empty()) ensureDir(dir);
    return writeFileText(path, text, error, false);
}

// ===========================================================================
// Cópia de arquivos, modo PC (mempatch) e pack Xbox
// ===========================================================================
bool copyFileIfMissing(const std::wstring& src, const std::wstring& dst) {
    if (!fileExists(src)) return false;
    if (fileExists(dst)) return true;
    std::wstring dir = parentDir(dst);
    if (!dir.empty()) ensureDir(dir);
    return CopyFileW(src.c_str(), dst.c_str(), TRUE) != 0 || fileExists(dst);
}

static std::uint16_t rd16le(const std::uint8_t* p) { return (std::uint16_t)(p[0] | (p[1] << 8)); }
static std::uint32_t rd32le(const std::uint8_t* p) {
    return (std::uint32_t)p[0] | ((std::uint32_t)p[1] << 8) | ((std::uint32_t)p[2] << 16) | ((std::uint32_t)p[3] << 24);
}

// Gera o mempatch do modo PC a partir do ELF PAL (SLES-53481): troca a marca
// "PLAYSTATION(R)" por "PC" nas mensagens de memory card/salvamento, compactando cada
// mensagem e preenchendo com 00 até o fim do bloco. Endereços são VA (via PHDR PT_LOAD).
bool generatePcMempatch(const std::wstring& elfPath, const std::wstring& outPath, std::wstring* error) {
    std::string elfBytes;
    std::wstring readErr;
    if (!readFileBytes(elfPath, elfBytes, &readErr)) {
        if (error) *error = L"Não foi possível ler o ELF: " + readErr;
        return false;
    }
    const auto* d = reinterpret_cast<const std::uint8_t*>(elfBytes.data());
    const size_t n = elfBytes.size();
    if (n < 0x100 || std::memcmp(d, "\x7F" "ELF", 4) != 0 || d[4] != 1 || d[5] != 1) {
        if (error) *error = L"ELF fora do formato esperado (MIPS32 little-endian).";
        return false;
    }
    const std::uint32_t phoff = rd32le(d + 28);
    const std::uint16_t phentsize = rd16le(d + 42);
    const std::uint16_t phnum = rd16le(d + 44);
    struct Seg { std::uint32_t off, vaddr, filesz; };
    std::vector<Seg> segs;
    for (std::uint16_t i = 0; i < phnum; ++i) {
        const size_t at = (size_t)phoff + (size_t)i * phentsize;
        if (at + 0x20 > n) break;
        if (rd32le(d + at) != 1) continue; // PT_LOAD
        segs.push_back({rd32le(d + at + 4), rd32le(d + at + 8), rd32le(d + at + 16)});
    }
    if (segs.empty()) {
        if (error) *error = L"ELF sem segmentos PT_LOAD.";
        return false;
    }
    auto mapVa = [&](std::uint64_t fileOff, std::uint32_t& va) -> bool {
        for (const Seg& s : segs) {
            if (fileOff >= s.off && fileOff < (std::uint64_t)s.off + s.filesz) {
                va = (std::uint32_t)(s.vaddr + (fileOff - s.off));
                return true;
            }
        }
        return false;
    };

    static const std::uint8_t kPat[] = {0x30, 0x4C, 0x41, 0x59, 0x33, 0x54, 0x41, 0x54, 0x49, 0x4F, 0x4E, 0x8E, 0x12};
    static const std::uint8_t kRep[] = {0x30, 0x23};
    const size_t kPatLen = sizeof(kPat), kRepLen = sizeof(kRep);

    std::vector<size_t> hits;
    for (size_t i = 0; i + kPatLen <= n;) {
        const void* p = std::memchr(d + i, kPat[0], n - i - kPatLen + 1);
        if (!p) break;
        const size_t at = (const std::uint8_t*)p - d;
        if (std::memcmp(d + at, kPat, kPatLen) == 0) {
            hits.push_back(at);
            i = at + kPatLen;
        } else {
            i = at + 1;
        }
    }
    if (hits.empty()) {
        if (error) *error = L"Marca PlayStation não encontrada no ELF (jogo inesperado?).";
        return false;
    }
    // Região das mensagens de memory card/save (mesmo layout do PAL SLES-53481).
    const size_t kRegionStart = 0x68ea00;
    if (kRegionStart >= n || hits.front() < kRegionStart) {
        if (error) *error = L"Região de mensagens fora do esperado no ELF.";
        return false;
    }
    size_t regionEnd = n;
    for (size_t i = hits.back(); i + 1 < n; ++i) {
        if (d[i] == 0 && d[i + 1] == 0) { regionEnd = i; break; }
    }
    if (regionEnd <= hits.back()) {
        if (error) *error = L"Não foi possível delimitar a região de mensagens no ELF.";
        return false;
    }

    std::wstring text;
    text += L"# BulletsRecomp: mensagens de memory card sem a marca PlayStation (PlayStation(R)2 -> PC)\n";
    text += L"# <VA hex> <bytes hex> (compacta cada mensagem no mesmo inicio, terminador ff ff preservado)\n";
    int changed = 0;
    auto emitBlock = [&](size_t a, size_t b) {
        const size_t len = b - a;
        if (len == 0) return;
        std::vector<std::uint8_t> nb(d + a, d + b);
        bool any = false;
        for (size_t i = 0; i + kPatLen <= nb.size();) {
            if (std::memcmp(nb.data() + i, kPat, kPatLen) == 0) {
                // substitui e compacta o restante do bloco
                nb.erase(nb.begin() + i, nb.begin() + i + kPatLen);
                nb.insert(nb.begin() + i, kRep, kRep + kRepLen);
                any = true;
            } else {
                ++i;
            }
        }
        if (!any) return;
        if (nb.size() < len) nb.resize(len, 0);
        size_t diff = 0;
        while (diff < len && diff < nb.size() && nb[diff] == d[a + diff]) ++diff;
        if (diff >= len) return;
        std::uint32_t va = 0;
        if (!mapVa(a + diff, va)) return;
        ++changed;
        wchar_t head[16];
        swprintf(head, 16, L"%08X ", (unsigned)va);
        text += head;
        for (size_t i = diff; i < nb.size(); ++i) {
            if (i > diff) text += L' ';
            wchar_t hb[4];
            swprintf(hb, 4, L"%02X", (unsigned)nb[i]);
            text += hb;
        }
        text += L'\n';
    };
    size_t pos = kRegionStart;
    for (size_t i = kRegionStart; i + 1 < regionEnd;) {
        if (d[i] == 0 && d[i + 1] == 0) {
            size_t runEnd = i + 2;
            while (runEnd < regionEnd && d[runEnd] == 0) ++runEnd;
            if (i > pos) emitBlock(pos, i);
            pos = runEnd;
            i = runEnd;
        } else {
            ++i;
        }
    }
    if (pos < regionEnd) emitBlock(pos, regionEnd);

    if (changed == 0) {
        if (error) *error = L"Nenhuma mensagem com a marca PlayStation foi alterada.";
        return false;
    }
    std::wstring dir = parentDir(outPath);
    if (!dir.empty()) ensureDir(dir);
    if (!writeFileText(outPath, text, error, false)) return false;
    return true;
}

static bool sameFileContents(const std::wstring& a, const std::wstring& b) {
    std::ifstream fa(fs::path(a), std::ios::binary), fb(fs::path(b), std::ios::binary);
    if (!fa || !fb) return false;
    char ba[4096], bb[4096];
    for (;;) {
        fa.read(ba, sizeof(ba));
        fb.read(bb, sizeof(bb));
        const std::streamsize na = fa.gcount(), nb = fb.gcount();
        if (na != nb) return false;
        if (na > 0 && std::memcmp(ba, bb, static_cast<size_t>(na)) != 0) return false;
        if (na == 0) break;
    }
    return !fa.bad() && !fb.bad();
}

// Sincroniza os packs de textura (PNGs próprios, desenhados por scripts\make-ptbr-pack.py
// e scripts\make-xbox-pack.ps1) para saves\texpack. Nada do jogo é redistribuído.
//   - pack\ptbr: tradução pt-BR (tutoriais, HUD, menus, tela de título...), SEMPRE aplicada;
//   - pack\xbox: botões Xbox, aplicado só com xbox=true (chip "Botões Xbox").
// Compara o conteúdo (não só o tamanho) e remove de saves\texpack os PNGs que não existem
// mais nos packs ativos (ex.: pack Xbox desligado não deixa PNGs antigos para trás).
bool syncTexturePacks(const Paths& paths, bool xbox, std::wstring* error) {
    std::vector<std::wstring> sources;
    if (dirExists(paths.packPtbrDir)) sources.push_back(paths.packPtbrDir);
    if (xbox && dirExists(paths.packSourceDir)) sources.push_back(paths.packSourceDir);
    if (sources.empty()) {
        if (error) *error = L"Packs de textura ausentes em: " + paths.packPtbrDir;
        return false;
    }
    ensureDir(paths.texpackDir);
    std::error_code ec;
    int copied = 0, removed = 0;
    std::set<std::wstring> keep;
    for (const auto& dir : sources) {
        std::error_code ecDir;
        for (const auto& entry : fs::directory_iterator(fs::path(dir), ecDir)) {
            if (ecDir) break;
            if (!entry.is_regular_file()) continue;
            const std::wstring name = entry.path().filename().wstring();
            if (toLower(name.size() >= 4 ? name.substr(name.size() - 4) : name) != L".png") continue;
            keep.insert(toLower(name));
            const std::wstring src = joinPath(dir, name);
            const std::wstring dst = joinPath(paths.texpackDir, name);
            // mantém o pack sincronizado com a versão do launcher (conteúdo idêntico)
            if (!fileExists(dst) || !sameFileContents(src, dst)) {
                if (CopyFileW(src.c_str(), dst.c_str(), FALSE)) ++copied;
            }
        }
    }
    std::error_code ec2;
    for (const auto& entry : fs::directory_iterator(fs::path(paths.texpackDir), ec2)) {
        if (ec2) break;
        if (!entry.is_regular_file()) continue;
        const std::wstring name = entry.path().filename().wstring();
        const std::wstring low = toLower(name);
        if (low.size() < 4 || low.substr(low.size() - 4) != L".png") continue;
        if (keep.find(low) == keep.end() && DeleteFileW(entry.path().c_str())) ++removed;
    }
    (void)copied; (void)removed;
    if (!dirExists(paths.texpackDir)) {
        if (error) *error = L"Não foi possível preparar saves\\texpack.";
        return false;
    }
    return true;
}

// ===========================================================================
// Música do launcher: streams VDS (ADPCM PS2) da ISO -> índice + WAV
// ===========================================================================
static bool fileStamp(const std::wstring& path, std::uint64_t& size, std::uint64_t& mtime) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) return false;
    size = ((std::uint64_t)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    mtime = ((std::uint64_t)fad.ftLastWriteTime.dwHighDateTime << 32) | fad.ftLastWriteTime.dwLowDateTime;
    return true;
}

static std::wstring isoKey(const std::wstring& isoPath) {
    wchar_t full[MAX_PATH * 4];
    DWORD n = GetFullPathNameW(isoPath.c_str(), (DWORD)std::size(full), full, nullptr);
    std::wstring s = (n > 0 && n < std::size(full)) ? std::wstring(full, n) : isoPath;
    return toLower(s);
}

static bool scanVdsStreams(const std::wstring& isoPath, std::vector<MusicStream>& out, std::wstring* error) {
    out.clear();
    FILE* f = _wfopen(isoPath.c_str(), L"rb");
    if (!f) {
        if (error) *error = L"Não foi possível abrir a ISO para localizar a música.";
        return false;
    }
    _fseeki64(f, 0, SEEK_END);
    const std::uint64_t fileSize = (std::uint64_t)_ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    const size_t kChunk = 8u << 20; // 8 MB
    const size_t kOverlap = 0x40;
    std::vector<std::uint8_t> buf(kChunk + kOverlap);
    std::uint64_t pos = 0;
    bool ok = true;
    while (pos < fileSize && ok) {
        const size_t want = (size_t)std::min<std::uint64_t>(kChunk + kOverlap, fileSize - pos);
        _fseeki64(f, (std::int64_t)pos, SEEK_SET);
        const size_t got = std::fread(buf.data(), 1, want, f);
        if (got < 24) break;
        const size_t scanLimit = (pos + got >= fileSize) ? got : (got > kOverlap ? got - kOverlap : 0);
        for (size_t i = 0; i + 24 <= got && i < scanLimit;) {
            const uint8_t* p = (const uint8_t*)std::memchr(buf.data() + i, 'V', std::min(got - i, scanLimit - i + 3));
            if (!p) break;
            const size_t at = (size_t)(p - buf.data());
            if (at + 24 > got) { i = at + 1; continue; }
            const std::uint8_t* h = buf.data() + at;
            if (std::memcmp(h, "VDS ", 4) == 0) {
                const std::uint32_t size = rd32le(h + 4);
                const std::uint32_t hdr = rd32le(h + 8);
                const std::uint32_t rate = rd32le(h + 12);
                const std::uint32_t ch = rd32le(h + 16);
                const std::uint32_t blk = rd32le(h + 20);
                const std::uint64_t off = pos + at;
                if (size >= 0x1000 && size <= 0x4000000 && hdr == 0x10 && rate >= 8000 && rate <= 96000 && ch == 2 && blk == 0x400 &&
                    off + size <= fileSize && (out.empty() || off >= out.back().offset + out.back().size)) {
                    MusicStream ms;
                    ms.offset = off; ms.size = size; ms.rate = rate; ms.channels = ch;
                    out.push_back(ms);
                    i = at + 4;
                    continue;
                }
            }
            i = at + 1;
        }
        if (pos + got >= fileSize) break;
        pos += got - kOverlap;
    }
    std::fclose(f);
    if (out.empty()) {
        if (error) *error = L"Nenhum stream de música VDS encontrado na ISO.";
        return false;
    }
    return true;
}

bool loadMusicIndex(const Paths& paths, const std::wstring& isoPath, std::vector<MusicStream>& out, std::wstring* error) {
    out.clear();
    std::uint64_t size = 0, mtime = 0;
    if (!fileStamp(isoPath, size, mtime)) {
        if (error) *error = L"ISO não encontrada para extrair a música.";
        return false;
    }
    const std::wstring key = isoKey(isoPath);
    // tenta o índice em cache
    std::wstring txt;
    if (readFileText(paths.musicIndexPath, txt, nullptr)) {
        if (!txt.empty() && txt[0] == 0xFEFF) txt.erase(0, 1);
        std::wstring isoLine, sizeLine, mtimeLine, countLine;
        std::vector<MusicStream> cached;
        size_t p = 0;
        while (p <= txt.size()) {
            size_t nl = txt.find(L'\n', p);
            std::wstring line = trim(txt.substr(p, nl == std::wstring::npos ? std::wstring::npos : nl - p));
            if (nl == std::wstring::npos) p = txt.size() + 1; else p = nl + 1;
            if (line.empty() || line[0] == L'#') continue;
            size_t eq = line.find(L'=');
            if (eq != std::wstring::npos) {
                std::wstring k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
                if (k == L"iso") isoLine = v;
                else if (k == L"size") sizeLine = v;
                else if (k == L"mtime") mtimeLine = v;
                else if (k == L"count") countLine = v;
                continue;
            }
            unsigned long long off = 0, sz = 0, rate = 0, ch = 0;
            if (swscanf(line.c_str(), L"%llu %llu %llu %llu", &off, &sz, &rate, &ch) == 4) {
                MusicStream ms; ms.offset = off; ms.size = (std::uint32_t)sz; ms.rate = (std::uint32_t)rate; ms.channels = (std::uint32_t)ch;
                cached.push_back(ms);
            }
        }
        if (!cached.empty() && isoLine == key && sizeLine == std::to_wstring(size) && mtimeLine == std::to_wstring(mtime)) {
            out = std::move(cached);
            return true;
        }
    }
    // escaneia a ISO (primeira vez ou ISO alterada)
    std::wstring scanErr;
    if (!scanVdsStreams(isoPath, out, &scanErr)) {
        if (error) *error = scanErr;
        return false;
    }
    ensureDir(paths.musicDir);
    std::wstring idx;
    idx += L"# BulletsRecomp: indice de musicas VDS da ISO do usuario (gerado automaticamente)\r\n";
    idx += L"iso=" + key + L"\r\n";
    idx += L"size=" + std::to_wstring(size) + L"\r\n";
    idx += L"mtime=" + std::to_wstring(mtime) + L"\r\n";
    idx += L"count=" + std::to_wstring(out.size()) + L"\r\n";
    for (const MusicStream& m : out) {
        idx += std::to_wstring(m.offset) + L" " + std::to_wstring(m.size) + L" " + std::to_wstring(m.rate) + L" " + std::to_wstring(m.channels) + L"\r\n";
    }
    writeFileText(paths.musicIndexPath, idx, nullptr, false);
    return true;
}

namespace {
// Decodificador ADPCM do SPU2 (PS2), igual ao do hardware (e ao usado pelo runtime do jogo):
//   bloco de 16 bytes: byte 0 = shift (nibble baixo) / filtro (nibble alto), byte 1 = flags,
//   bytes 2..15 = 28 amostras de 4 bits (nibble baixo primeiro).
//   residual = ((int16)(nibble << 12)) >> shift
//   amostra  = clamp(residual + ((h1*f0 + h2*f1 + 32) >> 6))
// O estado (h1, h2) continua de bloco em bloco dentro do mesmo canal.
struct AdpcmDec {
    int h1 = 0, h2 = 0;
    static constexpr int kFilter[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};

    // Deslocamento aritmético (piso) portátil, equivalente ao >> de inteiros negativos.
    static int shiftArith(int v, int sh) {
        return v >= 0 ? (v >> sh) : -(((-v) + ((1 << sh) - 1)) >> sh);
    }

    void decodeBlock(const std::uint8_t* b, std::int16_t*& out) {
        const int shift = b[0] & 0x0F;
        int filt = (b[0] >> 4) & 0x0F;
        if (filt > 4) filt = 4;
        const int f0 = kFilter[filt][0], f1 = kFilter[filt][1];
        for (int i = 2; i < 16; ++i) {
            const int byte = b[i];
            for (int k = 0; k < 2; ++k) {
                const int nib = k == 0 ? (byte & 0x0F) : (byte >> 4);
                int sample = nib << 12;
                if (sample >= 0x8000) sample -= 0x10000; // (int16_t)(nibble << 12)
                sample = shiftArith(sample, shift);
                sample += shiftArith(h1 * f0 + h2 * f1 + 32, 6);
                if (sample > 32767) sample = 32767;
                else if (sample < -32768) sample = -32768;
                h2 = h1;
                h1 = sample;
                *out++ = (std::int16_t)sample;
            }
        }
    }
};
} // namespace

bool prepareMusicCache(const Paths& paths, std::wstring* error) {
    if (paths.musicDir.empty()) return false;
    const std::wstring stampPath = joinPath(paths.musicDir, L"decoder.txt");
    const std::wstring want = std::to_wstring(kMusicDecoderVersion);
    std::wstring txt;
    if (readFileText(stampPath, txt, nullptr)) {
        if (!txt.empty() && txt[0] == 0xFEFF) txt.erase(0, 1);
        if (trim(txt) == want) return true;
    }
    // Decodificador mudou (ex.: correção do interleave e da fórmula ADPCM na versão 3): os WAVs
    // em cache foram gerados com o decodificador antigo e precisam ser refeitos.
    if (!ensureDir(paths.musicDir)) {
        if (error) *error = L"Não foi possível preparar a pasta de música.";
        return false;
    }
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(joinPath(paths.musicDir, L"track_*.wav").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteFileW(joinPath(paths.musicDir, fd.cFileName).c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (!writeFileText(stampPath, want + L"\r\n", nullptr, false)) {
        if (error) *error = L"Não foi possível atualizar o marcador do cache de música.";
        return false;
    }
    return true;
}

bool extractMusicTrack(const std::wstring& isoPath, const MusicStream& stream, const std::wstring& wavPath, std::wstring* error) {
    FILE* f = _wfopen(isoPath.c_str(), L"rb");
    if (!f) {
        if (error) *error = L"Não foi possível abrir a ISO.";
        return false;
    }
    _fseeki64(f, 0, SEEK_END);
    const std::uint64_t fileSize = (std::uint64_t)_ftelli64(f);
    if (stream.offset >= fileSize || stream.size < 0x800 || stream.offset + stream.size > fileSize) {
        std::fclose(f);
        if (error) *error = L"Stream de música fora dos limites da ISO.";
        return false;
    }
    _fseeki64(f, (std::int64_t)stream.offset, SEEK_SET);
    std::vector<std::uint8_t> data(stream.size);
    const size_t got = std::fread(data.data(), 1, data.size(), f);
    std::fclose(f);
    if (got < 0x800 || std::memcmp(data.data(), "VDS ", 4) != 0) {
        if (error) *error = L"Stream VDS inválido na ISO.";
        return false;
    }
    std::uint32_t rate = rd32le(data.data() + 0x0C);
    std::uint32_t channels = rd32le(data.data() + 0x10);
    if (rate < 8000 || rate > 96000) rate = stream.rate ? stream.rate : 48000;
    if (channels != 1 && channels != 2) channels = 2;
    // Interleave do VDS no cabeçalho (+0x14): canais alternados em blocos desse tamanho em bytes
    // (0x400 = 64 blocos de ADPCM de 16 bytes por canal), e não bloco a bloco.
    const std::uint32_t interleave = rd32le(data.data() + 0x14);
    size_t chunkBlocks = interleave / 16;
    if (chunkBlocks == 0) chunkBlocks = 1;
    const size_t body = 0x800;
    const size_t end = got;
    const size_t nblocks = end > body ? (end - body) / 16 : 0;

    size_t framesPerCh = 0; // amostras (quadros) por canal; cada bloco de 16 bytes gera 28
    std::vector<std::int16_t> left, right;
    if (channels == 2) {
        auto channelBlockCount = [&](size_t half) {
            size_t blocks = 0;
            for (size_t s = 0; s < nblocks; s += 2 * chunkBlocks) {
                const size_t first = s + half * chunkBlocks;
                if (first >= nblocks) break;
                blocks += std::min(chunkBlocks, nblocks - first);
            }
            return blocks;
        };
        const size_t lBlocks = channelBlockCount(0), rBlocks = channelBlockCount(1);
        left.assign(lBlocks * 28, 0);
        right.assign(rBlocks * 28, 0);
        AdpcmDec decL, decR;
        std::int16_t* pl = left.data();
        std::int16_t* pr = right.data();
        for (size_t s = 0; s < nblocks; s += 2 * chunkBlocks) {
            const size_t lEnd = std::min(nblocks, s + chunkBlocks);
            for (size_t i = s; i < lEnd; ++i) decL.decodeBlock(data.data() + body + i * 16, pl);
            const size_t rStart = s + chunkBlocks;
            if (rStart >= nblocks) break;
            const size_t rEnd = std::min(nblocks, rStart + chunkBlocks);
            for (size_t i = rStart; i < rEnd; ++i) decR.decodeBlock(data.data() + body + i * 16, pr);
        }
        framesPerCh = std::min(lBlocks, rBlocks) * 28;
    } else {
        framesPerCh = nblocks * 28;
        left.assign(framesPerCh, 0);
        AdpcmDec dec;
        std::int16_t* out = left.data();
        for (size_t i = 0; i < nblocks; ++i) dec.decodeBlock(data.data() + body + i * 16, out);
    }

    std::wstring dir = parentDir(wavPath);
    if (!dir.empty()) ensureDir(dir);
    FILE* w = _wfopen(wavPath.c_str(), L"wb");
    if (!w) {
        if (error) *error = L"Não foi possível gravar o WAV: " + wavPath;
        return false;
    }
    const std::uint32_t frames = (std::uint32_t)framesPerCh;
    const std::uint32_t dataBytes = frames * channels * 2;
    auto w32 = [&](std::uint32_t v) { std::uint8_t b[4] = {(std::uint8_t)v, (std::uint8_t)(v >> 8), (std::uint8_t)(v >> 16), (std::uint8_t)(v >> 24)}; std::fwrite(b, 1, 4, w); };
    auto w16 = [&](std::uint16_t v) { std::uint8_t b[2] = {(std::uint8_t)v, (std::uint8_t)(v >> 8)}; std::fwrite(b, 1, 2, w); };
    std::fwrite("RIFF", 1, 4, w); w32(36 + dataBytes); std::fwrite("WAVE", 1, 4, w);
    std::fwrite("fmt ", 1, 4, w); w32(16); w16(1); w16((std::uint16_t)channels); w32(rate); w32(rate * channels * 2); w16((std::uint16_t)(channels * 2)); w16(16);
    std::fwrite("data", 1, 4, w); w32(dataBytes);
    if (channels == 2) {
        std::vector<std::int16_t> inter(framesPerCh * 2);
        for (size_t i = 0; i < framesPerCh; ++i) { inter[i * 2] = left[i]; inter[i * 2 + 1] = right[i]; }
        std::fwrite(inter.data(), 2, inter.size(), w);
    } else {
        std::fwrite(left.data(), 2, framesPerCh, w);
    }
    const bool ok = std::ferror(w) == 0;
    std::fclose(w);
    if (!ok) {
        if (error) *error = L"Falha ao gravar o WAV.";
        return false;
    }
    return true;
}

std::wstring musicTrackTitle(int track) {
    // Identificação por comparação dos envelopes de ataque/energia dos streams VDS da ISO PAL
    // com as prévias oficiais do álbum "Moonlit Shadow (10.000 Bullets) Original Soundtrack".
    // Só entra aqui o que teve correspondência inequívoca (melhor candidato isolado).
    if (track == 2) return L"Junk! Junk! Junk!";
    return std::wstring();
}

// ===========================================================================
// Atualizações pelo GitHub (WinHTTP + API de releases)
// ===========================================================================
int compareVersions(const std::wstring& aIn, const std::wstring& bIn) {
    auto parse = [](const std::wstring& in) {
        std::wstring s = trim(in);
        if (!s.empty() && (s[0] == L'v' || s[0] == L'V')) s.erase(0, 1);
        std::vector<int> v;
        int cur = 0; bool any = false;
        for (wchar_t ch : s) {
            if (ch >= L'0' && ch <= L'9') { cur = cur * 10 + (int)(ch - L'0'); any = true; }
            else if (ch == L'.') { v.push_back(any ? cur : 0); cur = 0; any = false; }
            else break;
        }
        if (any) v.push_back(cur);
        while (v.size() < 3) v.push_back(0);
        return v;
    };
    const auto va = parse(aIn), vb = parse(bIn);
    const size_t n = std::max(va.size(), vb.size());
    for (size_t i = 0; i < n; ++i) {
        const int x = i < va.size() ? va[i] : 0, y = i < vb.size() ? vb[i] : 0;
        if (x != y) return x > y ? 1 : -1;
    }
    return 0;
}

static bool jsonStringAfter(const std::string& body, const std::string& key, size_t from, std::string& out) {
    const std::string pat = "\"" + key + "\"";
    size_t p = body.find(pat, from);
    if (p == std::string::npos) return false;
    p = body.find(':', p + pat.size());
    if (p == std::string::npos) return false;
    ++p;
    while (p < body.size() && (body[p] == ' ' || body[p] == '\t' || body[p] == '\r' || body[p] == '\n')) ++p;
    if (p >= body.size() || body[p] != '"') return false;
    ++p;
    std::string r;
    while (p < body.size() && body[p] != '"') {
        if (body[p] == '\\' && p + 1 < body.size()) {
            ++p;
            char c = body[p];
            if (c == 'n') r += '\n';
            else if (c == 't') r += '\t';
            else if (c == 'r') r += '\r';
            else if (c == 'u' && p + 4 < body.size()) {
                // apenas escapes básicos; suficientes para tags/URLs
                p += 4;
            } else r += c;
        } else {
            r += body[p];
        }
        ++p;
    }
    out = r;
    return true;
}

UpdateInfo checkGithubUpdate(const std::wstring& repo) {
    UpdateInfo info;
    info.currentVersion = kLauncherVersion;
    HINTERNET ses = WinHttpOpen(L"BulletsRecomp-Launcher", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) { info.error = L"Não foi possível iniciar o WinHTTP."; return info; }
    WinHttpSetTimeouts(ses, 5000, 5000, 8000, 8000);
    UpdateInfo result;
    result.currentVersion = kLauncherVersion;
    HINTERNET con = WinHttpConnect(ses, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!con) { WinHttpCloseHandle(ses); result.error = L"Falha ao conectar em api.github.com."; return result; }
    // Lista as releases (mais recentes primeiro). A rota /releases/latest ignora pré-releases,
    // e as nossas versões beta são publicadas como pré-release.
    const std::wstring path = L"/repos/" + repo + L"/releases?per_page=10";
    HINTERNET req = WinHttpOpenRequest(con, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!req) {
        WinHttpCloseHandle(con); WinHttpCloseHandle(ses);
        result.error = L"Falha ao montar a consulta de atualização.";
        return result;
    }
    DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));
    const wchar_t* headers = L"Accept: application/vnd.github+json\r\nUser-Agent: BulletsRecomp-Launcher\r\nX-GitHub-Api-Version: 2022-11-28\r\n";
    BOOL ok = WinHttpSendRequest(req, headers, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(req, nullptr);
    DWORD status = 0, statusSize = sizeof(status);
    if (ok) WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
    std::string body;
    if (ok && status == 200) {
        for (;;) {
            DWORD avail = 0;
            if (!WinHttpQueryDataAvailable(req, &avail) || avail == 0) break;
            std::string chunk(avail, '\0');
            DWORD got = 0;
            if (!WinHttpReadData(req, chunk.data(), avail, &got) || got == 0) break;
            body.append(chunk.data(), got);
            if (body.size() > (1u << 20)) break;
        }
    }
    WinHttpCloseHandle(req); WinHttpCloseHandle(con); WinHttpCloseHandle(ses);
    if (!ok) { result.error = L"Sem conexão com o GitHub."; return result; }
    if (status == 404) { result.error = L"Nenhuma release publicada no GitHub ainda."; return result; }
    if (status != 200) { result.error = L"GitHub respondeu HTTP " + std::to_wstring(status) + L"."; return result; }
    std::string tag, url, zip;
    {
        size_t searchFrom = 0;
        while (true) {
            std::string cand;
            if (!jsonStringAfter(body, "tag_name", searchFrom, cand)) break;
            const size_t tagKey = body.find("\"tag_name\"", searchFrom);
            const size_t nextTagKey = body.find("\"tag_name\"", tagKey + 1);
            const size_t objEnd = nextTagKey == std::string::npos ? body.size() : nextTagKey;
            // O campo "url" (primeiro de cada release) marca o início do objeto no JSON.
            size_t objStart = body.rfind("\"url\":", tagKey);
            if (objStart == std::string::npos) objStart = searchFrom;
            const size_t draftPos = body.find("\"draft\": true", objStart);
            const bool isDraft = draftPos != std::string::npos && draftPos < objEnd;
            if (!isDraft) {
                tag = cand;
                jsonStringAfter(body, "html_url", tagKey, url);
                size_t at = objStart;
                std::string u;
                while (at < objEnd && jsonStringAfter(body, "browser_download_url", at, u)) {
                    std::string low = u;
                    for (char& c : low) c = (char)tolower((unsigned char)c);
                    if (low.size() >= 4 && low.substr(low.size() - 4) == ".zip") { zip = u; break; }
                    const size_t next = body.find("\"browser_download_url\"", at + 1);
                    if (next == std::string::npos || next >= objEnd) break;
                    at = next;
                }
                break;
            }
            searchFrom = objEnd;
        }
    }
    if (tag.empty()) { result.error = L"Nenhuma release publicada no GitHub ainda."; return result; }
    auto toWide = [](const std::string& s) {
        if (s.empty()) return std::wstring();
        int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring w((size_t)std::max(n, 0), L'\0');
        if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
        return w;
    };
    result.ok = true;
    result.latestTag = toWide(tag);
    result.releaseUrl = toWide(url);
    result.zipUrl = toWide(zip);
    result.updateAvailable = compareVersions(result.latestTag, kLauncherVersion) > 0;
    return result;
}

// ===========================================================================
// ISO 9660 / SYSTEM.CNF
// ===========================================================================
static std::uint32_t rd32(const std::uint8_t* p) {
    return (std::uint32_t)p[0] | ((std::uint32_t)p[1] << 8) | ((std::uint32_t)p[2] << 16) | ((std::uint32_t)p[3] << 24);
}

static bool readAt(HANDLE h, std::uint64_t off, void* buf, std::uint32_t len) {
    LARGE_INTEGER li{};
    li.QuadPart = (LONGLONG)off;
    if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return false;
    std::uint8_t* p = static_cast<std::uint8_t*>(buf);
    std::uint32_t left = len;
    while (left > 0) {
        DWORD got = 0;
        if (!ReadFile(h, p, left, &got, nullptr) || got == 0) return false;
        p += got;
        left -= got;
    }
    return true;
}

std::wstring serialFromBootFile(const std::wstring& bootFileIn) {
    std::wstring name = bootFileIn;
    size_t semi = name.find(L';');
    if (semi != std::wstring::npos) name = name.substr(0, semi);
    size_t slash = name.find_last_of(L"\\/");
    if (slash != std::wstring::npos) name = name.substr(slash + 1);
    name = toLower(name);
    for (auto& c : name) c = (wchar_t)towupper(c);
    if (name.size() != 11 || name[4] != L'_' || name[8] != L'.') return L"";
    for (int i : {0, 1, 2, 3})
        if (name[i] < L'A' || name[i] > L'Z') return L"";
    for (int i : {5, 6, 7, 9, 10})
        if (name[i] < L'0' || name[i] > L'9') return L"";
    return name.substr(0, 4) + L"-" + name.substr(5, 3) + name.substr(9, 2);
}

IsoInfo validateIso(const std::wstring& path) {
    IsoInfo info;
    if (trim(path).empty()) {
        info.error = L"Nenhuma ISO selecionada.";
        return info;
    }
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND || e == ERROR_INVALID_NAME)
            info.error = L"Arquivo ISO não encontrado: " + path;
        else
            info.error = L"Não foi possível abrir a ISO (erro " + std::to_wstring(e) + L"): " + path;
        return info;
    }
    struct Closer { HANDLE h; ~Closer() { CloseHandle(h); } } closer{h};

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(h, &size) || size.QuadPart < 0) {
        info.error = L"Não foi possível obter o tamanho da ISO.";
        return info;
    }
    info.sizeBytes = (std::uint64_t)size.QuadPart;
    if (info.sizeBytes < 17ull * 2048ull) {
        info.error = L"O arquivo é pequeno demais para ser uma ISO de DVD de PlayStation 2.";
        return info;
    }

    std::uint8_t pvd[2048];
    if (!readAt(h, 16ull * 2048ull, pvd, 2048)) {
        info.error = L"Falha de leitura no setor de descrição do volume da ISO.";
        return info;
    }
    if (pvd[0] != 1 || std::memcmp(pvd + 1, "CD001", 5) != 0) {
        info.error = L"O arquivo não é uma imagem ISO 9660 válida (assinatura CD001 ausente).";
        return info;
    }
    const std::uint16_t blockSize = (std::uint16_t)(pvd[128] | (pvd[129] << 8));
    if (blockSize != 2048) {
        info.error = L"ISO com setores de " + std::to_wstring(blockSize) + L" bytes não é suportada (esperado 2048).";
        return info;
    }

    // Volume ID (32 bytes, ASCII com espaços no fim)
    {
        std::wstring vol;
        for (int i = 0; i < 32; ++i) {
            std::uint8_t c = pvd[40 + i];
            if (c == 0) break;
            if (c >= 0x20 && c < 0x7F) vol += (wchar_t)c;
        }
        info.volumeId = trim(vol);
    }

    const std::uint8_t* root = pvd + 156;
    const std::uint32_t rootLba = rd32(root + 2);
    const std::uint32_t rootLen = rd32(root + 10);
    if (rootLba == 0 || rootLen < 34 || rootLen > (4u << 20)) {
        info.error = L"Diretório raiz da ISO inválido.";
        return info;
    }
    std::vector<std::uint8_t> dir(rootLen);
    if (!readAt(h, (std::uint64_t)rootLba * 2048ull, dir.data(), rootLen)) {
        info.error = L"Não foi possível ler o diretório raiz da ISO.";
        return info;
    }

    bool found = false;
    std::uint32_t cnfLba = 0, cnfSize = 0;
    for (std::uint32_t pos = 0; pos < rootLen;) {
        const std::uint8_t recLen = dir[pos];
        if (recLen == 0) {
            std::uint32_t next = (pos / 2048u + 1u) * 2048u;
            if (next <= pos) break;
            pos = next;
            continue;
        }
        if (recLen < 34 || pos + recLen > rootLen) break;
        const std::uint8_t* rec = &dir[pos];
        const std::uint8_t nameLen = rec[32];
        if (33u + nameLen <= recLen) {
            const bool special = (nameLen == 1 && ((rec[33] == 0) || (rec[33] == 1)));
            if (!special) {
                std::string nm(reinterpret_cast<const char*>(rec + 33), nameLen);
                size_t semi = nm.find(';');
                if (semi != std::string::npos) nm = nm.substr(0, semi);
                while (!nm.empty() && nm.back() == '.') nm.pop_back();
                std::wstring wname;
                for (unsigned char c : nm) wname += (wchar_t)towupper(c);
                if (wname == L"SYSTEM.CNF" && (rec[25] & 0x02) == 0) {
                    found = true;
                    cnfLba = rd32(rec + 2);
                    cnfSize = rd32(rec + 10);
                    break;
                }
            }
        }
        pos += recLen;
    }
    if (!found) {
        info.error = L"SYSTEM.CNF não encontrado na raiz da ISO: a imagem não parece ser um disco de PlayStation 2.";
        return info;
    }
    if (cnfLba == 0 || cnfSize == 0 || cnfSize > 65536) {
        info.error = L"SYSTEM.CNF inválido na ISO.";
        return info;
    }
    std::vector<std::uint8_t> raw(cnfSize);
    if (!readAt(h, (std::uint64_t)cnfLba * 2048ull, raw.data(), cnfSize)) {
        info.error = L"Não foi possível ler o SYSTEM.CNF da ISO.";
        return info;
    }

    // SYSTEM.CNF: linhas CHAVE = valor
    std::map<std::string, std::string> cnf;
    size_t cpos = 0;
    std::string cnfText(reinterpret_cast<const char*>(raw.data()), raw.size());
    while (cpos <= cnfText.size()) {
        size_t nl = cnfText.find('\n', cpos);
        std::string line = cnfText.substr(cpos, nl == std::string::npos ? std::string::npos : nl - cpos);
        if (nl == std::string::npos) cpos = cnfText.size() + 1; else cpos = nl + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\0' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        while (!k.empty() && (k.front() == ' ' || k.front() == '\t')) k.erase(k.begin());
        while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
        for (auto& ch : k) ch = (char)toupper((unsigned char)ch);
        if (!k.empty()) cnf[k] = v;
    }

    auto itBoot = cnf.find("BOOT2");
    if (itBoot == cnf.end() || trim(ansiToWide(CP_ACP, itBoot->second)).empty()) {
        info.error = L"SYSTEM.CNF sem a chave BOOT2: não é um disco de PlayStation 2 válido.";
        return info;
    }
    std::wstring bootVal = trim(ansiToWide(CP_ACP, itBoot->second));
    std::wstring bootPath = bootVal;
    size_t colon = bootPath.find(L':');
    if (colon != std::wstring::npos) bootPath = bootPath.substr(colon + 1);
    size_t slash = bootPath.find_last_of(L"\\/");
    if (slash != std::wstring::npos) bootPath = bootPath.substr(slash + 1);
    size_t semi = bootPath.find(L';');
    if (semi != std::wstring::npos) bootPath = bootPath.substr(0, semi);
    bootPath = trim(bootPath);
    if (bootPath.empty()) {
        info.error = L"BOOT2 inválido no SYSTEM.CNF: " + bootVal;
        return info;
    }
    info.bootFile = bootPath;
    info.serial = serialFromBootFile(bootPath);
    std::wstring compact;
    for (wchar_t c : toLower(info.serial)) if (c != L'-') compact += (wchar_t)towupper(c);
    if (compact.empty()) {
        info.error = L"BOOT2 não aponta para um executável de jogo reconhecível: " + bootVal;
        return info;
    }
    if (compact != kExpectedSerialCompact) {
        info.error = L"ISO de outro jogo (serial " + info.serial + L"). Este port espera 10.000 Bullets PAL, serial " + kExpectedSerial + L".";
        return info;
    }
    if (auto it = cnf.find("VER"); it != cnf.end()) info.version = trim(ansiToWide(CP_ACP, it->second));
    if (auto it = cnf.find("VMODE"); it != cnf.end()) info.vmode = trim(ansiToWide(CP_ACP, it->second));
    info.valid = true;
    return info;
}

std::wstring findLikelyIso(const std::wstring& configured) {
    if (!configured.empty() && validateIso(configured).valid) return configured;

    static const wchar_t* const subdirs[] = {L"JOGOS PS2", L"Jogos PS2", L"PS2", L"ISOs", L"Games", L"Jogos", L""};
    std::vector<std::wstring> drives;
    for (wchar_t d = L'J'; d <= L'N'; ++d) drives.push_back(std::wstring(1, d) + L":");
    for (wchar_t d = L'I'; d >= L'D'; --d) drives.push_back(std::wstring(1, d) + L":");
    drives.push_back(L"C:");

    for (const auto& drive : drives) {
        std::wstring root = drive + L"\\";
        UINT type = GetDriveTypeW(root.c_str());
        if (type != DRIVE_FIXED && type != DRIVE_REMOVABLE) continue;
        for (const wchar_t* sub : subdirs) {
            std::wstring dir = sub[0] ? joinPath(root, sub) : root;
            if (!dirExists(dir)) continue;
            WIN32_FIND_DATAW fd{};
            HANDLE f = FindFirstFileW((joinPath(dir, L"*.iso")).c_str(), &fd);
            if (f == INVALID_HANDLE_VALUE) continue;
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                std::uint64_t size = ((std::uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
                if (size < (400ull << 20)) continue;
                std::wstring nm = toLower(fd.cFileName);
                if (nm.find(L"bullet") == std::wstring::npos && nm.find(L"10.000") == std::wstring::npos && nm.find(L"10000") == std::wstring::npos)
                    continue;
                std::wstring full = joinPath(dir, fd.cFileName);
                if (validateIso(full).valid) {
                    FindClose(f);
                    return full;
                }
            } while (FindNextFileW(f, &fd));
            FindClose(f);
        }
    }
    return L"";
}

// ===========================================================================
// Caminhos do projeto e linha de comando
// ===========================================================================
Paths resolvePaths(const std::wstring& exePath, const std::wstring& configPath, const Config& cfgIn) {
    Config cfg = cfgIn;
    normalizeConfig(cfg);
    Paths p;
    p.rootDir = parentDir(exePath);
    if (p.rootDir.empty()) p.rootDir = exeDirectory();
    p.backendDir = joinPath(p.rootDir, L"backend");
    p.scriptsDir = joinPath(p.rootDir, L"scripts");
    p.savesDir = joinPath(p.rootDir, L"saves");
    p.logsDir = joinPath(p.savesDir, L"logs");
    p.musicDir = joinPath(p.savesDir, L"music");
    p.gameName = cfg.name;
    p.gameDir = joinPath(joinPath(p.backendDir, L"games"), p.gameName);
    p.runnerExe = joinPath(joinPath(joinPath(p.backendDir, L"build"), L"native-" + p.gameName), L"ps2run.exe");
    p.configPath = configPath.empty() ? joinPath(p.rootDir, L"launcher.ini") : configPath;
    p.keysIniPath = joinPath(p.savesDir, L"keys.ini");
    p.memcardPath = joinPath(p.savesDir, L"memcard.ps2");
    p.mempatchPath = joinPath(p.savesDir, L"mempatch_pc.txt");
    p.texpackDir = joinPath(p.savesDir, L"texpack");
    p.packPtbrDir = joinPath(joinPath(p.rootDir, L"pack"), L"ptbr");
    p.packSourceDir = joinPath(joinPath(p.rootDir, L"pack"), L"xbox");
    p.packTtsDir = joinPath(joinPath(p.rootDir, L"pack"), L"tts");
    p.packVozesDir = joinPath(joinPath(p.rootDir, L"pack"), L"vozes");
    p.packVozesIngameDir = joinPath(joinPath(p.rootDir, L"pack"), L"vozes_ingame");
    p.musicIndexPath = joinPath(p.musicDir, L"index.txt");
    p.buildScript = joinPath(p.scriptsDir, L"build-game.ps1");
    p.compilerExe = joinPath(joinPath(joinPath(joinPath(joinPath(p.backendDir, L"tools"), L"portable"), L"llvm-mingw"), L"bin"), L"clang++.exe");
    return p;
}

std::wstring elfPathFor(const Paths& paths, const IsoInfo& iso) {
    if (!iso.valid || iso.bootFile.empty()) return L"";
    return joinPath(joinPath(paths.gameDir, L"disc"), iso.bootFile);
}

std::wstring quoteArg(const std::wstring& arg) {
    if (arg.empty()) return L"\"\"";
    if (arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    for (size_t i = 0;; ++i) {
        size_t backslashes = 0;
        while (i < arg.size() && arg[i] == L'\\') { ++backslashes; ++i; }
        if (i == arg.size()) {
            out.append(backslashes * 2, L'\\');
            break;
        }
        if (arg[i] == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out += L'"';
        } else {
            out.append(backslashes, L'\\');
            out += arg[i];
        }
    }
    out += L'"';
    return out;
}

LaunchPlan buildLaunchPlan(const Paths& basePaths, const Config& cfg, const IsoInfo& iso, bool checkFiles) {
    LaunchPlan plan;
    Paths paths = basePaths;
    plan.workDir = paths.rootDir;

    if (!iso.valid || iso.bootFile.empty()) {
        plan.error = L"ISO inválida ou não selecionada. Escolha a ISO PAL de 10.000 Bullets (SLES-53481).";
        return plan;
    }
    if (paths.rootDir.empty() || paths.gameName.empty()) {
        plan.error = L"Configuração de caminhos inválida.";
        return plan;
    }
    paths.elfPath = elfPathFor(paths, iso);

    if (checkFiles) {
        if (!fileExists(paths.runnerExe)) {
            plan.error = L"Runner não encontrado:\n" + paths.runnerExe +
                         L"\n\nClique em \"Preparar / Compilar\" para gerar o port a partir da ISO.";
            return plan;
        }
        if (!fileExists(paths.elfPath)) {
            plan.error = L"Executável do jogo não encontrado em:\n" + paths.elfPath +
                         L"\n\nClique em \"Preparar / Compilar\" para refazer a compilação.";
            return plan;
        }
        if (cfg.iso.empty() || !fileExists(cfg.iso)) {
            plan.error = L"Arquivo ISO não encontrado:\n" + cfg.iso;
            return plan;
        }
    }

    std::wstring a;
    auto add = [&](const std::wstring& s) {
        if (!a.empty()) a += L' ';
        a += s;
    };
    add(quoteArg(paths.elfPath));
    add(L"--disc"); add(quoteArg(cfg.iso));
    add(L"--game-dir"); add(quoteArg(paths.gameDir));
    add(L"--quick-dir"); add(quoteArg(paths.savesDir));
    add(L"--memcard"); add(quoteArg(paths.memcardPath));
    add(cfg.fullscreen ? L"--fullscreen" : L"--window");
    if (cfg.widescreen) add(L"--widescreen");
    if (cfg.runAhead > 0) { add(L"--run-ahead"); add(std::to_wstring(std::clamp(cfg.runAhead, 0, 2))); }
    // 60 Hz nativo: forca o relogio de campos em 59,94 Hz (o disco e PAL/50 Hz; o jogo roda ~20% mais rapido).
    if (cfg.videoRate == L"ntsc") add(L"--ntsc");
    // Patches de dados/codigo gerados pelo build (pnach.py apply -> patches.txt): sem isto o runner abria o ELF
    // original sem os patches de dados (ex.: textos das mensagens de memory card).
    const std::wstring patchesTxt = joinPath(paths.gameDir, L"patches.txt");
    if (fileExists(patchesTxt)) { add(L"--patches"); add(quoteArg(patchesTxt)); }

    plan.exe = paths.runnerExe;
    plan.args = a;

    plan.env.emplace_back(L"PS2_WINDOW_TITLE", L"10.000 Bullets");
    // valores vazios removem a variável do ambiente do processo filho (evita vazamento de testes)
    plan.env.emplace_back(L"PS2_CD_FAST", cfg.fastLoad ? L"1" : L"");
    plan.env.emplace_back(L"PS2_TITLE_CLEAN", cfg.pcMode ? L"1" : L"");
    plan.env.emplace_back(L"PS2_TEX_DUMP", L"");
    if (cfg.pcMode && !paths.mempatchPath.empty() && fileExists(paths.mempatchPath))
        plan.env.emplace_back(L"PS2_MEMPATCH", paths.mempatchPath);
    else
        plan.env.emplace_back(L"PS2_MEMPATCH", L"");
    // Packs de textura (tradução pt-BR sempre + botões Xbox conforme o chip): o runtime substitui
    // as texturas do jogo pelos PNGs de saves\texpack (sincronizado pelo launcher antes de jogar).
    if (dirHasPng(paths.texpackDir))
        plan.env.emplace_back(L"PS2_TEX_PACK", paths.texpackDir);
    else
        plan.env.emplace_back(L"PS2_TEX_PACK", L"");
    // Traducao pt-BR dos dialogos: patch de bytes BRDPATCH gerado pelo build e copiado para a pasta do jogo.
    const std::wstring discPatch = joinPath(paths.gameDir, L"bullets-ptbr-disc.bin");
    if (fileExists(discPatch))
        plan.env.emplace_back(L"PS2_DISC_PATCH", discPatch);
    else
        plan.env.emplace_back(L"PS2_DISC_PATCH", L"");
    // Dublagem pt-BR dos filmes: gravacoes de dubladores em pack\vozes (prioridade fala a fala) e TTS local
    // em pack\tts (reserva). Os dois ficam fora do zip; sem WAVs a variavel fica vazia e o runtime segue
    // com o audio original do filme (ou com o outro pack, se houver).
    if (dirHasTtsPack(paths.packVozesDir))
        plan.env.emplace_back(L"PS2_VOICE_PACK", paths.packVozesDir);
    else
        plan.env.emplace_back(L"PS2_VOICE_PACK", L"");
    if (dirHasTtsPack(paths.packTtsDir))
        plan.env.emplace_back(L"PS2_TTS_PACK", paths.packTtsDir);
    else
        plan.env.emplace_back(L"PS2_TTS_PACK", L"");
    // Dublagem pt-BR das falas dentro do jogo (pack\vozes_ingame): index.txt + WAVs uNNN.wav.
    if (dirHasIngamePack(paths.packVozesIngameDir))
        plan.env.emplace_back(L"PS2_VOICE_INGAME", paths.packVozesIngameDir);
    else
        plan.env.emplace_back(L"PS2_VOICE_INGAME", L"");
    if (cfg.skillPoints > 0)
        plan.env.emplace_back(L"PS2_SKILL_POINTS", std::to_wstring(cfg.skillPoints));
    else
        plan.env.emplace_back(L"PS2_SKILL_POINTS", L"");
    // Mods de jogo (cartao MODS do launcher): cada um vira uma variavel de ambiente lida pelo runtime.
    plan.env.emplace_back(L"PS2_AMMO50", cfg.modAmmo50 ? L"1" : L"");
    plan.env.emplace_back(L"PS2_AMMO500", cfg.modAmmo500 ? L"1" : L"");
    plan.env.emplace_back(L"PS2_FAST_RELOAD", cfg.modFastReload ? L"1" : L"");
    plan.env.emplace_back(L"PS2_SLOW_GAGE_DRAIN", cfg.modSlowGageDrain ? L"1" : L"");
    plan.env.emplace_back(L"PS2_FAST_GAGE_FILL", cfg.modFastGageFill ? L"1" : L"");
    plan.env.emplace_back(L"PS2_LOW_DAMAGE", cfg.modLowDamage ? L"1" : L"");
    plan.env.emplace_back(L"PS2_FAST_SHOOT", cfg.modFastShoot ? L"1" : L"");
    plan.env.emplace_back(L"PS2_FIXED_AIM", cfg.modFixedAim ? L"1" : L"");
    plan.env.emplace_back(L"PS2_HD_REMASTER", cfg.hdRemaster ? L"1" : L"");
    if (cfg.presentMode == L"fifo" || cfg.presentMode == L"mailbox" || cfg.presentMode == L"immediate")
        plan.env.emplace_back(L"PS2_PRESENT_MODE", cfg.presentMode);
    int ee = std::clamp(cfg.eeSpeed, 100, 400);
    if (ee != 100) plan.env.emplace_back(L"PS2_EE_SPEED", std::to_wstring(ee));
    // FPS sem limite (60 Hz+): remove a espera pelo relogio/tela; o som fica fora de passo (opcao explicita).
    plan.env.emplace_back(L"PS2_NO_LIMIT", cfg.unlockFps ? L"1" : L"");
    if (fileExists(paths.compilerExe)) plan.env.emplace_back(L"PS2_VU_CXX", paths.compilerExe);

    plan.ok = true;
    return plan;
}

std::wstring buildGameCommand(const Paths& paths, const std::wstring& iso, const std::wstring& logFile) {
    std::wstring powershell = L"powershell.exe";
    wchar_t sysDir[MAX_PATH + 1] = L"";
    UINT n = GetSystemDirectoryW(sysDir, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        std::wstring full = std::wstring(sysDir) + L"\\WindowsPowerShell\\v1.0\\powershell.exe";
        if (fileExists(full)) powershell = quoteArg(full);
    }
    std::wstring cmd = powershell + L" -NoProfile -ExecutionPolicy Bypass -File " + quoteArg(paths.buildScript);
    cmd += L" -Iso " + quoteArg(iso);
    cmd += L" -Name " + quoteArg(paths.gameName);
    if (!logFile.empty()) cmd += L" -LogFile " + quoteArg(logFile);
    return cmd;
}

// ===========================================================================
// ProcessRunner
// ===========================================================================
static std::wstring decodeOutputLine(const std::string& bytes) {
    std::wstring w;
    if (utf8ToWideStrict(bytes, w)) return w;
    return ansiToWide(CP_OEMCP, bytes);
}

static std::vector<wchar_t> makeEnvBlock(const std::vector<std::pair<std::wstring, std::wstring>>& overrides) {
    std::map<std::wstring, std::wstring> vars; // chave em maiúsculas -> entrada "Chave=Valor"
    if (LPWCH block = GetEnvironmentStringsW()) {
        for (const wchar_t* p = block; *p;) {
            std::wstring entry(p);
            p += entry.size() + 1;
            size_t eq = entry.find(L'=');
            if (eq == std::wstring::npos || eq == 0) continue; // ignora pseudo-variáveis "=X:"
            vars[toLower(entry.substr(0, eq))] = entry;
        }
        FreeEnvironmentStringsW(block);
    }
    for (const auto& [k, v] : overrides) {
        std::wstring key = toLower(k);
        if (v.empty()) vars.erase(key);
        else vars[key] = k + L"=" + v;
    }
    std::vector<wchar_t> out;
    for (const auto& [k, entry] : vars) {
        out.insert(out.end(), entry.begin(), entry.end());
        out.push_back(L'\0');
    }
    out.push_back(L'\0');
    return out;
}

struct ProcessRunner::Impl {
    HANDLE job = nullptr;
    HANDLE process = nullptr;
    std::thread worker;
    std::atomic<bool> active{false};
    std::mutex mutex;
};

ProcessRunner::ProcessRunner() : impl_(new Impl()) {}

ProcessRunner::~ProcessRunner() {
    if (!impl_) return;
    if (impl_->active.load()) cancel();
    wait();
    delete impl_;
    impl_ = nullptr;
}

bool ProcessRunner::active() const {
    return impl_ && impl_->active.load();
}

bool ProcessRunner::start(const std::wstring& commandLine, const std::wstring& workDir,
                          const std::vector<std::pair<std::wstring, std::wstring>>& env,
                          std::function<void(const std::wstring&)> onLine,
                          std::function<void(int)> onExit) {
    if (!impl_ || impl_->active.load() || commandLine.empty()) return false;
    wait(); // limpa handles de uma execução anterior

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE readPipe = nullptr, writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) return false;
    if (!SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(readPipe); CloseHandle(writePipe);
        return false;
    }
    HANDLE nulIn = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    if (nulIn == INVALID_HANDLE_VALUE) {
        CloseHandle(readPipe); CloseHandle(writePipe);
        return false;
    }
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
        jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
    }

    std::vector<wchar_t> envBlock = makeEnvBlock(env);
    std::vector<wchar_t> cmd(commandLine.begin(), commandLine.end());
    cmd.push_back(L'\0');

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = nulIn;

    PROCESS_INFORMATION pi{};
    const std::wstring cwd = workDir.empty() ? std::wstring() : workDir;
    BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                             CREATE_SUSPENDED | CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
                             envBlock.data(), cwd.empty() ? nullptr : cwd.c_str(), &si, &pi);
    CloseHandle(writePipe);
    CloseHandle(nulIn);
    if (!ok) {
        CloseHandle(readPipe);
        if (job) CloseHandle(job);
        return false;
    }
    if (job) AssignProcessToJobObject(job, pi.hProcess); // se falhar (job do pai), o cancelamento usa TerminateProcess
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->job = job;
        impl_->process = pi.hProcess;
    }
    impl_->active.store(true);

    Impl* impl = impl_;
    impl->worker = std::thread([impl, readPipe, handleOut = onLine, handleExit = onExit]() {
        std::string pending;
        char buf[4096];
        DWORD got = 0;
        auto emit = [&](std::string& bytes) {
            if (!bytes.empty() && bytes.back() == '\r') bytes.pop_back();
            if (handleOut) handleOut(decodeOutputLine(bytes));
        };
        while (ReadFile(readPipe, buf, sizeof(buf), &got, nullptr) && got > 0) {
            pending.append(buf, got);
            size_t start = 0, nl;
            while ((nl = pending.find('\n', start)) != std::string::npos) {
                std::string line = pending.substr(start, nl - start);
                emit(line);
                start = nl + 1;
            }
            if (start > 0) pending.erase(0, start);
            if (pending.size() > 65536) {
                std::string line = pending;
                pending.clear();
                emit(line);
            }
        }
        if (!pending.empty()) emit(pending);
        CloseHandle(readPipe);

        HANDLE process = nullptr;
        {
            std::lock_guard<std::mutex> lock(impl->mutex);
            process = impl->process;
        }
        int exitCode = 1;
        if (process && WaitForSingleObject(process, INFINITE) == WAIT_OBJECT_0) {
            DWORD code = 0;
            if (GetExitCodeProcess(process, &code)) exitCode = (int)code;
        }
        impl->active.store(false);
        if (handleExit) handleExit(exitCode);
    });
    return true;
}

void ProcessRunner::cancel() {
    if (!impl_) return;
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->job) {
        if (TerminateJobObject(impl_->job, 1)) return;
    }
    if (impl_->process) TerminateProcess(impl_->process, 1);
}

void ProcessRunner::wait() {
    if (!impl_) return;
    if (impl_->worker.joinable()) impl_->worker.join();
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->job) { CloseHandle(impl_->job); impl_->job = nullptr; }
    if (impl_->process) { CloseHandle(impl_->process); impl_->process = nullptr; }
    impl_->active.store(false);
}

}  // namespace br
