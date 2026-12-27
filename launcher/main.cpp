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

// Geometria lógica (tudo é desenhado em unidades lógicas 1240x860 e escalado por DPI/área útil)
constexpr float kW = 1240.0f;
constexpr float kH = 860.0f;
constexpr float kTitleH = 36.0f;
constexpr float kHeaderY = kTitleH;          // 36
constexpr float kHeaderH = 82.0f;            // até 118
constexpr float kHeroX = 24.0f, kHeroY = 128.0f, kHeroW = 540.0f, kHeroH = 634.0f; // até 762
constexpr float kPanelX = 580.0f, kPanelR = 1216.0f, kPanelW = kPanelR - kPanelX;
constexpr float kInnerL = 596.0f, kInnerR = 1200.0f;
constexpr float kColW = 295.0f, kCol2X = 905.0f;
constexpr float kCard1Y = 128.0f, kCard1H = 282.0f;   // 128..410
constexpr float kCard2Y = 418.0f, kCard2H = 98.0f;    // 418..516
constexpr float kCard3Y = 524.0f, kCard3H = 238.0f;   // 524..762
constexpr float kCardHeadH = 30.0f;
constexpr float kFooterActY = 770.0f, kFooterActH = 36.0f;
constexpr float kFooterBadgeY = 812.0f, kFooterBadgeH = 34.0f;
constexpr float kPlayX = 1010.0f, kBtnY = 46.0f, kBtnH = 58.0f;
constexpr float kPlayW = 206.0f, kBuildX = 842.0f, kBuildW = 156.0f;

enum Act : int {
    ACT_NONE = 0,
    ACT_CLOSE, ACT_MINIMIZE, ACT_MAXIMIZE,
    ACT_BROWSE_ISO, ACT_DETECT_ISO,
    ACT_TOGGLE_FAST, ACT_TOGGLE_PC, ACT_TOGGLE_XBOX,
    ACT_TOGGLE_WIDE, ACT_TOGGLE_FULL,
    ACT_TOGGLE_MUSIC, ACT_TRACK_PREV, ACT_TRACK_NEXT,
    ACT_TOGGLE_AUTO_UPDATE, ACT_CHECK_UPDATE, ACT_OPEN_REPO, ACT_OPEN_REPO_BADGE,
    ACT_PLAY, ACT_BUILD, ACT_CANCEL_BUILD, ACT_OPEN_LOGS,
    ACT_COMBO_BASE = 200,   // + ComboId
};

enum ComboId : int {
    CB_RENDERER = 0, CB_SCALE, CB_LOOK, CB_SHARP2D, CB_PRESENT, CB_DEINT, CB_SKILL, CB_COUNT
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
        fMono_, fBullet_, fBadge_;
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
    void getComboOptions(int id, std::vector<Opt>& out, int& selected) const;
    std::wstring comboCurrentLabel(int id) const;
    void applyComboValue(int id, const std::wstring& value);
    std::wstring updateButtonLabel() const;
    std::wstring updateStateLabel() const;
    std::wstring updateStatusText() const;
    std::wstring lastPlayedValue() const;
    std::wstring playTimeLabel() const;
    struct UpdateRow { float swX = 0, labelX = 0, labelW = 0, linkX = 0, linkW = 0; gd::RectF btn; };
    UpdateRow updateRowLayout(gd::Graphics& g);
    struct Badge { float x, y, w, h; std::wstring text; unsigned dot; int act; };
    std::vector<Badge> badgeLayout(gd::Graphics& g);
    void toggleMaximize();

    // Desenho
    void drawTitleBar(gd::Graphics& g, Painter& p);
    void drawHeader(gd::Graphics& g, Painter& p);
    void drawHero(gd::Graphics& g, Painter& p);
    void drawCard(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                  const std::wstring& tag, int icon);
    void drawIcon(gd::Graphics& g, int icon, float cx, float cy, const gd::Color& c);
    void drawSwitch(gd::Graphics& g, float x, float y, bool on, bool enabled = true);
    void drawToggleTile(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& title,
                        const std::wstring& sub, bool on, int act);
    void drawCombo(gd::Graphics& g, Painter& p, int id, float x, float y, float w, float h);
    void drawSteelButton(gd::Graphics& g, Painter& p, float x, float y, float w, float h, const std::wstring& label,
                         int act, bool enabled);
    void drawNavButton(gd::Graphics& g, float x, float y, float w, float h, int dir, bool enabled, int act);
    void drawCardOptim(gd::Graphics& g, Painter& p);
    void drawCardExtras(gd::Graphics& g, Painter& p);
    void drawCardUpdates(gd::Graphics& g, Painter& p);
    void drawFooterActivity(gd::Graphics& g, Painter& p);
    void drawFooterBadges(gd::Graphics& g, Painter& p);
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
    fBullet_.reset(); fBadge_.reset();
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
    fBtnBig_ = mk(famUi_.get(), 19.5f, bold);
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
    fTileTitle_ = mk(famUi_.get(), 11.0f, bold);
    fTileSub_ = mk(famUi_.get(), 9.0f, reg);
    fFieldLabel_ = mk(famUi_.get(), 8.7f, bold);
    fCombo_ = mk(famUi_.get(), 11.3f, reg);
    fBody_ = mk(famUi_.get(), 11.2f, reg);
    fBodyBold_ = mk(famUi_.get(), 11.7f, bold);
    fSmall_ = mk(famUi_.get(), 10.0f, reg);
    fCapMini_ = mk(famUi_.get(), 8.5f, bold);
    fTrack_ = mk(famUi_.get(), 11.6f, bold);
    fUpdateBtn_ = mk(famUi_.get(), 9.2f, bold);
    fLink_ = mk(famUi_.get(), 9.9f, bold);
    fAct_ = mk(famUi_.get(), 10.2f, reg);
    fMono_ = mk(famMono_.get(), 9.1f, reg);
    fBullet_ = mk(famUi_.get(), 9.9f, reg);
    fBadge_ = mk(famUi_.get(), 8.9f, bold);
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
    switch (id) {
        case CB_RENDERER: return gd::RectF(kInnerL, 232, kColW, 30);
        case CB_SCALE: return gd::RectF(kCol2X, 232, kColW, 30);
        case CB_LOOK: return gd::RectF(kInnerL, 282, kColW, 30);
        case CB_SHARP2D: return gd::RectF(kCol2X, 282, kColW, 30);
        case CB_PRESENT: return gd::RectF(kInnerL, 332, kColW, 30);
        case CB_DEINT: return gd::RectF(kCol2X, 332, kColW, 30);
        case CB_SKILL: return gd::RectF(kInnerL, 466, 132, 30);
        default: return gd::RectF(0, 0, 0, 0);
    }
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

std::wstring App::updateStateLabel() const {
    if (updateChecking_) return L"VERIFICANDO ATUALIZAÇÕES…";
    if (updateAvailable_) return L"ATUALIZAÇÃO DISPONÍVEL: " + updateTag_;
    if (updateFailed_) return L"SEM CONEXÃO COM O GITHUB";
    if (updateOk_) return L"VERSÃO ATUALIZADA";
    if (!cfg_.autoUpdate) return L"VERSÃO " + std::wstring(kLauncherVersion) + L" · BETA";
    return L"AGUARDANDO VERIFICAÇÃO";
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

std::wstring App::lastPlayedValue() const {
    if (cfg_.lastPlayed <= 0) return L"—";
    const std::time_t now = std::time(nullptr);
    std::time_t last = (std::time_t)cfg_.lastPlayed;
    if (last > now) last = now;
    std::tm lt{}, nt{};
    if (std::tm* p = std::localtime(&last)) lt = *p; else return L"—";
    if (std::tm* p = std::localtime(&now)) nt = *p; else return L"—";
    lt.tm_hour = lt.tm_min = lt.tm_sec = 0; lt.tm_isdst = -1;
    nt.tm_hour = nt.tm_min = nt.tm_sec = 0; nt.tm_isdst = -1;
    const std::time_t ld = std::mktime(&lt), nd = std::mktime(&nt);
    if (ld == (std::time_t)-1 || nd == (std::time_t)-1) return L"—";
    const long long days = (long long)std::llround(std::difftime(nd, ld) / 86400.0);
    if (days <= 0) return L"HOJE";
    if (days == 1) return L"ONTEM";
    if (days <= 30) return L"HÁ " + std::to_wstring(days) + L" DIAS";
    wchar_t buf[24];
    swprintf(buf, 24, L"%02d/%02d/%04d", (int)lt.tm_mday, (int)(lt.tm_mon + 1), (int)(lt.tm_year + 1900));
    return buf;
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

App::UpdateRow App::updateRowLayout(gd::Graphics& g) {
    Painter p{g, fmt_.get()};
    UpdateRow r;
    const float bw = std::max(172.0f, p.width(*fUpdateBtn_, updateButtonLabel()) + 34.0f);
    r.btn = gd::RectF(kInnerL, 604, bw, 30);
    const std::wstring link = L"Abrir no GitHub ↗";
    r.linkW = p.width(*fLink_, link);
    r.linkX = kInnerR - r.linkW;
    r.labelW = p.width(*fSmall_, L"Atualizações automáticas");
    r.swX = r.btn.X + r.btn.Width + 18.0f;
    r.labelX = r.swX + 34.0f + 8.0f;
    return r;
}

std::vector<App::Badge> App::badgeLayout(gd::Graphics& g) {
    Painter p{g, fmt_.get()};
    std::vector<Badge> out;
    float x = 24.0f;
    auto add = [&](const std::wstring& text, unsigned dot, int act) {
        const float w = 22.0f + p.width(*fBadge_, text) + 12.0f;
        out.push_back(Badge{x, kFooterBadgeY, w, kFooterBadgeH, text, dot, act});
        x += w + 8.0f;
    };
    add(L"PC RECOMPILATION", kRedHi, ACT_NONE);
    add(L"PORT NATIVO PC", kGreen, ACT_NONE);
    if (cfg_.iso.empty()) add(L"ISO PENDENTE", kAmber, ACT_NONE);
    else if (lastIso_.valid) add(L"ISO OK · " + lastIso_.serial, kGreen, ACT_NONE);
    else add(L"ISO INVÁLIDA", 0xFF6B6B, ACT_NONE);
    add(L"TEMPO DE JOGO: " + playTimeLabel(), kGold, ACT_NONE);
    add(L"SAVES: " + formatBytes(savesBytes_), 0x8E9AAB, ACT_NONE);
    const std::wstring gh = L"GITHUB  ↗";
    const float gw = 22.0f + p.width(*fBadge_, gh) + 12.0f;
    out.push_back(Badge{kPanelR - gw, kFooterBadgeY, gw, kFooterBadgeH, gh, kSteelHi, ACT_OPEN_REPO_BADGE});
    return out;
}

void App::buildHots(gd::Graphics& g) {
    hots_.clear();
    auto add = [&](int act, float x, float y, float w, float h) { hots_.push_back(Hot{act, x, y, w, h}); };
    add(ACT_MINIMIZE, kW - 132, 0, 44, kTitleH);
    add(ACT_MAXIMIZE, kW - 88, 0, 44, kTitleH);
    add(ACT_CLOSE, kW - 44, 0, 44, kTitleH);

    if (!buildRunning_) add(ACT_PLAY, kPlayX, kBtnY, kPlayW, kBtnH);
    if (buildRunning_) add(ACT_CANCEL_BUILD, kBuildX, kBtnY, kBuildW, kBtnH);
    else if (!gameRunning_) add(ACT_BUILD, kBuildX, kBtnY, kBuildW, kBtnH);

    if (!buildRunning_ && !gameRunning_) {
        add(ACT_BROWSE_ISO, 335, 702, 128, 34);
        add(ACT_DETECT_ISO, 470, 702, 72, 34);
    }

    add(ACT_TOGGLE_FAST, 596, 166, 194, 44);
    add(ACT_TOGGLE_PC, 801, 166, 194, 44);
    add(ACT_TOGGLE_XBOX, 1006, 166, 194, 44);
    for (int i = 0; i < CB_COUNT; ++i) {
        const gd::RectF r = comboRect(i);
        add(ACT_COMBO_BASE + i, r.X, r.Y, r.Width, r.Height);
    }
    add(ACT_TOGGLE_WIDE, 596, 370, 194, 32);
    add(ACT_TOGGLE_FULL, 801, 370, 194, 32);
    add(ACT_TOGGLE_MUSIC, 1006, 370, 194, 32);

    if (cfg_.music && musicCount_.load() > 1) {
        add(ACT_TRACK_PREV, 1104, 466, 26, 30);
        add(ACT_TRACK_NEXT, 1170, 466, 26, 30);
    }

    const UpdateRow ur = updateRowLayout(g);
    add(ACT_TOGGLE_AUTO_UPDATE, ur.swX - 2, 606, 34 + 8 + ur.labelW + 6, 26);
    if (!updateChecking_) add(ACT_CHECK_UPDATE, ur.btn.X, ur.btn.Y, ur.btn.Width, ur.btn.Height);
    add(ACT_OPEN_REPO, ur.linkX - 6, 604, ur.linkW + 12, 30);
    add(ACT_OPEN_LOGS, kInnerR - 82, 772, 86, 22);

    const std::vector<Badge> badges = badgeLayout(g);
    for (const Badge& b : badges)
        if (b.act != ACT_NONE) add(b.act, b.x, b.y, b.w, b.h);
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
        case CB_SKILL: cfg_.skillPoints = _wtoi(value.c_str()); break;
        default: return;
    }
    normalizeConfig(cfg_);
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
    const float w = std::max(cr.Width, 160.0f);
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

    // Fundo: aço escuro com brilho frio no topo direito e um leve calor vermelho na base.
    {
        gd::LinearGradientBrush bg(gd::RectF(0, 0, kW, kH), col(0x0C0F14), col(0x080A0E), gd::LinearGradientModeVertical);
        fillRect(g, &bg, 0, 0, kW, kH);
        gd::LinearGradientBrush glow(gd::RectF(580, kTitleH, 660, 430), col(0x243144, 120), col(0x243144, 0), gd::LinearGradientModeVertical);
        fillRect(g, &glow, 580, kTitleH, 660, 430);
        gd::LinearGradientBrush warm(gd::RectF(0, 600, 680, 260), col(0x7A1118, 0), col(0x7A1118, 48), gd::LinearGradientModeVertical);
        fillRect(g, &warm, 0, 600, 680, 260);
    }

    drawTitleBar(g, p);
    drawHeader(g, p);
    drawHero(g, p);
    drawCardOptim(g, p);
    drawCardExtras(g, p);
    drawCardUpdates(g, p);
    drawFooterActivity(g, p);
    drawFooterBadges(g, p);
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

void App::drawTitleBar(gd::Graphics& g, Painter& p) {
    gd::SolidBrush bg(col(0x07090C));
    fillRect(g, &bg, 0, 0, kW, kTitleH);
    if (iconBmp_) g.DrawImage(iconBmp_.get(), gd::RectF(14, 10, 16, 16));
    const float cy = kTitleH / 2.0f;
    p.textMid(38, cy, *fTitleBar_, col(0xCBD3DE), L"10,000 BULLETS - PC RECOMPILATION");
    const float tw = p.width(*fTitleBar_, L"10,000 BULLETS - PC RECOMPILATION");
    p.textMid(38 + tw + 12, cy + 0.3f, *fCapMini_, col(kFaint), L"v" + std::wstring(kLauncherVersion));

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

void App::drawHeader(gd::Graphics& g, Painter& p) {
    gd::LinearGradientBrush hb(gd::RectF(0, kHeaderY, kW, kHeaderH), col(0x12161C), col(0x0B0E12), gd::LinearGradientModeVertical);
    fillRect(g, &hb, 0, kHeaderY, kW, kHeaderH);
    gd::Pen hsep(col(0x242B35), 1.0f);
    g.DrawLine(&hsep, 0.0f, kHeaderY + kHeaderH - 0.5f, kW, kHeaderY + kHeaderH - 0.5f);
    {
        gd::LinearGradientBrush accent(gd::RectF(24, kHeaderY + kHeaderH - 3.4f, 96, 2.4f), col(kRedHi, 230), col(kRedHi, 0), gd::LinearGradientModeHorizontal);
        fillRect(g, &accent, 24, kHeaderY + kHeaderH - 3.4f, 96, 2.4f);
    }

    // Logotipo em duas linhas (arte tipográfica própria, sem arte oficial do jogo)
    p.text(30.0f, 38.5f, *fLogo_, col(kText), L"10.000");
    p.text(30.0f, 63.5f, *fLogo_, col(kText), L"BULLETS");
    const float logoW = std::max(p.width(*fLogo_, L"10.000"), p.width(*fLogo_, L"BULLETS"));

    // Selo vermelho "PC RECOMPILATION vX"
    const std::wstring seal = L"PC RECOMPILATION  v" + std::wstring(kLauncherVersion);
    const float sealW = p.width(*fSeal_, seal) + 22.0f;
    const float sealX = 30.0f + logoW + 18.0f, sealY = 65.0f, sealH = 21.0f;
    fillChamferGrad(g, sealX, sealY, sealW, sealH, 4.0f, col(0xE4363C), col(0xA8161D));
    strokeChamfer(g, sealX, sealY, sealW, sealH, 4.0f, col(0xFF7A7E, 95), 1.0f);
    p.textCentered(sealX + sealW / 2.0f, sealY + sealH / 2.0f, *fSeal_, col(0xFFFFFF), seal);

    // Divisor e informações de estado
    const float divX = sealX + sealW + 24.0f;
    gd::Pen div(col(0x28303B), 1.0f);
    g.DrawLine(&div, divX, 51.0f, divX, 103.0f);
    const float infoX = divX + 20.0f;
    {
        const std::wstring pre = L"ÚLTIMA JOGADA: ";
        p.textMid(infoX, 60.0f, *fHeaderSmall_, col(kMuted), pre);
        const float pw = p.width(*fHeaderSmall_, pre);
        const std::wstring val = lastPlayedValue();
        p.textMid(infoX + pw + 3.0f, 60.0f, *fHeaderValue_, col(cfg_.lastPlayed > 0 ? kText : kTextDim), val);
    }
    {
        unsigned sc = kMuted;
        if (updateChecking_) sc = 0x9FB6D6;
        else if (updateAvailable_) sc = kAmber;
        else if (updateFailed_) sc = 0xFF7B7F;
        else if (updateOk_) sc = kGreen;
        gd::SolidBrush dot(col(sc));
        g.FillEllipse(&dot, infoX - 1.0f, 78.9f, 6.0f, 6.0f);
        const float maxW = std::max(80.0f, kBuildX - 16.0f - (infoX + 13.0f));
        p.textMid(infoX + 13.0f, 82.0f, *fVersion_, col(sc), p.fit(*fVersion_, updateStateLabel(), maxW));
    }

    // Botão principal: JOGAR / ENCERRAR JOGO / COMPILANDO…
    {
        const float x = kPlayX, y = kBtnY, w = kPlayW, h = kBtnH;
        if (buildRunning_) {
            fillChamferGrad(g, x, y, w, h, 10.0f, col(0x1D232C), col(0x11151A));
            strokeChamfer(g, x, y, w, h, 10.0f, col(0x343D49), 1.1f);
            const int dots = animTick_ % 4;
            const std::wstring label = L"COMPILANDO" + std::wstring((size_t)dots, L'.');
            p.textCentered(x + w / 2.0f, y + h / 2.0f - 2.0f, *fBtnMid_, col(0xB4BECC), label);
            const float frac = (float)((animTick_ % 24) + 1) / 24.0f;
            fillRound(g, x + 16.0f, y + h - 11.0f, w - 32.0f, 3.0f, 1.5f, col(0x262E39));
            fillRound(g, x + 16.0f, y + h - 11.0f, (w - 32.0f) * frac, 3.0f, 1.5f, col(kRedHi));
        } else {
            const bool hov = hover_ == ACT_PLAY && pressed_ != ACT_PLAY;
            const bool prs = pressed_ == ACT_PLAY;
            if (hov) fillChamfer(g, x - 2.0f, y - 1.0f, w + 4.0f, h + 3.0f, 11.0f, col(kRedHi, 34));
            fillChamfer(g, x + 1.0f, y + 3.0f, w, h, 10.0f, col(0x000000, 110));
            const gd::Color c1 = prs ? col(0xB01A21) : hov ? col(0xF34B50) : col(0xE23239);
            const gd::Color c2 = prs ? col(0x7E1118) : hov ? col(0xC01E25) : col(0xB21820);
            fillChamferGrad(g, x, y, w, h, 10.0f, c1, c2);
            gd::Pen hl(col(0xFFFFFF, prs ? 26 : 62), 1.0f);
            g.DrawLine(&hl, x + 13.0f, y + 1.7f, x + w - 13.0f, y + 1.7f);
            strokeChamfer(g, x, y, w, h, 10.0f, col(hov ? 0xFFB0B3 : 0xFF7E82, 130), 1.2f);
            strokeChamferInset(g, x, y, w, h, 10.0f, 3.0f, col(0x4A0C10, 90), 1.0f);

            const bool red = gameRunning_;
            const std::wstring label = red ? L"ENCERRAR JOGO" : L"JOGAR";
            const float tw = p.width(*fBtnBig_, label);
            const float iconW = 12.0f, gap = 9.0f;
            const float total = iconW + gap + tw;
            const float sx = x + (w - total) / 2.0f, cy = y + h / 2.0f;
            if (red) {
                fillRound(g, sx, cy - 5.5f, 11.0f, 11.0f, 2.0f, col(0xFFFFFF));
            } else {
                gd::PointF tri[3] = {gd::PointF(sx + 1.0f, cy - 7.0f), gd::PointF(sx + 12.0f, cy), gd::PointF(sx + 1.0f, cy + 7.0f)};
                gd::SolidBrush wb(col(0xFFFFFF));
                g.FillPolygon(&wb, tri, 3);
            }
            p.textMid(sx + iconW + gap, cy, *fBtnBig_, col(0xFFFFFF), label);
        }
    }

    // Botão secundário: PREPARAR PORT / CANCELAR
    {
        const float x = kBuildX, y = kBtnY, w = kBuildW, h = kBtnH;
        const float cx = x + w / 2.0f;
        if (buildRunning_) {
            const bool hov = hover_ == ACT_CANCEL_BUILD && pressed_ != ACT_CANCEL_BUILD;
            const bool prs = pressed_ == ACT_CANCEL_BUILD;
            fillChamferGrad(g, x, y, w, h, 9.0f, col(prs ? 0x2A1418 : hov ? 0x411C21 : 0x30181C), col(0x1C0F12));
            strokeChamfer(g, x, y, w, h, 9.0f, col(hov ? 0xA55156 : 0x6C3339), 1.1f);
            p.textCentered(cx, y + h / 2.0f, *fBtnMid_, col(0xFF8D91), L"CANCELAR");
        } else {
            const bool enabled = !gameRunning_;
            const bool hov = enabled && hover_ == ACT_BUILD && pressed_ != ACT_BUILD;
            const bool prs = enabled && pressed_ == ACT_BUILD;
            fillChamferGrad(g, x, y, w, h, 9.0f,
                            col(prs ? 0x151B23 : hov ? 0x242E3B : 0x1B222C),
                            col(prs ? 0x0E1217 : hov ? 0x171E27 : 0x11161D));
            strokeChamfer(g, x, y, w, h, 9.0f, col(enabled ? (hov ? 0x5F6E84 : 0x3C4654) : 0x252D37), 1.1f);
            p.textCentered(cx, y + 21.0f, *fBtnMid_, col(enabled ? kText : 0x5F6B7A), L"PREPARAR PORT");
            p.textCentered(cx, y + 40.0f, *fBtnSub_, col(enabled ? kMuted : 0x4C5765), enabled ? L"compilar da ISO" : L"indisponível em jogo");
        }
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
    drawIcon(g, icon, x + 21.0f, y + 15.0f, col(0xBAC4D1));
    p.textMid(x + 36.0f, y + 15.0f, *fCardTitle_, col(kText), title);
    const float tw = p.width(*fCardTitle_, title);
    const float ulW = std::min(tw + 70.0f, 170.0f);
    {
        gd::LinearGradientBrush ul(gd::RectF(x + 36.0f, y + 26.4f, ulW, 2.0f), col(kRedHi, 235), col(kRedHi, 0), gd::LinearGradientModeHorizontal);
        fillRect(g, &ul, x + 36.0f, y + 26.4f, ulW, 2.0f);
    }
    if (!tag.empty()) {
        p.textRight(x + w - 14.0f, y + 15.0f - p.height(*fCardTag_) / 2.0f, *fCardTag_, col(kMuted), tag);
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

void App::drawHero(gd::Graphics& g, Painter& p) {
    const float x = kHeroX, y = kHeroY, w = kHeroW, h = kHeroH;
    fillChamfer(g, x + 2.0f, y + 4.0f, w, h, 10.0f, col(0x000000, 95));
    gd::GraphicsPath clip;
    makeChamfer(clip, x, y, w, h, 10.0f);
    const gd::GraphicsState st = g.Save();
    g.SetClip(&clip, gd::CombineModeReplace);
    {
        gd::LinearGradientBrush bg(gd::RectF(x, y, w, h), col(0x232A34), col(0x080A0E), gd::LinearGradientModeVertical);
        fillRect(g, &bg, x, y, w, h);
        if (hero_) {
            // Arte do painel (launcher\art\hero.png, 2x): a arte do jogo inteira centralizada no
            // quadro, com margens escuras lisas e a base em degradê para o bloco de controles.
            g.DrawImage(hero_.get(), gd::RectF(x, y, w, h));
        }
    }
    g.Restore(st);
    strokeChamfer(g, x, y, w, h, 10.0f, col(0x3C4552), 1.3f);
    strokeChamferInset(g, x, y, w, h, 10.0f, 3.2f, col(0x1A2028), 1.0f);
    gd::Pen hl(col(0xFFFFFF, 24), 1.0f);
    g.DrawLine(&hl, x + 12.0f, y + 1.3f, x + w - 12.0f, y + 1.3f);

    // A arte (293x633) fica centralizada em 540x634 -> margens laterais de 123,5 px (sem selo/nome).
    const float colX = x + 22.0f;
    const float rightEdge = x + w - 22.0f;

    // Bloco inferior (sobre a base em degradê): status + validação na primeira linha, caminho + botões na segunda.
    std::wstring pill;
    gd::Color pbg, pbd, pfg;
    if (cfg_.iso.empty()) {
        pill = L"AGUARDANDO ISO"; pbg = col(kAmber, 26); pbd = col(kAmber, 115); pfg = col(kAmber);
    } else if (!lastIso_.valid) {
        pill = L"ISO INVÁLIDA"; pbg = col(0xFF7B7F, 28); pbd = col(0xFF7B7F, 120); pfg = col(0xFF7B7F);
    } else if (runnerReady_) {
        pill = L"PORT PRONTO"; pbg = col(kGreen, 28); pbd = col(kGreen, 120); pfg = col(kGreen);
    } else {
        pill = L"PORT NÃO COMPILADO"; pbg = col(0xFF7B7F, 28); pbd = col(0xFF7B7F, 120); pfg = col(0xFF8A8E);
    }
    const float pillY = y + 536.0f, pillH = 22.0f;
    const float pw = p.width(*fPill_, pill) + 22.0f;
    fillChamfer(g, colX, pillY, pw, pillH, 4.0f, pbg);
    strokeChamfer(g, colX, pillY, pw, pillH, 4.0f, pbd, 1.0f);
    p.textCentered(colX + pw / 2.0f, pillY + pillH / 2.0f, *fPill_, pfg, pill);

    std::wstring isoLine;
    gd::Color isoCol = col(kMuted);
    if (cfg_.iso.empty()) {
        isoLine = L"Escolha o arquivo .iso do jogo (PAL, SLES-53481).";
    } else if (lastIso_.valid) {
        isoLine = L"ISO válida  ·  PAL  ·  " + formatBytes(lastIso_.sizeBytes);
        isoCol = col(kGreen);
    } else {
        isoLine = lastIso_.error.empty() ? L"ISO inválida." : lastIso_.error;
        isoCol = col(0xFF7B7F);
    }
    const float statusX = colX + pw + 10.0f;
    p.textMid(statusX, pillY + pillH / 2.0f, *fIsoStatus_, isoCol,
              p.fit(*fIsoStatus_, isoLine, std::max(0.0f, rightEdge - statusX)));

    const float browseX = x + 311.0f, detectX = x + 446.0f, btnY = y + 574.0f, btnH = 34.0f;
    const float pathMaxW = browseX - 12.0f - colX;
    if (cfg_.iso.empty()) {
        p.text(colX, y + 583.0f, *fPath_, col(kTextDim), L"Nenhuma ISO selecionada");
    } else {
        p.text(colX, y + 583.0f, *fPath_, col(kText), p.fit(*fPath_, cfg_.iso, pathMaxW));
    }

    const bool isoEnabled = !buildRunning_ && !gameRunning_;
    drawSteelButton(g, p, browseX, btnY, 128.0f, btnH, L"Escolher ISO…", ACT_BROWSE_ISO, isoEnabled);
    drawSteelButton(g, p, detectX, btnY, 72.0f, btnH, L"Detectar", ACT_DETECT_ISO, isoEnabled);
}

void App::drawCardOptim(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kPanelX, kCard1Y, kPanelW, kCard1H, L"OTIMIZAÇÕES & FLUIDEZ", L"APLICADO AO JOGO", 0);
    drawToggleTile(g, p, 596, 166, 194, 44, L"Carregamento rápido", L"Menos espera nas telas", cfg_.fastLoad, ACT_TOGGLE_FAST);
    drawToggleTile(g, p, 801, 166, 194, 44, L"Modo PC", L"Textos e saves com nome PC", cfg_.pcMode, ACT_TOGGLE_PC);
    drawToggleTile(g, p, 1006, 166, 194, 44, L"Botões Xbox", L"Prompts com botões Xbox", cfg_.xboxButtons, ACT_TOGGLE_XBOX);

    struct Def { int id; const wchar_t* label; };
    static const Def defs[] = {
        {CB_RENDERER, L"RENDERIZADOR"},
        {CB_SCALE, L"ESCALA INTERNA"},
        {CB_LOOK, L"QUALIDADE DA IMAGEM"},
        {CB_SHARP2D, L"NITIDEZ DOS GRÁFICOS 2D"},
        {CB_PRESENT, L"APRESENTAÇÃO (V-SYNC)"},
        {CB_DEINT, L"DESENTRELAÇAMENTO"},
    };
    for (const Def& d : defs) {
        const gd::RectF r = comboRect(d.id);
        p.text(r.X + 1.0f, r.Y - 13.6f, *fFieldLabel_, col(0x8B97A7), d.label);
        drawCombo(g, p, d.id, r.X, r.Y, r.Width, r.Height);
    }

    drawToggleTile(g, p, 596, 370, 194, 32, L"Widescreen 16:9", L"", cfg_.widescreen, ACT_TOGGLE_WIDE);
    drawToggleTile(g, p, 801, 370, 194, 32, L"Tela cheia", L"", cfg_.fullscreen, ACT_TOGGLE_FULL);
    drawToggleTile(g, p, 1006, 370, 194, 32, L"Música do launcher", L"", cfg_.music, ACT_TOGGLE_MUSIC);
}

void App::drawCardExtras(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kPanelX, kCard2Y, kPanelW, kCard2H, L"EXTRAS & PROGRESSO", L"MODS & MÚSICA", 1);

    // Pontos de habilidade (mod)
    p.text(kInnerL + 1.0f, 452.6f, *fFieldLabel_, col(0x8B97A7), L"PONTOS DE HABILIDADE (MOD)");
    drawCombo(g, p, CB_SKILL, kInnerL, 466, 132, 30);
    {
        const float tx = kInnerL + 132.0f + 14.0f; // 742
        p.text(tx, 463.8f, *fBodyBold_, col(kText), L"Pontos de habilidade");
        std::wstring sub;
        if (cfg_.skillPoints > 0) sub = L"+" + fmtInt(cfg_.skillPoints) + L" para cada personagem";
        else sub = L"Mod de pontos desativado";
        p.text(tx, 482.0f, *fSmall_, col(kMuted), p.fit(*fSmall_, sub, kInnerR - 300.0f - tx));
    }

    // Música do launcher: faixa atual (padrão "Junk! Junk! Junk!", extraída da ISO)
    const int total = musicCount_.load();
    const int idx = total > 0 ? std::clamp(cfg_.musicTrack, 0, total - 1) : std::clamp(cfg_.musicTrack, 0, kMusicTrackCount - 1);
    {
        std::wstring lab = L"MÚSICA DO LAUNCHER  ·  FAIXA " + std::to_wstring(idx + 1) + L" DE " +
                           (total > 0 ? std::to_wstring(total) : std::to_wstring(kMusicTrackCount));
        p.text(kCol2X + 1.0f, 452.6f, *fFieldLabel_, col(0x8B97A7), p.fit(*fFieldLabel_, lab, 252.0f));
        std::wstring title = musicTrackTitle(idx);
        if (title.empty()) title = L"Faixa " + std::to_wstring(idx + 1);
        const bool on = cfg_.music;
        p.text(kCol2X, 463.8f, *fTrack_, col(on ? kText : kTextDim), p.fit(*fTrack_, title, 188.0f));
        std::wstring sub;
        if (!on) sub = L"Música desligada";
        else if (total == 0) sub = (cfg_.iso.empty() || !lastIso_.valid) ? L"Aguardando ISO para tocar" : L"Preparando faixa…";
        else if (musicPlaying_ == idx) sub = L"Tocando no launcher · em loop";
        else sub = L"Preparando faixa…";
        p.text(kCol2X, 482.0f, *fSmall_, col(kMuted), p.fit(*fSmall_, sub, 188.0f));

        const bool canTrack = on && total > 1;
        drawNavButton(g, 1104, 466, 26, 30, -1, canTrack, ACT_TRACK_PREV);
        drawNavButton(g, 1170, 466, 26, 30, +1, canTrack, ACT_TRACK_NEXT);
        std::wstring num;
        if (total > 0) num = std::to_wstring(idx + 1) + L" / " + std::to_wstring(total);
        else num = on ? L"…" : L"—";
        p.textCentered(1150.0f, 481.0f, *fNav_, col(canTrack ? kText : kFaint), num);
    }
}

void App::drawCardUpdates(gd::Graphics& g, Painter& p) {
    drawCard(g, p, kPanelX, kCard3Y, kPanelW, kCard3H, L"GITHUB UPDATES & COMUNIDADE", L"REPO: 10000-Bullets-Recomp-PC", 2);

    p.text(kInnerL, 559.5f, *fBodyBold_, col(kText), L"VERSÃO " + std::wstring(kLauncherVersion) + L" · BETA");
    {
        gd::Color stc = col(kTextDim);
        if (updateChecking_) stc = col(0x9FB6D6);
        else if (updateAvailable_) stc = col(kAmber);
        else if (updateFailed_) stc = col(0xFF8A8E);
        else if (updateOk_) stc = col(0x9EDDB4);
        p.text(kInnerL, 579.2f, *fBody_, stc, p.fit(*fBody_, updateStatusText(), kInnerR - kInnerL - 2.0f));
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
                       p.fit(*fUpdateBtn_, updateButtonLabel(), b.Width - 14.0f));
    } else {
        const bool hov = hover_ == ACT_CHECK_UPDATE && pressed_ != ACT_CHECK_UPDATE;
        const bool prs = pressed_ == ACT_CHECK_UPDATE;
        fillChamferGrad(g, b.X, b.Y, b.Width, b.Height, 5.0f,
                        col(prs ? 0x19202A : hov ? 0x2A3544 : 0x202833),
                        col(prs ? 0x11161D : hov ? 0x1A222C : 0x141A22));
        strokeChamfer(g, b.X, b.Y, b.Width, b.Height, 5.0f, col(hov ? 0x69788F : 0x3C4755), 1.0f);
        p.textCentered(b.X + b.Width / 2.0f, b.Y + b.Height / 2.0f, *fUpdateBtn_, col(0xE9EEF5), updateButtonLabel());
    }

    drawSwitch(g, ur.swX, 610.0f, cfg_.autoUpdate);
    p.textMid(ur.labelX, 619.0f, *fSmall_, col(hover_ == ACT_TOGGLE_AUTO_UPDATE ? kText : kTextDim), L"Atualizações automáticas");
    {
        const std::wstring link = L"Abrir no GitHub ↗";
        const bool hovLink = hover_ == ACT_OPEN_REPO;
        p.text(ur.linkX, 619.0f - p.height(*fLink_) / 2.0f, *fLink_, col(hovLink ? 0xFFFFFF : 0xD5DCE5), link);
        if (hovLink) {
            gd::Pen ul(col(kRedHi), 1.0f);
            g.DrawLine(&ul, ur.linkX, 634.5f, ur.linkX + ur.linkW, 634.5f);
        }
    }

    p.text(kInnerL, 644.5f, *fCapMini_, col(0x8B97A7), L"NOVIDADES");
    static const wchar_t* const notes[5] = {
        L"• Música “Junk! Junk! Junk!” (faixa 3) sem chiado",
        L"• Build do port corrigido (PREPARAR PORT → JOGAR)",
        L"• Novo visual PC Recompilation em aço e vermelho",
        L"• Tempo de jogo, última jogada e pontos de habilidade",
        L"• Updater e releases direto pelo GitHub",
    };
    float ny = 661.0f;
    for (int i = 0; i < 5; ++i, ny += 16.6f) {
        p.text(kInnerL, ny, *fBullet_, col(i == 0 ? 0xE4EAF1 : kTextDim), p.fit(*fBullet_, notes[i], kInnerR - kInnerL - 2.0f));
    }
}

void App::drawFooterActivity(gd::Graphics& g, Painter& p) {
    fillChamfer(g, 24.0f, kFooterActY, 1192.0f, kFooterActH, 6.0f, col(0x0E1218));
    strokeChamfer(g, 24.0f, kFooterActY, 1192.0f, kFooterActH, 6.0f, col(0x28313C), 1.0f);
    fillRound(g, 34.0f, 779.2f, 3.0f, 18.0f, 1.5f, col(kRedHi));

    const std::wstring link = L"Abrir logs";
    const float lw = p.width(*fLink_, link);
    const bool hovLink = hover_ == ACT_OPEN_LOGS;
    p.text(kInnerR - lw, 773.6f, *fLink_, col(hovLink ? 0xFFFFFF : 0xD5DCE5), link);
    if (hovLink) {
        gd::Pen ul(col(kRedHi), 1.0f);
        g.DrawLine(&ul, kInnerR - lw, 786.2f, kInnerR, 786.2f);
    }

    p.textMid(46.0f, 780.2f, *fCapMini_, col(0x8B97A7), L"ATIVIDADE");
    const float tagW = p.width(*fCapMini_, L"ATIVIDADE");
    const float stX = 46.0f + tagW + 14.0f;
    const float stMax = (kInnerR - lw - 20.0f) - stX;
    p.textMid(stX, 780.2f, *fAct_, col(0xD8DFE8), p.fit(*fAct_, status_, stMax));

    std::wstring lastLog = logLines_.empty() ? L"Sem atividade ainda." : logLines_.back();
    p.text(46.0f, 787.8f, *fMono_, col(logLines_.empty() ? kFaint : 0x8E9BAA), p.fit(*fMono_, lastLog, kInnerR - 46.0f - 8.0f));
}

void App::drawFooterBadges(gd::Graphics& g, Painter& p) {
    const std::vector<Badge> badges = badgeLayout(g);
    for (const Badge& b : badges) {
        const bool hov = b.act != ACT_NONE && hover_ == b.act;
        fillChamfer(g, b.x, b.y, b.w, b.h, 5.0f, col(hov ? 0x1B222C : 0x0E1218));
        strokeChamfer(g, b.x, b.y, b.w, b.h, 5.0f, col(hov ? 0x617088 : 0x28313C), 1.0f);
        gd::SolidBrush dot(col(b.dot));
        g.FillEllipse(&dot, b.x + 9.5f, b.y + b.h / 2.0f - 2.75f, 5.5f, 5.5f);
        p.textMid(b.x + 21.0f, b.y + b.h / 2.0f, *fBadge_, col(hov ? kText : 0xD2DAE4), b.text);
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
    if (lastIso_.valid) return L"Clique em PREPARAR PORT para compilar o jogo a partir da ISO.";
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
        openCombo(act - ACT_COMBO_BASE);
        return;
    }
    switch (act) {
        case ACT_CLOSE: PostMessageW(hwnd_, WM_CLOSE, 0, 0); break;
        case ACT_MINIMIZE: ShowWindow(hwnd_, SW_MINIMIZE); break;
        case ACT_MAXIMIZE: toggleMaximize(); break;
        case ACT_BROWSE_ISO: onBrowseIso(); break;
        case ACT_DETECT_ISO: onDetectIso(); break;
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
        case ACT_OPEN_REPO:
        case ACT_OPEN_REPO_BADGE: {
            const std::wstring url = L"https://github.com/" + std::wstring(kGithubRepo);
            logLine(L"Abrindo GitHub: " + url);
            openPath(url);
            break;
        }
        case ACT_PLAY:
            if (gameRunning_) stopGame(); else startGame();
            break;
        case ACT_BUILD: startBuild(false); break;
        case ACT_CANCEL_BUILD: cancelBuild(); break;
        case ACT_OPEN_LOGS: openLogsFolder(); break;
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
    //  - Botões Xbox: sincroniza pack\xbox -> saves\texpack.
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
    if (cfg_.xboxButtons) {
        std::wstring xerr;
        if (!syncXboxPack(p, &xerr)) logLine(L"Botões Xbox: " + xerr);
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
