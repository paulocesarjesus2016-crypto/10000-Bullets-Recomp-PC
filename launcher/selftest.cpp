// Autoteste do launcher (--selftest). Não abre janela; testa o núcleo (INI, ISO, keys.ini,
// linha de comando, mempatch PC, pack Xbox, música VDS, atualização GitHub, processos) e grava um relatório texto.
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
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace br {
namespace {

struct Report {
    std::wstring text;
    int passed = 0, failed = 0, skipped = 0;

    void pass(const std::wstring& name, const std::wstring& detail = L"") {
        ++passed;
        text += L"PASS " + name + (detail.empty() ? L"" : L" - " + detail) + L"\r\n";
    }
    void fail(const std::wstring& name, const std::wstring& detail) {
        ++failed;
        text += L"FAIL " + name + L" - " + detail + L"\r\n";
    }
    void skip(const std::wstring& name, const std::wstring& detail) {
        ++skipped;
        text += L"SKIP " + name + L" - " + detail + L"\r\n";
    }
    void check(bool cond, const std::wstring& name, const std::wstring& okDetail, const std::wstring& failDetail) {
        if (cond) pass(name, okDetail); else fail(name, failDetail);
    }
};

static bool contains(const std::wstring& hay, const std::wstring& needle) {
    return hay.find(needle) != std::wstring::npos;
}

static bool startsWith(const std::wstring& hay, const std::wstring& prefix) {
    return hay.size() >= prefix.size() && hay.compare(0, prefix.size(), prefix) == 0;
}

static size_t countOccurrences(const std::wstring& hay, const std::wstring& needle) {
    size_t n = 0, pos = 0;
    while ((pos = hay.find(needle, pos)) != std::wstring::npos) { ++n; pos += needle.size(); }
    return n;
}

static void writeOut(const std::wstring& text) {
    std::string utf8;
    int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    if (n > 0) {
        utf8.resize((size_t)n);
        WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), utf8.data(), n, nullptr, nullptr);
    }
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) {
        DWORD type = GetFileType(h);
        if (type == FILE_TYPE_PIPE || type == FILE_TYPE_DISK) {
            DWORD written = 0;
            WriteFile(h, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
            return;
        }
    }
    if (AttachConsole(ATTACH_PARENT_PROCESS) || GetLastError() == ERROR_ACCESS_DENIED) {
        HANDLE con = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (con != INVALID_HANDLE_VALUE) {
            DWORD mode = 0, written = 0;
            if (GetConsoleMode(con, &mode)) WriteConsoleW(con, text.data(), (DWORD)text.size(), &written, nullptr);
            else WriteFile(con, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
            CloseHandle(con);
        }
    }
}

static std::wstring makeTempRoot() {
    wchar_t tmp[MAX_PATH + 1] = L"";
    DWORD n = GetTempPathW(MAX_PATH, tmp);
    std::wstring base = (n > 0 && n <= MAX_PATH) ? std::wstring(tmp, n) : L".";
    return joinPath(base, L"BulletsRecomp-selftest-" + std::to_wstring((unsigned long)GetCurrentProcessId()));
}

static std::string readBytes(const std::wstring& path, size_t maxBytes = (size_t)-1) {
    std::ifstream f(fs::path(path), std::ios::binary);
    if (!f) return std::string();
    std::string s;
    f.seekg(0, std::ios::end);
    std::streamoff sz = f.tellg();
    if (sz < 0) return std::string();
    f.seekg(0, std::ios::beg);
    size_t want = (size_t)sz;
    if (want > maxBytes) want = maxBytes;
    s.resize(want);
    if (want) f.read(s.data(), (std::streamsize)want);
    return s;
}

static std::vector<std::wstring> listPng(const std::wstring& dir) {
    std::vector<std::wstring> out;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(fs::path(dir), ec)) {
        if (ec) break;
        if (!entry.is_regular_file()) continue;
        const std::wstring n = toLower(entry.path().filename().wstring());
        if (n.size() >= 4 && n.substr(n.size() - 4) == L".png") out.push_back(entry.path().filename().wstring());
    }
    return out;
}

static std::wstring normalizeTextForCompare(const std::wstring& in) {
    std::wstring s = in;
    if (!s.empty() && s[0] == 0xFEFF) s.erase(0, 1);
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) {
        if (c == L'\r') continue;
        out += c;
    }
    while (!out.empty() && (out.back() == L'\n' || out.back() == L' ' || out.back() == L'\t')) out.pop_back();
    return out;
}

static std::uint32_t rd32at(const std::string& b, size_t off) {
    if (off + 4 > b.size()) return 0;
    return (std::uint32_t)(std::uint8_t)b[off] | ((std::uint32_t)(std::uint8_t)b[off + 1] << 8) |
           ((std::uint32_t)(std::uint8_t)b[off + 2] << 16) | ((std::uint32_t)(std::uint8_t)b[off + 3] << 24);
}

static std::uint16_t rd16at(const std::string& b, size_t off) {
    if (off + 2 > b.size()) return 0;
    return (std::uint16_t)((std::uint8_t)b[off] | ((std::uint16_t)(std::uint8_t)b[off + 1] << 8));
}

static std::wstring envValue(const LaunchPlan& p, const std::wstring& key, bool& found) {
    found = false;
    for (const auto& [k, v] : p.env) {
        if (k == key) { found = true; return v; }
    }
    return std::wstring();
}

static bool isHex(const std::wstring& s) {
    if (s.empty()) return false;
    for (wchar_t c : s) {
        const bool ok = (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'F') || (c >= L'a' && c <= L'f');
        if (!ok) return false;
    }
    return true;
}

}  // namespace

int runSelfTest(const std::wstring& exeDir, const std::wstring& configOverride, const std::wstring& reportPath) {
    Report r;
    const std::wstring tmpRoot = makeTempRoot();
    std::error_code ec;
    fs::remove_all(fs::path(tmpRoot), ec);
    ensureDir(tmpRoot);
    const std::wstring configPath = configOverride.empty() ? joinPath(exeDir, L"launcher.ini") : configOverride;

    // 1. Texto e quoting -----------------------------------------------------
    {
        bool ok = trim(L"  abc \r\n") == L"abc";
        ok = ok && normalizeKey(L" Mute_In-Background ") == L"muteinbackground";
        ok = ok && normalizeKey(L"sharp_2d") == L"sharp2d";
        ok = ok && formatBytes(1452408832ull) == L"1,35 GB";
        ok = ok && formatBytes(512ull) == L"512 B";
        r.check(ok, L"texto-e-formatacao", L"trim/normalizeKey/formatBytes ok", L"resultado inesperado em trim/normalizeKey/formatBytes");
    }
    {
        bool ok = true;
        ok = ok && quoteArg(L"abc") == L"abc";
        ok = ok && quoteArg(L"C:\\A B\\c.iso") == L"\"C:\\A B\\c.iso\"";
        ok = ok && quoteArg(L"") == L"\"\"";
        ok = ok && quoteArg(L"C:\\dir with space\\") == L"\"C:\\dir with space\\\\\"";
        ok = ok && quoteArg(L"a\"b") == L"\"a\\\"b\"";
        r.check(ok, L"quote-args", L"aspas e barras invertidas finais ok", L"quoteArg devolveu valor inesperado");
    }
    {
        bool ok = serialFromBootFile(L"SLES_534.81;1") == L"SLES-53481";
        ok = ok && serialFromBootFile(L"cdrom0:\\SLES_534.81;1") == L"SLES-53481";
        ok = ok && serialFromBootFile(L"sles_534.81") == L"SLES-53481";
        ok = ok && serialFromBootFile(L"SLUS_200.00") == L"SLUS-20000";
        ok = ok && serialFromBootFile(L"lixo") == L"";
        r.check(ok, L"serial-bootfile", L"serial extraído do nome do executável (BOOT2)", L"serialFromBootFile devolveu valor inesperado");
    }

    // 2. launcher.ini ---------------------------------------------------------
    const std::wstring iniPath = joinPath(tmpRoot, L"launcher.ini");
    Config sample;
    sample.iso = L"J:\\JOGOS PS2\\10.000 BULLETS.iso";
    sample.renderer = L"pcsx2";
    sample.scale = 6;
    sample.widescreen = true;
    sample.fullscreen = true;
    sample.look = L"crisp_edges";
    sample.sharp2d = L"sharpest";
    sample.deinterlace = L"blend";
    sample.presentMode = L"fifo";
    sample.volume = 73;
    sample.mute = true;
    sample.muteBackground = true;
    sample.runAhead = 2;
    sample.eeSpeed = 200;
    sample.videoRate = L"ntsc";
    sample.unlockFps = true;
    sample.fastLoad = false;
    sample.pcMode = false;
    sample.xboxButtons = false;
    sample.skillPoints = 12345;
    sample.modAmmo50 = true;
    sample.modAmmo500 = true;
    sample.modFastReload = true;
    sample.modSlowGageDrain = true;
    sample.modFastGageFill = true;
    sample.modLowDamage = true;
    sample.modFastShoot = true;
    sample.modFixedAim = true;
    sample.music = false;
    sample.musicTrack = 4;
    sample.autoUpdate = false;
    sample.playSeconds = 4567;
    sample.lastPlayed = 1766800000LL;
    {
        std::wstring err;
        bool saved = saveConfig(iniPath, sample, &err);
        Config loaded;
        bool okLoad = saved && loadConfig(iniPath, loaded, &err);
        bool same = okLoad && loaded.iso == sample.iso && loaded.name == sample.name && loaded.renderer == L"pcsx2" && loaded.scale == 6 &&
                    loaded.widescreen && loaded.fullscreen && loaded.look == L"crisp_edges" && loaded.sharp2d == L"sharpest" &&
                    loaded.deinterlace == L"blend" && loaded.presentMode == L"fifo" && loaded.volume == 73 && loaded.mute &&
                    loaded.muteBackground && loaded.runAhead == 2 && loaded.eeSpeed == 200 && !loaded.hdRemaster &&
                    loaded.videoRate == L"ntsc" && loaded.unlockFps &&
                    !loaded.fastLoad && !loaded.pcMode && !loaded.xboxButtons && loaded.skillPoints == 12345 &&
                    loaded.modAmmo50 && loaded.modAmmo500 && loaded.modFastReload && loaded.modSlowGageDrain && loaded.modFastGageFill &&
                    loaded.modLowDamage && loaded.modFastShoot && loaded.modFixedAim &&
                    !loaded.music && loaded.musicTrack == 4 && !loaded.autoUpdate &&
                    loaded.playSeconds == 4567 && loaded.lastPlayed == 1766800000LL;
        r.check(same, L"config-roundtrip", L"launcher.ini gravado e relido com todos os campos (inclui [launch]/[mods]/[launcher])", saved ? L"valores relidos diferentes do gravado" : (L"falha ao gravar: " + err));
    }
    {
        Config loaded;
        std::wstring err;
        bool ok = loadConfig(joinPath(tmpRoot, L"nao-existe.ini"), loaded, &err);
        ok = ok && loaded.renderer == L"pcsx2" && loaded.scale == 1 && !loaded.widescreen && !loaded.fullscreen &&
             loaded.look == L"sharp_edges" && loaded.sharp2d == L"sharp" && loaded.deinterlace == L"auto" &&
             loaded.presentMode == L"auto" && loaded.volume == 100 && !loaded.mute && !loaded.muteBackground &&
             loaded.runAhead == 0 && loaded.eeSpeed == 100 && !loaded.hdRemaster &&
             loaded.videoRate == L"pal" && !loaded.unlockFps && loaded.name == L"10000bullets" &&
             loaded.fastLoad && loaded.pcMode && loaded.xboxButtons && loaded.skillPoints == 5000 &&
             !loaded.modAmmo50 && !loaded.modAmmo500 && !loaded.modFastReload && !loaded.modSlowGageDrain && !loaded.modFastGageFill &&
             !loaded.modLowDamage && !loaded.modFastShoot && !loaded.modFixedAim &&
             loaded.music && loaded.musicTrack == kDefaultMusicTrack && loaded.autoUpdate &&
             loaded.playSeconds == 0 && loaded.lastPlayed == 0;
        ok = ok && kDefaultMusicTrack == 2 && musicTrackTitle(kDefaultMusicTrack) == L"Junk! Junk! Junk!" &&
             musicTrackTitle(0).empty() && musicTrackTitle(19).empty();
        r.check(ok, L"config-defaults", L"arquivo ausente devolve os padrões (Acelerado, otimizações e extras ligados, +5.000 pontos, música ligada na faixa 3 = Junk! Junk! Junk!)", L"padrões inesperados");
    }
    {
        // Arquivo no formato antigo (0.1.0), sem [launch]/[mods]/[launcher].
        const std::wstring legacy =
            L"; BulletsRecomp - configuracoes do launcher (10.000 Bullets, PS2 PAL SLES-53481)\r\n"
            L"[game]\r\niso=J:\\old\\bullets.iso\r\nname=10000bullets\r\n"
            L"[video]\r\nrenderer=classic\r\nscale=2\r\nwidescreen=on\r\nfullscreen=off\r\nlook=soft\r\nsharp_2d=soft\r\n"
            L"deinterlace=off\r\npresent_mode=auto\r\n"
            L"[audio]\r\nvolume=60\r\nmute=on\r\nmute_background=off\r\n"
            L"[advanced]\r\nrun_ahead=1\r\nee_speed=100\r\nlanguage=auto\r\n";
        const std::wstring legacyPath = joinPath(tmpRoot, L"legacy.ini");
        writeFileText(legacyPath, legacy);
        Config loaded;
        std::wstring err;
        bool ok = loadConfig(legacyPath, loaded, &err);
        ok = ok && loaded.iso == L"J:\\old\\bullets.iso" && loaded.renderer == L"classic" && loaded.scale == 2 && loaded.widescreen &&
             loaded.look == L"soft" && loaded.sharp2d == L"soft" && loaded.deinterlace == L"off" && loaded.volume == 60 &&
             loaded.mute && loaded.runAhead == 1;
        ok = ok && loaded.fastLoad && loaded.pcMode && loaded.xboxButtons && loaded.skillPoints == 5000 &&
             !loaded.modAmmo50 && !loaded.modAmmo500 && !loaded.modFastReload && !loaded.modSlowGageDrain && !loaded.modFastGageFill &&
             !loaded.modLowDamage && !loaded.modFastShoot && !loaded.modFixedAim &&
             loaded.music && loaded.musicTrack == kDefaultMusicTrack && loaded.autoUpdate;
        r.check(ok, L"config-legado", L"launcher.ini 0.1.0 mantém [video]/[audio] e recebe os padrões novos (música ligada, faixa 3 = Junk! Junk! Junk!)", L"leitura do formato antigo inesperada");
    }
    {
        Config c;
        c.name = L"../evil name";
        c.renderer = L"outro";
        c.scale = 99;
        c.volume = -5;
        c.runAhead = 9;
        c.eeSpeed = 9999;
        c.videoRate = L"xx";
        c.presentMode = L"bogus";
        c.look = L"bogus";
        c.sharp2d = L"bogus";
        c.deinterlace = L"bogus";
        c.skillPoints = -1;
        c.musicTrack = 99;
        c.playSeconds = -10;
        c.lastPlayed = -5;
        normalizeConfig(c);
        bool ok = c.name == L"10000bullets" && c.renderer == L"pcsx2" && c.scale == 8 && c.volume == 0 && c.runAhead == 2 &&
                  c.eeSpeed == 400 && c.videoRate == L"pal" && c.presentMode == L"auto" && c.look == L"sharp_edges" &&
                  c.sharp2d == L"sharp" && c.deinterlace == L"auto" && c.skillPoints == 0 && c.musicTrack == 19 &&
                  c.playSeconds == 0 && c.lastPlayed == 0;
        Config c2;
        c2.name = L"jogo_2-teste";
        c2.renderer = L"classic";
        c2.scale = 8;
        c2.skillPoints = 1000000;
        c2.musicTrack = -5;
        c2.playSeconds = 999999999999LL;
        c2.lastPlayed = 999999999999LL;
        normalizeConfig(c2);
        ok = ok && c2.name == L"jogo_2-teste" && c2.renderer == L"classic" && c2.scale == 4 && c2.skillPoints == 999999 && c2.musicTrack == 0 &&
             c2.playSeconds == 9999999999LL && c2.lastPlayed == 99999999999LL;
        Config hd;
        hd.hdRemaster = true;
        hd.scale = 1;
        hd.look = L"soft";
        hd.sharp2d = L"soft";
        hd.deinterlace = L"blend";
        normalizeConfig(hd);
        ok = ok && hd.hdRemaster && hd.scale == 4 && hd.look == L"sharp" && hd.sharp2d == L"sharpest" && hd.deinterlace == L"off";
        Config c3;
        c3.renderer = L"pcsx2";
        c3.scale = 8;
        c3.skillPoints = 999999;
        normalizeConfig(c3);
        ok = ok && c3.scale == 8 && c3.skillPoints == 999999;
        r.check(ok, L"config-sanitize", L"valores inválidos normalizados (clássico limita escala a 4x; pontos 0..999.999; faixa 0..19)", L"normalizeConfig deixou passar valor inválido");
    }

    // 3. keys.ini -------------------------------------------------------------
    {
        const std::wstring sampleKeys =
            L"# keys.ini de exemplo\r\n"
            L"# renderer = classic (comentário preservado)\r\n"
            L"scale = 2\r\n"
            L"Volume = 50 # inline antigo\r\n"
            L"pad_cross = a\r\n"
            L"Cross = Space, Enter\r\n"
            L"mute_in_background = off\r\n"
            L"input_mode = keyboard_mouse\r\n";
        Config c = defaultConfig();
        c.scale = 3; c.widescreen = true; c.look = L"crisp"; c.sharp2d = L"soft"; c.deinterlace = L"off";
        c.volume = 80; c.mute = false; c.muteBackground = true;
        std::wstring out = buildKeysIni(sampleKeys, c);
        std::wstring again = buildKeysIni(out, c);
        bool ok = again == out; // idempotente
        ok = ok && contains(out, L"pad_cross = a") && contains(out, L"Cross = Space, Enter") && contains(out, L"input_mode = keyboard_mouse");
        ok = ok && contains(out, L"# renderer = classic (comentário preservado)");
        ok = ok && !contains(out, L"# inline antigo");
        ok = ok && contains(out, L"\r\nscale = 3\r\n") && contains(out, L"\r\nvolume = 80\r\n") &&
             contains(out, L"\r\nrenderer = pcsx2\r\n") && contains(out, L"\r\nwidescreen = on\r\n") &&
             contains(out, L"\r\nmute_in_background = on\r\n") && contains(out, L"\r\nlook = crisp\r\n");
        ok = ok && countOccurrences(out, L"scale = ") == 1 && countOccurrences(out, L"volume = ") == 1;
        Config classic = c;
        classic.renderer = L"classic";
        const std::wstring outClassic = buildKeysIni(out, classic);
        ok = ok && contains(outClassic, L"\r\nrenderer = classic\r\n") && countOccurrences(outClassic, L"\r\nrenderer = ") == 1 &&
             contains(outClassic, L"# renderer = classic (comentário preservado)");

        const std::wstring keysPath = joinPath(tmpRoot, L"saves\\keys.ini");
        std::wstring err;
        ok = ok && writeKeysIni(keysPath, c, &err);
        std::wstring before, after;
        ok = ok && readFileText(keysPath, before);
        ok = ok && before == buildKeysIni(L"", c);
        // Simula o menu F1 do jogo acrescentando/reescrevendo linhas e grava de novo pelo launcher.
        ok = ok && writeFileText(keysPath, before + L"pad_start = start\r\nscale = 7\r\n");
        ok = ok && writeKeysIni(keysPath, c, &err);
        ok = ok && readFileText(keysPath, after);
        ok = ok && contains(after, L"pad_start = start") && contains(after, L"\r\nscale = 3\r\n") && countOccurrences(after, L"scale = ") == 1;
        r.check(ok, L"keys-ini", L"preserva atalhos/comentários, substitui só as chaves gerenciadas e é idempotente", L"buildKeysIni/writeKeysIni com resultado inesperado" + (err.empty() ? L"" : L" (" + err + L")"));
    }

    // 4. Caminhos e linha de comando -----------------------------------------
    Config launchCfg = defaultConfig();
    Paths paths = resolvePaths(L"C:\\Games\\BulletsRecomp\\BulletsRecomp.exe", L"", launchCfg);
    {
        bool ok = paths.rootDir == L"C:\\Games\\BulletsRecomp" &&
                  paths.backendDir == L"C:\\Games\\BulletsRecomp\\backend" &&
                  paths.savesDir == L"C:\\Games\\BulletsRecomp\\saves" &&
                  paths.logsDir == L"C:\\Games\\BulletsRecomp\\saves\\logs" &&
                  paths.musicDir == L"C:\\Games\\BulletsRecomp\\saves\\music" &&
                  paths.musicIndexPath == L"C:\\Games\\BulletsRecomp\\saves\\music\\index.txt" &&
                  paths.gameDir == L"C:\\Games\\BulletsRecomp\\backend\\games\\10000bullets" &&
                  paths.runnerExe == L"C:\\Games\\BulletsRecomp\\backend\\build\\native-10000bullets\\ps2run.exe" &&
                  paths.keysIniPath == L"C:\\Games\\BulletsRecomp\\saves\\keys.ini" &&
                  paths.memcardPath == L"C:\\Games\\BulletsRecomp\\saves\\memcard.ps2" &&
                  paths.mempatchPath == L"C:\\Games\\BulletsRecomp\\saves\\mempatch_pc.txt" &&
                  paths.texpackDir == L"C:\\Games\\BulletsRecomp\\saves\\texpack" &&
                  paths.packPtbrDir == L"C:\\Games\\BulletsRecomp\\pack\\ptbr" &&
                  paths.packSourceDir == L"C:\\Games\\BulletsRecomp\\pack\\xbox" &&
                  paths.packTtsDir == L"C:\\Games\\BulletsRecomp\\pack\\tts" &&
                  paths.packVozesDir == L"C:\\Games\\BulletsRecomp\\pack\\vozes" &&
                  paths.packVozesIngameDir == L"C:\\Games\\BulletsRecomp\\pack\\vozes_ingame" &&
                  paths.buildScript == L"C:\\Games\\BulletsRecomp\\scripts\\build-game.ps1";
        r.check(ok, L"paths", L"estrutura de pastas resolvida a partir do .exe", L"caminho resolvido diferente do esperado: runner=" + paths.runnerExe);
    }
    {
        IsoInfo iso;
        iso.valid = true;
        iso.bootFile = L"SLES_534.81";
        iso.serial = kExpectedSerial;
        iso.sizeBytes = 1452408832ull;

        Config full = launchCfg;
        full.iso = L"J:\\JOGOS PS2\\10.000 BULLETS.iso";
        full.fullscreen = true;
        full.widescreen = true;
        full.runAhead = 2;
        full.presentMode = L"fifo";
        full.eeSpeed = 200;
        full.videoRate = L"ntsc";
        full.unlockFps = true;
        // full: fastLoad=true (padrão), pcMode=true, xboxButtons=true, skillPoints=5000 (padrões)
        LaunchPlan p1 = buildLaunchPlan(paths, full, iso, false);
        const std::wstring qGameDir = quoteArg(paths.gameDir);
        const std::wstring qSaves = quoteArg(paths.savesDir);
        const std::wstring qMemcard = quoteArg(paths.memcardPath);
        const std::wstring qElf = quoteArg(L"C:\\Games\\BulletsRecomp\\backend\\games\\10000bullets\\disc\\SLES_534.81");
        bool ok = p1.ok && p1.exe == paths.runnerExe && p1.workDir == paths.rootDir;
        ok = ok && contains(p1.args, qElf);
        ok = ok && contains(p1.args, L"--disc " + quoteArg(L"J:\\JOGOS PS2\\10.000 BULLETS.iso"));
        ok = ok && contains(p1.args, L"--game-dir " + qGameDir);
        ok = ok && contains(p1.args, L"--quick-dir " + qSaves);
        ok = ok && contains(p1.args, L"--memcard " + qMemcard);
        ok = ok && contains(p1.args, L"--fullscreen") && !contains(p1.args, L"--window");
        ok = ok && contains(p1.args, L"--widescreen") && contains(p1.args, L"--run-ahead 2") && !contains(p1.args, L"--language");
        ok = ok && contains(p1.args, L"--ntsc");
        bool f = false;
        ok = ok && envValue(p1, L"PS2_WINDOW_TITLE", f) == L"10.000 Bullets" && f;
        ok = ok && envValue(p1, L"PS2_CD_FAST", f) == L"1" && f;
        ok = ok && envValue(p1, L"PS2_TITLE_CLEAN", f) == L"1" && f;
        ok = ok && envValue(p1, L"PS2_SKILL_POINTS", f) == L"5000" && f; // não depende do mempatch
        ok = ok && envValue(p1, L"PS2_AMMO50", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_AMMO500", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_FAST_RELOAD", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_SLOW_GAGE_DRAIN", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_FAST_GAGE_FILL", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_LOW_DAMAGE", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_FAST_SHOOT", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_FIXED_AIM", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_HD_REMASTER", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_MEMPATCH", f) == L"" && f;         // arquivo ainda não gerado
        ok = ok && envValue(p1, L"PS2_TEX_PACK", f) == L"" && f;         // pasta ainda não sincronizada
        ok = ok && envValue(p1, L"PS2_DISC_PATCH", f) == L"" && f;       // patch de tradução ainda não gerado
        ok = ok && envValue(p1, L"PS2_TTS_PACK", f) == L"" && f;         // pack de dublagem TTS ausente
        ok = ok && envValue(p1, L"PS2_VOICE_PACK", f) == L"" && f;       // gravacoes de dubladores ausentes
        ok = ok && envValue(p1, L"PS2_TEX_DUMP", f) == L"" && f;
        ok = ok && envValue(p1, L"PS2_PRESENT_MODE", f) == L"fifo" && f;
        ok = ok && envValue(p1, L"PS2_EE_SPEED", f) == L"200" && f;
        ok = ok && envValue(p1, L"PS2_NO_LIMIT", f) == L"1" && f;

        // Caminhos reais temporários com saves\mempatch_pc.txt e saves\texpack prontos.
        Paths tmpPaths = resolvePaths(joinPath(tmpRoot, L"BulletsRecomp.exe"), L"", launchCfg);
        ensureDir(tmpPaths.savesDir);
        ensureDir(tmpPaths.texpackDir);
        writeFileText(tmpPaths.mempatchPath, L"# fake\n");
        writeFileText(joinPath(tmpPaths.texpackDir, L"fake.png"), L"x");

        Config minimal = launchCfg;
        minimal.iso = full.iso;
        minimal.fastLoad = false;
        minimal.pcMode = false;
        minimal.xboxButtons = false;
        minimal.skillPoints = 0;
        LaunchPlan p2 = buildLaunchPlan(tmpPaths, minimal, iso, false);
        bool ok2 = p2.ok && contains(p2.args, L"--window") && !contains(p2.args, L"--fullscreen") && !contains(p2.args, L"--widescreen") &&
                   !contains(p2.args, L"--run-ahead") && !contains(p2.args, L"--language") && !contains(p2.args, L"--ntsc");
        ok2 = ok2 && envValue(p2, L"PS2_NO_LIMIT", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_CD_FAST", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_TITLE_CLEAN", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_MEMPATCH", f) == L"" && f;
        // O pack de texturas da tradução pt-BR vale mesmo com o chip de botões Xbox desligado:
        // havendo PNGs em saves\texpack (aqui o fake.png), o plano exporta PS2_TEX_PACK.
        ok2 = ok2 && envValue(p2, L"PS2_TEX_PACK", f) == tmpPaths.texpackDir && f;
        // Sem WAVs em pack\tts o plano não exporta PS2_TTS_PACK; sem WAVs em pack\vozes, nem PS2_VOICE_PACK.
        ok2 = ok2 && envValue(p2, L"PS2_TTS_PACK", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_VOICE_PACK", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_VOICE_INGAME", f) == L"" && f;
        ok2 = ok2 && envValue(p2, L"PS2_SKILL_POINTS", f) == L"" && f;
        for (const auto& [k, v] : p2.env) {
            if (k == L"PS2_PRESENT_MODE" || k == L"PS2_EE_SPEED") ok2 = false;
        }
        // Sem nenhum PNG em saves\texpack o plano não exporta o pack (PS2_TEX_PACK vazio).
        fs::remove(fs::path(joinPath(tmpPaths.texpackDir, L"fake.png")), ec);
        LaunchPlan pNoPack = buildLaunchPlan(tmpPaths, minimal, iso, false);
        const bool okNoPack = pNoPack.ok && envValue(pNoPack, L"PS2_TEX_PACK", f) == L"" && f;
        ok2 = ok2 && okNoPack;
        writeFileText(joinPath(tmpPaths.texpackDir, L"fake.png"), L"x");

        // Otimizações ligadas com arquivos presentes: env aponta para saves\mempatch_pc.txt e saves\texpack;
        // pontos de habilidade funcionam mesmo sem o mempatch.
        Config enabled = minimal;
        enabled.fastLoad = true;
        enabled.pcMode = true;
        enabled.xboxButtons = true;
        enabled.skillPoints = 7000;
        enabled.modAmmo50 = true;
        enabled.modAmmo500 = true;
        enabled.modFastReload = true;
        enabled.modSlowGageDrain = true;
        enabled.modFastGageFill = true;
        enabled.modLowDamage = true;
        enabled.modFastShoot = true;
        enabled.modFixedAim = true;
        enabled.hdRemaster = true;
        fs::remove(fs::path(tmpPaths.mempatchPath), ec);
        LaunchPlan pSkill = buildLaunchPlan(tmpPaths, enabled, iso, false);
        bool okSkill = pSkill.ok && envValue(pSkill, L"PS2_CD_FAST", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_TITLE_CLEAN", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_MEMPATCH", f) == L"" && f &&
                       envValue(pSkill, L"PS2_TEX_PACK", f) == tmpPaths.texpackDir && f &&
                       envValue(pSkill, L"PS2_SKILL_POINTS", f) == L"7000" && f &&
                       envValue(pSkill, L"PS2_AMMO50", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_AMMO500", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_FAST_RELOAD", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_SLOW_GAGE_DRAIN", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_FAST_GAGE_FILL", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_LOW_DAMAGE", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_FAST_SHOOT", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_FIXED_AIM", f) == L"1" && f &&
                       envValue(pSkill, L"PS2_HD_REMASTER", f) == L"1" && f;
        writeFileText(tmpPaths.mempatchPath, L"# fake\n");
        LaunchPlan pMempatch = buildLaunchPlan(tmpPaths, enabled, iso, false);
        bool okMem = pMempatch.ok && envValue(pMempatch, L"PS2_MEMPATCH", f) == tmpPaths.mempatchPath && f;
        // patches.txt gerado pelo build (pnach.py apply) na pasta do jogo: o plano precisa passar --patches (patches de dados).
        bool okNoPatches = pMempatch.ok && !contains(pMempatch.args, L"--patches") &&
                           envValue(pMempatch, L"PS2_DISC_PATCH", f) == L"" && f;
        ensureDir(tmpPaths.gameDir);
        const std::wstring patchesTxt = joinPath(tmpPaths.gameDir, L"patches.txt");
        writeFileText(patchesTxt, L"1 00369578 4 819D717\r\n");
        LaunchPlan pPatches = buildLaunchPlan(tmpPaths, enabled, iso, false);
        bool okPatches = pPatches.ok && contains(pPatches.args, L"--patches " + quoteArg(patchesTxt));
        okNoPatches = okNoPatches && okPatches;
        // Patch de traducao pt-BR (BRDPATCH) na pasta do jogo: o plano precisa exportar PS2_DISC_PATCH.
        const std::wstring discPatch = joinPath(tmpPaths.gameDir, L"bullets-ptbr-disc.bin");
        writeFileText(discPatch, L"BRDPATCH");
        LaunchPlan pDisc = buildLaunchPlan(tmpPaths, enabled, iso, false);
        bool okDisc = pDisc.ok && envValue(pDisc, L"PS2_DISC_PATCH", f) == discPatch && f;
        okNoPatches = okNoPatches && okDisc;
        // Packs de dublagem (pack\vozes\<bloco>\<indice>.wav e pack\tts\<bloco>\<indice>.wav): cada variável
        // só é exportada havendo WAVs na pasta; os dois packs podem coexistir (o runtime escolhe fala a fala).
        ensureDir(joinPath(tmpPaths.packTtsDir, L"1"));
        const std::wstring fakeWav = joinPath(joinPath(tmpPaths.packTtsDir, L"1"), L"0.wav");
        writeFileText(fakeWav, L"RIFF");
        LaunchPlan pTts = buildLaunchPlan(tmpPaths, minimal, iso, false);
        bool okTts = pTts.ok && envValue(pTts, L"PS2_TTS_PACK", f) == tmpPaths.packTtsDir && f &&
                     envValue(pTts, L"PS2_VOICE_PACK", f) == L"" && f;
        ensureDir(joinPath(tmpPaths.packVozesDir, L"1"));
        const std::wstring fakeVoice = joinPath(joinPath(tmpPaths.packVozesDir, L"1"), L"0.wav");
        writeFileText(fakeVoice, L"RIFF");
        LaunchPlan pBoth = buildLaunchPlan(tmpPaths, minimal, iso, false);
        bool okVoice = pBoth.ok && envValue(pBoth, L"PS2_VOICE_PACK", f) == tmpPaths.packVozesDir && f &&
                       envValue(pBoth, L"PS2_TTS_PACK", f) == tmpPaths.packTtsDir && f;
        fs::remove(fs::path(fakeWav), ec);
        LaunchPlan pVoiceOnly = buildLaunchPlan(tmpPaths, minimal, iso, false);
        okVoice = okVoice && pVoiceOnly.ok && envValue(pVoiceOnly, L"PS2_VOICE_PACK", f) == tmpPaths.packVozesDir && f &&
                  envValue(pVoiceOnly, L"PS2_TTS_PACK", f) == L"" && f;
        fs::remove(fs::path(fakeVoice), ec);
        LaunchPlan pTtsEmpty = buildLaunchPlan(tmpPaths, minimal, iso, false);
        okTts = okTts && pTtsEmpty.ok && envValue(pTtsEmpty, L"PS2_TTS_PACK", f) == L"" && f &&
                envValue(pTtsEmpty, L"PS2_VOICE_PACK", f) == L"" && f;
        okNoPatches = okNoPatches && okTts && okVoice;
        // Pack de dublagem in-game (index.txt + WAVs uNNN.wav): so exporta PS2_VOICE_INGAME com os dois presentes.
        ensureDir(tmpPaths.packVozesIngameDir);
        writeFileText(joinPath(tmpPaths.packVozesIngameDir, L"index.txt"), L"# vazio\r\n");
        LaunchPlan pIngameIndex = buildLaunchPlan(tmpPaths, minimal, iso, false);
        bool okIngame = pIngameIndex.ok && envValue(pIngameIndex, L"PS2_VOICE_INGAME", f) == L"" && f;
        writeFileText(joinPath(tmpPaths.packVozesIngameDir, L"u000.wav"), L"RIFF");
        LaunchPlan pIngame = buildLaunchPlan(tmpPaths, minimal, iso, false);
        okIngame = okIngame && pIngame.ok && envValue(pIngame, L"PS2_VOICE_INGAME", f) == tmpPaths.packVozesIngameDir && f;
        fs::remove(fs::path(joinPath(tmpPaths.packVozesIngameDir, L"u000.wav")), ec);
        LaunchPlan pIngameNoWav = buildLaunchPlan(tmpPaths, minimal, iso, false);
        okIngame = okIngame && pIngameNoWav.ok && envValue(pIngameNoWav, L"PS2_VOICE_INGAME", f) == L"" && f;
        okNoPatches = okNoPatches && okIngame;

        // Com checkFiles=true e runner inexistente, o plano precisa falhar com mensagem útil.
        LaunchPlan p3 = buildLaunchPlan(paths, minimal, iso, true);
        bool ok3 = !p3.ok && contains(p3.error, L"Runner");
        r.check(ok && ok2 && okSkill && okMem && okNoPatches && ok3, L"launch-plan",
                L"argumentos, variáveis de ambiente (carregamento rápido, modo PC, botões Xbox, pontos de habilidade, 8 mods de jogo, HD REMASTER), --patches, PS2_VOICE_PACK, PS2_TTS_PACK, PS2_VOICE_INGAME e erro de runner ausente ok",
                L"plano de execução inesperado (p1=" + std::to_wstring(ok) + L" p2=" + std::to_wstring(ok2) + L" skill=" +
                    std::to_wstring(okSkill) + L" mempatch=" + std::to_wstring(okMem) + L" patches=" + std::to_wstring(okNoPatches) +
                    L" tts=" + std::to_wstring(okTts) + L" voice=" + std::to_wstring(okVoice) + L" ingame=" + std::to_wstring(okIngame) + L" check=" + std::to_wstring(ok3) + L")");
    }
    {
        std::wstring cmd = buildGameCommand(paths, L"J:\\JOGOS PS2\\10.000 BULLETS.iso", L"C:\\Games\\BulletsRecomp\\saves\\logs\\build-1.log");
        bool ok = contains(cmd, L"powershell.exe") && contains(cmd, L"-NoProfile") && contains(cmd, L"-ExecutionPolicy Bypass");
        ok = ok && contains(cmd, L"-File " + quoteArg(paths.buildScript));
        ok = ok && contains(cmd, L"-Iso " + quoteArg(L"J:\\JOGOS PS2\\10.000 BULLETS.iso")) && contains(cmd, L"-Name 10000bullets");
        ok = ok && contains(cmd, L"-LogFile " + quoteArg(L"C:\\Games\\BulletsRecomp\\saves\\logs\\build-1.log"));
        r.check(ok, L"build-command", L"chamada do build-game.ps1 com caminhos entre aspas", L"comando de compilação inesperado: " + cmd);
    }
    {
        std::wstring ts = formatTimestamp(L"build");
        r.check(ts.rfind(L"build-", 0) == 0 && ts.size() == 21, L"timestamp", ts, L"timestamp fora do formato build-AAAAMMDD-HHMMSS: " + ts);
    }

    // 5. ISO: casos inválidos -------------------------------------------------
    {
        IsoInfo m = validateIso(joinPath(tmpRoot, L"nao-existe.iso"));
        std::wstring junkSmall = joinPath(tmpRoot, L"pequena.iso");
        writeFileText(junkSmall, std::wstring(1000, L'x'));
        IsoInfo s = validateIso(junkSmall);
        std::wstring junkBig = joinPath(tmpRoot, L"lixo.iso");
        std::string zeros(17 * 2048, '\0');
        {
            std::ofstream f(fs::path(junkBig), std::ios::binary | std::ios::trunc);
            f.write(zeros.data(), (std::streamsize)zeros.size());
        }
        IsoInfo b = validateIso(junkBig);
        bool ok = !m.valid && !m.error.empty() && !s.valid && !s.error.empty() && !b.valid && !b.error.empty();
        r.check(ok, L"iso-invalida", L"arquivo ausente/pequeno/sem CD001 rejeitados com mensagem",
                L"validação aceitou entrada inválida ou ficou sem mensagem");
    }

    // 6. ISO real -------------------------------------------------------------
    Config onDisk;
    loadConfig(configPath, onDisk);
    std::wstring candidate = onDisk.iso;
    if (candidate.empty() || !fileExists(candidate)) candidate = L"J:\\JOGOS PS2\\10.000 BULLETS.iso";
    IsoInfo realIso;
    if (!fileExists(candidate)) {
        r.skip(L"iso-real", L"ISO não encontrada em " + candidate);
        r.skip(L"iso-detect", L"sem ISO para detectar");
    } else {
        realIso = validateIso(candidate);
        bool ok = realIso.valid && realIso.serial == kExpectedSerial && realIso.bootFile == L"SLES_534.81" &&
                  realIso.vmode == L"PAL" && realIso.sizeBytes > (1ull << 30);
        r.check(ok, L"iso-real",
                L"serial=" + realIso.serial + L" boot=" + realIso.bootFile + L" vmode=" + realIso.vmode +
                    L" volume=" + realIso.volumeId + L" tamanho=" + formatBytes(realIso.sizeBytes),
                realIso.valid ? (L"campos inesperados: serial=" + realIso.serial + L" boot=" + realIso.bootFile + L" vmode=" + realIso.vmode)
                              : (L"ISO rejeitada: " + realIso.error));
        std::wstring found = findLikelyIso(candidate);
        if (found.empty()) r.skip(L"iso-detect", L"nenhuma ISO encontrada automaticamente");
        else {
            IsoInfo fi = validateIso(found);
            r.check(fi.valid && fi.serial == kExpectedSerial, L"iso-detect", found, L"detecção devolveu arquivo inválido: " + found);
        }
    }

    // 7. Mempatch do modo PC (a partir do ELF compilado) ----------------------
    Paths real = resolvePaths(joinPath(exeDir, L"BulletsRecomp.exe"), configPath, onDisk);
    {
        const std::wstring elf = realIso.valid ? elfPathFor(real, realIso) : L"";
        if (elf.empty() || !fileExists(elf)) {
            r.skip(L"mempatch-pc", L"ELF do jogo ainda não compilado (necessário para gerar o mempatch)");
        } else {
            const std::wstring outPath = joinPath(tmpRoot, L"mempatch_pc.txt");
            std::wstring err;
            const bool gen = generatePcMempatch(elf, outPath, &err);
            std::wstring text;
            if (gen) readFileText(outPath, text, nullptr);
            const std::wstring norm = normalizeTextForCompare(text);
            size_t patches = 0, bad = 0;
            bool paddingOk = true;
            {
                size_t pos = 0;
                while (pos <= norm.size()) {
                    size_t nl = norm.find(L'\n', pos);
                    std::wstring line = trim(norm.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos));
                    if (nl == std::wstring::npos) pos = norm.size() + 1; else pos = nl + 1;
                    if (line.empty() || line[0] == L'#') continue;
                    ++patches;
                    std::vector<std::wstring> tok;
                    size_t p = 0;
                    while (p <= line.size()) {
                        size_t sp = line.find(L' ', p);
                        tok.push_back(line.substr(p, sp == std::wstring::npos ? std::wstring::npos : sp - p));
                        if (sp == std::wstring::npos) break;
                        p = sp + 1;
                    }
                    if (tok.size() < 3 || tok[0].size() != 8 || !isHex(tok[0])) { ++bad; continue; }
                    const unsigned long va = wcstoul(tok[0].c_str(), nullptr, 16);
                    if (va < 0x00100000ul || va >= 0x02000000ul) { ++bad; continue; }
                    for (size_t i = 1; i < tok.size(); ++i)
                        if (tok[i].size() != 2 || !isHex(tok[i])) { ++bad; break; }
                    if (tok.back() != L"00") paddingOk = false;
                }
            }
            bool refOk = true;
            bool haveRef = false;
            const std::wstring refPath = joinPath(exeDir, L"test-artifacts\\mempatch_clean.txt");
            if (fileExists(refPath)) {
                std::wstring ref;
                if (readFileText(refPath, ref, nullptr)) {
                    haveRef = true;
                    refOk = normalizeTextForCompare(ref) == norm;
                }
            }
            bool negOk = true;
            {
                const std::wstring junk = joinPath(tmpRoot, L"nao-elf.bin");
                writeFileText(junk, L"isto nao e um ELF");
                std::wstring e2;
                negOk = !generatePcMempatch(junk, joinPath(tmpRoot, L"nao-gerar.txt"), &e2) && !e2.empty();
            }
            const bool ok = gen && patches == 80 && bad == 0 && paddingOk &&
                            startsWith(norm, L"# BulletsRecomp: mensagens de memory card") &&
                            contains(norm, L"\n0078DA20 23 09 FF 49 4E 00 2D 25 2D 2F 32 39 00 23 21 32 24") &&
                            refOk && negOk;
            r.check(ok, L"mempatch-pc",
                    L"80 blocos de mensagem gerados a partir do ELF" + std::wstring(haveRef ? L" (idênticos à referência validada em jogo)" : L""),
                    (gen ? L"patches=" + std::to_wstring(patches) + L" inválidos=" + std::to_wstring(bad) +
                               L" padding=" + std::to_wstring(paddingOk) + L" referencia=" + (haveRef ? std::wstring(refOk ? L"ok" : L"diferente") : L"ausente") +
                               L" negativo=" + std::to_wstring(negOk)
                         : L"generatePcMempatch falhou: " + err));
        }
    }

    // 8. Packs de textura (tradução pt-BR sempre + botões Xbox opcional) -------
    {
        if (!dirExists(real.packPtbrDir)) {
            r.skip(L"pack-texturas", L"pasta pack\\ptbr ausente em " + real.packPtbrDir);
        } else {
            const std::vector<std::wstring> ptbr = listPng(real.packPtbrDir);
            const std::vector<std::wstring> xbox = dirExists(real.packSourceDir) ? listPng(real.packSourceDir) : std::vector<std::wstring>{};
            const auto inPtbr = [&](const std::wstring& n) { return std::find(ptbr.begin(), ptbr.end(), n) != ptbr.end(); };
            // Nomes do Xbox que não existem no pt-BR (os demais sobrescrevem o pt-BR quando o chip está ligado).
            size_t xboxOnly = 0;
            for (const auto& n : xbox) if (!inPtbr(n)) ++xboxOnly;
            Paths tp = real;
            tp.texpackDir = joinPath(tmpRoot, L"texpack");
            std::wstring err;
            // Tradução pt-BR SEMPRE (mesmo com o chip de botões Xbox desligado).
            const bool ok1 = syncTexturePacks(tp, false, &err);
            const std::vector<std::wstring> after1 = listPng(tp.texpackDir);
            size_t copiedP = 0, sameP = 0, pngOkP = 0;
            for (const auto& n : ptbr) {
                const std::string a = readBytes(joinPath(real.packPtbrDir, n)), b = readBytes(joinPath(tp.texpackDir, n));
                if (!b.empty()) ++copiedP;
                if (!a.empty() && a == b) ++sameP;
                if (b.size() > 8 && b[0] == '\x89' && b[1] == 'P' && b[2] == 'N' && b[3] == 'G') ++pngOkP;
            }
            // Sem o Xbox, nenhum PNG do pack Xbox pode aparecer em saves\texpack (nos nomes
            // que o pack pt-BR também tem, o conteúdo tem de ser o do pt-BR, não o do Xbox).
            bool xboxLeak = false;
            for (const auto& n : xbox) {
                if (inPtbr(n)) {
                    if (readBytes(joinPath(tp.texpackDir, n)) != readBytes(joinPath(real.packPtbrDir, n))) xboxLeak = true;
                } else if (fileExists(joinPath(tp.texpackDir, n))) xboxLeak = true;
            }
            // Re-sincronização: conteúdo alterado (mesmo tamanho) deve ser restaurado e PNG antigo removido.
            bool resyncPtbr = false;
            if (ok1 && !ptbr.empty()) {
                const std::wstring firstSrc = joinPath(real.packPtbrDir, ptbr[0]);
                const std::wstring firstDst = joinPath(tp.texpackDir, ptbr[0]);
                const std::string orig = readBytes(firstSrc);
                std::string altered = orig;
                if (altered.size() > 8) altered[altered.size() / 2] = static_cast<char>(altered[altered.size() / 2] ^ 0xFF);
                {
                    std::ofstream f(fs::path(firstDst), std::ios::binary | std::ios::trunc);
                    if (!altered.empty()) f.write(altered.data(), (std::streamsize)altered.size());
                }
                {
                    std::ofstream f(fs::path(joinPath(tp.texpackDir, L"obsoleto-antigo.png")), std::ios::binary | std::ios::trunc);
                    f.write("PNG-antigo", 10);
                }
                const size_t beforeCount = listPng(tp.texpackDir).size();
                std::wstring err2;
                const bool ok2 = syncTexturePacks(tp, false, &err2);
                resyncPtbr = ok2 && beforeCount == ptbr.size() + 1 && readBytes(firstDst) == orig &&
                             listPng(tp.texpackDir).size() == ptbr.size() && !fileExists(joinPath(tp.texpackDir, L"obsoleto-antigo.png"));
            }
            // Ligando o chip de botões Xbox: os PNGs de pack\xbox entram junto com os do pt-BR
            // e sobrescrevem o pt-BR nos nomes iguais (os prompts de botão, por exemplo).
            std::wstring err3;
            const bool okX = syncTexturePacks(tp, true, &err3);
            const size_t countX = listPng(tp.texpackDir).size();
            const size_t expectedOn = ptbr.size() + xboxOnly;
            size_t sameX = 0;
            for (const auto& n : xbox) {
                const std::string a = readBytes(joinPath(real.packSourceDir, n)), b = readBytes(joinPath(tp.texpackDir, n));
                if (!a.empty() && a == b) ++sameX;
            }
            bool ptbrOn = true;
            for (const auto& n : ptbr) if (!fileExists(joinPath(tp.texpackDir, n))) ptbrOn = false;
            // Desligando de novo: os PNGs do Xbox saem, os do pt-BR ficam (nos nomes iguais, volta o pt-BR).
            std::wstring err4;
            const bool okOff = syncTexturePacks(tp, false, &err4);
            const std::vector<std::wstring> afterOff = listPng(tp.texpackDir);
            bool xboxGone = true;
            for (const auto& n : xbox) {
                if (inPtbr(n)) {
                    if (readBytes(joinPath(tp.texpackDir, n)) != readBytes(joinPath(real.packPtbrDir, n))) xboxGone = false;
                } else if (fileExists(joinPath(tp.texpackDir, n))) xboxGone = false;
            }
            bool ptbrKept = afterOff.size() == ptbr.size();
            for (const auto& n : ptbr) if (!fileExists(joinPath(tp.texpackDir, n))) ptbrKept = false;
            const bool ok = ok1 && after1.size() == ptbr.size() && copiedP == ptbr.size() && sameP == ptbr.size() &&
                            pngOkP == ptbr.size() && !xboxLeak && resyncPtbr && okX && countX == expectedOn &&
                            sameX == xbox.size() && ptbrOn && okOff && xboxGone && ptbrKept;
            r.check(ok, L"pack-texturas",
                    std::to_wstring(ptbr.size()) + L" PNGs próprios de pack\\ptbr (tradução, sempre) + " + std::to_wstring(xbox.size()) +
                    L" de pack\\xbox (opcional; nomes iguais sobrescrevem o pt-BR) sincronizados em saves\\texpack; re-sincroniza alterado, remove obsoleto e tira o Xbox ao desligar",
                    ok1 ? (L"ptbr=" + std::to_wstring(after1.size()) + L"/" + std::to_wstring(ptbr.size()) + L" iguais=" + std::to_wstring(sameP) +
                           L" png=" + std::to_wstring(pngOkP) + L" vazouXbox=" + (xboxLeak ? L"sim" : L"nao") + L" resync=" + (resyncPtbr ? L"ok" : L"falhou") +
                           L" comXbox=" + std::to_wstring(countX) + L"/" + std::to_wstring(expectedOn) + L" iguaisX=" + std::to_wstring(sameX) + L"/" + std::to_wstring(xbox.size()) +
                           L" semXbox=" + std::to_wstring(afterOff.size()) + L" removeuX=" + (xboxGone ? L"sim" : L"nao"))
                          : (L"syncTexturePacks falhou: " + err));
        }
    }

    // 9. Música do launcher (streams VDS da ISO do usuário) -------------------
    if (!realIso.valid) {
        r.skip(L"musica-vds", L"ISO real indisponível para indexar/decodificar a música");
    } else {
        Paths mp = real;
        mp.musicDir = joinPath(tmpRoot, L"music");
        mp.musicIndexPath = joinPath(mp.musicDir, L"index.txt");
        std::vector<MusicStream> streams;
        std::wstring err;
        const bool okIdx = loadMusicIndex(mp, candidate, streams, &err);
        std::vector<MusicStream> cached;
        std::wstring err2;
        const bool okCached = okIdx && loadMusicIndex(mp, candidate, cached, &err2);
        bool sameCache = okCached && cached.size() == streams.size();
        if (sameCache) {
            for (size_t i = 0; i < streams.size(); ++i)
                if (cached[i].offset != streams[i].offset || cached[i].size != streams[i].size) { sameCache = false; break; }
        }
        const bool idxFile = fileExists(mp.musicIndexPath) && countOccurrences([&] { std::wstring t; readFileText(mp.musicIndexPath, t, nullptr); return t; }(), L"count=") == 1;
        bool wavOk = false;
        std::wstring wavDetail;
        if (okIdx && !streams.empty()) {
            const size_t t = streams.size() > (size_t)kDefaultMusicTrack ? (size_t)kDefaultMusicTrack : 0;
            wchar_t name[40];
            swprintf(name, 40, L"track_%02zu.wav", t);
            const std::wstring wav = joinPath(mp.musicDir, name);
            std::wstring werr;
            const bool ext = extractMusicTrack(candidate, streams[t], wav, &werr);
            const std::string hdr = readBytes(wav, 44);
            const bool riff = hdr.size() >= 44 && std::memcmp(hdr.data(), "RIFF", 4) == 0 && std::memcmp(hdr.data() + 8, "WAVE", 4) == 0 &&
                              std::memcmp(hdr.data() + 12, "fmt ", 4) == 0 && std::memcmp(hdr.data() + 36, "data", 4) == 0;
            const std::uint32_t rate = rd32at(hdr, 24);
            const std::uint16_t ch = rd16at(hdr, 22);
            const std::uint16_t bits = rd16at(hdr, 34);
            const std::uint32_t dataBytes = rd32at(hdr, 40);
            std::error_code ec2;
            const std::uintmax_t fsz = fs::exists(fs::path(wav), ec2) ? fs::file_size(fs::path(wav), ec2) : 0;
            // O decodificador ADPCM correto gera áudio limpo: quase nenhuma amostra no limite e RMS audível.
            bool cleanDecode = false;
            std::wstring cleanDetail;
            if (ext && fsz > 44) {
                std::ifstream wf(fs::path(wav), std::ios::binary);
                wf.seekg(44);
                std::vector<std::int16_t> pcm((size_t)((fsz - 44) / 2));
                wf.read(reinterpret_cast<char*>(pcm.data()), (std::streamsize)(pcm.size() * 2));
                const size_t n = (size_t)wf.gcount() / 2;
                size_t clipped = 0;
                double sq = 0.0;
                for (size_t i = 0; i < n; ++i) {
                    const int v = pcm[i];
                    if (v >= 32767 || v <= -32767) ++clipped;
                    sq += (double)v * (double)v;
                }
                // Correlação L/R: o interleave correto (blocos de 0x400 bytes) deixa os canais coerentes;
                // interleave errado (bloco a bloco) derruba a correlação e produz o áudio "xiado".
                double corrLR = 0.0;
                if (ch == 2 && n >= 2) {
                    const double m = (double)(n / 2);
                    double sx = 0.0, sy = 0.0, sxx = 0.0, syy = 0.0, sxy = 0.0;
                    for (size_t i = 0; i + 1 < n; i += 2) {
                        const double x = (double)pcm[i], y = (double)pcm[i + 1];
                        sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y;
                    }
                    const double vx = sxx - sx * sx / m, vy = syy - sy * sy / m;
                    if (vx > 0.0 && vy > 0.0) corrLR = (sxy - sx * sy / m) / std::sqrt(vx * vy);
                }
                const double clipPct = n ? (100.0 * (double)clipped / (double)n) : 100.0;
                const double rms = n ? std::sqrt(sq / (double)n) / 32768.0 : 0.0;
                cleanDecode = n > 1000000 && clipPct < 0.05 && rms > 0.03 && rms < 0.5 && ch == 2 && corrLR > 0.7;
                wchar_t cbuf[128];
                swprintf(cbuf, 128, L" amostras=%zu cortadas=%.3f%% rms=%.3f corrLR=%+.3f", n, clipPct, rms, corrLR);
                cleanDetail = cbuf;
            }
            wavOk = ext && riff && rate == streams[t].rate && ch == streams[t].channels && bits == 16 && dataBytes > 1000000 &&
                    fsz == (std::uintmax_t)dataBytes + 44 && cleanDecode;
            wavDetail = std::wstring(L" faixa=") + std::to_wstring(t + 1) + L" taxa=" + std::to_wstring(rate) + L" canais=" + std::to_wstring(ch) +
                        L" quadros=" + std::to_wstring(dataBytes / (ch ? ch * 2 : 2)) + L" wav=" + formatBytes((std::uint64_t)fsz) + cleanDetail;
            if (!ext && !werr.empty()) wavDetail += L" erro=" + werr;
        }
        const bool ok = okIdx && streams.size() >= 20 && idxFile && sameCache && wavOk;
        r.check(ok, L"musica-vds",
                std::to_wstring(streams.size()) + L" streams VDS indexados em saves\\music\\index.txt, cache reutilizado e faixa padrão \"" +
                    musicTrackTitle(kDefaultMusicTrack) + L"\" (índice " + std::to_wstring(kDefaultMusicTrack) + L") decodificada:" + wavDetail,
                okIdx ? (L"streams=" + std::to_wstring(streams.size()) + L" index=" + std::to_wstring(idxFile) + L" cache=" + std::to_wstring(sameCache) +
                         L" wav=" + std::to_wstring(wavOk) + wavDetail)
                      : (L"loadMusicIndex falhou: " + err));
    }

    // 10. Versões e atualização pelo GitHub -----------------------------------
    {
        bool ok = compareVersions(L"v0.2.0", L"0.1.0") > 0 && compareVersions(L"v0.1.0", L"0.2.0") < 0 &&
                  compareVersions(L"0.2.0", L"v0.2.0") == 0 && compareVersions(L"v0.2.0-beta", L"0.2.0") == 0 &&
                  compareVersions(L"0.10.0", L"0.9.9") > 0 && compareVersions(L"v0.2.1", L"0.2.0") > 0 &&
                  compareVersions(L"v0.2.0", L"0.2.1") < 0;
        r.check(ok, L"compare-versions", L"comparação numérica de tags (v0.2.0 > v0.1.0, 0.10.0 > 0.9.9)", L"compareVersions devolveu valor inesperado");
    }
    {
        UpdateInfo info = checkGithubUpdate(kGithubRepo);
        if (info.ok) {
            std::wstring detail = L"última release: " + info.latestTag + L" (atual " + info.currentVersion +
                                  (info.updateAvailable ? L", atualização disponível" : L", sem atualização") + L")";
            if (!info.releaseUrl.empty()) detail += L" — " + info.releaseUrl;
            r.pass(L"github-update", detail);
        } else {
            r.skip(L"github-update", L"consulta informativa indisponível agora: " + info.error);
        }
    }

    // 11. Estado real do projeto (informativo) --------------------------------
    {
        const bool scriptOk = fileExists(real.buildScript);
        const bool patchesOk = fileExists(joinPath(real.rootDir, L"scripts\\apply-patches.ps1")) &&
                               fileExists(joinPath(real.rootDir, L"patches\\0001-runtime-system.patch"));
        std::error_code bec;
        const bool backendPresent = fs::exists(fs::path(real.backendDir), bec) && fs::is_directory(fs::path(real.backendDir), bec);
        const bool backendOk = !backendPresent || fileExists(joinPath(real.backendDir, L"scripts\\port.sh"));
        const std::wstring projDetail = backendOk
            ? (backendPresent ? (L"scripts, patches e backend encontrados em " + real.rootDir)
                              : (L"scripts e patches encontrados em " + real.rootDir + L" (backend será baixado pelo Preparar port)"))
            : (L"backend presente mas incompleto em " + real.rootDir);
        r.check(scriptOk && patchesOk && backendOk, L"projeto", projDetail,
                L"faltando: " + std::wstring(scriptOk ? L"" : L"scripts\\build-game.ps1 ") +
                    (patchesOk ? L"" : L"scripts\\apply-patches.ps1/patches\\*.patch ") + (backendOk ? L"" : L"backend\\scripts\\port.sh "));
        bool runner = fileExists(real.runnerExe);
        std::wstring elf = realIso.valid ? elfPathFor(real, realIso) : L"";
        bool elfOk = !elf.empty() && fileExists(elf);
        if (runner && elfOk) r.pass(L"runner-presente", real.runnerExe + L" e " + elf);
        else r.skip(L"runner-presente", L"runner/ELF ainda não compilados (use Preparar port)");
    }

    // 12. ProcessRunner -------------------------------------------------------
    {
        ProcessRunner pr;
        std::mutex mtx;
        std::vector<std::wstring> lines;
        bool done = false;
        int exitCode = -999;
        std::wstring cmd = L"cmd.exe /d /c echo BR-PROC-OK";
        bool started = pr.start(cmd, tmpRoot, {{L"BR_SELFTEST", L"ok"}},
                                [&](const std::wstring& line) { std::lock_guard<std::mutex> lk(mtx); lines.push_back(line); },
                                [&](int code) { std::lock_guard<std::mutex> lk(mtx); done = true; exitCode = code; });
        pr.wait();
        bool hasLine = false;
        {
            std::lock_guard<std::mutex> lk(mtx);
            for (const auto& l : lines) if (contains(l, L"BR-PROC-OK")) hasLine = true;
        }
        bool ok = started && done && exitCode == 0 && hasLine;

        ProcessRunner pr2;
        std::wstring envLine;
        std::mutex mtx2;
        bool started2 = pr2.start(L"cmd.exe /d /c echo %BR_SELFTEST%", tmpRoot, {{L"BR_SELFTEST", L"variavel-ok"}},
                                  [&](const std::wstring& line) { std::lock_guard<std::mutex> lk(mtx2); if (envLine.empty()) envLine = line; },
                                  nullptr);
        pr2.wait();
        bool ok2 = started2 && contains(trim(envLine), L"variavel-ok");
        r.check(ok && ok2, L"process-runner",
                L"processo filho, captura de saída, código de saída e ambiente próprio ok",
                L"started=" + std::to_wstring(started) + L" done=" + std::to_wstring(done) + L" exit=" + std::to_wstring(exitCode) +
                    L" saida=" + (hasLine ? L"sim" : L"nao") + L" env=" + envLine);
    }

    // Resumo ------------------------------------------------------------------
    std::wstring summary = L"RESULT " + std::to_wstring(r.passed) + L" passed, " + std::to_wstring(r.failed) + L" failed, " +
                           std::to_wstring(r.skipped) + L" skipped\r\n";
    std::wstring full = L"BulletsRecomp selftest " + std::wstring(kLauncherVersion) + L"\r\n" + r.text + summary;
    if (!reportPath.empty()) {
        std::wstring dir = parentDir(reportPath);
        if (!dir.empty()) ensureDir(dir);
        writeFileText(reportPath, full, nullptr, true);
    }
    writeOut(full);
    fs::remove_all(fs::path(tmpRoot), ec);
    return r.failed == 0 ? 0 : 1;
}

}  // namespace br
