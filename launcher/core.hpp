// BulletsRecomp - launcher nativo (Win32/C++) para o port de 10.000 Bullets (PS2 PAL, SLES-53481).
// Núcleo independente de UI: configurações (launcher.ini), validação da ISO (ISO 9660), escrita de
// saves\keys.ini, montagem da linha de comando do ps2run.exe e execução de processos com log.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace br {

constexpr const wchar_t* kLauncherVersion = L"1.0.0";
constexpr const wchar_t* kGameTitle = L"10.000 Bullets";
constexpr const wchar_t* kBackendCommit = L"8e7b63b";
constexpr const wchar_t* kExpectedSerial = L"SLES-53481";
constexpr const wchar_t* kExpectedSerialCompact = L"SLES53481";
constexpr const wchar_t* kDefaultGameName = L"10000bullets";

// ---------------------------------------------------------------------------
// Configuração do launcher (launcher.ini na pasta do executável)
// ---------------------------------------------------------------------------
struct Config {
    std::wstring iso;                    // [game] iso
    std::wstring name = kDefaultGameName; // [game] name (pasta em backend/games e native-<name>)
    std::wstring renderer = L"classic";  // classic | pcsx2          -> keys.ini renderer
    int scale = 1;                       // 1..8 (1..4 no clássico)  -> keys.ini scale
    bool widescreen = false;             // on | off                 -> keys.ini widescreen
    bool fullscreen = false;             // --fullscreen | --window
    std::wstring look = L"sharp_edges";  // sharp_edges|sharp|crisp|crisp_edges|soft|soft_edges -> keys.ini look
    std::wstring sharp2d = L"sharp";     // soft|sharp|sharpest      -> keys.ini sharp_2d
    std::wstring deinterlace = L"auto";  // auto|off|blend           -> keys.ini deinterlace
    std::wstring presentMode = L"auto";  // auto|fifo|mailbox|immediate -> PS2_PRESENT_MODE (auto = não define)
    int volume = 100;                    // 0..100                   -> keys.ini volume
    bool mute = false;                   // keys.ini mute
    bool muteBackground = false;         // keys.ini mute_in_background
    int runAhead = 0;                    // 0..2                     -> --run-ahead (0 = omite)
    int eeSpeed = 100;                   // 100..400 (%)             -> PS2_EE_SPEED (100 = omite)
    std::wstring language = L"auto";     // auto|en|fr|de|it|es|nl|ja -> --language (auto = omite)
};

Config defaultConfig();
bool loadConfig(const std::wstring& path, Config& out, std::wstring* error = nullptr);
bool saveConfig(const std::wstring& path, const Config& cfg, std::wstring* error = nullptr);
void normalizeConfig(Config& cfg);

// ---------------------------------------------------------------------------
// Validação da ISO (ISO 9660 / PVD / SYSTEM.CNF / BOOT2)
// ---------------------------------------------------------------------------
struct IsoInfo {
    bool valid = false;
    std::wstring error;
    std::wstring volumeId;
    std::wstring bootFile;  // ex.: SLES_534.81 (sem ;1)
    std::wstring serial;    // ex.: SLES-53481
    std::wstring version;   // VER do SYSTEM.CNF
    std::wstring vmode;     // VMODE do SYSTEM.CNF
    std::uint64_t sizeBytes = 0;
};

IsoInfo validateIso(const std::wstring& path);
std::wstring serialFromBootFile(const std::wstring& bootFile);
// Procura uma ISO válida do jogo em locais prováveis (usa a configurada primeiro).
std::wstring findLikelyIso(const std::wstring& configured);

// ---------------------------------------------------------------------------
// Caminhos do projeto
// ---------------------------------------------------------------------------
struct Paths {
    std::wstring rootDir;     // pasta do BulletsRecomp.exe
    std::wstring backendDir;  // root\backend (clone ps2nr)
    std::wstring scriptsDir;  // root\scripts
    std::wstring savesDir;    // root\saves (quick-dir/memcard)
    std::wstring logsDir;     // saves\logs
    std::wstring gameName;    // ex.: 10000bullets
    std::wstring gameDir;     // backend\games\<gameName>
    std::wstring runnerExe;   // backend\build\native-<gameName>\ps2run.exe
    std::wstring elfPath;     // backend\games\<gameName>\disc\<bootFile>
    std::wstring configPath;  // root\launcher.ini
    std::wstring keysIniPath; // saves\keys.ini
    std::wstring memcardPath; // saves\memcard.ps2
    std::wstring buildScript; // root\scripts\build-game.ps1
    std::wstring compilerExe; // backend\tools\portable\llvm-mingw\bin\clang++.exe
};

Paths resolvePaths(const std::wstring& exePath, const std::wstring& configPath, const Config& cfg);
std::wstring elfPathFor(const Paths& paths, const IsoInfo& iso);

// ---------------------------------------------------------------------------
// saves\keys.ini: opções de imagem/som gerenciadas pelo launcher; o resto
// (comentários, atalhos, pad_*, input_mode...) é preservado.
// ---------------------------------------------------------------------------
std::wstring buildKeysIni(const std::wstring& existing, const Config& cfg);
bool writeKeysIni(const std::wstring& path, const Config& cfg, std::wstring* error = nullptr);
std::wstring managedKeysBlock(const Config& cfg);

// ---------------------------------------------------------------------------
// Linha de comando do jogo
// ---------------------------------------------------------------------------
std::wstring quoteArg(const std::wstring& arg);
struct LaunchPlan {
    bool ok = false;
    std::wstring error;
    std::wstring exe;
    std::wstring args;
    std::wstring workDir;
    std::vector<std::pair<std::wstring, std::wstring>> env; // variáveis extras só do processo filho
};
LaunchPlan buildLaunchPlan(const Paths& paths, const Config& cfg, const IsoInfo& iso, bool checkFiles = true);
std::wstring buildGameCommand(const Paths& paths, const std::wstring& iso, const std::wstring& logFile);

// ---------------------------------------------------------------------------
// Utilidades de texto/caminho/arquivo
// ---------------------------------------------------------------------------
std::wstring trim(const std::wstring& s);
std::wstring toLower(std::wstring s);
std::wstring normalizeKey(const std::wstring& s); // minúsculas, sem espaços, '_' ou '-'
std::wstring formatBytes(std::uint64_t bytes);
std::wstring formatTimestamp(const std::wstring& prefix); // prefix-AAAAMMDD-HHMMSS
bool fileExists(const std::wstring& path);
bool dirExists(const std::wstring& path);
bool ensureDir(const std::wstring& path);
std::wstring joinPath(const std::wstring& a, const std::wstring& b);
std::wstring parentDir(const std::wstring& path);
std::wstring fileNameOf(const std::wstring& path);
std::wstring exeDirectory();
bool readFileText(const std::wstring& path, std::wstring& text, std::wstring* error = nullptr);
bool writeFileText(const std::wstring& path, const std::wstring& text, std::wstring* error = nullptr, bool utf8Bom = false);

// ---------------------------------------------------------------------------
// ProcessRunner: executa um processo filho (sem janela), captura stdout+stderr
// linha a linha em threads próprias e permite cancelar (Job Object).
// Os callbacks são chamados nas threads do runner, nunca na thread da UI.
// ---------------------------------------------------------------------------
class ProcessRunner {
public:
    ProcessRunner();
    ~ProcessRunner();
    ProcessRunner(const ProcessRunner&) = delete;
    ProcessRunner& operator=(const ProcessRunner&) = delete;

    bool start(const std::wstring& commandLine,
               const std::wstring& workDir,
               const std::vector<std::pair<std::wstring, std::wstring>>& env,
               std::function<void(const std::wstring&)> onLine,
               std::function<void(int)> onExit);
    void cancel();
    void wait();
    bool active() const;

private:
    struct Impl;
    Impl* impl_;
};

// ---------------------------------------------------------------------------
// Autoteste (--selftest [--report arquivo])
// ---------------------------------------------------------------------------
int runSelfTest(const std::wstring& exeDir, const std::wstring& configOverride, const std::wstring& reportPath);

}  // namespace br
