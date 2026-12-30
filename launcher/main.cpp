// BulletsRecomp - launcher nativo do port de PC de 10.000 Bullets (Win32 + GDI+, C++20).
// Visual "PC Recompilation" (aço escuro + vermelho): barra de título própria (minimizar/maximizar/
// fechar), cabeçalho com logotipo/selo, última jogada, estado da versão e botão JOGAR vermelho,
// arte original à esquerda com título sobreposto, cartões de otimizações/extras/updates à direita
// com molduras metálicas chanfradas, barra de atividade e rodapé de badges. Música extraída da ISO
// do usuário (faixa padrão: "Junk! Junk! Junk!"), atualizações pelo GitHub e geração do modo PC.
#include "core.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <shellapi.h>
#include <mmsystem.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

using namespace br;
namespace gd = Gdiplus;

// ---------------------------------------------------------------------------
// Recursos, constantes e identificadores
// ---------------------------------------------------------------------------
enum : int {
    IDI_APP_ICON = 101,
    IDR_HERO = 102,
};

constexpr UINT WM_APP_LOG = WM_APP + 1;
constexpr UINT WM_APP_BUILD_DONE = WM_APP + 2;
constexpr UINT WM_APP_GAME_DONE = WM_APP + 3;
constexpr UINT WM_APP_MUSIC = WM_APP + 4;
constexpr UINT WM_APP_UPDATE = WM_APP + 5;
constexpr UINT_PTR TIMER_ANIM = 1;

// Geometria lógica (tudo é desenhado em unidades lógicas 1240x700 e escalado por DPI/área útil)
// Layout do mockup: coluna esquerda com o cartão-pôster + ISO + estatísticas; coluna direita com
// OTIMIZAÇÕES & FLUIDEZ, EXTRAS & PROGRESSO + GITHUB UPDATES lado a lado e o botão JOGAR largo embaixo.
constexpr float kW = 1240.0f;
constexpr float kH = 700.0f;
constexpr float kTitleH = 36.0f;

// Coluna esquerda (x 16..400)
constexpr float kLeftX = 16.0f, kLeftW = 384.0f;              // 16..400
constexpr float kPosterY = 44.0f, kPosterH = 508.0f;          // 44..552

// Coluna direita (x 416..1224)
constexpr float kRightX = 416.0f, kRightR = 1224.0f, kRightW = kRightR - kRightX; // 808
constexpr float kOptY = 44.0f, kOptH = 368.0f;                // 44..412
constexpr float kOptL = kRightX + 14.0f, kOptR = kRightR - 14.0f; // 430..1210 (780)
constexpr float kOptGap = 10.0f;
constexpr float kOptColW = (kOptR - kOptL - kOptGap) / 2.0f;  // 385
constexpr float kOptCol2X = kOptL + kOptColW + kOptGap;       // 825
constexpr float kOptRow1Y = 82.0f, kOptRow1H = 40.0f;
constexpr float kOptTileGap = 8.0f;
constexpr float kOptTileW = (kOptR - kOptL - 3.0f * kOptTileGap) / 4.0f; // 189
constexpr float kOptComboY = 140.0f, kOptComboH = 27.0f, kOptComboPitch = 48.0f;
constexpr float kOptRowTogY = 368.0f, kOptRowTogH = 30.0f;
constexpr float kOptTogW = (kOptR - kOptL - 3.0f * kOptTileGap) / 4.0f; // 189
constexpr float kCardHeadH = 28.0f;
constexpr float kLowY = 420.0f, kLowH = 208.0f;               // 420..628
constexpr float kExtrasX = kRightX, kExtrasW = 390.0f;        // 416..806
constexpr float kUpdatesX = kRightX + kExtrasW + 10.0f, kUpdatesW = kRightR - kUpdatesX; // 816..1224 (408)
constexpr float kPlayX = kRightX, kPlayY = 636.0f, kPlayW = kRightW, kPlayH = 54.0f; // 636..690
constexpr float kGearX = kW - 176.0f, kGearW = 44.0f;

// Cartao EXTRAS & PROGRESSO / MODS: grade 4+4 de chips compactos (8 mods de jogo)
constexpr float kModX0 = kExtrasX + 14.0f;                    // 430
constexpr float kModInnerW = kExtrasW - 28.0f;                // 362
constexpr float kModGap = 6.0f;
constexpr float kModW = (kModInnerW - 3.0f * kModGap) / 4.0f; // 86,0
constexpr float kModRow1Y = 506.0f, kModRow2Y = 532.0f, kModH = 22.0f;
constexpr float kExtrasBtnY = 588.0f;

enum Act : int {
    ACT_NONE = 0,
    ACT_CLOSE, ACT_MINIMIZE, ACT_MAXIMIZE, ACT_GEAR,
    ACT_BROWSE_ISO, ACT_DETECT_ISO,
    ACT_TOGGLE_FAST, ACT_TOGGLE_PC, ACT_TOGGLE_XBOX, ACT_TOGGLE_UNLOCK,
    ACT_MOD_AMMO50, ACT_MOD_AMMO500, ACT_MOD_FAST_RELOAD, ACT_MOD_SLOW_GAGE, ACT_MOD_FAST_GAGE, ACT_MOD_LOW_DAMAGE,
    ACT_MOD_FAST_SHOOT, ACT_MOD_FIXED_AIM,
    ACT_TOGGLE_WIDE, ACT_TOGGLE_FULL, ACT_TOGGLE_HD,
    ACT_TOGGLE_MUSIC, ACT_TRACK_PREV, ACT_TRACK_NEXT,
    ACT_TOGGLE_AUTO_UPDATE, ACT_CHECK_UPDATE, ACT_OPEN_REPO,
    ACT_PLAY, ACT_BUILD, ACT_CANCEL_BUILD, ACT_OPEN_LOGS, ACT_OPEN_SAVES,
    ACT_MOD_MANAGER, ACT_ACHIEVEMENTS,
    ACT_COMBO_BASE = 200,   // + ComboId
};

enum ComboId : int {
    CB_RENDERER = 0, CB_SCALE, CB_VIDEO_RATE, CB_EE_SPEED, CB_LOOK, CB_SHARP2D, CB_PRESENT, CB_DEINT,
    CB_RUN_AHEAD, CB_SKILL, CB_GEAR_MENU, CB_COUNT
};

struct Opt {
    std::wstring label;
    std::wstring value;
};

const Opt kRenderers[] = {
    {L"Acelerado (Direct3D 12)", L"pcsx2"},
    {L"Clássico (renderer próprio)", L"classic"},
};
const Opt kLooks[] = {
    {L"Sharp + bordas suaves", L"sharp_edges"},
    {L"Sharp (nítido)", L"sharp"},
    {L"Crisp (pixel puro)", L"crisp"},
    {L"Crisp + bordas suaves", L"crisp_edges"},
    {L"Soft (suavizado)", L"soft"},
    {L"Soft + bordas suaves", L"soft_edges"},
};
const Opt kSharp2d[] = {
    {L"Sharp (padrão)", L"sharp"},
    {L"Sharpest (mais nítido)", L"sharpest"},
    {L"Soft", L"soft"},
};
const Opt kDeinterlace[] = {
    {L"Automático (padrão)", L"auto"},
    {L"Desligado", L"off"},
    {L"Blend (suave)", L"blend"},
};
const Opt kPresent[] = {
    {L"Automático (padrão)", L"auto"},
    {L"FIFO (VSync)", L"fifo"},
    {L"Mailbox", L"mailbox"},
    {L"Immediate (menor latência)", L"immediate"},
};
const Opt kVideoRates[] = {
    {L"PAL 50 Hz (original)", L"pal"},
    {L"NTSC 60 Hz nativo (59,94 Hz, +20%)", L"ntsc"},
};
const Opt kEeSpeeds[] = {
    {L"100% (relógio do console)", L"100"},
    {L"150%", L"150"},
    {L"200%", L"200"},
    {L"300%", L"300"},
    {L"400% (máx.)", L"400"},
};
const Opt kRunAhead[] = {
    {L"Desligado (0)", L"0"},
    {L"1 quadro (menos latência)", L"1"},
    {L"2 quadros (máx.)", L"2"},
};

// ---------------------------------------------------------------------------
// Cores e utilitários de desenho
// ---------------------------------------------------------------------------
inline gd::Color col(unsigned rgb, int a = 255) {
    return gd::Color((gd::ARGB)((unsigned)(a & 255) << 24) | (rgb & 0xFFFFFFu));
}

// Paleta "aço escuro + vermelho"
constexpr unsigned kText = 0xF2F5F8;
constexpr unsigned kTextDim = 0xA8B2BF;
constexpr unsigned kMuted = 0x7C8897;
constexpr unsigned kFaint = 0x5A6572;
constexpr unsigned kSteel = 0x2E3641;
constexpr unsigned kSteelHi = 0x4A5566;
constexpr unsigned kRed = 0xD8232A;
constexpr unsigned kRedHi = 0xE6393F;
constexpr unsigned kGold = 0xE3B341;
constexpr unsigned kGreen = 0x5ADE87;
constexpr unsigned kAmber = 0xF1C35A;

struct Hot {
    int act;
    float x, y, w, h;
};

struct PopupItem {
    float x, y, w, h;
    int index;
};

std::string utf8Of(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring fmtInt(int n) {
    std::wstring raw = std::to_wstring(n < 0 ? -(long long)n : (long long)n);
    std::wstring out;
    int count = 0;
    for (size_t i = raw.size(); i-- > 0;) {
        out.insert(out.begin(), raw[i]);
        if (++count % 3 == 0 && i > 0) out.insert(out.begin(), L'.');
    }
    if (n < 0) out.insert(out.begin(), L'-');
    return out;
}

inline void fillRect(gd::Graphics& g, const gd::Brush* b, float x, float y, float w, float h) {
    g.FillRectangle(b, gd::RectF(x, y, w, h));
}

void makeChamfer(gd::GraphicsPath& p, float x, float y, float w, float h, float c) {
    p.Reset();
    if (c <= 0.5f) { p.AddRectangle(gd::RectF(x, y, w, h)); return; }
    c = std::min(c, std::min(w, h) / 2.0f);
    gd::PointF pts[8] = {
        gd::PointF(x + c, y), gd::PointF(x + w - c, y), gd::PointF(x + w, y + c),
        gd::PointF(x + w, y + h - c), gd::PointF(x + w - c, y + h), gd::PointF(x + c, y + h),
        gd::PointF(x, y + h - c), gd::PointF(x, y + c),
    };
    p.AddPolygon(pts, 8);
}

void makeRound(gd::GraphicsPath& p, float x, float y, float w, float h, float r) {
    p.Reset();
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 0.5f) { p.AddRectangle(gd::RectF(x, y, w, h)); return; }
    const float d = r * 2;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

void fillRound(gd::Graphics& g, float x, float y, float w, float h, float r, const gd::Color& c) {
    gd::GraphicsPath p;
    makeRound(p, x, y, w, h, r);
    gd::SolidBrush b(c);
    g.FillPath(&b, &p);
}

void fillChamfer(gd::Graphics& g, float x, float y, float w, float h, float c, const gd::Color& color) {
    gd::GraphicsPath p;
    makeChamfer(p, x, y, w, h, c);
    gd::SolidBrush b(color);
    g.FillPath(&b, &p);
}

void fillChamferGrad(gd::Graphics& g, float x, float y, float w, float h, float c, const gd::Color& c1, const gd::Color& c2) {
    gd::GraphicsPath p;
    makeChamfer(p, x, y, w, h, c);
    gd::LinearGradientBrush b(gd::RectF(x, y, w, h), c1, c2, gd::LinearGradientModeVertical);
    g.FillPath(&b, &p);
}

void strokeChamfer(gd::Graphics& g, float x, float y, float w, float h, float c, const gd::Color& color, float lw = 1.0f) {
    gd::GraphicsPath p;
    makeChamfer(p, x + lw / 2.0f, y + lw / 2.0f, w - lw, h - lw, std::max(0.0f, c - lw * 0.35f));
    gd::Pen pen(color, lw);
    g.DrawPath(&pen, &p);
}

void strokeChamferInset(gd::Graphics& g, float x, float y, float w, float h, float c, float inset, const gd::Color& color, float lw = 1.0f) {
    gd::GraphicsPath p;
    makeChamfer(p, x + inset, y + inset, w - inset * 2.0f, h - inset * 2.0f, std::max(0.0f, c - inset * 0.4f));
    gd::Pen pen(color, lw);
    g.DrawPath(&pen, &p);
}

// Texto com o formato tipográfico (sem padding extra) e alinhamentos auxiliares.
struct Painter {
    gd::Graphics& g;
    const gd::StringFormat* fmt;

    float width(const gd::Font& f, const std::wstring& s) const {
        if (s.empty()) return 0.0f;
        gd::RectF box;
        gd::PointF origin(0, 0);
        g.MeasureString(s.c_str(), (INT)s.size(), &f, origin, fmt, &box);
        return box.Width;
    }
    float height(const gd::Font& f) const { return f.GetHeight(&g); }
    std::wstring fit(const gd::Font& f, const std::wstring& s, float maxW) const {
        if (maxW <= 6.0f) return L"";
        if (width(f, s) <= maxW) return s;
        const std::wstring dots = L"…";
        const float dw = width(f, dots);
        if (dw > maxW) return L"";
        size_t lo = 0, hi = s.size();
        while (lo < hi) {
            size_t mid = (lo + hi + 1) / 2;
            if (width(f, s.substr(0, mid)) + dw <= maxW) lo = mid; else hi = mid - 1;
        }
        std::wstring out = s.substr(0, lo);
        while (!out.empty() && out.back() == L' ') out.pop_back();
        return out + dots;
    }
    void text(float x, float y, const gd::Font& f, const gd::Color& c, const std::wstring& s) const {
        if (s.empty()) return;
        gd::SolidBrush b(c);
        g.DrawString(s.c_str(), (INT)s.size(), &f, gd::PointF(x, y), fmt, &b);
    }
    void textMid(float x, float cy, const gd::Font& f, const gd::Color& c, const std::wstring& s) const {
        text(x, cy - height(f) / 2.0f, f, c, s);
    }
    void textCentered(float cx, float cy, const gd::Font& f, const gd::Color& c, const std::wstring& s) const {
        text(cx - width(f, s) / 2.0f, cy - height(f) / 2.0f, f, c, s);
    }
    void textRight(float rx, float y, const gd::Font& f, const gd::Color& c, const std::wstring& s) const {
        text(rx - width(f, s), y, f, c, s);
    }
};

// ---------------------------------------------------------------------------
// App
// ---------------------------------------------------------------------------
class App {
public:
    App(HINSTANCE hinst, std::wstring exePath, std::wstring configOverride)
        : hinst_(hinst), exePath_(std::move(exePath)), configPathOverride_(std::move(configOverride)) {}
    ~App();

    bool create(std::wstring& error);
    int run();
    HWND hwnd() const { return hwnd_; }

private:
    HINSTANCE hinst_;
    std::wstring exePath_;
    std::wstring configPathOverride_;
    HWND hwnd_ = nullptr;

    // Escala efetiva (DPI e área útil da tela), deslocamento da área lógica e buffer de pintura
    float baseScale_ = 1.0f;
    float scale_ = 1.0f;
    float offX_ = 0.0f, offY_ = 0.0f;
    bool maximized_ = false;
    RECT normalRect_{};
    std::unique_ptr<gd::Bitmap> backBmp_;
    int backW_ = 0, backH_ = 0;

    // Recursos gráficos
    std::unique_ptr<gd::StringFormat> fmt_;
    std::unique_ptr<gd::FontFamily> famUi_, famMono_, famHero_;
    std::unique_ptr<gd::Font> fTitleBar_, fLogo_, fSeal_, fHeaderSmall_, fHeaderValue_, fVersion_, fBtnBig_, fBtnMid_,
        fBtnSub_, fHeroTitle_, fHeroSub_, fPill_, fPath_, fIsoStatus_, fNav_, fCardTitle_, fCardTag_, fTileTitle_,
        fTileSub_, fFieldLabel_, fCombo_, fBody_, fBodyBold_, fSmall_, fCapMini_, fTrack_, fUpdateBtn_, fLink_, fAct_,
        fMono_, fBullet_, fBadge_, fStats_;
    std::unique_ptr<gd::Bitmap> hero_;
    IStream* heroStream_ = nullptr;
    std::unique_ptr<gd::Bitmap> iconBmp_;
    HICON iconBig_ = nullptr, iconSmall_ = nullptr;

    // Estado da aplicação
    Paths paths_;
    Config cfg_;
    std::wstring cfgPath_;
    IsoInfo lastIso_;
    std::wstring validatedIsoPath_;
    bool runnerReady_ = false;
    std::wstring status_;
    std::uint64_t savesBytes_ = 0;
    ULONGLONG gameStartTick_ = 0;

    // Interação
    std::vector<Hot> hots_;
    int hover_ = 0;
    int pressed_ = 0;
    bool tracking_ = false;
    int openCombo_ = -1;
    int popupHover_ = -1;
    int popupSel_ = -1;
    float popupX_ = 0, popupY_ = 0, popupW_ = 0, popupH_ = 0;
    std::vector<PopupItem> popupItems_;

    // Atualizações (GitHub)
    bool updateChecking_ = false;
    bool updateUserInitiated_ = false;
    bool updateAvailable_ = false;
    bool updateOk_ = false;
    bool updateFailed_ = false;
    std::wstring updateError_;
    std::wstring updateTag_;
    std::wstring releaseUrl_;
    std::thread updateThread_;
    std::mutex updateMutex_;
    UpdateInfo updateResult_;

    // Música (streams VDS da ISO -> WAV em saves\music)
    std::thread musicWorker_;
    std::atomic<int> musicGen_{0};
    std::atomic<int> musicCount_{0};
    std::mutex musicMutex_;
    std::wstring musicReadyWav_;
    int musicReadyTrack_ = -1;
    std::wstring musicError_;
    std::vector<MusicStream> musicStreams_; // usado apenas pela thread de música
    bool musicIndexLoaded_ = false;
    std::wstring musicIndexIso_;
    int musicPlaying_ = -1;
    std::wstring musicLastLog_;

    // Log / atividade
    std::mutex logMutex_;
    std::vector<std::wstring> pendingOutput_;
    std::atomic<bool> logPosted_{false};
    std::ofstream sessionFile_;
    std::wstring sessionLogPath_;
    std::deque<std::wstring> logLines_;

    // Processos
    std::unique_ptr<ProcessRunner> buildRunner_;
    std::unique_ptr<ProcessRunner> gameRunner_;
    bool buildRunning_ = false;
    bool gameRunning_ = false;
    bool pendingAutoPlay_ = false;
    int animTick_ = 0;
    bool animTimer_ = false;
    std::atomic<bool> closing_{false};
    std::wstring lastBuildLog_;

    // Criação / gráficos
    void initGraphics();
    void loadHero();
    bool loadHeroFromResource();
    bool loadHeroFromFile(const std::wstring& path);
    void paint();
    void paintAll(gd::Graphics& g);
    void layoutForClient(int w, int h);

    // Layout / interação
    void buildHots(gd::Graphics& g);
    int hotAt(float x, float y) const;
    void openCombo(int id);
    void closeCombo();
    void updatePopupLayout(gd::Graphics& g);
    gd::RectF comboRect(int id) const;
    gd::RectF modChipRect(int idx) const;
    void getComboOptions(int id, std::vector<Opt>& out, int& selected) const;
    std::wstring comboCurrentLabel(int id) const;
    void applyComboValue(int id, const std::wstring& value);
    std::wstring updateButtonLabel() const;
    std::wstring updateStatusText() const;
    std::wstring playTimeLabel() const;
    std::wstring fpsTargetLabel() const;
    std::wstring gameStatusLabel() const;
    unsigned gameStatusColor() const;
    std::wstring modManagerLabel() const;
    struct UpdateRow { float swX = 0, labelX = 0, labelW = 0; gd::RectF btn; };
    UpdateRow updateRowLayout(gd::Graphics& g);
    void toggleMaximize();

    // Desenho
    void drawTitleBar(gd::Graphics& g, Painter& p);
    void drawGearIcon(gd::Graphics& g, float cx, float cy, const gd::Color& c);
    void drawPoster(gd::Graphics& g, Painter& p);
    void drawLeftInfo(gd::Graphics& g, Painter& p);
    void drawPlayButton(gd::Graphics& g, Painter& p);
    void drawCard(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                  const std::wstring& tag, int icon);
    void drawIcon(gd::Graphics& g, int icon, float cx, float cy, const gd::Color& c);
    void drawSwitch(gd::Graphics& g, float x, float y, bool on, bool enabled = true);
    void drawToggleTile(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                        const std::wstring& sub, bool on, int act);
    void drawModChip(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& label,
                     bool on, int act);
    void drawCombo(gd::Graphics& g, Painter& p, int id, float x, float y, float w, float h);
    void drawSteelButton(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& label,
                         int act, bool enabled);
    void drawNavButton(gd::Graphics& g, float x, float y, float w, float h, int dir, bool enabled, int act);
    void drawCardOptim(gd::Graphics& g, Painter& p);
    void drawCardExtras(gd::Graphics& g, Painter& p);
    void drawCardUpdates(gd::Graphics& g, Painter& p);
    void drawPopup(gd::Graphics& g, Painter& p);

    // Config / estado
    void refreshDerived();
    void refreshSavesSize();
    void addPlayTime();
    void onConfigChanged();
    void persistConfigQuietly();
    void onIsoChanged(const std::wstring& iso);
    std::wstring defaultStatus() const;

    // Ações
    void activate(int act);
    void onBrowseIso();
    void onDetectIso();
    void startBuild(bool autoPlay);
    void cancelBuild();
    void startGame();
    void stopGame();
    void openPath(const std::wstring& path);
    void openLogsFolder();

    // Música
    void startMusicAsync();
    void stopMusicOnly();
    void onMusicReady(int gen);
    void changeTrack(int delta);

    // Atualizações
    void runUpdateCheck(bool userInitiated);
    void onUpdateDone();

    // Log
    void enqueueOutput(const std::wstring& raw);
    void logLine(const std::wstring& text);
    void flushPendingOutput();

    // Processos
    bool confirmClose();
    void onBuildDone(int code);
    void onGameDone(int code);

    // Mensagens
    void onMouseMove(float x, float y);
    void onLButtonDown(float x, float y, LPARAM lp);
    void onLButtonUp(float x, float y);
    void onSetCursor();
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handleMessage(UINT msg, WPARAM wp, LPARAM lp);
    LRESULT onCreate();
};

// ---------------------------------------------------------------------------
// Criação da janela e recursos gráficos
// ---------------------------------------------------------------------------
App::~App() {
    closing_.store(true);
    if (buildRunner_) { buildRunner_->cancel(); buildRunner_->wait(); }
    if (gameRunner_) { gameRunner_->cancel(); gameRunner_->wait(); }
    if (musicWorker_.joinable()) musicWorker_.join();
    if (updateThread_.joinable()) updateThread_.join();
    PlaySoundW(nullptr, 0, 0);
    if (sessionFile_.is_open()) sessionFile_.close();
    hero_.reset();
    if (heroStream_) { heroStream_->Release(); heroStream_ = nullptr; }
    iconBmp_.reset();
    fTitleBar_.reset(); fLogo_.reset(); fSeal_.reset(); fHeaderSmall_.reset(); fHeaderValue_.reset(); fVersion_.reset();
    fBtnBig_.reset(); fBtnMid_.reset(); fBtnSub_.reset(); fHeroTitle_.reset(); fHeroSub_.reset(); fPill_.reset();
    fPath_.reset(); fIsoStatus_.reset(); fNav_.reset(); fCardTitle_.reset(); fCardTag_.reset(); fTileTitle_.reset();
    fTileSub_.reset(); fFieldLabel_.reset(); fCombo_.reset(); fBody_.reset(); fBodyBold_.reset(); fSmall_.reset();
    fCapMini_.reset(); fTrack_.reset(); fUpdateBtn_.reset(); fLink_.reset(); fAct_.reset(); fMono_.reset();
    fBullet_.reset(); fBadge_.reset(); fStats_.reset();
    famUi_.reset(); famMono_.reset(); famHero_.reset();
    fmt_.reset();
    backBmp_.reset();
    if (iconSmall_) { DestroyIcon(iconSmall_); iconSmall_ = nullptr; }
    if (iconBig_) { DestroyIcon(iconBig_); iconBig_ = nullptr; }
}

bool App::create(std::wstring& error) {
    // Escala efetiva: DPI do sistema, reduzida se a janela não couber na área útil da tela.
    int dpi = 96;
    if (HDC sdc = GetDC(nullptr)) {
        dpi = GetDeviceCaps(sdc, LOGPIXELSX);
        ReleaseDC(nullptr, sdc);
    }
    if (dpi <= 0) dpi = 96;
    const double dpiScale = dpi / 96.0;
    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    const double waW = std::max(320.0, (double)(wa.right - wa.left));
    const double waH = std::max(240.0, (double)(wa.bottom - wa.top));
    double sc = std::min(dpiScale, std::min((waW - 16.0) / (double)kW, (waH - 16.0) / (double)kH));
    if (sc < 0.5) sc = 0.5;
    baseScale_ = (float)sc;
    scale_ = baseScale_;
    offX_ = offY_ = 0.0f;
    const int w = (int)std::lround(kW * scale_);
    const int h = (int)std::lround(kH * scale_);
    const int x = wa.left + ((wa.right - wa.left) - w) / 2;
    const int y = wa.top + ((wa.bottom - wa.top) - h) / 2;

    iconBig_ = (HICON)LoadImageW(hinst_, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    iconSmall_ = (HICON)LoadImageW(hinst_, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    if (!iconBig_) iconBig_ = LoadIconW(nullptr, IDI_APPLICATION);
    if (!iconSmall_) iconSmall_ = LoadIconW(nullptr, IDI_APPLICATION);
    if (iconSmall_) { iconBmp_.reset(gd::Bitmap::FromHICON(iconSmall_)); if (iconBmp_ && iconBmp_->GetLastStatus() != gd::Ok) iconBmp_.reset(); }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = &App::WndProc;
    wc.hInstance = hinst_;
    wc.hIcon = iconBig_;
    wc.hIconSm = iconSmall_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"BulletsRecompLauncherV2";
    if (!RegisterClassExW(&wc)) {
        error = L"Falha ao registrar a classe da janela.";
        return false;
    }

    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"10,000 Bullets - PC RECOMPILATION",
                                WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, x, y, w, h, nullptr, nullptr, hinst_, this);
    if (!hwnd) {
        error = L"Falha ao criar a janela do launcher.";
        return false;
    }
    normalRect_ = RECT{x, y, x + w, y + h};
    // Cantos retos no Windows 11 (combina com a moldura chanfrada; ignorado em versões anteriores).
    if (HMODULE dwm = LoadLibraryW(L"dwmapi.dll")) {
        using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        auto fn = reinterpret_cast<DwmSetAttrFn>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute")));
        if (fn) { int pref = 1; fn(hwnd, 33, &pref, sizeof(pref)); }
        FreeLibrary(dwm);
    }
    return true;
}

int App::run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

void App::layoutForClient(int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (maximized_) {
        float sc = std::min((float)w / kW, (float)h / kH);
        if (sc < 0.35f) sc = 0.35f;
        scale_ = sc;
        offX_ = ((float)w - kW * sc) / 2.0f;
        offY_ = ((float)h - kH * sc) / 2.0f;
    } else {
        scale_ = baseScale_;
        offX_ = 0.0f;
        offY_ = 0.0f;
    }
}

void App::toggleMaximize() {
    if (!hwnd_) return;
    closeCombo();
    if (!maximized_) {
        RECT wr{};
        GetWindowRect(hwnd_, &wr);
        normalRect_ = wr;
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
        RECT area{};
        if (mon && GetMonitorInfoW(mon, &mi)) area = mi.rcWork;
        else SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
        maximized_ = true;
        SetWindowPos(hwnd_, nullptr, area.left, area.top, area.right - area.left, area.bottom - area.top, SWP_NOZORDER | SWP_NOACTIVATE);
    } else {
        maximized_ = false;
        SetWindowPos(hwnd_, nullptr, normalRect_.left, normalRect_.top, normalRect_.right - normalRect_.left,
                     normalRect_.bottom - normalRect_.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    layoutForClient(rc.right - rc.left, rc.bottom - rc.top);
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::initGraphics() {
    fmt_ = std::make_unique<gd::StringFormat>(gd::StringFormat::GenericTypographic());
    fmt_->SetFormatFlags(fmt_->GetFormatFlags() | gd::StringFormatFlagsNoWrap);

    auto makeFam = [&](const wchar_t* name) -> std::unique_ptr<gd::FontFamily> {
        auto f = std::make_unique<gd::FontFamily>(name);
        if (f->GetLastStatus() != gd::Ok) f = std::make_unique<gd::FontFamily>(L"Segoe UI");
        return f;
    };
    famUi_ = makeFam(L"Segoe UI");
    famMono_ = makeFam(L"Consolas");
    {   // Segoe UI Black deixa o título com mais impacto; se não existir, usa Segoe UI.
        auto black = std::make_unique<gd::FontFamily>(L"Segoe UI Black");
        if (black->GetLastStatus() == gd::Ok) famHero_ = std::move(black);
        else famHero_ = nullptr;
    }

    auto mk = [&](gd::FontFamily* fam, float px, int style) {
        return std::make_unique<gd::Font>(fam, px, style, gd::UnitPixel);
    };
    const int reg = gd::FontStyleRegular, bold = gd::FontStyleBold;
    fTitleBar_ = mk(famUi_.get(), 10.4f, bold);
    if (famHero_) fLogo_ = mk(famHero_.get(), 23.5f, reg);
    else fLogo_ = mk(famUi_.get(), 23.5f, bold);
    fSeal_ = mk(famUi_.get(), 9.0f, bold);
    fHeaderSmall_ = mk(famUi_.get(), 9.1f, bold);
    fHeaderValue_ = mk(famUi_.get(), 9.8f, bold);
    fVersion_ = mk(famUi_.get(), 10.0f, bold);
    fBtnBig_ = mk(famUi_.get(), 22.0f, bold);
    fBtnMid_ = mk(famUi_.get(), 11.4f, bold);
    fBtnSub_ = mk(famUi_.get(), 8.6f, reg);
    if (famHero_) fHeroTitle_ = mk(famHero_.get(), 40.0f, reg);
    else fHeroTitle_ = mk(famUi_.get(), 39.0f, bold);
    fHeroSub_ = mk(famUi_.get(), 13.2f, bold);
    fPill_ = mk(famUi_.get(), 8.5f, bold);
    fPath_ = mk(famUi_.get(), 12.2f, reg);
    fIsoStatus_ = mk(famUi_.get(), 10.2f, reg);
    fNav_ = mk(famUi_.get(), 10.2f, bold);
    fCardTitle_ = mk(famUi_.get(), 11.0f, bold);
    fCardTag_ = mk(famUi_.get(), 8.3f, bold);
    fTileTitle_ = mk(famUi_.get(), 10.2f, bold);
    fTileSub_ = mk(famUi_.get(), 9.0f, reg);
    fFieldLabel_ = mk(famUi_.get(), 8.6f, bold);
    fCombo_ = mk(famUi_.get(), 10.8f, reg);
    fBody_ = mk(famUi_.get(), 10.6f, reg);
    fBodyBold_ = mk(famUi_.get(), 11.4f, bold);
    fSmall_ = mk(famUi_.get(), 9.6f, reg);
    fCapMini_ = mk(famUi_.get(), 8.4f, bold);
    fTrack_ = mk(famUi_.get(), 11.4f, bold);
    fUpdateBtn_ = mk(famUi_.get(), 9.0f, bold);
    fLink_ = mk(famUi_.get(), 9.6f, bold);
    fAct_ = mk(famUi_.get(), 9.8f, reg);
    fMono_ = mk(famMono_.get(), 8.6f, reg);
    fBullet_ = mk(famUi_.get(), 9.4f, reg);
    fBadge_ = mk(famUi_.get(), 8.7f, bold);
    fStats_ = mk(famUi_.get(), 8.5f, bold);
}

bool App::loadHeroFromResource() {
    HRSRC res = FindResourceW(hinst_, MAKEINTRESOURCEW(IDR_HERO), RT_RCDATA);
    if (!res) return false;
    HGLOBAL hres = LoadResource(hinst_, res);
    const DWORD sz = SizeofResource(hinst_, res);
    const void* ptr = hres ? LockResource(hres) : nullptr;
    if (!ptr || sz == 0) return false;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sz);
    if (!mem) return false;
    void* dst = GlobalLock(mem);
    if (!dst) { GlobalFree(mem); return false; }
    std::memcpy(dst, ptr, sz);
    GlobalUnlock(mem);
    IStream* st = nullptr;
    if (FAILED(CreateStreamOnHGlobal(mem, TRUE, &st)) || !st) { GlobalFree(mem); return false; }
    auto bmp = std::unique_ptr<gd::Bitmap>(gd::Bitmap::FromStream(st));
    if (!bmp || bmp->GetLastStatus() != gd::Ok || bmp->GetWidth() == 0) { st->Release(); return false; }
    hero_ = std::move(bmp);
    heroStream_ = st;
    return true;
}

bool App::loadHeroFromFile(const std::wstring& path) {
    if (!fileExists(path)) return false;
    auto bmp = std::make_unique<gd::Bitmap>(path.c_str());
    if (!bmp || bmp->GetLastStatus() != gd::Ok || bmp->GetWidth() == 0) return false;
    hero_ = std::move(bmp);
    return true;
}

void App::loadHero() {
    if (loadHeroFromResource()) return;
    const std::wstring root = parentDir(exePath_);
    if (loadHeroFromFile(joinPath(root, L"launcher\\art\\hero.png"))) return;
    loadHeroFromFile(joinPath(root, L"art\\hero.png"));
}

// ---------------------------------------------------------------------------
// Layout, áreas clicáveis, combos e popup
// ---------------------------------------------------------------------------
gd::RectF App::comboRect(int id) const {
    auto grid = [&](int row, int col) {
        const float x = col == 0 ? kOptL : kOptCol2X;
        const float y = kOptComboY + (float)row * kOptComboPitch;
        return gd::RectF(x, y, kOptColW, kOptComboH);
    };
    switch (id) {
        case CB_RENDERER: return grid(0, 0);
        case CB_SCALE: return grid(0, 1);
        case CB_VIDEO_RATE: return grid(1, 0);
        case CB_EE_SPEED: return grid(1, 1);
        case CB_LOOK: return grid(2, 0);
        case CB_SHARP2D: return grid(2, 1);
        case CB_PRESENT: return grid(3, 0);
        case CB_DEINT: return grid(3, 1);
        case CB_RUN_AHEAD: return grid(4, 0);
        case CB_SKILL: return gd::RectF(kExtrasX + 14.0f, 467.0f, 122.0f, 27.0f);
        case CB_GEAR_MENU: return gd::RectF(kGearX, 0.0f, kGearW, kTitleH);
        default: return gd::RectF(0, 0, 0, 0);
    }
}

gd::RectF App::modChipRect(int idx) const {
    if (idx < 4) return gd::RectF(kModX0 + (float)idx * (kModW + kModGap), kModRow1Y, kModW, kModH);
    return gd::RectF(kModX0 + (float)(idx - 4) * (kModW + kModGap), kModRow2Y, kModW, kModH);
}

std::wstring App::updateButtonLabel() const {
    if (updateChecking_) return L"VERIFICANDO…";
    if (updateAvailable_) {
        std::wstring tag = updateTag_;
        if (!tag.empty() && (tag[0] == L'v' || tag[0] == L'V')) tag.erase(0, 1);
        return tag.empty() ? L"BAIXAR" : (L"BAIXAR v" + tag);
    }
    return L"BUSCAR ATUALIZAÇÕES";
}

std::wstring App::updateStatusText() const {
    if (updateChecking_) return L"Verificando atualizações no GitHub…";
    if (updateAvailable_) {
        return L"Nova versão " + updateTag_ + L" disponível no GitHub — use \"" + updateButtonLabel() + L"\" para abrir.";
    }
    if (updateFailed_) {
        return L"Não foi possível falar com o GitHub" + (updateError_.empty() ? L"." : (L": " + updateError_));
    }
    if (updateOk_) return L"Você está na versão mais recente (" + std::wstring(kLauncherVersion) + L").";
    return L"Verificação automática desligada — use o botão para buscar atualizações.";
}

std::wstring App::playTimeLabel() const {
    const long long s = std::max(0LL, cfg_.playSeconds);
    if (s < 60) return s > 0 ? L"< 1 min" : L"0 min";
    const long long min = s / 60;
    if (min < 60) return std::to_wstring(min) + L" min";
    const long long h = min / 60, r = min % 60;
    if (h >= 100) return std::to_wstring(h) + L" h";
    return std::to_wstring(h) + L" h " + std::to_wstring(r) + L" min";
}

std::wstring App::fpsTargetLabel() const {
    if (cfg_.unlockFps) return L"SEM LIMITE";
    return cfg_.videoRate == L"ntsc" ? L"60 FPS" : L"50 FPS";
}

std::wstring App::gameStatusLabel() const {
    if (buildRunning_) return L"Compilando o port…";
    if (gameRunning_) return L"Jogo em execução";
    if (cfg_.iso.empty()) return L"Aguardando ISO";
    if (!lastIso_.valid) return L"ISO inválida";
    if (!runnerReady_) return L"Port não compilado — use a engrenagem";
    return L"Pronto para jogar";
}

unsigned App::gameStatusColor() const {
    if (buildRunning_) return 0x9FB6D6;
    if (gameRunning_) return kGreen;
    if (cfg_.iso.empty()) return kAmber;
    if (!lastIso_.valid || !runnerReady_) return 0xFF7B7F;
    return kGreen;
}

std::wstring App::modManagerLabel() const {
    const int active = (cfg_.pcMode ? 1 : 0) + (cfg_.xboxButtons ? 1 : 0) + (cfg_.skillPoints > 0 ? 1 : 0) +
                       (cfg_.modAmmo50 ? 1 : 0) + (cfg_.modAmmo500 ? 1 : 0) + (cfg_.modFastReload ? 1 : 0) +
                       (cfg_.modSlowGageDrain ? 1 : 0) +
                       (cfg_.modFastGageFill ? 1 : 0) + (cfg_.modLowDamage ? 1 : 0) + (cfg_.modFastShoot ? 1 : 0);
    return L"Mod Manager: " + std::to_wstring(active) + (active == 1 ? L" ativo" : L" ativos");
}

App::UpdateRow App::updateRowLayout(gd::Graphics& g) {
    Painter p{g, fmt_.get()};
    UpdateRow r;
    const float innerL = kUpdatesX + 14.0f, innerR = kRightR - 14.0f;
    const float bw = std::max(158.0f, p.width(*fUpdateBtn_, updateButtonLabel()) + 28.0f);
    r.btn = gd::RectF(innerL, 488.0f, std::min(bw, 200.0f), 28.0f);
    r.labelW = p.width(*fSmall_, L"Atualizações automáticas");
    r.swX = r.btn.X + r.btn.Width + 16.0f;
    r.labelX = r.swX + 34.0f + 6.0f;
    if (r.labelX + r.labelW > innerR) r.labelW = std::max(0.0f, innerR - r.labelX);
    return r;
}

void App::buildHots(gd::Graphics& g) {
    hots_.clear();
    auto add = [&](int act, float x, float y, float w, float h) { hots_.push_back(Hot{act, x, y, w, h}); };
    add(ACT_MINIMIZE, kW - 132, 0, 44, kTitleH);
    add(ACT_MAXIMIZE, kW - 88, 0, 44, kTitleH);
    add(ACT_CLOSE, kW - 44, 0, 44, kTitleH);
    add(ACT_GEAR, kGearX, 0, kGearW, kTitleH);

    // Botão JOGAR largo, ocupando toda a largura do painel direito.
    add(ACT_PLAY, kPlayX, kPlayY, kPlayW, kPlayH);

    // Coluna esquerda: escolher/detectar ISO.
    if (!buildRunning_ && !gameRunning_) {
        add(ACT_BROWSE_ISO, 206, 590, 112, 28);
        add(ACT_DETECT_ISO, 326, 590, 74, 28);
    }

    // OTIMIZAÇÕES & FLUIDEZ: 4 interruptores, 5 linhas de combos (10), 3 interruptores.
    static const int row1Acts[4] = {ACT_TOGGLE_FAST, ACT_TOGGLE_PC, ACT_TOGGLE_XBOX, ACT_TOGGLE_UNLOCK};
    for (int i = 0; i < 4; ++i)
        add(row1Acts[i], kOptL + (float)i * (kOptTileW + kOptTileGap), kOptRow1Y, kOptTileW, kOptRow1H);
    static const int combos[] = {CB_RENDERER, CB_SCALE, CB_VIDEO_RATE, CB_EE_SPEED, CB_LOOK, CB_SHARP2D,
                                 CB_PRESENT, CB_DEINT, CB_RUN_AHEAD, CB_SKILL};
    for (int id : combos) {
        const gd::RectF r = comboRect(id);
        add(ACT_COMBO_BASE + id, r.X, r.Y, r.Width, r.Height);
    }
    static const int rowTogActs[4] = {ACT_TOGGLE_WIDE, ACT_TOGGLE_FULL, ACT_TOGGLE_MUSIC, ACT_TOGGLE_HD};
    for (int i = 0; i < 4; ++i)
        add(rowTogActs[i], kOptL + (float)i * (kOptTogW + kOptTileGap), kOptRowTogY, kOptTogW, kOptRowTogH);

    // EXTRAS & PROGRESSO: 8 mods de jogo (2 fileiras de 4) + musica + atalhos
    static const int modActs[8] = {ACT_MOD_AMMO50, ACT_MOD_AMMO500, ACT_MOD_FAST_RELOAD, ACT_MOD_SLOW_GAGE,
                                   ACT_MOD_FAST_GAGE, ACT_MOD_LOW_DAMAGE, ACT_MOD_FAST_SHOOT,
                                   ACT_MOD_FIXED_AIM};
    for (int i = 0; i < 8; ++i) {
        const gd::RectF r = modChipRect(i);
        add(modActs[i], r.X, r.Y, r.Width, r.Height);
    }
    if (cfg_.music && musicCount_.load() > 1) {
        add(ACT_TRACK_PREV, 720, 556, 22, 26);
        add(ACT_TRACK_NEXT, 770, 556, 22, 26);
    }
    add(ACT_MOD_MANAGER, kExtrasX + 14.0f, kExtrasBtnY, 176, 30);
    add(ACT_ACHIEVEMENTS, kExtrasX + 198.0f, kExtrasBtnY, 176, 30);

    // GITHUB UPDATES & COMUNIDADE
    const UpdateRow ur = updateRowLayout(g);
    add(ACT_TOGGLE_AUTO_UPDATE, ur.swX - 2, 490, 32 + 8 + ur.labelW + 6, 24);
    if (!updateChecking_) add(ACT_CHECK_UPDATE, ur.btn.X, ur.btn.Y, ur.btn.Width, ur.btn.Height);
    add(ACT_OPEN_REPO, kUpdatesX + 14.0f, 520, 160, 18);
}

int App::hotAt(float x, float y) const {
    for (size_t i = hots_.size(); i-- > 0;) {
        const Hot& h = hots_[i];
        if (x >= h.x && x <= h.x + h.w && y >= h.y && y <= h.y + h.h) return h.act;
    }
    return ACT_NONE;
}

void App::getComboOptions(int id, std::vector<Opt>& out, int& selected) const {
    out.clear();
    selected = 0;
    auto fillFrom = [&](const Opt* opts, size_t n, const std::wstring& cur) {
        for (size_t i = 0; i < n; ++i) out.push_back(opts[i]);
        for (size_t i = 0; i < n; ++i) if (out[i].value == cur) { selected = (int)i; break; }
    };
    switch (id) {
        case CB_RENDERER: fillFrom(kRenderers, sizeof(kRenderers) / sizeof(kRenderers[0]), cfg_.renderer); break;
        case CB_SCALE: {
            const int maxS = cfg_.renderer == L"classic" ? 4 : 8;
            for (int i = 1; i <= maxS; ++i) {
                Opt o;
                o.label = i == 1 ? L"1x (nativa)" : (std::to_wstring(i) + L"x");
                o.value = std::to_wstring(i);
                out.push_back(o);
            }
            const int cur = std::clamp(cfg_.scale, 1, maxS);
            selected = cur - 1;
            break;
        }
        case CB_LOOK: fillFrom(kLooks, sizeof(kLooks) / sizeof(kLooks[0]), cfg_.look); break;
        case CB_SHARP2D: fillFrom(kSharp2d, sizeof(kSharp2d) / sizeof(kSharp2d[0]), cfg_.sharp2d); break;
        case CB_PRESENT: fillFrom(kPresent, sizeof(kPresent) / sizeof(kPresent[0]), cfg_.presentMode); break;
        case CB_DEINT: fillFrom(kDeinterlace, sizeof(kDeinterlace) / sizeof(kDeinterlace[0]), cfg_.deinterlace); break;
        case CB_VIDEO_RATE: fillFrom(kVideoRates, sizeof(kVideoRates) / sizeof(kVideoRates[0]), cfg_.videoRate); break;
        case CB_EE_SPEED: fillFrom(kEeSpeeds, sizeof(kEeSpeeds) / sizeof(kEeSpeeds[0]), std::to_wstring(cfg_.eeSpeed)); break;
        case CB_RUN_AHEAD: fillFrom(kRunAhead, sizeof(kRunAhead) / sizeof(kRunAhead[0]), std::to_wstring(cfg_.runAhead)); break;
        case CB_GEAR_MENU: {
            auto addItem = [&](const wchar_t* label, int act) {
                Opt o; o.label = label; o.value = L"act:" + std::to_wstring(act); out.push_back(o);
            };
            if (buildRunning_) addItem(L"Cancelar compilação", ACT_CANCEL_BUILD);
            else if (!gameRunning_) addItem(L"Preparar port (compilar da ISO)", ACT_BUILD);
            addItem(L"Abrir logs", ACT_OPEN_LOGS);
            addItem(L"Abrir pasta de saves", ACT_OPEN_SAVES);
            addItem(L"Abrir no GitHub", ACT_OPEN_REPO);
            selected = -1;
            break;
        }
        case CB_SKILL: {
            std::vector<int> vals = {0, 1000, 5000, 10000, 50000, 99999, 999999};
            const int cur = std::clamp(cfg_.skillPoints, 0, 999999);
            if (std::find(vals.begin(), vals.end(), cur) == vals.end()) vals.push_back(cur);
            std::sort(vals.begin(), vals.end());
            for (int v : vals) {
                Opt o;
                if (v == 0) o.label = L"Desligado";
                else if (v == 999999) o.label = L"+999.999 (máx.)";
                else o.label = L"+" + fmtInt(v);
                o.value = std::to_wstring(v);
                out.push_back(o);
            }
            for (size_t i = 0; i < out.size(); ++i) if (out[i].value == std::to_wstring(cur)) { selected = (int)i; break; }
            break;
        }
        default: break;
    }
}

std::wstring App::comboCurrentLabel(int id) const {
    std::vector<Opt> opts;
    int sel = 0;
    getComboOptions(id, opts, sel);
    if (sel < 0 || sel >= (int)opts.size()) return L"";
    return opts[(size_t)sel].label;
}

void App::applyComboValue(int id, const std::wstring& value) {
    switch (id) {
        case CB_RENDERER:
            cfg_.renderer = value;
            if (cfg_.renderer == L"classic" && cfg_.scale > 4) cfg_.scale = 4;
            break;
        case CB_SCALE: cfg_.scale = _wtoi(value.c_str()); break;
        case CB_LOOK: cfg_.look = value; break;
        case CB_SHARP2D: cfg_.sharp2d = value; break;
        case CB_PRESENT: cfg_.presentMode = value; break;
        case CB_DEINT: cfg_.deinterlace = value; break;
        case CB_VIDEO_RATE: cfg_.videoRate = value; break;
        case CB_EE_SPEED: cfg_.eeSpeed = _wtoi(value.c_str()); break;
        case CB_RUN_AHEAD: cfg_.runAhead = _wtoi(value.c_str()); break;
        case CB_GEAR_MENU:
            if (value.rfind(L"act:", 0) == 0) {
                const int act = _wtoi(value.c_str() + 4);
                normalizeConfig(cfg_);
                onConfigChanged();
                activate(act);
            }
            return;
        case CB_SKILL: cfg_.skillPoints = _wtoi(value.c_str()); break;
        default: return;
    }
    normalizeConfig(cfg_);
    if (id == CB_VIDEO_RATE) {
        logLine(cfg_.videoRate == L"ntsc"
            ? L"Taxa de vídeo: NTSC 60 Hz nativo (59,94 Hz — o jogo roda ~20% mais rápido que o PAL 50 Hz)."
            : L"Taxa de vídeo: PAL 50 Hz (ritmo original do disco PAL).");
    } else if (id == CB_EE_SPEED) {
        logLine(L"Velocidade do processador (EE): " + std::to_wstring(cfg_.eeSpeed) + L"% do relógio do console.");
    } else if (id == CB_RUN_AHEAD) {
        logLine(cfg_.runAhead > 0 ? (L"Run-ahead: " + std::to_wstring(cfg_.runAhead) + L" quadro(s).")
                                  : L"Run-ahead desligado.");
    }
    onConfigChanged();
}

void App::closeCombo() {
    if (openCombo_ < 0) return;
    openCombo_ = -1;
    popupHover_ = -1;
    popupItems_.clear();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::updatePopupLayout(gd::Graphics& g) {
    popupItems_.clear();
    if (openCombo_ < 0) return;
    std::vector<Opt> opts;
    int sel = 0;
    getComboOptions(openCombo_, opts, sel);
    popupSel_ = sel;
    const gd::RectF cr = comboRect(openCombo_);
    const float w = std::max(cr.Width, openCombo_ == CB_GEAR_MENU ? 264.0f : 160.0f);
    const float ih = 30.0f, pad = 6.0f;
    const float h = (float)opts.size() * ih + pad * 2.0f;
    float x = cr.X;
    if (x + w > kW - 8) x = kW - 8 - w;
    float y = cr.Y + cr.Height + 4.0f;
    if (y + h > kH - 8) y = cr.Y - 4.0f - h;
    if (y < 8) y = 8;
    popupX_ = x; popupY_ = y; popupW_ = w; popupH_ = h;
    if (popupHover_ >= (int)opts.size()) popupHover_ = -1;
    for (size_t i = 0; i < opts.size(); ++i)
        popupItems_.push_back(PopupItem{x + pad, y + pad + (float)i * ih, w - pad * 2.0f, ih, (int)i});
    (void)g;
}

void App::openCombo(int id) {
    if (openCombo_ == id) { closeCombo(); return; }
    openCombo_ = id;
    popupHover_ = -1;
    hover_ = 0;
    InvalidateRect(hwnd_, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Pintura (GDI+, tudo em coordenadas lógicas com escala/deslocamento aplicados)
// ---------------------------------------------------------------------------
void App::paint() {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hwnd_, &ps);
    if (!hdc) return;
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    const int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w > 0 && h > 0) {
        if (!backBmp_ || backW_ != w || backH_ != h) {
            backBmp_ = std::make_unique<gd::Bitmap>(w, h, PixelFormat32bppRGB);
            backW_ = w; backH_ = h;
        }
        if (backBmp_ && backBmp_->GetLastStatus() == gd::Ok) {
            {
                gd::Graphics g(backBmp_.get());
                paintAll(g);
                g.Flush(gd::FlushIntentionSync);
            }
            // Copia o quadro pronto para a janela (GetHBITMAP evita o HDC "travado" do GDI+).
            HBITMAP hbm = nullptr;
            if (backBmp_->GetHBITMAP(gd::Color(0, 0, 0), &hbm) == gd::Ok && hbm) {
                HDC mem = CreateCompatibleDC(hdc);
                if (mem) {
                    HGDIOBJ old = SelectObject(mem, hbm);
                    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
                    SelectObject(mem, old);
                    DeleteDC(mem);
                }
                DeleteObject(hbm);
            }
        }
    }
    EndPaint(hwnd_, &ps);
}

void App::paintAll(gd::Graphics& g) {
    g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
    g.SetInterpolationMode(gd::InterpolationModeHighQualityBicubic);
    g.SetTextRenderingHint(gd::TextRenderingHintClearTypeGridFit);
    g.SetCompositingQuality(gd::CompositingQualityHighQuality);
    g.Clear(col(0x05070A));
    gd::Matrix m(scale_, 0, 0, scale_, offX_, offY_);
    g.SetTransform(&m);

    buildHots(g);
    if (openCombo_ >= 0) updatePopupLayout(g);

    Painter p{g, fmt_.get()};

    // Fundo: aço escuro com brilho frio no painel direito e um leve calor vermelho na base.
    {
        gd::LinearGradientBrush bg(gd::RectF(0, 0, kW, kH), col(0x0C0F14), col(0x07090D), gd::LinearGradientModeVertical);
        fillRect(g, &bg, 0, 0, kW, kH);
        gd::LinearGradientBrush glow(gd::RectF(kRightX, kTitleH, kRightW, 460), col(0x223044, 105), col(0x223044, 0), gd::LinearGradientModeVertical);
        fillRect(g, &glow, kRightX, kTitleH, kRightW, 460);
        gd::LinearGradientBrush warm(gd::RectF(kRightX, 560, kRightW, 140), col(0x7A1118, 0), col(0x7A1118, 38), gd::LinearGradientModeVertical);
        fillRect(g, &warm, kRightX, 560, kRightW, 140);
    }

    drawTitleBar(g, p);
    drawPoster(g, p);
    drawLeftInfo(g, p);
    drawCardOptim(g, p);
    drawCardExtras(g, p);
    drawCardUpdates(g, p);
    drawPlayButton(g, p);
    if (openCombo_ >= 0) drawPopup(g, p);

    gd::Pen frame(col(0x2A313B), 1.0f);
    g.DrawRectangle(&frame, 0.5f, 0.5f, kW - 1.0f, kH - 1.0f);
}

// ---------------------------------------------------------------------------
// Desenho: barra de título, cabeçalho, herói e controles
// ---------------------------------------------------------------------------
void strokeRound(gd::Graphics& g, float x, float y, float w, float h, float r, const gd::Color& c, float lw = 1.0f) {
    gd::GraphicsPath p;
    makeRound(p, x + lw / 2.0f, y + lw / 2.0f, w - lw, h - lw, std::max(0.0f, r - lw / 2.0f));
    gd::Pen pen(c, lw);
    g.DrawPath(&pen, &p);
}

void App::drawGearIcon(gd::Graphics& g, float cx, float cy, const gd::Color& c) {
    gd::PointF pts[16];
    const float rOut = 7.4f, rIn = 5.0f;
    for (int i = 0; i < 16; ++i) {
        const float a = (float)i * 3.14159265f * 2.0f / 16.0f - 3.14159265f / 16.0f;
        const float r = (i % 2 == 0) ? rOut : rIn;
        pts[i] = gd::PointF(cx + std::cos(a) * r, cy + std::sin(a) * r);
    }
    gd::SolidBrush b(c);
    g.FillPolygon(&b, pts, 16);
    gd::SolidBrush hole(col(0x080A0E));
    g.FillEllipse(&hole, cx - 2.6f, cy - 2.6f, 5.2f, 5.2f);
    gd::Pen ring(c, 0.9f);
    g.DrawEllipse(&ring, cx - 2.6f, cy - 2.6f, 5.2f, 5.2f);
}

void App::drawTitleBar(gd::Graphics& g, Painter& p) {
    gd::SolidBrush bg(col(0x07090C));
    fillRect(g, &bg, 0, 0, kW, kTitleH);
    if (iconBmp_) g.DrawImage(iconBmp_.get(), gd::RectF(14, 10, 16, 16));
    const float cy = kTitleH / 2.0f;
    p.textMid(38, cy, *fTitleBar_, col(0xCBD3DE),
              L"10.000 BULLETS  ·  PC RECOMPILATION  ·  LAUNCHER v" + std::wstring(kLauncherVersion));

    // Engrenagem: abre o menu de preparação do port, logs, saves e GitHub.
    {
        const bool hov = (hover_ == ACT_GEAR || openCombo_ == CB_GEAR_MENU) && pressed_ != ACT_GEAR;
        const bool prs = pressed_ == ACT_GEAR;
        if (hov || prs) {
            gd::SolidBrush sb(col(prs ? 0x252D38 : 0x1B212A));
            fillRect(g, &sb, kGearX, 0, kGearW, kTitleH - 1);
        }
        drawGearIcon(g, kGearX + kGearW / 2.0f, cy, col(hov || prs ? 0xF2F5F8 : 0xB4BECB));
    }

    struct TBtn { int act; float x; };
    const TBtn btns[3] = {{ACT_MINIMIZE, kW - 132}, {ACT_MAXIMIZE, kW - 88}, {ACT_CLOSE, kW - 44}};
    for (const TBtn& b : btns) {
        const bool hov = hover_ == b.act && pressed_ != b.act;
        const bool prs = pressed_ == b.act;
        if (hov) { gd::SolidBrush sb(b.act == ACT_CLOSE ? col(0xD8232A) : col(0x1B212A)); fillRect(g, &sb, b.x, 0, 44, kTitleH - 1); }
        if (prs) { gd::SolidBrush sb(b.act == ACT_CLOSE ? col(0xB0181F) : col(0x252D38)); fillRect(g, &sb, b.x, 0, 44, kTitleH - 1); }
    }
    auto glyphColor = [&](int act) {
        if (act == ACT_CLOSE && hover_ == ACT_CLOSE) return col(0xFFFFFF);
        if (hover_ == act) return col(0xF2F5F8);
        return col(0xB4BECB);
    };
    {
        gd::Pen pen(glyphColor(ACT_MINIMIZE), 1.3f);
        const float x = kW - 132 + 15.0f;
        g.DrawLine(&pen, x, 18.5f, x + 13.0f, 18.5f);
    }
    {
        gd::Pen pen(glyphColor(ACT_MAXIMIZE), 1.3f);
        const float x = kW - 88 + 16.0f;
        if (!maximized_) {
            g.DrawRectangle(&pen, x, 12.5f, 11.0f, 11.0f);
        } else {
            g.DrawRectangle(&pen, x + 2.5f, 11.5f, 8.5f, 8.5f);
            g.DrawRectangle(&pen, x, 14.0f, 8.5f, 8.5f);
        }
    }
    {
        gd::Pen pen(glyphColor(ACT_CLOSE), 1.35f);
        const float cx = kW - 22.0f, my = 17.5f;
        g.DrawLine(&pen, cx - 5.0f, my - 5.0f, cx + 5.0f, my + 5.0f);
        g.DrawLine(&pen, cx - 5.0f, my + 5.0f, cx + 5.0f, my - 5.0f);
    }
    gd::Pen line(col(0x1C222B), 1.0f);
    g.DrawLine(&line, 0.0f, kTitleH - 0.5f, kW, kTitleH - 0.5f);
}

void App::drawIcon(gd::Graphics& g, int icon, float cx, float cy, const gd::Color& c) {
    gd::Pen pen(c, 1.35f);
    pen.SetLineJoin(gd::LineJoinRound);
    if (icon == 0) {
        // Três "sliders" (otimizações)
        for (int i = -1; i <= 1; ++i) {
            const float y = cy + (float)i * 4.6f;
            g.DrawLine(&pen, cx - 6.5f, y, cx + 6.5f, y);
            const float kx = cx + (i == -1 ? -2.5f : (i == 0 ? 3.0f : -1.0f));
            gd::SolidBrush knob(col(0x171C24));
            g.FillEllipse(&knob, kx - 2.1f, y - 2.1f, 4.2f, 4.2f);
            g.DrawEllipse(&pen, kx - 2.1f, y - 2.1f, 4.2f, 4.2f);
        }
    } else if (icon == 1) {
        // Losango/estrela (extras e progresso)
        gd::PointF pts[4] = {gd::PointF(cx, cy - 7.0f), gd::PointF(cx + 7.0f, cy), gd::PointF(cx, cy + 7.0f), gd::PointF(cx - 7.0f, cy)};
        g.DrawPolygon(&pen, pts, 4);
        gd::SolidBrush dot(c);
        g.FillEllipse(&dot, cx - 1.6f, cy - 1.6f, 3.2f, 3.2f);
    } else {
        // Globo (GitHub/comunidade)
        g.DrawEllipse(&pen, cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
        g.DrawEllipse(&pen, cx - 3.2f, cy - 7.0f, 6.4f, 14.0f);
        g.DrawLine(&pen, cx - 7.0f, cy, cx + 7.0f, cy);
        g.DrawLine(&pen, cx - 6.1f, cy - 3.6f, cx + 6.1f, cy - 3.6f);
        g.DrawLine(&pen, cx - 6.1f, cy + 3.6f, cx + 6.1f, cy + 3.6f);
    }
}

void App::drawPoster(gd::Graphics& g, Painter& p) {
    const float x = kLeftX, y = kPosterY, w = kLeftW, h = kPosterH;
    fillChamfer(g, x + 2.0f, y + 4.0f, w, h, 9.0f, col(0x000000, 95));
    gd::GraphicsPath clip;
    makeChamfer(clip, x, y, w, h, 9.0f);
    const gd::GraphicsState st = g.Save();
    g.SetClip(&clip, gd::CombineModeReplace);
    {
        gd::LinearGradientBrush bg(gd::RectF(x, y, w, h), col(0x1A2029), col(0x07090D), gd::LinearGradientModeVertical);
        fillRect(g, &bg, x, y, w, h);
        if (hero_) g.DrawImage(hero_.get(), gd::RectF(x, y, w, h));
        gd::LinearGradientBrush gloss(gd::RectF(x, y, w, 72.0f), col(0xFFFFFF, 14), col(0xFFFFFF, 0), gd::LinearGradientModeVertical);
        fillRect(g, &gloss, x, y, w, 72.0f);
        gd::LinearGradientBrush shade(gd::RectF(x, y + h - 92.0f, w, 92.0f), col(0x05070B, 0), col(0x05070B, 165), gd::LinearGradientModeVertical);
        fillRect(g, &shade, x, y + h - 92.0f, w, 92.0f);
    }
    g.Restore(st);
    strokeChamfer(g, x, y, w, h, 9.0f, col(0x3C4552), 1.3f);
    strokeChamferInset(g, x, y, w, h, 9.0f, 3.2f, col(0x1A2028), 1.0f);
    gd::Pen hl(col(0xFFFFFF, 24), 1.0f);
    g.DrawLine(&hl, x + 12.0f, y + 1.3f, x + w - 12.0f, y + 1.3f);

    // Selo "PC RECOMPILATION vX" no canto inferior do cartão (a arte do pôster já traz o selo original).
    const std::wstring seal = L"PC RECOMPILATION  v" + std::wstring(kLauncherVersion);
    const float sw = p.width(*fSeal_, seal) + 20.0f, sh = 22.0f;
    const float sx = x + 16.0f, sy = y + h - 16.0f - sh;
    fillChamferGrad(g, sx, sy, sw, sh, 4.0f, col(0xE4363C), col(0xA8161D));
    strokeChamfer(g, sx, sy, sw, sh, 4.0f, col(0xFF7A7E, 95), 1.0f);
    p.textCentered(sx + sw / 2.0f, sy + sh / 2.0f, *fSeal_, col(0xFFFFFF), seal);
}

void App::drawLeftInfo(gd::Graphics& g, Painter& p) {
    const float x = kLeftX + 2.0f, r = kLeftX + kLeftW - 2.0f;

    // Situação da ISO
    {
        std::wstring line; unsigned dot = kMuted;
        if (cfg_.iso.empty()) { line = L"ISO não selecionada"; dot = kAmber; }
        else if (lastIso_.valid) { line = L"ISO válida · " + lastIso_.serial + L" · " + formatBytes(lastIso_.sizeBytes); dot = kGreen; }
        else { line = lastIso_.error.empty() ? L"ISO inválida" : lastIso_.error; dot = 0xFF7B7F; }
        gd::SolidBrush db(col(dot));
        g.FillEllipse(&db, x, 566.0f, 7.0f, 7.0f);
        p.textMid(x + 14.0f, 569.5f, *fBodyBold_, col(lastIso_.valid ? 0xE8EEF5 : kTextDim), p.fit(*fBodyBold_, line, r - x - 14.0f));
    }

    // Current ISO + nome do arquivo + botões
    p.text(x, 583.5f, *fFieldLabel_, col(0x8B97A7), L"Current ISO:");
    const std::wstring name = cfg_.iso.empty() ? L"Nenhuma ISO selecionada" : fileNameOf(cfg_.iso);
    p.textMid(x, 604.0f, *fPath_, col(cfg_.iso.empty() ? kFaint : kText), p.fit(*fPath_, name, 186.0f - x));
    const bool isoEnabled = !buildRunning_ && !gameRunning_;
    drawSteelButton(g, p, 206, 590, 112, 28, L"Escolher ISO…", ACT_BROWSE_ISO, isoEnabled);
    drawSteelButton(g, p, 326, 590, 74, 28, L"Detectar", ACT_DETECT_ISO, isoEnabled);

    // Estatísticas: tempo de jogo, saves e FPS alvo
    {
        const std::wstring s1 = L"TEMPO DE JOGO: " + playTimeLabel();
        const std::wstring s2 = L"SAVES: " + formatBytes(savesBytes_);
        const std::wstring s3 = L"FPS ALVO: " + fpsTargetLabel();
        float sx = x;
        auto stat = [&](const std::wstring& t, unsigned c) {
            gd::SolidBrush db(col(c));
            g.FillEllipse(&db, sx, 633.0f, 5.5f, 5.5f);
            p.textMid(sx + 9.0f, 635.8f, *fStats_, col(0xCDD6E0), t);
            sx += 9.0f + p.width(*fStats_, t) + 9.0f;
        };
        stat(s1, kGold);
        if (sx < r) stat(s2, 0x8E9AAB);
        if (sx < r) stat(s3, (cfg_.videoRate == L"ntsc" || cfg_.unlockFps) ? kGreen : kAmber);
        (void)s3;
    }

    // Renderizador e status
    {
        gd::SolidBrush db(col(gameStatusColor()));
        g.FillEllipse(&db, x, 653.0f, 6.0f, 6.0f);
        const std::wstring line = std::wstring(L"VULKAN / D3D12") + L"   ·   STATUS: " + gameStatusLabel();
        p.textMid(x + 12.0f, 656.4f, *fStats_, col(0xC5CFDB), p.fit(*fStats_, line, r - x - 12.0f));
    }

    // Atividade recente (linha compacta)
    {
        const std::wstring lastLog = logLines_.empty() ? status_ : logLines_.back();
        p.textMid(x, 676.0f, *fSmall_, col(0x8B97A7), p.fit(*fSmall_, lastLog, r - x));
    }
}

void App::drawCard(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                   const std::wstring& tag, int icon) {
    fillChamfer(g, x + 2.0f, y + 4.0f, w, h, 9.0f, col(0x000000, 95));
    gd::GraphicsPath cp;
    makeChamfer(cp, x, y, w, h, 9.0f);
    const gd::GraphicsState st = g.Save();
    g.SetClip(&cp, gd::CombineModeReplace);
    {
        gd::LinearGradientBrush bg(gd::RectF(x, y, w, h), col(0x171C24), col(0x0C0F14), gd::LinearGradientModeVertical);
        fillRect(g, &bg, x, y, w, h);
        gd::LinearGradientBrush head(gd::RectF(x, y, w, kCardHeadH), col(0x232A34), col(0x171D25), gd::LinearGradientModeVertical);
        fillRect(g, &head, x, y, w, kCardHeadH);
        gd::LinearGradientBrush gloss(gd::RectF(x, y, w, 64.0f), col(0xFFFFFF, 10), col(0xFFFFFF, 0), gd::LinearGradientModeVertical);
        fillRect(g, &gloss, x, y, w, 64.0f);
    }
    g.Restore(st);

    gd::Pen sep(col(0x27303B), 1.0f);
    g.DrawLine(&sep, x + 1.5f, y + kCardHeadH - 0.5f, x + w - 1.5f, y + kCardHeadH - 0.5f);
    drawIcon(g, icon, x + 21.0f, y + 14.0f, col(0xBAC4D1));
    p.textMid(x + 36.0f, y + 14.0f, *fCardTitle_, col(kText), title);
    const float tw = p.width(*fCardTitle_, title);
    const float ulW = std::min(tw + 70.0f, 170.0f);
    {
        gd::LinearGradientBrush ul(gd::RectF(x + 36.0f, y + 25.2f, ulW, 2.0f), col(kRedHi, 235), col(kRedHi, 0), gd::LinearGradientModeHorizontal);
        fillRect(g, &ul, x + 36.0f, y + 25.2f, ulW, 2.0f);
    }
    if (!tag.empty()) {
        p.textRight(x + w - 14.0f, y + 14.0f - p.height(*fCardTag_) / 2.0f, *fCardTag_, col(kMuted), tag);
    }
    strokeChamfer(g, x, y, w, h, 9.0f, col(0x3C4552), 1.25f);
    strokeChamferInset(g, x, y, w, h, 9.0f, 3.2f, col(0x1B2129), 1.0f);
    gd::Pen top(col(0xFFFFFF, 24), 1.0f);
    g.DrawLine(&top, x + 11.0f, y + 1.3f, x + w - 11.0f, y + 1.3f);
}

void App::drawSwitch(gd::Graphics& g, float x, float y, bool on, bool enabled) {
    const float w = 34.0f, h = 18.0f, k = 13.2f, ky = y + 2.4f;
    if (!enabled) {
        fillRound(g, x, y, w, h, 9.0f, col(0x1C222B));
        strokeRound(g, x, y, w, h, 9.0f, col(0x2A323D));
        fillRound(g, x + 2.4f, ky, k, k, 6.6f, col(0x6A7583));
        return;
    }
    if (on) {
        fillRound(g, x, y, w, h, 9.0f, col(0xD72A32));
        strokeRound(g, x, y, w, h, 9.0f, col(0xFF7A7E, 110));
        fillRound(g, x + 1.5f, y + 1.5f, w - 3.0f, h * 0.44f, 4.0f, col(0xFFFFFF, 24));
        const float kx = x + w - k - 2.4f;
        fillRound(g, kx, ky + 1.0f, k, k, 6.6f, col(0x000000, 70));
        fillRound(g, kx, ky, k, k, 6.6f, col(0xFFFFFF));
    } else {
        fillRound(g, x, y, w, h, 9.0f, col(0x232A34));
        strokeRound(g, x, y, w, h, 9.0f, col(0x3A4452));
        fillRound(g, x + 2.4f, ky + 1.0f, k, k, 6.6f, col(0x000000, 60));
        fillRound(g, x + 2.4f, ky, k, k, 6.6f, col(0xAFB9C5));
    }
}

void App::drawToggleTile(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                         const std::wstring& sub, bool on, int act) {
    const bool hov = hover_ == act && pressed_ != act;
    const bool prs = pressed_ == act;
    const gd::Color top = on ? col(prs ? 0x1A212B : hov ? 0x232C38 : 0x1D2530)
                             : col(prs ? 0x11151B : hov ? 0x181E26 : 0x12171E);
    const gd::Color bot = on ? col(prs ? 0x12171E : hov ? 0x18202A : 0x141A21)
                             : col(prs ? 0x0C1015 : hov ? 0x10151B : 0x0D1116);
    fillChamferGrad(g, x, y, w, h, 6.0f, top, bot);
    strokeChamfer(g, x, y, w, h, 6.0f, col(on ? (hov ? 0x5C6B80 : 0x434F5F) : (hov ? 0x3F4A59 : 0x28313C)), 1.0f);
    if (on) {
        const float bh = sub.empty() ? 12.0f : h - 18.0f;
        fillRound(g, x + 5.0f, y + (h - bh) / 2.0f, 2.5f, bh, 1.25f, col(kRedHi));
    }
    const float textX = x + 12.0f, maxW = w - 12.0f - 34.0f - 14.0f;
    if (sub.empty()) {
        p.textMid(textX, y + h / 2.0f, *fTileTitle_, col(on ? kText : 0xBCC5D0), p.fit(*fTileTitle_, title, maxW));
    } else {
        p.text(textX, y + 5.0f, *fTileTitle_, col(on ? kText : 0xBCC5D0), p.fit(*fTileTitle_, title, maxW));
        p.text(textX, y + 21.6f, *fTileSub_, col(kMuted), p.fit(*fTileSub_, sub, maxW));
    }
    drawSwitch(g, x + w - 10.0f - 34.0f, y + (h - 18.0f) / 2.0f, on);
}

void App::drawModChip(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& label,
                      bool on, int act) {
    const bool hov = hover_ == act && pressed_ != act;
    const bool prs = pressed_ == act;
    const gd::Color top = on ? col(prs ? 0x1A212B : hov ? 0x232C38 : 0x1D2530)
                             : col(prs ? 0x11151B : hov ? 0x181E26 : 0x12171E);
    const gd::Color bot = on ? col(prs ? 0x12171E : hov ? 0x18202A : 0x141A21)
                             : col(prs ? 0x0C1015 : hov ? 0x10151B : 0x0D1116);
    fillChamferGrad(g, x, y, w, h, 5.0f, top, bot);
    strokeChamfer(g, x, y, w, h, 5.0f,
                  col(on ? (hov ? 0x7A8CA6 : 0x5C6B80) : (hov ? 0x3F4A59 : 0x28313C)), 1.0f);
    if (on) fillRound(g, x + 4.0f, y + 4.0f, 2.5f, h - 8.0f, 1.25f, col(kRedHi));
    const float lx = x + w - 9.0f, ly = y + h / 2.0f;
    if (on) {
        gd::SolidBrush b(col(kRedHi));
        g.FillEllipse(&b, lx - 2.5f, ly - 2.5f, 5.0f, 5.0f);
    } else {
        gd::Pen pen(col(0x46525F), 1.1f);
        g.DrawEllipse(&pen, lx - 2.5f, ly - 2.5f, 5.0f, 5.0f);
    }
    const float tx = x + 9.0f, maxW = w - 9.0f - 14.0f;
    p.textMid(tx, ly, *fFieldLabel_, col(on ? kText : 0xAEB8C4), p.fit(*fFieldLabel_, label, maxW));
}

void App::drawCombo(gd::Graphics& g, Painter& p, int id, float x, float y, float w, float h) {
    const int act = ACT_COMBO_BASE + id;
    const bool open = openCombo_ == id;
    const bool hov = (hover_ == act || pressed_ == act) && !open;
    fillChamferGrad(g, x, y, w, h, 5.0f, col(open ? 0x181E27 : hov ? 0x141A22 : 0x0F1319), col(0x0A0D12));
    strokeChamfer(g, x, y, w, h, 5.0f, col(open ? kRedHi : hov ? 0x5A6779 : 0x2C3540), 1.0f);
    p.textMid(x + 12.0f, y + h / 2.0f, *fCombo_, col(kText), p.fit(*fCombo_, comboCurrentLabel(id), w - 44.0f));
    gd::Pen pen(col(open ? 0xFF6B70 : 0x9AA6B5), 1.55f);
    pen.SetLineJoin(gd::LineJoinRound);
    const float cx = x + w - 17.0f, cy = y + h / 2.0f;
    if (!open) {
        g.DrawLine(&pen, cx - 4.0f, cy - 2.0f, cx, cy + 2.0f);
        g.DrawLine(&pen, cx, cy + 2.0f, cx + 4.0f, cy - 2.0f);
    } else {
        g.DrawLine(&pen, cx - 4.0f, cy + 2.0f, cx, cy - 2.0f);
        g.DrawLine(&pen, cx, cy - 2.0f, cx + 4.0f, cy + 2.0f);
    }
}

void App::drawSteelButton(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& label,
                          int act, bool enabled) {
    const bool hov = enabled && hover_ == act && pressed_ != act;
    const bool prs = enabled && pressed_ == act;
    fillChamferGrad(g, x, y, w, h, 5.0f,
                    col(prs ? 0x19202A : hov ? 0x2A3544 : 0x202833),
                    col(prs ? 0x11161D : hov ? 0x1A222C : 0x141A22));
    strokeChamfer(g, x, y, w, h, 5.0f, col(!enabled ? 0x232A33 : hov ? 0x69788F : 0x3C4755), 1.0f);
    p.textCentered(x + w / 2.0f, y + h / 2.0f, *fNav_, col(enabled ? 0xE9EEF5 : 0x5C6877), label);
}

void App::drawNavButton(gd::Graphics& g, float x, float y, float w, float h, int dir, bool enabled, int act) {
    const bool hov = enabled && hover_ == act && pressed_ != act;
    const bool prs = enabled && pressed_ == act;
    fillChamferGrad(g, x, y, w, h, 5.0f,
                    col(prs ? 0x19202A : hov ? 0x2B3645 : 0x1E2630),
                    col(prs ? 0x11161D : hov ? 0x1A222C : 0x131920));
    strokeChamfer(g, x, y, w, h, 5.0f, col(!enabled ? 0x232A33 : hov ? 0x69788F : 0x3A4452), 1.0f);
    gd::Pen pen(col(enabled ? 0xE4EAF1 : 0x4E5967), 1.65f);
    pen.SetLineJoin(gd::LineJoinRound);
    const float cx = x + w / 2.0f, cy = y + h / 2.0f;
    if (dir < 0) {
        g.DrawLine(&pen, cx + 2.5f, cy - 4.0f, cx - 1.5f, cy);
        g.DrawLine(&pen, cx - 1.5f, cy, cx + 2.5f, cy + 4.0f);
    } else {
        g.DrawLine(&pen, cx - 2.5f, cy - 4.0f, cx + 1.5f, cy);
        g.DrawLine(&pen, cx + 1.5f, cy, cx - 2.5f, cy + 4.0f);
    }
}

void App::drawPlayButton(gd::Graphics& g, Painter& p) {
    const float x = kPlayX, y = kPlayY, w = kPlayW, h = kPlayH;
    if (buildRunning_) {
        fillChamferGrad(g, x, y, w, h, 10.0f, col(0x1D232C), col(0x11151A));
        strokeChamfer(g, x, y, w, h, 10.0f, col(0x343D49), 1.1f);
        const int dots = animTick_ % 4;
        p.textCentered(x + w / 2.0f, y + h / 2.0f - 6.0f, *fBtnBig_, col(0xB4BECC),
                       L"COMPILANDO" + std::wstring((size_t)dots, L'.'));
        const float frac = (float)((animTick_ % 24) + 1) / 24.0f;
        fillRound(g, x + 20.0f, y + h - 11.0f, w - 40.0f, 3.0f, 1.5f, col(0x262E39));
        fillRound(g, x + 20.0f, y + h - 11.0f, (w - 40.0f) * frac, 3.0f, 1.5f, col(kRedHi));
        return;
    }
    const bool red = gameRunning_;
    const bool hov = hover_ == ACT_PLAY && pressed_ != ACT_PLAY;
    const bool prs = pressed_ == ACT_PLAY;
    if (hov) fillChamfer(g, x - 2.0f, y - 1.0f, w + 4.0f, h + 3.0f, 11.0f, col(kRedHi, 32));
    fillChamfer(g, x + 1.0f, y + 3.0f, w, h, 10.0f, col(0x000000, 110));
    gd::Color c1, c2;
    if (red) {
        c1 = prs ? col(0x272F3B) : hov ? col(0x3A4657) : col(0x2B3543);
        c2 = prs ? col(0x141920) : hov ? col(0x232C38) : col(0x19202A);
    } else {
        c1 = prs ? col(0xB01A21) : hov ? col(0xF34B50) : col(0xE23239);
        c2 = prs ? col(0x7E1118) : hov ? col(0xC01E25) : col(0xB21820);
    }
    fillChamferGrad(g, x, y, w, h, 10.0f, c1, c2);
    if (!red) {
        gd::Pen hl(col(0xFFFFFF, prs ? 26 : 62), 1.0f);
        g.DrawLine(&hl, x + 13.0f, y + 1.7f, x + w - 13.0f, y + 1.7f);
        strokeChamfer(g, x, y, w, h, 10.0f, col(hov ? 0xFFB0B3 : 0xFF7E82, 130), 1.2f);
        strokeChamferInset(g, x, y, w, h, 10.0f, 3.0f, col(0x4A0C10, 90), 1.0f);
    } else {
        strokeChamfer(g, x, y, w, h, 10.0f, col(hov ? 0x6B7B92 : 0x3C4755, 160), 1.2f);
    }

    const std::wstring label = red ? L"ENCERRAR JOGO" : L"JOGAR";
    const std::wstring sub = red ? L"FECHAR O JOGO EM EXECUÇÃO" : L"INICIAR 10.000 BULLETS";
    const float lw = p.width(*fBtnBig_, label);
    const float sw = p.width(*fBtnSub_, sub);
    const float iconW = 16.0f, gap = 12.0f, subGap = 20.0f;
    const float total = iconW + gap + lw + subGap + sw;
    const float sx = x + (w - total) / 2.0f, cy = y + h / 2.0f;
    if (red) {
        fillRound(g, sx, cy - 6.5f, 13.0f, 13.0f, 2.5f, col(0xFFFFFF));
    } else {
        gd::PointF tri[3] = {gd::PointF(sx + 1.0f, cy - 8.5f), gd::PointF(sx + 15.0f, cy), gd::PointF(sx + 1.0f, cy + 8.5f)};
        gd::SolidBrush wb(col(0xFFFFFF));
        g.FillPolygon(&wb, tri, 3);
    }
    p.textMid(sx + iconW + gap, cy, *fBtnBig_, red ? col(0xE8EEF5) : col(0xFFFFFF), label);
    const float sepX = sx + iconW + gap + lw + subGap / 2.0f;
    gd::Pen sep(col(red ? 0x5A6A80 : 0xFFFFFF, red ? 150 : 90), 1.0f);
    g.DrawLine(&sep, sepX, y + 16.0f, sepX, y + h - 16.0f);
    p.textMid(sepX + subGap / 2.0f, cy + 1.0f, *fBtnSub_, col(red ? 0xC5CFDB : 0xFFE3E4), sub);
}

void App::drawCardOptim(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kRightX, kOptY, kRightW, kOptH, L"OTIMIZAÇÕES & FLUIDEZ", L"APLICADO AO JOGO", 0);

    // Linha 1: 4 interruptores (carregamento, modo PC, botões Xbox, FPS sem limite / 60 Hz+)
    static const int row1Acts[4] = {ACT_TOGGLE_FAST, ACT_TOGGLE_PC, ACT_TOGGLE_XBOX, ACT_TOGGLE_UNLOCK};
    static const wchar_t* const row1Titles[4] = {L"Carregamento rápido", L"Modo PC", L"Botões Xbox", L"FPS sem limite"};
    for (int i = 0; i < 4; ++i) {
        const bool on = i == 0 ? cfg_.fastLoad : i == 1 ? cfg_.pcMode : i == 2 ? cfg_.xboxButtons : cfg_.unlockFps;
        drawToggleTile(g, p, kOptL + (float)i * (kOptTileW + kOptTileGap), kOptRow1Y, kOptTileW, kOptRow1H,
                       row1Titles[i], L"", on, row1Acts[i]);
    }

    struct Def { int id; const wchar_t* label; };
    static const Def defs[] = {
        {CB_RENDERER, L"RENDERIZADOR"},
        {CB_SCALE, L"ESCALA INTERNA"},
        {CB_VIDEO_RATE, L"TAXA DE VÍDEO (60 Hz NATIVO)"},
        {CB_EE_SPEED, L"VELOCIDADE DO PROCESSADOR (EE)"},
        {CB_LOOK, L"QUALIDADE DA IMAGEM"},
        {CB_SHARP2D, L"NITIDEZ DOS GRÁFICOS 2D"},
        {CB_PRESENT, L"APRESENTAÇÃO (V-SYNC)"},
        {CB_DEINT, L"DESENTRELAÇAMENTO"},
        {CB_RUN_AHEAD, L"RUN-AHEAD (LATÊNCIA)"},
    };
    for (const Def& d : defs) {
        const gd::RectF r = comboRect(d.id);
        p.text(r.X + 1.0f, r.Y - 11.6f, *fFieldLabel_, col(0x8B97A7), d.label);
        drawCombo(g, p, d.id, r.X, r.Y, r.Width, r.Height);
    }

    // Linha inferior: 3 interruptores
    drawToggleTile(g, p, kOptL + 0.0f * (kOptTogW + kOptTileGap), kOptRowTogY, kOptTogW, kOptRowTogH,
                   L"Widescreen 16:9", L"", cfg_.widescreen, ACT_TOGGLE_WIDE);
    drawToggleTile(g, p, kOptL + 1.0f * (kOptTogW + kOptTileGap), kOptRowTogY, kOptTogW, kOptRowTogH,
                   L"Tela cheia", L"", cfg_.fullscreen, ACT_TOGGLE_FULL);
    drawToggleTile(g, p, kOptL + 2.0f * (kOptTogW + kOptTileGap), kOptRowTogY, kOptTogW, kOptRowTogH,
                   L"Música do launcher", L"", cfg_.music, ACT_TOGGLE_MUSIC);
    drawToggleTile(g, p, kOptL + 3.0f * (kOptTogW + kOptTileGap), kOptRowTogY, kOptTogW, kOptRowTogH,
                   L"HD REMASTER", L"", cfg_.hdRemaster, ACT_TOGGLE_HD);
}

void App::drawCardExtras(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kExtrasX, kLowY, kExtrasW, kLowH, L"EXTRAS & PROGRESSO", L"MODS & MÚSICA", 1);
    const float innerL = kExtrasX + 14.0f;   // 430
    const float innerR = kExtrasX + kExtrasW - 14.0f; // 792

    // Pontos de habilidade (mod)
    p.text(innerL + 1.0f, 455.0f, *fFieldLabel_, col(0x8B97A7), L"PONTOS DE HABILIDADE (MOD)");
    drawCombo(g, p, CB_SKILL, innerL, 467.0f, 122.0f, 27.0f);
    {
        const float tx = innerL + 122.0f + 12.0f; // 564
        p.text(tx, 465.0f, *fBodyBold_, col(kText), L"Pontos de habilidade");
        std::wstring sub;
        if (cfg_.skillPoints > 0) sub = L"+" + fmtInt(cfg_.skillPoints) + L" para cada personagem";
        else sub = L"Mod de pontos desativado";
        p.text(tx, 481.5f, *fSmall_, col(kMuted), p.fit(*fSmall_, sub, innerR - tx));
    }

    // Mods de jogo (8 chips, 2 fileiras de 4): valem ao iniciar o jogo (viram PS2_* no plano de execucao)
    p.text(innerL + 1.0f, 503.0f, *fFieldLabel_, col(0x8B97A7), L"MODS DE JOGO (APLICADOS AO INICIAR)");
    static const wchar_t* const modLabels[8] = {L"MUNIÇÃO 50", L"MUNIÇÃO 500/80", L"RECARGA RÁPIDA",
                                                L"STAMINA LONGA", L"ENCHA RÁPIDO", L"MENOS DANO",
                                                L"TIRO RÁPIDO", L"MIRA FIXA"};
    const bool modStates[8] = {cfg_.modAmmo50, cfg_.modAmmo500, cfg_.modFastReload, cfg_.modSlowGageDrain,
                               cfg_.modFastGageFill, cfg_.modLowDamage, cfg_.modFastShoot,
                               cfg_.modFixedAim};
    static const int modActs[8] = {ACT_MOD_AMMO50, ACT_MOD_AMMO500, ACT_MOD_FAST_RELOAD, ACT_MOD_SLOW_GAGE,
                                   ACT_MOD_FAST_GAGE, ACT_MOD_LOW_DAMAGE, ACT_MOD_FAST_SHOOT,
                                   ACT_MOD_FIXED_AIM};
    for (int i = 0; i < 8; ++i) {
        const gd::RectF r = modChipRect(i);
        drawModChip(g, p, r.X, r.Y, r.Width, r.Height, modLabels[i], modStates[i], modActs[i]);
    }

    // Música do launcher: faixa atual (padrão "Junk! Junk! Junk!", extraída da ISO do usuário)
    const int total = musicCount_.load();
    const int idx = total > 0 ? std::clamp(cfg_.musicTrack, 0, total - 1) : std::clamp(cfg_.musicTrack, 0, kMusicTrackCount - 1);
    {
        const bool on = cfg_.music;
        std::wstring lab = L"MÚSICA DO LAUNCHER  ·  FAIXA " + std::to_wstring(idx + 1) + L" DE " +
                           (total > 0 ? std::to_wstring(total) : std::to_wstring(kMusicTrackCount));
        if (!on) lab = L"MÚSICA DO LAUNCHER  ·  DESLIGADA";
        else if (total == 0) lab += (cfg_.iso.empty() || !lastIso_.valid) ? L"  ·  AGUARDANDO ISO" : L"  ·  PREPARANDO";
        else if (musicPlaying_ != idx) lab += L"  ·  PREPARANDO";
        p.text(innerL + 1.0f, 564.0f, *fFieldLabel_, col(0x8B97A7), p.fit(*fFieldLabel_, lab, 272.0f));
        std::wstring title = musicTrackTitle(idx);
        if (title.empty()) title = L"Faixa " + std::to_wstring(idx + 1);
        p.text(innerL, 578.0f, *fTrack_, col(on ? kText : kTextDim), p.fit(*fTrack_, title, 278.0f));

        const bool canTrack = on && total > 1;
        drawNavButton(g, 720, 556, 22, 26, -1, canTrack, ACT_TRACK_PREV);
        drawNavButton(g, 770, 556, 22, 26, +1, canTrack, ACT_TRACK_NEXT);
        std::wstring num;
        if (total > 0) num = std::to_wstring(idx + 1) + L"/" + std::to_wstring(total);
        else num = on ? L"…" : L"—";
        p.textCentered(756.0f, 569.0f, *fSmall_, col(canTrack ? kText : kFaint), num);
    }

    // Mod Manager e Conquistas / Troféus
    drawSteelButton(g, p, kExtrasX + 14.0f, kExtrasBtnY, 176.0f, 30.0f, modManagerLabel(), ACT_MOD_MANAGER, true);
    drawSteelButton(g, p, kExtrasX + 198.0f, kExtrasBtnY, 176.0f, 30.0f, L"Conquistas / Troféus: 0/42", ACT_ACHIEVEMENTS, true);
}

void App::drawCardUpdates(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kUpdatesX, kLowY, kUpdatesW, kLowH, L"GITHUB UPDATES & COMUNIDADE", L"REPO OFICIAL", 2);
    const float innerL = kUpdatesX + 14.0f, innerR = kRightR - 14.0f; // 830..1210

    p.text(innerL, 454.5f, *fBodyBold_, col(kText), L"VERSÃO " + std::wstring(kLauncherVersion));
    {
        gd::Color stc = col(kTextDim);
        if (updateChecking_) stc = col(0x9FB6D6);
        else if (updateAvailable_) stc = col(kAmber);
        else if (updateFailed_) stc = col(0xFF8A8E);
        else if (updateOk_) stc = col(0x9EDDB4);
        p.text(innerL, 470.0f, *fSmall_, stc, p.fit(*fSmall_, updateStatusText(), innerR - innerL - 2.0f));
    }

    const UpdateRow ur = updateRowLayout(g);
    const gd::RectF b = ur.btn;
    if (updateChecking_) {
        fillChamferGrad(g, b.X, b.Y, b.Width, b.Height, 5.0f, col(0x151B23), col(0x0F1318));
        strokeChamfer(g, b.X, b.Y, b.Width, b.Height, 5.0f, col(0x2C3540), 1.0f);
        p.textCentered(b.X + b.Width / 2.0f, b.Y + b.Height / 2.0f, *fUpdateBtn_, col(kMuted), updateButtonLabel());
    } else if (updateAvailable_) {
        const bool hov = hover_ == ACT_CHECK_UPDATE && pressed_ != ACT_CHECK_UPDATE;
        const bool prs = pressed_ == ACT_CHECK_UPDATE;
        fillChamferGrad(g, b.X, b.Y, b.Width, b.Height, 5.0f,
                        col(prs ? 0xC68F28 : hov ? 0xEDBC51 : 0xD9A63A),
                        col(prs ? 0x8D6414 : hov ? 0xB8821E : 0xA57417));
        strokeChamfer(g, b.X, b.Y, b.Width, b.Height, 5.0f, col(0xFFE3AA, 140), 1.0f);
        p.textCentered(b.X + b.Width / 2.0f, b.Y + b.Height / 2.0f, *fUpdateBtn_, col(0x1A1205),
                       p.fit(*fUpdateBtn_, updateButtonLabel(), b.Width - 12.0f));
    } else {
        const bool hov = hover_ == ACT_CHECK_UPDATE && pressed_ != ACT_CHECK_UPDATE;
        const bool prs = pressed_ == ACT_CHECK_UPDATE;
        fillChamferGrad(g, b.X, b.Y, b.Width, b.Height, 5.0f,
                        col(prs ? 0x19202A : hov ? 0x2A3544 : 0x202833),
                        col(prs ? 0x11161D : hov ? 0x1A222C : 0x141A22));
        strokeChamfer(g, b.X, b.Y, b.Width, b.Height, 5.0f, col(hov ? 0x69788F : 0x3C4755), 1.0f);
        p.textCentered(b.X + b.Width / 2.0f, b.Y + b.Height / 2.0f, *fUpdateBtn_, col(0xE9EEF5),
                       p.fit(*fUpdateBtn_, updateButtonLabel(), b.Width - 12.0f));
    }

    drawSwitch(g, ur.swX, 494.0f, cfg_.autoUpdate);
    p.textMid(ur.labelX, 502.0f, *fSmall_, col(hover_ == ACT_TOGGLE_AUTO_UPDATE ? kText : kTextDim),
              p.fit(*fSmall_, L"Atualizações automáticas", ur.labelW));

    {
        const std::wstring link = L"Abrir no GitHub ↗";
        const bool hovLink = hover_ == ACT_OPEN_REPO;
        p.textMid(innerL, 529.0f, *fLink_, col(hovLink ? 0xFFFFFF : 0xD5DCE5), link);
        if (hovLink) {
            gd::Pen ul(col(kRedHi), 1.0f);
            g.DrawLine(&ul, innerL, 536.6f, innerL + p.width(*fLink_, link), 536.6f);
        }
        p.textRight(innerR, 529.0f - p.height(*fSmall_) / 2.0f, *fSmall_, col(kFaint), L"releases · changelog no GitHub");
    }

    p.text(innerL, 542.5f, *fCapMini_, col(0x8B97A7), L"NOVIDADES / CHANGELOG");
    static const wchar_t* const notes[4] = {
        L"• Dublagem pt-BR dos filmes: gravações de dubladores (pack\\vozes) têm prioridade sobre o TTS local (pack\\tts), fala a fala",
        L"• Importador scripts\\dub\\importar-gravacoes.ps1: converte WAVs B01_F01.wav para 48 kHz mono, corta silêncio e confere a duração-alvo",
        L"• Roteiro de gravação (--roteiro) com 41 blocos, 324 falas, tempos e textos pt-BR; launcher 0.8.5 exporta PS2_VOICE_PACK e PS2_TTS_PACK",
        L"• Prólogo EV1_4/1_01: 4 falas dubladas (gravadas ou TTS) e áudio original atenuado enquanto a fala toca; sem pack fica o áudio original",
    };
    float ny = 555.5f;
    for (int i = 0; i < 4; ++i, ny += 14.4f) {
        p.text(innerL, ny, *fBullet_, col(i == 0 ? 0xE4EAF1 : kTextDim), p.fit(*fBullet_, notes[i], innerR - innerL - 2.0f));
    }
}

void App::drawPopup(gd::Graphics& g, Painter& p) {
    for (int i = 3; i >= 1; --i)
        fillChamfer(g, popupX_ - (float)i, popupY_ - (float)i + 3.0f, popupW_ + 2.0f * (float)i, popupH_ + 2.0f * (float)i,
                    8.0f + (float)i, col(0x000000, 24));
    fillChamferGrad(g, popupX_, popupY_, popupW_, popupH_, 7.0f, col(0x1B222C), col(0x11161D));
    strokeChamfer(g, popupX_, popupY_, popupW_, popupH_, 7.0f, col(0x4C596B), 1.1f);

    std::vector<Opt> opts;
    int sel = 0;
    getComboOptions(openCombo_, opts, sel);
    for (size_t i = 0; i < popupItems_.size() && i < opts.size(); ++i) {
        const PopupItem& it = popupItems_[i];
        const bool hov = popupHover_ == (int)i;
        if (hov) fillRound(g, it.x, it.y + 1.0f, it.w, it.h - 2.0f, 5.0f, col(0x273140));
        if ((int)i == sel) fillRound(g, it.x + 2.0f, it.y + 8.0f, 3.0f, it.h - 16.0f, 1.5f, col(kRedHi));
        const gd::Color tc = (int)i == sel ? col(0xFFFFFF) : (hov ? col(0xFFFFFF) : col(0xCCD4DE));
        p.textMid(it.x + 12.0f, it.y + it.h / 2.0f, *fCombo_, tc, p.fit(*fCombo_, opts[i].label, it.w - 20.0f));
    }
}
// ---------------------------------------------------------------------------
// Estado / configuração
// ---------------------------------------------------------------------------
void App::refreshDerived() {
    if (trim(cfg_.iso).empty()) {
        lastIso_ = IsoInfo();
        validatedIsoPath_.clear();
    } else if (cfg_.iso != validatedIsoPath_) {
        lastIso_ = validateIso(cfg_.iso);
        validatedIsoPath_ = cfg_.iso;
    }
    runnerReady_ = false;
    if (lastIso_.valid) {
        const std::wstring elf = elfPathFor(paths_, lastIso_);
        runnerReady_ = fileExists(paths_.runnerExe) && !elf.empty() && fileExists(elf);
    }
    refreshSavesSize();
}

void App::refreshSavesSize() {
    std::uint64_t total = 0;
    std::error_code ec;
    if (!paths_.savesDir.empty() && fs::exists(paths_.savesDir, ec)) {
        fs::recursive_directory_iterator it(paths_.savesDir, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator end;
        while (!ec && it != end) {
            std::error_code ec2;
            if (it->is_directory(ec2) && !ec2) {
                // gs-cache é cache de shaders do renderer, não conta como dados de save.
                if (toLower(it->path().filename().wstring()) == L"gs-cache") it.disable_recursion_pending();
            } else if (it->is_regular_file(ec2) && !ec2) {
                const auto sz = it->file_size(ec2);
                if (!ec2) total += (std::uint64_t)sz;
            }
            it.increment(ec);
        }
    }
    savesBytes_ = total;
}

void App::addPlayTime() {
    if (!gameStartTick_) return;
    const ULONGLONG now = GetTickCount64();
    if (now > gameStartTick_) cfg_.playSeconds += (long long)((now - gameStartTick_) / 1000);
    gameStartTick_ = 0;
    persistConfigQuietly();
}

std::wstring App::defaultStatus() const {
    if (cfg_.iso.empty()) return L"Selecione a ISO de 10.000 Bullets para começar.";
    if (lastIso_.valid && runnerReady_) return L"Tudo pronto! Clique em JOGAR para iniciar.";
    if (lastIso_.valid) return L"Use a engrenagem (topo) → Preparar port para compilar o jogo a partir da ISO.";
    return L"ISO inválida — confira o detalhe na área do jogo.";
}

void App::persistConfigQuietly() {
    std::wstring err;
    if (!saveConfig(paths_.configPath, cfg_, &err)) logLine(L"Falha ao gravar launcher.ini: " + err);
    if (!paths_.savesDir.empty() && !writeKeysIni(paths_.keysIniPath, cfg_, &err)) logLine(L"Falha ao gravar keys.ini: " + err);
}

void App::onConfigChanged() {
    persistConfigQuietly();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::onIsoChanged(const std::wstring& iso) {
    cfg_.iso = trim(iso);
    validatedIsoPath_.clear();
    persistConfigQuietly();
    refreshDerived();
    closeCombo();
    status_ = defaultStatus();
    if (cfg_.iso.empty()) logLine(L"ISO removida.");
    else if (lastIso_.valid) logLine(L"ISO selecionada: " + cfg_.iso);
    else logLine(L"ISO rejeitada: " + (lastIso_.error.empty() ? cfg_.iso : lastIso_.error));
    startMusicAsync();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Ações
// ---------------------------------------------------------------------------
void App::onBrowseIso() {
    if (buildRunning_) return;
    closeCombo();
    const std::wstring initialDir = cfg_.iso.empty() ? L"" : parentDir(cfg_.iso);
    std::vector<wchar_t> buf(32768, L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter = L"Imagens de disco (*.iso)\0*.iso\0Todos os arquivos (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = (DWORD)buf.size();
    ofn.lpstrInitialDir = initialDir.empty() ? nullptr : initialDir.c_str();
    ofn.lpstrTitle = L"Selecione a ISO de 10.000 Bullets (SLES-53481)";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn)) {
        onIsoChanged(buf.data());
        SetForegroundWindow(hwnd_);
    }
}

void App::onDetectIso() {
    if (buildRunning_) return;
    closeCombo();
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    const std::wstring found = findLikelyIso(cfg_.iso);
    SetCursor(old);
    if (found.empty()) {
        MessageBoxW(hwnd_,
                    L"Nenhuma ISO válida de 10.000 Bullets (SLES-53481) foi encontrada automaticamente.\n\n"
                    L"Use \"Escolher ISO…\" para indicar o arquivo .iso manualmente.",
                    kGameTitle, MB_OK | MB_ICONINFORMATION);
        return;
    }
    onIsoChanged(found);
}

void App::openPath(const std::wstring& path) {
    HINSTANCE r = ShellExecuteW(hwnd_, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) logLine(L"Não foi possível abrir: " + path);
}

void App::openLogsFolder() {
    ensureDir(paths_.logsDir);
    openPath(paths_.logsDir);
}

void App::activate(int act) {
    if (act >= ACT_COMBO_BASE && act < ACT_COMBO_BASE + (int)CB_COUNT) {
        const int id = act - ACT_COMBO_BASE;
        if (id != CB_GEAR_MENU) openCombo(id);
        return;
    }
    switch (act) {
        case ACT_CLOSE: PostMessageW(hwnd_, WM_CLOSE, 0, 0); break;
        case ACT_MINIMIZE: ShowWindow(hwnd_, SW_MINIMIZE); break;
        case ACT_MAXIMIZE: toggleMaximize(); break;
        case ACT_GEAR: openCombo(CB_GEAR_MENU); break;
        case ACT_BROWSE_ISO: onBrowseIso(); break;
        case ACT_DETECT_ISO: onDetectIso(); break;
        case ACT_TOGGLE_UNLOCK:
            cfg_.unlockFps = !cfg_.unlockFps; onConfigChanged();
            logLine(cfg_.unlockFps
                ? L"FPS sem limite ligado (60 Hz+): o jogo roda sem espera pelo relógio/tela; o som pode ficar fora de passo."
                : L"FPS sem limite desligado: o jogo volta ao ritmo normal (50/60 Hz).");
            break;
        case ACT_TOGGLE_FAST:
            cfg_.fastLoad = !cfg_.fastLoad; onConfigChanged();
            logLine(cfg_.fastLoad ? L"Carregamento rápido ligado." : L"Carregamento rápido desligado.");
            break;
        case ACT_TOGGLE_PC:
            cfg_.pcMode = !cfg_.pcMode; onConfigChanged();
            logLine(cfg_.pcMode ? L"Modo PC ligado (textos e saves com nome PC)." : L"Modo PC desligado.");
            break;
        case ACT_TOGGLE_XBOX:
            cfg_.xboxButtons = !cfg_.xboxButtons; onConfigChanged();
            logLine(cfg_.xboxButtons ? L"Botões Xbox ligados." : L"Botões Xbox desligados.");
            break;
        case ACT_MOD_AMMO50:
            cfg_.modAmmo50 = !cfg_.modAmmo50; onConfigChanged();
            logLine(cfg_.modAmmo50 ? L"Mod Munição 50 ligado: pistolas do Crow com pente 50 (vale ao iniciar o jogo)."
                                   : L"Mod Munição 50 desligado.");
            break;
        case ACT_MOD_AMMO500:
            cfg_.modAmmo500 = !cfg_.modAmmo500; onConfigChanged();
            logLine(cfg_.modAmmo500 ? L"Mod Munição 500/80 ligado: metralhadoras com 500 balas e pistolas da Alice com 80 (vale ao iniciar o jogo)."
                                    : L"Mod Munição 500/80 desligado.");
            break;
        case ACT_MOD_FAST_RELOAD:
            cfg_.modFastReload = !cfg_.modFastReload; onConfigChanged();
            logLine(cfg_.modFastReload ? L"Mod Recarga rápida ligado: recarga bem mais rápida (vale ao iniciar o jogo)."
                                       : L"Mod Recarga rápida desligado.");
            break;
        case ACT_MOD_SLOW_GAGE:
            cfg_.modSlowGageDrain = !cfg_.modSlowGageDrain; onConfigChanged();
            logLine(cfg_.modSlowGageDrain ? L"Mod Stamina longa ligado: o Gun Gage demora 4x mais para acabar (vale ao iniciar o jogo)."
                                          : L"Mod Stamina longa desligado.");
            break;
        case ACT_MOD_FAST_GAGE:
            cfg_.modFastGageFill = !cfg_.modFastGageFill; onConfigChanged();
            logLine(cfg_.modFastGageFill ? L"Mod Encha rápido ligado: o Gun Gage enche 5x mais rápido em qualquer dificuldade (vale ao iniciar o jogo)."
                                         : L"Mod Encha rápido desligado.");
            break;
        case ACT_MOD_LOW_DAMAGE:
            cfg_.modLowDamage = !cfg_.modLowDamage; onConfigChanged();
            logLine(cfg_.modLowDamage ? L"Mod Menos dano ligado: perda de HP reduzida a 10% para todos os personagens (vale ao iniciar o jogo)."
                                      : L"Mod Menos dano desligado.");
            break;
        case ACT_MOD_FAST_SHOOT:
            cfg_.modFastShoot = !cfg_.modFastShoot; onConfigChanged();
            logLine(cfg_.modFastShoot ? L"Mod Tiro rápido ligado: o toque dispara na hora e segurar o botão de tiro dá rajada (vale ao iniciar o jogo)."
                                      : L"Mod Tiro rápido desligado.");
            break;
        case ACT_MOD_FIXED_AIM:
            cfg_.modFixedAim = !cfg_.modFixedAim; onConfigChanged();
            logLine(cfg_.modFixedAim ? L"Mod Mira fixa ligado: ao mirar com R1 o Critical Shot fica travado no alvo (vale ao iniciar o jogo)."
                                     : L"Mod Mira fixa desligado.");
            break;
        case ACT_TOGGLE_HD:
            cfg_.hdRemaster = !cfg_.hdRemaster; onConfigChanged();
            logLine(cfg_.hdRemaster ? L"HD REMASTER ligado: escala 4x, nitidez máxima (sharp/sharpest 2D) e sem desentrelaçamento."
                                    : L"HD REMASTER desligado: volta às opções de imagem escolhidas.");
            break;
        case ACT_TOGGLE_WIDE:
            cfg_.widescreen = !cfg_.widescreen; onConfigChanged();
            logLine(cfg_.widescreen ? L"Widescreen 16:9 ligado." : L"Widescreen 16:9 desligado.");
            break;
        case ACT_TOGGLE_FULL:
            cfg_.fullscreen = !cfg_.fullscreen; onConfigChanged();
            logLine(cfg_.fullscreen ? L"Tela cheia ligada." : L"Tela cheia desligada.");
            break;
        case ACT_TOGGLE_MUSIC:
            cfg_.music = !cfg_.music;
            onConfigChanged();
            logLine(cfg_.music ? L"Música do launcher ligada." : L"Música do launcher desligada.");
            startMusicAsync();
            break;
        case ACT_TRACK_PREV: changeTrack(-1); break;
        case ACT_TRACK_NEXT: changeTrack(+1); break;
        case ACT_TOGGLE_AUTO_UPDATE:
            cfg_.autoUpdate = !cfg_.autoUpdate;
            onConfigChanged();
            logLine(cfg_.autoUpdate ? L"Atualizações automáticas ligadas." : L"Atualizações automáticas desligadas.");
            if (cfg_.autoUpdate && !updateAvailable_ && !updateChecking_) runUpdateCheck(false);
            break;
        case ACT_CHECK_UPDATE:
            if (updateAvailable_ && !releaseUrl_.empty()) {
                logLine(L"Abrindo página da nova versão: " + releaseUrl_);
                openPath(releaseUrl_);
            } else {
                runUpdateCheck(true);
            }
            break;
        case ACT_OPEN_REPO: {
            const std::wstring url = L"https://github.com/" + std::wstring(kGithubRepo);
            logLine(L"Abrindo GitHub: " + url);
            openPath(url);
            break;
        }
        case ACT_PLAY:
            if (gameRunning_) stopGame(); else startGame();
            break;
        case ACT_BUILD:
            if (buildRunning_) cancelBuild();
            else startBuild(false);
            break;
        case ACT_CANCEL_BUILD: cancelBuild(); break;
        case ACT_OPEN_LOGS: openLogsFolder(); break;
        case ACT_OPEN_SAVES:
            ensureDir(paths_.savesDir);
            logLine(L"Abrindo pasta de saves: " + paths_.savesDir);
            openPath(paths_.savesDir);
            break;
        case ACT_MOD_MANAGER:
            ensureDir(paths_.savesDir);
            logLine(L"Mod Manager: " + modManagerLabel() + L" — abrindo a pasta de saves (texpack, mempatch, keys.ini).");
            openPath(paths_.savesDir);
            break;
        case ACT_ACHIEVEMENTS:
            MessageBoxW(hwnd_, L"As conquistas e os troféus de 10.000 Bullets ainda não são monitorados nesta versão do port.", kGameTitle, MB_OK | MB_ICONINFORMATION);
            break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Log / atividade
// ---------------------------------------------------------------------------
void App::enqueueOutput(const std::wstring& raw) {
    {
        std::lock_guard<std::mutex> lock(logMutex_);
        pendingOutput_.push_back(raw);
    }
    if (!logPosted_.exchange(true) && hwnd_) PostMessageW(hwnd_, WM_APP_LOG, 0, 0);
}

void App::logLine(const std::wstring& text) {
    {
        std::lock_guard<std::mutex> lock(logMutex_);
        pendingOutput_.push_back(text);
    }
    flushPendingOutput();
    if (hwnd_) InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::flushPendingOutput() {
    std::vector<std::wstring> lines;
    {
        std::lock_guard<std::mutex> lock(logMutex_);
        lines.swap(pendingOutput_);
    }
    if (lines.empty()) return;
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t ts[24];
    swprintf(ts, 24, L"[%02d:%02d:%02d] ", (int)st.wHour, (int)st.wMinute, (int)st.wSecond);
    std::wstring block;
    for (const auto& raw : lines) {
        std::wstring clean;
        clean.reserve(raw.size());
        for (wchar_t c : raw) {
            if (c == L'\r') continue;
            if (c == L'\n' || c == L'\t') clean += L' ';
            else if (c == 0) continue;
            else clean += c;
        }
        clean = trim(clean);
        if (clean.empty()) continue;
        if (clean.size() > 3000) clean.resize(3000);
        std::wstring full = std::wstring(ts) + clean;
        logLines_.push_back(full);
        while (logLines_.size() > 80) logLines_.pop_front();
        block += full;
        block += L"\r\n";
    }
    if (!block.empty() && sessionFile_.is_open()) {
        const std::string utf8 = utf8Of(block);
        sessionFile_.write(utf8.data(), (std::streamsize)utf8.size());
        sessionFile_.flush();
    }
}

// ---------------------------------------------------------------------------
// Música (streams VDS da ISO -> WAV -> PlaySound em loop)
// ---------------------------------------------------------------------------
void App::stopMusicOnly() {
    ++musicGen_;
    PlaySoundW(nullptr, 0, 0);
    musicPlaying_ = -1;
}

void App::startMusicAsync() {
    const int gen = ++musicGen_;
    PlaySoundW(nullptr, 0, 0);
    musicPlaying_ = -1;
    if (musicWorker_.joinable()) musicWorker_.join();
    if (!cfg_.music) { musicLastLog_.clear(); InvalidateRect(hwnd_, nullptr, FALSE); return; }
    if (cfg_.iso.empty() || !lastIso_.valid) {
        musicCount_.store(0);
        {
            std::lock_guard<std::mutex> lk(musicMutex_);
            musicReadyTrack_ = -1;
            musicReadyWav_.clear();
            musicError_.clear();
        }
        const std::wstring title = musicTrackTitle(cfg_.musicTrack);
        const std::wstring note = L"[música] Aguardando a ISO para tocar a faixa " + std::to_wstring(cfg_.musicTrack + 1) +
                                  (title.empty() ? L"." : L" — " + title + L".");
        if (musicLastLog_ != note) { musicLastLog_ = note; logLine(note); }
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    const std::wstring iso = cfg_.iso;
    const int track = cfg_.musicTrack;
    const Paths paths = paths_;
    // Mantém a contagem de faixas quando o índice da mesma ISO já está em cache, para os botões
    // de troca de faixa continuarem ativos enquanto a próxima faixa é decodificada.
    if (!(musicIndexLoaded_ && musicIndexIso_ == iso)) musicCount_.store(0);
    musicWorker_ = std::thread([this, gen, iso, track, paths]() {
        std::vector<MusicStream> streams;
        std::wstring err;
        bool ok = true;
        if (!musicIndexLoaded_ || musicIndexIso_ != iso) {
            ok = loadMusicIndex(paths, iso, streams, &err);
            if (musicGen_.load() != gen) return;
            if (ok) {
                musicStreams_ = streams;
                musicIndexLoaded_ = true;
                musicIndexIso_ = iso;
                musicCount_.store((int)streams.size());
            } else {
                musicIndexLoaded_ = false;
                musicStreams_.clear();
                musicIndexIso_.clear();
                musicCount_.store(0);
            }
        } else {
            streams = musicStreams_;
        }
        std::wstring wav;
        int t = -1;
        if (ok && !streams.empty()) {
            t = std::clamp(track, 0, (int)streams.size() - 1);
            wchar_t name[40];
            swprintf(name, 40, L"track_%02d.wav", t);
            wav = joinPath(paths.musicDir, name);
            std::wstring cacheErr;
            const bool cacheFresh = prepareMusicCache(paths, &cacheErr);
            if (!cacheFresh || !fileExists(wav)) ok = extractMusicTrack(iso, streams[(size_t)t], wav, &err);
            if (!ok) {
                if (err.empty()) err = L"Falha ao preparar a faixa " + std::to_wstring(t + 1) + L".";
                wav.clear();
                t = -1;
            }
        } else {
            if (err.empty()) err = L"Nenhuma faixa de música encontrada na ISO.";
            t = -1;
        }
        if (musicGen_.load() != gen) return;
        {
            std::lock_guard<std::mutex> lk(musicMutex_);
            musicReadyWav_ = wav;
            musicReadyTrack_ = t;
            musicError_ = ok ? L"" : err;
        }
        if (!closing_.load()) PostMessageW(hwnd_, WM_APP_MUSIC, (WPARAM)gen, 0);
    });
}

void App::onMusicReady(int gen) {
    if (gen != musicGen_.load()) return;
    std::wstring wav, err;
    int track = -1;
    {
        std::lock_guard<std::mutex> lk(musicMutex_);
        wav = musicReadyWav_;
        track = musicReadyTrack_;
        err = musicError_;
    }
    if (track >= 0 && !wav.empty()) {
        bool started = false;
        if (cfg_.music && !gameRunning_ && !closing_.load()) {
            if (PlaySoundW(wav.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT)) {
                musicPlaying_ = track;
                started = true;
            } else {
                err = L"Falha ao tocar a faixa " + std::to_wstring(track + 1) + L".";
            }
        }
        if (track != cfg_.musicTrack) {
            cfg_.musicTrack = track;
            persistConfigQuietly();
        }
        refreshSavesSize();
        const std::wstring title = musicTrackTitle(track);
        const std::wstring suffix = title.empty() ? L"." : (L" — " + title + L".");
        if (!err.empty()) {
            const std::wstring note = L"[música] " + err;
            if (musicLastLog_ != note) { musicLastLog_ = note; logLine(note); }
        } else {
            const std::wstring note = started
                ? (L"[música] Faixa " + std::to_wstring(track + 1) + L" tocando (" + fileNameOf(wav) + L")" + suffix)
                : (gameRunning_ ? (L"[música] Faixa " + std::to_wstring(track + 1) + L" pronta (toca ao encerrar o jogo)" + suffix)
                                : (L"[música] Faixa " + std::to_wstring(track + 1) + L" preparada" + suffix));
            if (musicLastLog_ != note) { musicLastLog_ = note; logLine(note); }
        }
    } else if (!err.empty()) {
        const std::wstring note = L"[música] " + err;
        if (musicLastLog_ != note) { musicLastLog_ = note; logLine(note); }
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::changeTrack(int delta) {
    if (!cfg_.music) return;
    const int total = musicCount_.load();
    if (total <= 1) return;
    int t = cfg_.musicTrack + delta;
    if (t < 0) t = total - 1;
    if (t >= total) t = 0;
    if (t == cfg_.musicTrack) return;
    cfg_.musicTrack = t;
    persistConfigQuietly();
    InvalidateRect(hwnd_, nullptr, FALSE);
    startMusicAsync();
}

// ---------------------------------------------------------------------------
// Atualizações pelo GitHub
// ---------------------------------------------------------------------------
void App::runUpdateCheck(bool userInitiated) {
    if (updateChecking_) return;
    if (updateThread_.joinable()) updateThread_.join();
    updateChecking_ = true;
    updateUserInitiated_ = userInitiated;
    if (userInitiated) {
        status_ = L"Verificando atualizações no GitHub…";
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
    updateThread_ = std::thread([this]() {
        UpdateInfo info = checkGithubUpdate(kGithubRepo);
        {
            std::lock_guard<std::mutex> lk(updateMutex_);
            updateResult_ = info;
        }
        if (!closing_.load()) PostMessageW(hwnd_, WM_APP_UPDATE, 0, 0);
    });
}

void App::onUpdateDone() {
    if (updateThread_.joinable()) updateThread_.join();
    UpdateInfo info;
    {
        std::lock_guard<std::mutex> lk(updateMutex_);
        info = updateResult_;
    }
    updateChecking_ = false;
    if (info.ok) {
        updateFailed_ = false;
        updateOk_ = true;
        updateError_.clear();
        if (info.updateAvailable) {
            updateAvailable_ = true;
            updateTag_ = info.latestTag;
            releaseUrl_ = info.releaseUrl.empty() ? (L"https://github.com/" + std::wstring(kGithubRepo) + L"/releases") : info.releaseUrl;
            status_ = L"Nova versão " + info.latestTag + L" disponível no GitHub — clique em \"" + updateButtonLabel() + L"\".";
            logLine(L"Atualização disponível: " + info.latestTag + L" — " + releaseUrl_);
        } else {
            updateAvailable_ = false;
            updateTag_.clear();
            releaseUrl_.clear();
            if (updateUserInitiated_) status_ = L"Você está na versão mais recente (" + std::wstring(kLauncherVersion) + L").";
            logLine(L"Atualizações: a versão mais recente no GitHub é " + info.latestTag + L".");
        }
    } else {
        updateAvailable_ = false;
        updateOk_ = false;
        updateFailed_ = true;
        updateError_ = info.error;
        if (updateUserInitiated_) status_ = L"Não foi possível verificar atualizações: " + info.error;
        logLine(L"Atualizações: " + info.error);
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Compilação e jogo
// ---------------------------------------------------------------------------
void App::startBuild(bool autoPlay) {
    if (buildRunning_ || gameRunning_) return;
    closeCombo();
    if (cfg_.iso.empty()) {
        MessageBoxW(hwnd_, L"Selecione a ISO de 10.000 Bullets (SLES-53481) antes de preparar o port.", kGameTitle, MB_OK | MB_ICONWARNING);
        return;
    }
    validatedIsoPath_.clear();
    refreshDerived();
    if (!lastIso_.valid) {
        InvalidateRect(hwnd_, nullptr, FALSE);
        MessageBoxW(hwnd_, (L"Não é possível preparar o port:\n\n" + lastIso_.error).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    if (!fileExists(paths_.buildScript)) {
        MessageBoxW(hwnd_, (L"Script de compilação não encontrado:\n" + paths_.buildScript).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    persistConfigQuietly();

    lastBuildLog_ = joinPath(paths_.logsDir, formatTimestamp(L"build") + L".log");
    const std::wstring cmd = buildGameCommand(paths_, cfg_.iso, lastBuildLog_);
    logLine(L"=== Preparação/compilação iniciada ===");
    logLine(L"ISO: " + cfg_.iso);
    logLine(L"Log detalhado do build: " + lastBuildLog_);
    logLine(L"Comando: " + cmd);

    buildRunner_ = std::make_unique<ProcessRunner>();
    buildRunning_ = true;
    pendingAutoPlay_ = autoPlay;
    animTick_ = 0;
    status_ = L"Compilando o port a partir da ISO… isso pode levar alguns minutos na primeira vez.";
    if (!animTimer_) { SetTimer(hwnd_, TIMER_ANIM, 140, nullptr); animTimer_ = true; }
    InvalidateRect(hwnd_, nullptr, FALSE);

    HWND hwnd = hwnd_;
    const bool ok = buildRunner_->start(cmd, paths_.rootDir, {},
                                        [this](const std::wstring& line) { enqueueOutput(line); },
                                        [this, hwnd](int code) {
                                            if (!closing_.load()) PostMessageW(hwnd, WM_APP_BUILD_DONE, (WPARAM)code, 0);
                                        });
    if (!ok) {
        buildRunning_ = false;
        pendingAutoPlay_ = false;
        buildRunner_.reset();
        if (animTimer_) { KillTimer(hwnd_, TIMER_ANIM); animTimer_ = false; }
        logLine(L"Falha ao iniciar o processo de compilação (powershell.exe).");
        status_ = L"Falha ao iniciar a compilação. Verifique se o PowerShell está disponível.";
        InvalidateRect(hwnd_, nullptr, FALSE);
        MessageBoxW(hwnd_, L"Não foi possível iniciar o processo de compilação (powershell.exe).", kGameTitle, MB_OK | MB_ICONERROR);
    }
}

void App::cancelBuild() {
    if (!buildRunning_ || !buildRunner_) return;
    if (MessageBoxW(hwnd_, L"Cancelar a preparação/compilação em andamento?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    logLine(L"Cancelamento solicitado…");
    status_ = L"Cancelando compilação…";
    InvalidateRect(hwnd_, nullptr, FALSE);
    buildRunner_->cancel();
}

void App::startGame() {
    if (buildRunning_ || gameRunning_) return;
    closeCombo();
    if (cfg_.iso.empty()) {
        MessageBoxW(hwnd_, L"Selecione a ISO de 10.000 Bullets (SLES-53481) antes de jogar.", kGameTitle, MB_OK | MB_ICONWARNING);
        return;
    }
    validatedIsoPath_.clear();
    refreshDerived();
    if (!lastIso_.valid) {
        InvalidateRect(hwnd_, nullptr, FALSE);
        MessageBoxW(hwnd_, (L"Não é possível jogar:\n\n" + lastIso_.error).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    std::wstring err;
    if (!saveConfig(paths_.configPath, cfg_, &err)) logLine(L"Falha ao gravar launcher.ini: " + err);
    if (!writeKeysIni(paths_.keysIniPath, cfg_, &err)) {
        logLine(L"Falha ao gravar keys.ini: " + err);
        MessageBoxW(hwnd_, (L"Não foi possível gravar saves\\keys.ini:\n" + err).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }

    const Paths p = resolvePaths(exePath_, paths_.configPath, cfg_);
    // Preparações do lançamento (na máquina do usuário, sem tocar na ISO nem no ELF):
    //  - Modo PC: gera saves\mempatch_pc.txt a partir do ELF extraído (mensagens de save com "PC");
    //  - Packs de textura: tradução pt-BR (pack\ptbr, sempre) e botões Xbox (pack\xbox, conforme o chip) -> saves\texpack.
    if (cfg_.pcMode) {
        const std::wstring elf = elfPathFor(p, lastIso_);
        std::wstring perr;
        if (!elf.empty() && fileExists(elf)) {
            if (!generatePcMempatch(elf, p.mempatchPath, &perr))
                logLine(L"Modo PC: mempatch não gerado (" + perr + L").");
        } else {
            logLine(L"Modo PC: executável do jogo não encontrado em " + elf + L"; mempatch não gerado.");
        }
    }
    {
        std::wstring xerr;
        if (!syncTexturePacks(p, cfg_.xboxButtons, &xerr)) logLine(L"Texturas: " + xerr);
    }
    const LaunchPlan plan = buildLaunchPlan(p, cfg_, lastIso_, true);
    if (!plan.ok) {
        if (fileExists(paths_.buildScript)) {
            const std::wstring ask = plan.error + L"\n\nDeseja preparar e compilar o port agora?";
            if (MessageBoxW(hwnd_, ask.c_str(), kGameTitle, MB_YESNO | MB_ICONQUESTION) == IDYES) startBuild(true);
        } else {
            MessageBoxW(hwnd_, plan.error.c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        }
        return;
    }

    const std::wstring cmd = quoteArg(plan.exe) + L" " + plan.args;
    logLine(L"=== Jogo iniciado ===");
    logLine(L"Comando: " + cmd);

    stopMusicOnly();
    gameRunner_ = std::make_unique<ProcessRunner>();
    gameRunning_ = true;
    status_ = L"Jogo em execução — use F1 na janela do jogo para o menu rápido (salvar, carregar, tela, som, teclas, sair).";
    InvalidateRect(hwnd_, nullptr, FALSE);

    HWND hwnd = hwnd_;
    const bool ok = gameRunner_->start(cmd, plan.workDir, plan.env,
                                       [this](const std::wstring& line) { enqueueOutput(line); },
                                       [this, hwnd](int code) {
                                           if (!closing_.load()) PostMessageW(hwnd, WM_APP_GAME_DONE, (WPARAM)code, 0);
                                       });
    if (!ok) {
        gameRunning_ = false;
        gameStartTick_ = 0;
        gameRunner_.reset();
        logLine(L"Falha ao iniciar o runner do jogo.");
        status_ = L"Falha ao iniciar o jogo. Veja em Abrir logs.";
        InvalidateRect(hwnd_, nullptr, FALSE);
        MessageBoxW(hwnd_, (L"Não foi possível iniciar o jogo:\n" + plan.exe).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    gameStartTick_ = GetTickCount64();
    cfg_.lastPlayed = (long long)std::time(nullptr);
    persistConfigQuietly();
    ShowWindow(hwnd_, SW_MINIMIZE);
}

void App::stopGame() {
    if (!gameRunning_ || !gameRunner_) return;
    if (MessageBoxW(hwnd_, L"Encerrar o jogo em execução?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    logLine(L"Encerramento do jogo solicitado…");
    status_ = L"Encerrando o jogo…";
    InvalidateRect(hwnd_, nullptr, FALSE);
    gameRunner_->cancel();
}

void App::onBuildDone(int code) {
    if (animTimer_) { KillTimer(hwnd_, TIMER_ANIM); animTimer_ = false; }
    if (buildRunner_) {
        buildRunner_->wait();
        buildRunner_.reset();
    }
    buildRunning_ = false;
    validatedIsoPath_.clear();
    refreshDerived();
    if (code == 0) {
        logLine(L"=== Compilação concluída com sucesso ===");
        if (pendingAutoPlay_) {
            pendingAutoPlay_ = false;
            status_ = L"Compilação concluída. Iniciando o jogo…";
            InvalidateRect(hwnd_, nullptr, FALSE);
            startGame();
            return;
        }
        status_ = L"Compilação concluída! Clique em JOGAR para iniciar o jogo.";
    } else {
        pendingAutoPlay_ = false;
        logLine(L"=== Compilação não concluída (código " + std::to_wstring(code) + L") ===");
        status_ = L"Compilação não concluída (código " + std::to_wstring(code) + L"). Veja em Abrir logs.";
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void App::onGameDone(int code) {
    addPlayTime();
    if (gameRunner_) {
        gameRunner_->wait();
        gameRunner_.reset();
    }
    gameRunning_ = false;
    refreshSavesSize();
    logLine(L"=== Jogo encerrado (código " + std::to_wstring(code) + L") ===");
    status_ = code == 0 ? L"Jogo encerrado. Pronto para jogar de novo quando quiser."
                        : (L"Jogo encerrado (código " + std::to_wstring(code) + L") — veja em Abrir logs se algo falhou.");
    if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);
    if (cfg_.music) {
        musicLastLog_.clear();
        startMusicAsync();
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

bool App::confirmClose() {
    if (buildRunning_) {
        if (MessageBoxW(hwnd_, L"Há uma compilação em andamento. Deseja cancelar e sair?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES)
            return false;
    }
    if (gameRunning_) {
        if (MessageBoxW(hwnd_, L"O jogo está em execução. Deseja encerrar o jogo e sair?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES)
            return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Entrada do usuário
// ---------------------------------------------------------------------------
void App::onMouseMove(float x, float y) {
    if (!tracking_) {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd_;
        TrackMouseEvent(&tme);
        tracking_ = true;
    }
    if (openCombo_ >= 0) {
        int ph = -1;
        for (const PopupItem& it : popupItems_)
            if (x >= it.x && x <= it.x + it.w && y >= it.y && y <= it.y + it.h) { ph = it.index; break; }
        if (ph != popupHover_) { popupHover_ = ph; InvalidateRect(hwnd_, nullptr, FALSE); }
        return;
    }
    const int h = hotAt(x, y);
    if (h != hover_) { hover_ = h; InvalidateRect(hwnd_, nullptr, FALSE); }
}

void App::onLButtonDown(float x, float y, LPARAM lp) {
    (void)lp;
    SetFocus(hwnd_);
    if (openCombo_ >= 0) {
        int ph = -1;
        for (const PopupItem& it : popupItems_)
            if (x >= it.x && x <= it.x + it.w && y >= it.y && y <= it.y + it.h) { ph = it.index; break; }
        if (ph >= 0) {
            std::vector<Opt> opts;
            int sel = 0;
            getComboOptions(openCombo_, opts, sel);
            const int id = openCombo_;
            closeCombo();
            if (ph < (int)opts.size()) applyComboValue(id, opts[(size_t)ph].value);
        } else {
            closeCombo(); // clique fora apenas fecha o menu
        }
        return;
    }
    const int h = hotAt(x, y);
    if (h != ACT_NONE) {
        pressed_ = h;
        SetCapture(hwnd_);
        InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    if (y < kTitleH && !maximized_) {
        // Arrastar a janela pela barra de título própria
        POINT sp{(int)std::lround(x * scale_ + offX_), (int)std::lround(y * scale_ + offY_)};
        ClientToScreen(hwnd_, &sp);
        ReleaseCapture();
        SendMessageW(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(sp.x, sp.y));
    }
}

void App::onLButtonUp(float x, float y) {
    if (pressed_ == ACT_NONE) return;
    const int act = pressed_;
    pressed_ = ACT_NONE;
    if (GetCapture() == hwnd_) ReleaseCapture();
    InvalidateRect(hwnd_, nullptr, FALSE);
    if (hotAt(x, y) == act) activate(act);
}

void App::onSetCursor() {
    const bool clickable = openCombo_ >= 0 ? (popupHover_ >= 0) : (hover_ != ACT_NONE);
    SetCursor(LoadCursorW(nullptr, clickable ? IDC_HAND : IDC_ARROW));
}

// ---------------------------------------------------------------------------
// Inicialização / mensagens
// ---------------------------------------------------------------------------
LRESULT App::onCreate() {
    cfgPath_ = configPathOverride_.empty() ? joinPath(parentDir(exePath_), L"launcher.ini") : configPathOverride_;
    Config loaded;
    std::wstring loadErr;
    const bool loadOk = loadConfig(cfgPath_, loaded, &loadErr);
    cfg_ = loaded;
    paths_ = resolvePaths(exePath_, cfgPath_, cfg_);
    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    sessionLogPath_ = joinPath(paths_.logsDir, formatTimestamp(L"launcher") + L".log");
    sessionFile_.open(fs::path(sessionLogPath_), std::ios::binary | std::ios::app);

    if (loaded.iso.empty() || !validateIso(loaded.iso).valid) {
        const std::wstring found = findLikelyIso(loaded.iso);
        if (!found.empty()) { loaded.iso = found; saveConfig(cfgPath_, loaded); }
    }
    cfg_ = loaded;
    normalizeConfig(cfg_);
    paths_ = resolvePaths(exePath_, cfgPath_, cfg_);

    initGraphics();
    loadHero();
    refreshDerived();
    if (!fileExists(paths_.keysIniPath)) writeKeysIni(paths_.keysIniPath, cfg_);
    status_ = defaultStatus();

    logLine(L"BulletsRecomp Launcher " + std::wstring(kLauncherVersion) + L" iniciado.");
    if (!loadOk) logLine(L"Falha ao ler launcher.ini: " + loadErr);
    logLine(L"Pasta do launcher: " + paths_.rootDir);
    logLine(L"Log da sessão: " + sessionLogPath_);
    if (lastIso_.valid) logLine(L"ISO: " + cfg_.iso);
    else logLine(L"ISO ainda não selecionada ou inválida.");

    startMusicAsync();
    if (cfg_.autoUpdate) runUpdateCheck(false);
    return 0;
}

LRESULT App::handleMessage(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            return onCreate();

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            paint();
            return 0;

        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                layoutForClient(LOWORD(lp), HIWORD(lp));
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;

        case WM_MOUSEMOVE:
            onMouseMove(((float)GET_X_LPARAM(lp) - offX_) / scale_, ((float)GET_Y_LPARAM(lp) - offY_) / scale_);
            return 0;

        case WM_MOUSELEAVE:
            tracking_ = false;
            if (hover_ != ACT_NONE || popupHover_ >= 0) {
                hover_ = ACT_NONE;
                popupHover_ = -1;
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;

        case WM_LBUTTONDOWN:
            onLButtonDown(((float)GET_X_LPARAM(lp) - offX_) / scale_, ((float)GET_Y_LPARAM(lp) - offY_) / scale_, lp);
            return 0;

        case WM_LBUTTONUP:
            onLButtonUp(((float)GET_X_LPARAM(lp) - offX_) / scale_, ((float)GET_Y_LPARAM(lp) - offY_) / scale_);
            return 0;

        case WM_LBUTTONDBLCLK:
            return 0;

        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT) { onSetCursor(); return TRUE; }
            break;

        case WM_KEYDOWN:
            if (wp == VK_F11) { toggleMaximize(); return 0; }
            if (wp == VK_ESCAPE && openCombo_ >= 0) { closeCombo(); return 0; }
            if (wp == VK_RETURN || wp == VK_SPACE) {
                if (openCombo_ >= 0) {
                    std::vector<Opt> opts;
                    int sel = 0;
                    getComboOptions(openCombo_, opts, sel);
                    const int id = openCombo_;
                    closeCombo();
                    if (sel >= 0 && sel < (int)opts.size()) applyComboValue(id, opts[(size_t)sel].value);
                    return 0;
                }
            }
            break;

        case WM_TIMER:
            if (wp == TIMER_ANIM) {
                animTick_++;
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            break;

        case WM_APP_LOG: {
            flushPendingOutput();
            logPosted_.store(false);
            bool more = false;
            { std::lock_guard<std::mutex> lk(logMutex_); more = !pendingOutput_.empty(); }
            if (more && !logPosted_.exchange(true)) PostMessageW(hwnd_, WM_APP_LOG, 0, 0);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_APP_MUSIC:
            onMusicReady((int)wp);
            return 0;

        case WM_APP_UPDATE:
            onUpdateDone();
            return 0;

        case WM_APP_BUILD_DONE:
            flushPendingOutput();
            logPosted_.store(false);
            onBuildDone((int)wp);
            return 0;

        case WM_APP_GAME_DONE:
            flushPendingOutput();
            logPosted_.store(false);
            onGameDone((int)wp);
            return 0;

        case WM_CLOSE: {
            if (openCombo_ >= 0) closeCombo();
            if (!confirmClose()) return 0;
            addPlayTime();
            closing_.store(true);
            if (animTimer_) { KillTimer(hwnd_, TIMER_ANIM); animTimer_ = false; }
            ++musicGen_;
            PlaySoundW(nullptr, 0, 0);
            if (buildRunner_) { buildRunner_->cancel(); buildRunner_->wait(); buildRunner_.reset(); }
            if (gameRunner_) { gameRunner_->cancel(); gameRunner_->wait(); gameRunner_.reset(); }
            if (musicWorker_.joinable()) musicWorker_.join();
            if (updateThread_.joinable()) updateThread_.join();
            buildRunning_ = false;
            gameRunning_ = false;
            persistConfigQuietly();
            if (sessionFile_.is_open()) {
                const std::string end = utf8Of(L"[launcher] encerrado\r\n");
                sessionFile_.write(end.data(), (std::streamsize)end.size());
                sessionFile_.flush();
            }
            DestroyWindow(hwnd_);
            return 0;
        }

        case WM_DESTROY:
            if (sessionFile_.is_open()) sessionFile_.close();
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

LRESULT CALLBACK App::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    App* app = (App*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (msg == WM_NCCREATE) {
        const CREATESTRUCTW* cs = (const CREATESTRUCTW*)lp;
        app = (App*)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)app);
        if (app) app->hwnd_ = hwnd;
    }
    if (app) return app->handleMessage(msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

std::wstring parseArgValue(int argc, wchar_t** argv, const wchar_t* name, bool& present) {
    present = false;
    for (int i = 1; i < argc; ++i) {
        if (wcscmp(argv[i], name) == 0) {
            present = true;
            if (i + 1 < argc) return argv[i + 1];
            return L"";
        }
    }
    return L"";
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    using SetDpiAwareFn = BOOL(WINAPI*)();
    if (HMODULE user32 = GetModuleHandleW(L"user32.dll")) {
        auto fn = reinterpret_cast<SetDpiAwareFn>(reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDPIAware")));
        if (fn) fn();
    }

    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    auto getExe = []() {
        std::wstring buf(MAX_PATH, L'\0');
        for (;;) {
            DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
            if (n == 0) return std::wstring();
            if (n < buf.size()) { buf.resize(n); break; }
            if (buf.size() > 32768) { buf.resize(n); break; }
            buf.resize(buf.size() * 2);
        }
        return buf;
    };

    const std::wstring exePath = getExe();
    const std::wstring exeDir = parentDir(exePath);

    bool reportPresent = false, configPresent = false;
    std::wstring reportPath, configOverride;
    bool selftest = false;
    if (argv) {
        reportPath = parseArgValue(argc, argv, L"--report", reportPresent);
        configOverride = parseArgValue(argc, argv, L"--config", configPresent);
        for (int i = 1; i < argc; ++i)
            if (wcscmp(argv[i], L"--selftest") == 0) selftest = true;
    }

    if (selftest) {
        const int rc = br::runSelfTest(exeDir, configPresent ? configOverride : L"", reportPath);
        if (argv) LocalFree(argv);
        return rc;
    }
    if (argv) LocalFree(argv);

    gd::GdiplusStartupInput gsi;
    ULONG_PTR gdipToken = 0;
    if (gd::GdiplusStartup(&gdipToken, &gsi, nullptr) != gd::Ok) {
        MessageBoxW(nullptr, L"Falha ao iniciar o GDI+.", L"10.000 Bullets — Launcher", MB_OK | MB_ICONERROR);
        return 1;
    }

    int rc = 0;
    {
        App app(hInstance, exePath, configPresent ? configOverride : L"");
        std::wstring error;
        if (!app.create(error)) {
            MessageBoxW(nullptr, error.c_str(), L"10.000 Bullets — Launcher", MB_OK | MB_ICONERROR);
            rc = 1;
        } else {
            ShowWindow(app.hwnd(), nCmdShow == SW_SHOWDEFAULT ? SW_SHOWNORMAL : nCmdShow);
            UpdateWindow(app.hwnd());
            rc = app.run();
        }
    }

    gd::GdiplusShutdown(gdipToken);
    return rc;
}
