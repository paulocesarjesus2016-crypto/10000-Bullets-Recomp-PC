#include "core.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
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

    if (c.renderer != L"pcsx2") c.renderer = L"classic";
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
    static const wchar_t* const langs[] = {L"auto", L"en", L"fr", L"de", L"it", L"es"};
    if (std::find_if(std::begin(langs), std::end(langs), [&](const wchar_t* l) { return c.language == l; }) == std::end(langs)) c.language = L"auto";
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
    get(L"advanced.language", out.language);

    out.renderer = toLower(out.renderer);
    out.look = toLower(out.look);
    out.sharp2d = toLower(out.sharp2d);
    out.deinterlace = toLower(out.deinterlace);
    out.presentMode = toLower(out.presentMode);
    out.language = toLower(out.language);
    out.iso = trim(out.iso);
    normalizeConfig(out);
    return true;
}

bool saveConfig(const std::wstring& path, const Config& cfgIn, std::wstring* error) {
    Config cfg = cfgIn;
    normalizeConfig(cfg);
    std::wstring t;
    t += L"; BulletsRecomp - configuracoes do launcher (10.000 Bullets, PS2 PAL SLES-53481)\r\n";
    t += L"; Editavel pela janela Configuracoes do launcher.\r\n";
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
    t += L"[audio]\r\n";
    t += L"volume=" + std::to_wstring(cfg.volume) + L"\r\n";
    t += std::wstring(L"mute=") + (cfg.mute ? L"on" : L"off") + L"\r\n";
    t += std::wstring(L"mute_background=") + (cfg.muteBackground ? L"on" : L"off") + L"\r\n";
    t += L"[advanced]\r\n";
    t += L"run_ahead=" + std::to_wstring(cfg.runAhead) + L"\r\n";
    t += L"ee_speed=" + std::to_wstring(cfg.eeSpeed) + L"\r\n";
    t += L"language=" + cfg.language + L"\r\n";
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
    p.gameName = cfg.name;
    p.gameDir = joinPath(joinPath(p.backendDir, L"games"), p.gameName);
    p.runnerExe = joinPath(joinPath(joinPath(p.backendDir, L"build"), L"native-" + p.gameName), L"ps2run.exe");
    p.configPath = configPath.empty() ? joinPath(p.rootDir, L"launcher.ini") : configPath;
    p.keysIniPath = joinPath(p.savesDir, L"keys.ini");
    p.memcardPath = joinPath(p.savesDir, L"memcard.ps2");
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
    if (!cfg.language.empty() && cfg.language != L"auto") { add(L"--language"); add(cfg.language); }

    plan.exe = paths.runnerExe;
    plan.args = a;

    plan.env.emplace_back(L"PS2_WINDOW_TITLE", L"10.000 Bullets");
    if (cfg.presentMode == L"fifo" || cfg.presentMode == L"mailbox" || cfg.presentMode == L"immediate")
        plan.env.emplace_back(L"PS2_PRESENT_MODE", cfg.presentMode);
    int ee = std::clamp(cfg.eeSpeed, 100, 400);
    if (ee != 100) plan.env.emplace_back(L"PS2_EE_SPEED", std::to_wstring(ee));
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
