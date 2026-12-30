// BulletsRecomp - launcher nativo (Win32/C++) para o port de 10.000 Bullets (PS2 PAL, SLES-53481).
// Núcleo independente de UI: configurações (launcher.ini), validação da ISO (ISO 9660), escrita de
// saves\keys.ini, mempatch do modo PC, extração de música (streams VDS da ISO), linha de comando do
// runner, verificação de atualizações no GitHub e execução de processos com log.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace br {

constexpr const wchar_t* kLauncherVersion = L"0.8.11";
constexpr const wchar_t* kGameTitle = L"10.000 Bullets";
constexpr const wchar_t* kBackendCommit = L"8e7b63b";
constexpr const wchar_t* kExpectedSerial = L"SLES-53481";
constexpr const wchar_t* kExpectedSerialCompact = L"SLES53481";
constexpr const wchar_t* kDefaultGameName = L"10000bullets";
constexpr const wchar_t* kGithubRepo = L"paulocesarjesus2016-crypto/10000-Bullets-Recomp-PC";
constexpr int kMusicTrackCount = 20;   // streams VDS de música encontrados na ISO PAL
constexpr int kDefaultMusicTrack = 2;  // faixa padrão: "Junk! Junk! Junk!" (3ª faixa, índice 2)

// ---------------------------------------------------------------------------
// Configuração do launcher (launcher.ini na pasta do executável)
// ---------------------------------------------------------------------------
struct Config {
    std::wstring iso;                    // [game] iso
    std::wstring name = kDefaultGameName; // [game] name (pasta em backend/games e native-<name>)
    std::wstring renderer = L"pcsx2";    // classic | pcsx2          -> keys.ini renderer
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
    std::wstring videoRate = L"pal";     // pal|ntsc                 -> --ntsc (NTSC 60 Hz nativo, jogo ~20% mais r�pido); pal = rel�gio PAL 50 Hz
    bool unlockFps = false;              // FPS sem limite (60 Hz+)   -> PS2_NO_LIMIT=1 (sem espera pelo rel�gio/tela)
    bool hdRemaster = false;             // HD REMASTER: escala 4x + sharpest 2D + sem desentrelacar (PS2_HD_REMASTER=1)

    // [launch] otimizações e modo PC
    bool fastLoad = true;                // PS2_CD_FAST=1 (carregamento acelerado)
    bool pcMode = true;                  // mempatch PC + PS2_TITLE_CLEAN=1
    bool xboxButtons = true;             // pack de botões Xbox (PS2_TEX_PACK=saves\texpack)
    // [mods]
    int skillPoints = 5000;              // 0 = sem mod; 1..999999 = pontos de habilidade extras por execucao
    bool modAmmo50 = false;              // PS2_AMMO50=1        : pistolas do Crow com pente 50 (em vez de 14)
    bool modAmmo500 = false;             // PS2_AMMO500=1       : metralhadoras com pente 500 (em vez de 60) e pistolas da Alice com 80 (em vez de 10)
    bool modFastReload = false;          // PS2_FAST_RELOAD=1   : recarga das armas mais rapida
    bool modSlowGageDrain = false;       // PS2_SLOW_GAGE_DRAIN=1: Gun Gage/stamina demora 4x mais para acabar
    bool modFastGageFill = false;        // PS2_FAST_GAGE_FILL=1 : Gun Gage enche 5x mais rapido em qualquer dificuldade
    bool modLowDamage = false;           // PS2_LOW_DAMAGE=1    : dano no HP reduzido a 10% para todos os personagens
    bool modFastShoot = false;           // PS2_FAST_SHOOT=1    : tiro rapido (disparo imediato e rajada segurando o botao de tiro)
    bool modFixedAim = false;            // PS2_FIXED_AIM=1     : mira fixa ao mirar com R1
    // [launcher]
    bool music = true;                   // música no launcher (extraída da ISO do usuário)
    int musicTrack = kDefaultMusicTrack; // 0..19 (padrão 2 = "Junk! Junk! Junk!")
    bool autoUpdate = true;              // verificar atualizações no GitHub ao abrir
    long long playSeconds = 0;           // tempo de jogo acumulado (badge TEMPO DE JOGO)
    long long lastPlayed = 0;            // última jogada (segundos desde 1970; 0 = nunca)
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
    std::wstring musicDir;    // saves\music
    std::wstring gameName;    // ex.: 10000bullets
    std::wstring gameDir;     // backend\games\<gameName>
    std::wstring runnerExe;   // backend\build\native-<gameName>\ps2run.exe
    std::wstring elfPath;     // backend\games\<gameName>\disc\<bootFile>
    std::wstring configPath;  // root\launcher.ini
    std::wstring keysIniPath; // saves\keys.ini
    std::wstring memcardPath; // saves\memcard.ps2
    std::wstring mempatchPath; // saves\mempatch_pc.txt (modo PC, gerado a partir do ELF)
    std::wstring texpackDir;  // saves\texpack (packs de textura: tradução pt-BR + botões Xbox)
    std::wstring packPtbrDir; // root\pack\ptbr (tradução pt-BR das texturas, sempre aplicada)
    std::wstring packSourceDir; // root\pack\xbox (pack de botões Xbox, opcional; sem assets do jogo)
    std::wstring packTtsDir;   // root\pack\tts (dublagem pt-BR dos filmes por TTS local; opcional, fora do zip)
    std::wstring packVozesDir; // root\pack\vozes (gravacoes de dubladores reais; prioridade sobre o TTS; fora do zip)
    std::wstring packVozesIngameDir; // root\pack\vozes_ingame (dublagem pt-BR das falas dentro do jogo; fora do zip)
    std::wstring musicIndexPath; // saves\music\index.txt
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
// Modo PC: gera saves\mempatch_pc.txt a partir do ELF (mensagens de memory card
// e salvamentos trocam a marca PlayStation por PC; endereços VA via PHDR).
// ---------------------------------------------------------------------------
bool generatePcMempatch(const std::wstring& elfPath, const std::wstring& outPath, std::wstring* error = nullptr);

// ---------------------------------------------------------------------------
// Packs de textura (PNGs próprios em pack\ptbr e, opcionalmente, pack\xbox ->
// saves\texpack). A tradução pt-BR (pack\ptbr) é sempre aplicada; o pack de
// botões Xbox só entra com xbox=true. Remove PNGs obsoletos de saves\texpack.
// ---------------------------------------------------------------------------
bool syncTexturePacks(const Paths& paths, bool xbox, std::wstring* error = nullptr);

// ---------------------------------------------------------------------------
// Música do launcher: localiza os streams VDS (ADPCM PS2) na ISO do usuário,
// guarda o índice em saves\music\index.txt e decodifica uma faixa para WAV.
// ---------------------------------------------------------------------------
struct MusicStream {
    std::uint64_t offset = 0;
    std::uint32_t size = 0;
    std::uint32_t rate = 0;
    std::uint32_t channels = 2;
};

// Versão do decodificador ADPCM (muda quando a decodificação é corrigida; invalida WAVs antigos).
constexpr int kMusicDecoderVersion = 3;

bool loadMusicIndex(const Paths& paths, const std::wstring& isoPath, std::vector<MusicStream>& out, std::wstring* error = nullptr);
// Garante que o cache de WAVs em saves\music foi gerado pela versão atual do decodificador:
// se o marcador decoder.txt estiver ausente ou diferente, apaga os track_*.wav antigos.
bool prepareMusicCache(const Paths& paths, std::wstring* error = nullptr);
bool extractMusicTrack(const std::wstring& isoPath, const MusicStream& stream, const std::wstring& wavPath, std::wstring* error = nullptr);
// Título conhecido de uma faixa (índice 0..19); vazio quando não identificado.
// Índice 2 = "Junk! Junk! Junk!" (identificada comparando os streams VDS da ISO com o álbum oficial).
std::wstring musicTrackTitle(int track);

// ---------------------------------------------------------------------------
// Atualizações pelo GitHub (API pública de releases)
// ---------------------------------------------------------------------------
struct UpdateInfo {
    bool ok = false;
    std::wstring error;
    std::wstring currentVersion;
    std::wstring latestTag;
    std::wstring releaseUrl;
    std::wstring zipUrl;
    bool updateAvailable = false;
};

UpdateInfo checkGithubUpdate(const std::wstring& repo);
int compareVersions(const std::wstring& a, const std::wstring& b); // >0 se a > b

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
bool copyFileIfMissing(const std::wstring& src, const std::wstring& dst);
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
