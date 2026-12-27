// Autoteste do launcher (--selftest). Não abre janela; testa o núcleo (INI, ISO, keys.ini,
// linha de comando, execução de processo) e grava um relatório texto.
#include "core.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <cstdio>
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
    sample.language = L"fr";
    {
        std::wstring err;
        bool saved = saveConfig(iniPath, sample, &err);
        Config loaded;
        bool okLoad = saved && loadConfig(iniPath, loaded, &err);
        bool same = okLoad && loaded.iso == sample.iso && loaded.name == sample.name && loaded.renderer == L"pcsx2" && loaded.scale == 6 &&
                    loaded.widescreen && loaded.fullscreen && loaded.look == L"crisp_edges" && loaded.sharp2d == L"sharpest" &&
                    loaded.deinterlace == L"blend" && loaded.presentMode == L"fifo" && loaded.volume == 73 && loaded.mute &&
                    loaded.muteBackground && loaded.runAhead == 2 && loaded.eeSpeed == 200 && loaded.language == L"fr";
        r.check(same, L"config-roundtrip", L"launcher.ini gravado e relido com todos os campos", saved ? L"valores relidos diferentes do gravado" : (L"falha ao gravar: " + err));
    }
    {
        Config loaded;
        std::wstring err;
        bool ok = loadConfig(joinPath(tmpRoot, L"nao-existe.ini"), loaded, &err);
        ok = ok && loaded.renderer == L"classic" && loaded.scale == 1 && !loaded.widescreen && !loaded.fullscreen &&
             loaded.look == L"sharp_edges" && loaded.sharp2d == L"sharp" && loaded.deinterlace == L"auto" &&
             loaded.presentMode == L"auto" && loaded.volume == 100 && !loaded.mute && !loaded.muteBackground &&
             loaded.runAhead == 0 && loaded.eeSpeed == 100 && loaded.language == L"auto" && loaded.name == L"10000bullets";
        r.check(ok, L"config-defaults", L"arquivo ausente devolve os padrões", L"padrões inesperados");
    }
    {
        Config c;
        c.name = L"../evil name";
        c.renderer = L"outro";
        c.scale = 99;
        c.volume = -5;
        c.runAhead = 9;
        c.eeSpeed = 9999;
        c.language = L"xx";
        c.presentMode = L"bogus";
        c.look = L"bogus";
        c.sharp2d = L"bogus";
        c.deinterlace = L"bogus";
        normalizeConfig(c);
        bool ok = c.name == L"10000bullets" && c.renderer == L"classic" && c.scale == 4 && c.volume == 0 && c.runAhead == 2 &&
                  c.eeSpeed == 400 && c.language == L"auto" && c.presentMode == L"auto" && c.look == L"sharp_edges" &&
                  c.sharp2d == L"sharp" && c.deinterlace == L"auto";
        Config c2;
        c2.name = L"jogo_2-teste";
        c2.renderer = L"pcsx2";
        c2.scale = 8;
        normalizeConfig(c2);
        ok = ok && c2.name == L"jogo_2-teste" && c2.scale == 8;
        r.check(ok, L"config-sanitize", L"valores inválidos normalizados (clássico limita escala a 4x)", L"normalizeConfig deixou passar valor inválido");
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
             contains(out, L"\r\nrenderer = classic\r\n") && contains(out, L"\r\nwidescreen = on\r\n") &&
             contains(out, L"\r\nmute_in_background = on\r\n") && contains(out, L"\r\nlook = crisp\r\n");
        ok = ok && countOccurrences(out, L"scale = ") == 1 && countOccurrences(out, L"volume = ") == 1;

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
                  paths.gameDir == L"C:\\Games\\BulletsRecomp\\backend\\games\\10000bullets" &&
                  paths.runnerExe == L"C:\\Games\\BulletsRecomp\\backend\\build\\native-10000bullets\\ps2run.exe" &&
                  paths.keysIniPath == L"C:\\Games\\BulletsRecomp\\saves\\keys.ini" &&
                  paths.memcardPath == L"C:\\Games\\BulletsRecomp\\saves\\memcard.ps2" &&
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
        full.language = L"fr";
        full.presentMode = L"fifo";
        full.eeSpeed = 200;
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
        ok = ok && contains(p1.args, L"--widescreen") && contains(p1.args, L"--run-ahead 2") && contains(p1.args, L"--language fr");
        bool envTitle = false, envFifo = false, envEe = false;
        for (const auto& [k, v] : p1.env) {
            if (k == L"PS2_WINDOW_TITLE" && v == L"10.000 Bullets") envTitle = true;
            if (k == L"PS2_PRESENT_MODE" && v == L"fifo") envFifo = true;
            if (k == L"PS2_EE_SPEED" && v == L"200") envEe = true;
        }
        ok = ok && envTitle && envFifo && envEe;

        Config minimal = launchCfg;
        minimal.iso = full.iso;
        LaunchPlan p2 = buildLaunchPlan(paths, minimal, iso, false);
        bool ok2 = p2.ok && contains(p2.args, L"--window") && !contains(p2.args, L"--fullscreen") && !contains(p2.args, L"--widescreen") &&
                   !contains(p2.args, L"--run-ahead") && !contains(p2.args, L"--language");
        bool envOff = true;
        for (const auto& [k, v] : p2.env) {
            if (k == L"PS2_PRESENT_MODE" || k == L"PS2_EE_SPEED") envOff = false;
        }
        // Com checkFiles=true e runner inexistente, o plano precisa falhar com mensagem útil.
        LaunchPlan p3 = buildLaunchPlan(paths, minimal, iso, true);
        bool ok3 = !p3.ok && contains(p3.error, L"Runner");
        r.check(ok && ok2 && envOff && ok3, L"launch-plan",
                L"argumentos, variáveis de ambiente e erro de runner ausente ok", L"plano de execução inesperado");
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

    // 7. Estado real do projeto (informativo) --------------------------------
    {
        Paths real = resolvePaths(joinPath(exeDir, L"BulletsRecomp.exe"), configPath, onDisk);
        bool scriptOk = fileExists(real.buildScript);
        bool backendOk = fileExists(joinPath(real.backendDir, L"scripts\\port.sh"));
        r.check(scriptOk && backendOk, L"projeto", L"scripts e backend encontrados em " + real.rootDir,
                L"faltando: " + std::wstring(scriptOk ? L"" : L"scripts\\build-game.ps1 ") + (backendOk ? L"" : L"backend\\scripts\\port.sh"));
        bool runner = fileExists(real.runnerExe);
        std::wstring elf = realIso.valid ? elfPathFor(real, realIso) : L"";
        bool elfOk = !elf.empty() && fileExists(elf);
        if (runner && elfOk) r.pass(L"runner-presente", real.runnerExe + L" e " + elf);
        else r.skip(L"runner-presente", L"runner/ELF ainda não compilados (use Preparar / Compilar)");
    }

    // 8. ProcessRunner --------------------------------------------------------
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
