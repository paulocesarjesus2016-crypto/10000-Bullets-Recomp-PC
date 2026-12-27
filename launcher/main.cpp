// BulletsRecomp - janela do launcher (Win32/C++).
#include "core.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

#ifndef PBS_MARQUEE
#define PBS_MARQUEE 0x08
#endif
#ifndef PBM_SETMARQUEE
#define PBM_SETMARQUEE (WM_USER + 10)
#endif

namespace {

using namespace br;

// ---------------------------------------------------------------------------
// IDs dos controles
// ---------------------------------------------------------------------------
enum : int {
    IDI_APP_ICON = 101,

    IDC_TABS = 100, IDC_TITLE, IDC_SUBTITLE,

    // Aba Início
    IDC_LBL_ISO = 1000, IDC_ISO_EDIT, IDC_ISO_BROWSE, IDC_ISO_DETECT, IDC_ISO_STATUS, IDC_RUNNER_STATUS,
    IDC_BTN_PLAY, IDC_BTN_BUILD, IDC_BTN_CANCEL, IDC_PROGRESS, IDC_STATUS_HOME, IDC_LBL_ACTIVITY, IDC_LOG_HOME,

    // Aba Configurações
    IDC_CFG_GRP_VIDEO = 2000, IDC_CFG_LBL_RENDERER, IDC_CFG_RENDERER, IDC_CFG_LBL_SCALE, IDC_CFG_SCALE,
    IDC_CFG_LBL_LOOK, IDC_CFG_LOOK, IDC_CFG_LBL_SHARP2D, IDC_CFG_SHARP2D, IDC_CFG_LBL_DEINT, IDC_CFG_DEINT,
    IDC_CFG_LBL_PRESENT, IDC_CFG_PRESENT, IDC_CFG_FULLSCREEN, IDC_CFG_WIDESCREEN,
    IDC_CFG_GRP_AUDIO, IDC_CFG_LBL_VOLUME, IDC_CFG_VOLUME, IDC_CFG_VOLUME_LBL, IDC_CFG_MUTE, IDC_CFG_MUTE_BG,
    IDC_CFG_GRP_ADV, IDC_CFG_LBL_RUNAHEAD, IDC_CFG_RUNAHEAD, IDC_CFG_LBL_EESPEED, IDC_CFG_EESPEED, IDC_CFG_LBL_LANG, IDC_CFG_LANG,
    IDC_CFG_GRP_FILES, IDC_CFG_SAVE, IDC_CFG_OPEN_KEYS, IDC_CFG_RESET, IDC_CFG_HINT, IDC_CFG_CONFIRM,

    // Aba Logs
    IDC_LOGS_LABEL = 3000, IDC_LOGS_EDIT, IDC_LOGS_OPEN_DIR, IDC_LOGS_OPEN_GAME, IDC_LOGS_CLEAR,

    // Aba Sobre
    IDC_ABOUT_EDIT = 4000,
};

constexpr UINT WM_APP_LOG = WM_APP + 1;
constexpr UINT WM_APP_BUILD_DONE = WM_APP + 2;
constexpr UINT WM_APP_GAME_DONE = WM_APP + 3;

struct Option {
    const wchar_t* label;
    const wchar_t* value;
};
template <std::size_t N>
constexpr int countOf(const Option (&)[N]) { return (int)N; }

const Option kRenderers[] = {
    {L"Clássico (renderer próprio)", L"classic"},
    {L"PCSX2 GS (mais preciso)", L"pcsx2"},
};
const Option kLooks[] = {
    {L"Crisp (pixel puro)", L"crisp"},
    {L"Crisp + bordas suaves", L"crisp_edges"},
    {L"Soft (suavizado)", L"soft"},
    {L"Soft + bordas suaves", L"soft_edges"},
    {L"Sharp (nítido)", L"sharp"},
    {L"Sharp + bordas suaves", L"sharp_edges"},
};
const Option kSharp2d[] = {
    {L"Soft", L"soft"},
    {L"Sharp (padrão)", L"sharp"},
    {L"Sharpest (mais nítido)", L"sharpest"},
};
const Option kDeinterlace[] = {
    {L"Automático (padrão)", L"auto"},
    {L"Desligado (off)", L"off"},
    {L"Blend (suave)", L"blend"},
};
const Option kPresent[] = {
    {L"Automático (padrão)", L"auto"},
    {L"FIFO (VSync)", L"fifo"},
    {L"Mailbox", L"mailbox"},
    {L"Immediate (menor latência)", L"immediate"},
};
const Option kRunAhead[] = {
    {L"Desligado (padrão)", L"0"},
    {L"1 quadro", L"1"},
    {L"2 quadros", L"2"},
};
const Option kEeSpeeds[] = {
    {L"100% (padrão)", L"100"},
    {L"125%", L"125"},
    {L"150%", L"150"},
    {L"175%", L"175"},
    {L"200%", L"200"},
    {L"250%", L"250"},
    {L"300%", L"300"},
    {L"350%", L"350"},
    {L"400% (máximo)", L"400"},
};
const Option kLanguages[] = {
    {L"Automático (menu do jogo)", L"auto"},
    {L"English", L"en"},
    {L"Français", L"fr"},
    {L"Deutsch", L"de"},
    {L"Italiano", L"it"},
    {L"Español", L"es"},
};

std::string utf8Of(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring windowText(HWND h) {
    if (!h) return L"";
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring s((size_t)len + 1, L'\0');
    int got = GetWindowTextW(h, s.data(), len + 1);
    s.resize((size_t)(got > 0 ? got : 0));
    return s;
}

void fillComboOptions(HWND cb, const Option* opts, int n) {
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < n; ++i) {
        int idx = (int)SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)opts[i].label);
        SendMessageW(cb, CB_SETITEMDATA, idx, (LPARAM)i);
    }
}

void selectComboOption(HWND cb, const Option* opts, int n, const std::wstring& value, int fallback = 0) {
    int sel = fallback;
    for (int i = 0; i < n; ++i) {
        if (value == opts[i].value) { sel = i; break; }
    }
    SendMessageW(cb, CB_SETCURSEL, sel, 0);
}

std::wstring comboOptionValue(HWND cb, const Option* opts, int n, int fallback = 0) {
    int sel = (int)SendMessageW(cb, CB_GETCURSEL, 0, 0);
    if (sel < 0) return opts[fallback].value;
    LRESULT d = SendMessageW(cb, CB_GETITEMDATA, sel, 0);
    if (d == CB_ERR || d < 0 || d >= n) return opts[fallback].value;
    return opts[d].value;
}

std::wstring appTitle() {
    return L"10.000 Bullets — BulletsRecomp Launcher";
}

// ===========================================================================
// App
// ===========================================================================
class App {
public:
    App(HINSTANCE hinst, std::wstring exePath, std::wstring configOverride)
        : hinst_(hinst), exePath_(std::move(exePath)), configPathOverride_(std::move(configOverride)) {}
    ~App();

    bool create(int nCmdShow, std::wstring& error);
    int run();
    HWND hwnd() const { return hwnd_; }

private:
    HINSTANCE hinst_;
    std::wstring exePath_;
    std::wstring configPathOverride_;
    HWND hwnd_ = nullptr;

    int dpi_ = 96;
    double scale_ = 1.0;

    Paths paths_;
    Config cfg_;
    IsoInfo lastIso_;
    bool runnerReady_ = false;

    HFONT fontUi_ = nullptr, fontBold_ = nullptr, fontTitle_ = nullptr, fontSubtitle_ = nullptr, fontMono_ = nullptr, fontPlay_ = nullptr;

    // Controles
    HWND tabs_ = nullptr;
    HWND title_ = nullptr, subtitle_ = nullptr;

    HWND lblIso_ = nullptr, isoEdit_ = nullptr, btnBrowse_ = nullptr, btnDetect_ = nullptr, isoStatus_ = nullptr, runnerStatus_ = nullptr;
    HWND btnPlay_ = nullptr, btnBuild_ = nullptr, btnCancel_ = nullptr, progress_ = nullptr, statusHome_ = nullptr, lblActivity_ = nullptr, logHomeEdit_ = nullptr;

    HWND grpVideo_ = nullptr, lblRenderer_ = nullptr, cbRenderer_ = nullptr, lblScale_ = nullptr, cbScale_ = nullptr;
    HWND lblLook_ = nullptr, cbLook_ = nullptr, lblSharp2d_ = nullptr, cbSharp2d_ = nullptr, lblDeint_ = nullptr, cbDeinterlace_ = nullptr;
    HWND lblPresent_ = nullptr, cbPresent_ = nullptr, chkWidescreen_ = nullptr, chkFullscreen_ = nullptr;
    HWND grpAudio_ = nullptr, lblVolume_ = nullptr, trackVolume_ = nullptr, lblVolumeValue_ = nullptr, chkMute_ = nullptr, chkMuteBg_ = nullptr;
    HWND grpAdv_ = nullptr, lblRunAhead_ = nullptr, cbRunAhead_ = nullptr, lblEeSpeed_ = nullptr, cbEeSpeed_ = nullptr, lblLanguage_ = nullptr, cbLanguage_ = nullptr;
    HWND grpFiles_ = nullptr, btnSave_ = nullptr, btnOpenKeys_ = nullptr, btnReset_ = nullptr, lblHint_ = nullptr, lblConfirm_ = nullptr;

    HWND lblLogs_ = nullptr, logLogsEdit_ = nullptr, btnLogsOpenDir_ = nullptr, btnLogsOpenGame_ = nullptr, btnLogsClear_ = nullptr;
    HWND aboutEdit_ = nullptr;

    std::vector<HWND> pages_[5];  // 0..3 abas, 4 sempre visível
    int activeTab_ = 0;

    std::wstring isoStatusText_, runnerStatusText_, customEeValue_;
    int isoState_ = 0;     // 0 neutro, 1 ok, 2 erro
    int runnerState_ = 0;  // 0 neutro, 1 ok, 2 aviso
    bool suppressIsoChange_ = false;

    // Logs
    std::mutex logMutex_;
    std::vector<std::wstring> pendingOutput_;
    std::atomic<bool> logPosted_{false};
    std::ofstream sessionFile_;
    std::wstring sessionLogPath_;

    // Processos
    std::unique_ptr<ProcessRunner> buildRunner_;
    std::unique_ptr<ProcessRunner> gameRunner_;
    bool buildRunning_ = false;
    bool gameRunning_ = false;
    std::atomic<bool> closing_{false};
    std::wstring lastBuildLog_;

    HICON iconBig_ = nullptr, iconSmall_ = nullptr;

    // Criação / layout
    void createFonts();
    HWND addControl(DWORD exStyle, const wchar_t* cls, const wchar_t* text, DWORD style, int id, int page, HFONT font);
    void createControls();
    void updatePageVisibility();
    void layout();
    void layoutHome(int cl, int ct, int cw, int ch);
    void layoutConfig(int cl, int ct, int cw, int ch);
    void layoutLogs(int cl, int ct, int cw, int ch);
    void layoutAbout(int cl, int ct, int cw, int ch);
    int S(int logical) const { return (int)(logical * scale_ + 0.5); }

    // Config
    void applyConfigToUi(const Config& c);
    Config readUiConfig();
    void fillScaleCombo(int rendererIdx, int want);
    int scaleFromCombo();
    void fillEeSpeedCombo(int selected);
    void updateVolumeLabel();
    void refreshIsoStatus();
    void refreshRunnerStatus();
    void setHomeStatus(const std::wstring& s);
    void setIsoTextAndPersist(const std::wstring& iso);
    void updateControls();
    void showTab(int index);
    void persistConfigQuietly();

    // Ações
    void onBrowseIso();
    void onDetectIso();
    void startBuild();
    void cancelBuild();
    void startGame();
    void stopGame();
    void saveSettings();
    void openKeysIni();
    void resetDefaults();
    void openPath(const std::wstring& path);
    void openLogsFolder();
    void openLatestGameLog();
    std::wstring findLatestGameLog();
    void showAboutText();

    // Log
    void enqueueOutput(const std::wstring& raw);
    void logLine(const std::wstring& text);
    void flushPendingOutput();
    void appendToEdit(HWND edit, const std::wstring& text);

    // Processos / mensagens
    void onBuildDone(int code);
    void onGameDone(int code);
    bool confirmClose();
    void drawPlayButton(const DRAWITEMSTRUCT* dis);

    // WndProc
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handleMessage(UINT msg, WPARAM wp, LPARAM lp);
    LRESULT onCreate();
    void onCommand(int id, int code, HWND ctl);
};

// ---------------------------------------------------------------------------
// Criação de fontes e controles
// ---------------------------------------------------------------------------
void App::createFonts() {
    auto mk = [&](int pt, bool bold, const wchar_t* face) {
        return CreateFontW(-MulDiv(pt, dpi_, 72), 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, face);
    };
    fontUi_ = mk(9, false, L"Segoe UI");
    fontBold_ = mk(9, true, L"Segoe UI");
    fontTitle_ = mk(22, true, L"Segoe UI");
    fontSubtitle_ = mk(10, false, L"Segoe UI");
    fontMono_ = mk(9, false, L"Consolas");
    fontPlay_ = mk(10, true, L"Segoe UI");
}

HWND App::addControl(DWORD exStyle, const wchar_t* cls, const wchar_t* text, DWORD style, int id, int page, HFONT font) {
    HWND h = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, hwnd_, (HMENU)(INT_PTR)id, hinst_, nullptr);
    if (!h) return nullptr;
    if (font) SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
    if (page >= 0 && page < 5) pages_[page].push_back(h);
    return h;
}

void App::createControls() {
    // Cabeçalho e abas (sempre visíveis)
    title_ = addControl(0, L"STATIC", L"10.000 BULLETS", SS_LEFT | SS_NOPREFIX, IDC_TITLE, 4, fontTitle_);
    subtitle_ = addControl(0, L"STATIC", L"Port nativo em C++ para PC  ·  PlayStation 2 PAL (SLES-53481)  ·  BulletsRecomp 1.0.0", SS_LEFT | SS_NOPREFIX, IDC_SUBTITLE, 4, fontSubtitle_);

    tabs_ = addControl(0, WC_TABCONTROLW, L"", TCS_HOTTRACK | WS_CLIPSIBLINGS | WS_TABSTOP, IDC_TABS, 4, fontUi_);
    if (tabs_) {
        const wchar_t* names[4] = {L"Início", L"Configurações", L"Logs", L"Sobre"};
        for (int i = 0; i < 4; ++i) {
            TCITEMW ti{};
            ti.mask = TCIF_TEXT;
            ti.pszText = (LPWSTR)names[i];
            SendMessageW(tabs_, TCM_INSERTITEMW, i, (LPARAM)&ti);
        }
    }

    // ---- Aba Início -------------------------------------------------------
    lblIso_ = addControl(0, L"STATIC", L"ISO do jogo (PlayStation 2 PAL — SLES-53481):", SS_LEFT | SS_NOPREFIX, IDC_LBL_ISO, 0, fontUi_);
    isoEdit_ = addControl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_LEFT | ES_AUTOHSCROLL | WS_TABSTOP, IDC_ISO_EDIT, 0, fontUi_);
    btnBrowse_ = addControl(0, L"BUTTON", L"Procurar...", BS_PUSHBUTTON | WS_TABSTOP, IDC_ISO_BROWSE, 0, fontUi_);
    btnDetect_ = addControl(0, L"BUTTON", L"Detectar ISO", BS_PUSHBUTTON | WS_TABSTOP, IDC_ISO_DETECT, 0, fontUi_);
    isoStatus_ = addControl(0, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, IDC_ISO_STATUS, 0, fontUi_);
    runnerStatus_ = addControl(0, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, IDC_RUNNER_STATUS, 0, fontUi_);
    btnPlay_ = addControl(0, L"BUTTON", L"Jogar", BS_OWNERDRAW | WS_TABSTOP, IDC_BTN_PLAY, 0, fontPlay_);
    btnBuild_ = addControl(0, L"BUTTON", L"Preparar / Compilar", BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_BUILD, 0, fontBold_);
    btnCancel_ = addControl(0, L"BUTTON", L"Cancelar compilação", BS_PUSHBUTTON | WS_TABSTOP, IDC_BTN_CANCEL, 0, fontUi_);
    progress_ = addControl(0, PROGRESS_CLASSW, L"", PBS_MARQUEE, IDC_PROGRESS, 0, fontUi_);
    statusHome_ = addControl(0, L"STATIC", L"Pronto.", SS_LEFT | SS_NOPREFIX, IDC_STATUS_HOME, 0, fontUi_);
    lblActivity_ = addControl(0, L"STATIC", L"Atividade (saída da compilação e do jogo):", SS_LEFT | SS_NOPREFIX, IDC_LBL_ACTIVITY, 0, fontBold_);
    logHomeEdit_ = addControl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, IDC_LOG_HOME, 0, fontMono_);
    SendMessageW(logHomeEdit_, EM_SETLIMITTEXT, 2000000, 0);
    SendMessageW(progress_, PBM_SETMARQUEE, FALSE, 0);

    // ---- Aba Configurações ------------------------------------------------
    grpVideo_ = addControl(0, L"BUTTON", L"Vídeo", BS_GROUPBOX, IDC_CFG_GRP_VIDEO, 1, fontUi_);
    lblRenderer_ = addControl(0, L"STATIC", L"Renderizador:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_RENDERER, 1, fontUi_);
    cbRenderer_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_RENDERER, 1, fontUi_);
    lblScale_ = addControl(0, L"STATIC", L"Escala interna:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_SCALE, 1, fontUi_);
    cbScale_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_SCALE, 1, fontUi_);
    lblLook_ = addControl(0, L"STATIC", L"Aparência da imagem:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_LOOK, 1, fontUi_);
    cbLook_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_LOOK, 1, fontUi_);
    lblSharp2d_ = addControl(0, L"STATIC", L"Nitidez dos gráficos 2D:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_SHARP2D, 1, fontUi_);
    cbSharp2d_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_SHARP2D, 1, fontUi_);
    lblDeint_ = addControl(0, L"STATIC", L"Desentrelaçamento:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_DEINT, 1, fontUi_);
    cbDeinterlace_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_DEINT, 1, fontUi_);
    lblPresent_ = addControl(0, L"STATIC", L"Apresentação / VSync:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_PRESENT, 1, fontUi_);
    cbPresent_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_PRESENT, 1, fontUi_);
    chkFullscreen_ = addControl(0, L"BUTTON", L"Tela cheia (fullscreen)", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_CFG_FULLSCREEN, 1, fontUi_);
    chkWidescreen_ = addControl(0, L"BUTTON", L"Widescreen 16:9", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_CFG_WIDESCREEN, 1, fontUi_);

    grpAudio_ = addControl(0, L"BUTTON", L"Áudio", BS_GROUPBOX, IDC_CFG_GRP_AUDIO, 1, fontUi_);
    lblVolume_ = addControl(0, L"STATIC", L"Volume:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_VOLUME, 1, fontUi_);
    trackVolume_ = addControl(0, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_BOTTOM | TBS_AUTOTICKS | WS_TABSTOP, IDC_CFG_VOLUME, 1, fontUi_);
    lblVolumeValue_ = addControl(0, L"STATIC", L"100%", SS_RIGHT | SS_NOPREFIX, IDC_CFG_VOLUME_LBL, 1, fontBold_);
    SendMessageW(trackVolume_, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(trackVolume_, TBM_SETTICFREQ, 10, 0);
    SendMessageW(trackVolume_, TBM_SETPAGESIZE, 0, 10);
    SendMessageW(trackVolume_, TBM_SETPOS, TRUE, 100);
    chkMute_ = addControl(0, L"BUTTON", L"Silenciar o som", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_CFG_MUTE, 1, fontUi_);
    chkMuteBg_ = addControl(0, L"BUTTON", L"Silenciar quando a janela estiver em segundo plano", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_CFG_MUTE_BG, 1, fontUi_);

    grpAdv_ = addControl(0, L"BUTTON", L"Avançado", BS_GROUPBOX, IDC_CFG_GRP_ADV, 1, fontUi_);
    lblRunAhead_ = addControl(0, L"STATIC", L"Run-ahead:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_RUNAHEAD, 1, fontUi_);
    cbRunAhead_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_RUNAHEAD, 1, fontUi_);
    lblEeSpeed_ = addControl(0, L"STATIC", L"Velocidade do Emotion Engine:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_EESPEED, 1, fontUi_);
    cbEeSpeed_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_EESPEED, 1, fontUi_);
    lblLanguage_ = addControl(0, L"STATIC", L"Idioma dos textos:", SS_LEFT | SS_NOPREFIX, IDC_CFG_LBL_LANG, 1, fontUi_);
    cbLanguage_ = addControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_CFG_LANG, 1, fontUi_);

    grpFiles_ = addControl(0, L"BUTTON", L"Arquivos e configurações", BS_GROUPBOX, IDC_CFG_GRP_FILES, 1, fontUi_);
    btnSave_ = addControl(0, L"BUTTON", L"Salvar configurações", BS_PUSHBUTTON | WS_TABSTOP, IDC_CFG_SAVE, 1, fontBold_);
    btnOpenKeys_ = addControl(0, L"BUTTON", L"Abrir keys.ini", BS_PUSHBUTTON | WS_TABSTOP, IDC_CFG_OPEN_KEYS, 1, fontUi_);
    btnReset_ = addControl(0, L"BUTTON", L"Restaurar padrões", BS_PUSHBUTTON | WS_TABSTOP, IDC_CFG_RESET, 1, fontUi_);
    lblHint_ = addControl(0, L"STATIC", L"As opções acima são gravadas em launcher.ini e aplicadas em saves\\keys.ini (atalhos e demais linhas são preservados).", SS_LEFT | SS_NOPREFIX, IDC_CFG_HINT, 1, fontUi_);
    lblConfirm_ = addControl(0, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, IDC_CFG_CONFIRM, 1, fontUi_);

    fillComboOptions(cbRenderer_, kRenderers, countOf(kRenderers));
    fillComboOptions(cbLook_, kLooks, countOf(kLooks));
    fillComboOptions(cbSharp2d_, kSharp2d, countOf(kSharp2d));
    fillComboOptions(cbDeinterlace_, kDeinterlace, countOf(kDeinterlace));
    fillComboOptions(cbPresent_, kPresent, countOf(kPresent));
    fillComboOptions(cbRunAhead_, kRunAhead, countOf(kRunAhead));
    fillComboOptions(cbLanguage_, kLanguages, countOf(kLanguages));
    fillScaleCombo(0, 1);
    fillEeSpeedCombo(100);

    // ---- Aba Logs ---------------------------------------------------------
    lblLogs_ = addControl(0, L"STATIC", L"Saída da sessão (launcher, compilação e jogo):", SS_LEFT | SS_NOPREFIX, IDC_LOGS_LABEL, 2, fontBold_);
    btnLogsOpenDir_ = addControl(0, L"BUTTON", L"Abrir pasta de logs", BS_PUSHBUTTON | WS_TABSTOP, IDC_LOGS_OPEN_DIR, 2, fontUi_);
    btnLogsOpenGame_ = addControl(0, L"BUTTON", L"Abrir log do jogo", BS_PUSHBUTTON | WS_TABSTOP, IDC_LOGS_OPEN_GAME, 2, fontUi_);
    btnLogsClear_ = addControl(0, L"BUTTON", L"Limpar", BS_PUSHBUTTON | WS_TABSTOP, IDC_LOGS_CLEAR, 2, fontUi_);
    logLogsEdit_ = addControl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, IDC_LOGS_EDIT, 2, fontMono_);
    SendMessageW(logLogsEdit_, EM_SETLIMITTEXT, 2000000, 0);

    // ---- Aba Sobre --------------------------------------------------------
    aboutEdit_ = addControl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, IDC_ABOUT_EDIT, 3, fontUi_);
    SendMessageW(aboutEdit_, EM_SETLIMITTEXT, 200000, 0);
    showAboutText();
}

void App::showAboutText() {
    const std::wstring t =
        L"10.000 Bullets — BulletsRecomp 1.0.0\r\n"
        L"Port nativo para Windows em C++20 do jogo 10.000 Bullets (PlayStation 2, disco PAL SLES-53481).\r\n"
        L"\r\n"
        L"COMO FUNCIONA\r\n"
        L"• O launcher valida a sua ISO (ISO 9660, SYSTEM.CNF, BOOT2 e serial SLES-53481).\r\n"
        L"• \"Preparar / Compilar\" traduz o executável do disco para C++ e compila o runner nativo ps2run.exe (backend ps2nr, commit 8e7b63b).\r\n"
        L"• \"Jogar\" executa o runner com a sua ISO. Nenhum arquivo do jogo é baixado ou redistribuído: o port é gerado a partir do disco que você fornece.\r\n"
        L"\r\n"
        L"NO JOGO\r\n"
        L"• F1 abre o menu rápido (salvar/carregar, imagem, resolução, tela cheia, som, teclas, sair).\r\n"
        L"• F2 alterna a aparência da imagem; F5 salva e F8 carrega o estado rápido; F9 gera o relatório de problema; F11 alterna tela cheia.\r\n"
        L"• Os controles de teclado e mouse ficam em saves\\keys.ini e podem ser alterados no próprio jogo (F1) ou editando o arquivo.\r\n"
        L"• As opções de imagem e som definidas na aba Configurações são gravadas em saves\\keys.ini ao jogar; os atalhos e demais linhas são preservados.\r\n"
        L"\r\n"
        L"ARQUIVOS\r\n"
        L"• launcher.ini — configurações desta janela.\r\n"
        L"• saves\\keys.ini — opções de imagem/som e teclas (usado pelo launcher e pelo F1).\r\n"
        L"• saves\\logs\\ — logs do launcher, da compilação (build-*.log) e do jogo (ps2run_*.log).\r\n"
        L"• saves\\memcard.ps2 — memory card virtual (criado no primeiro uso); saves\\states\\ — estados rápidos.\r\n"
        L"• backend\\games\\10000bullets\\ e backend\\build\\native-10000bullets\\ — dados e runner gerados a partir da ISO.\r\n"
        L"\r\n"
        L"CRÉDITOS E LICENÇAS\r\n"
        L"• Backend de recompilação: ps2nr (exoteric33/ps2-native-recomp), licença GPL-3.0.\r\n"
        L"• Renderer PCSX2 GS derivado do PCSX2 (GPL-3.0); renderer clássico e runtime do ps2nr.\r\n"
        L"• 10.000 Bullets é marca de seus respectivos donos. Este projeto não inclui conteúdo do jogo.\r\n";
    if (aboutEdit_) SetWindowTextW(aboutEdit_, t.c_str());
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------
void App::updatePageVisibility() {
    for (int p = 0; p < 4; ++p)
        for (HWND h : pages_[p])
            if (h) ShowWindow(h, (p == activeTab_) ? SW_SHOW : SW_HIDE);
}

void App::showTab(int index) {
    if (index < 0 || index > 3) return;
    activeTab_ = index;
    if (tabs_) SendMessageW(tabs_, TCM_SETCURSEL, index, 0);
    updatePageVisibility();
}

void App::layout() {
    if (!hwnd_ || !tabs_) return;
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    MoveWindow(title_, S(20), S(8), w - S(40), S(36), TRUE);
    MoveWindow(subtitle_, S(22), S(44), w - S(40), S(20), TRUE);
    // O controle de abas cobre só a faixa dos títulos: o corpo das páginas fica sobre o fundo
    // padrão da janela (COLOR_BTNFACE), igual ao dos rótulos/checkboxes, sem faixas de cor.
    MoveWindow(tabs_, S(14), S(64), w - S(28), S(32), TRUE);

    int cl = S(30), ct = S(64) + S(34);
    int cr = w - S(30), cb = h - S(24);
    int cw = cr - cl, ch = cb - ct;
    layoutHome(cl, ct, cw, ch);
    layoutConfig(cl, ct, cw, ch);
    layoutLogs(cl, ct, cw, ch);
    layoutAbout(cl, ct, cw, ch);
}

void App::layoutHome(int cl, int ct, int cw, int ch) {
    int x = cl, y = ct, w = cw;
    const int btnH = S(28), btnW = S(120);
    MoveWindow(lblIso_, x, y, w, S(18), TRUE);
    y += S(22);
    MoveWindow(isoEdit_, x, y, w - (btnW * 2 + S(10)), btnH, TRUE);
    MoveWindow(btnBrowse_, x + w - (btnW * 2 + S(10)), y, btnW, btnH, TRUE);
    MoveWindow(btnDetect_, x + w - btnW, y, btnW, btnH, TRUE);
    y += btnH + S(10);
    MoveWindow(isoStatus_, x, y, w, S(38), TRUE);
    y += S(40);
    MoveWindow(runnerStatus_, x, y, w, S(20), TRUE);
    y += S(28);
    const int playH = S(40);
    MoveWindow(btnPlay_, x, y, S(178), playH, TRUE);
    MoveWindow(btnBuild_, x + S(190), y, S(178), playH, TRUE);
    MoveWindow(btnCancel_, x + S(380), y + S(4), S(168), S(32), TRUE);
    y += playH + S(10);
    MoveWindow(progress_, x, y, w, S(14), TRUE);
    y += S(20);
    MoveWindow(statusHome_, x, y, w, S(20), TRUE);
    y += S(28);
    MoveWindow(lblActivity_, x, y, w, S(18), TRUE);
    y += S(21);
    int logH = (ct + ch) - y;
    if (logH < S(80)) logH = S(80);
    MoveWindow(logHomeEdit_, x, y, w, logH, TRUE);
}

void App::layoutConfig(int cl, int ct, int cw, int ch) {
    (void)ch;
    const int gap = S(16);
    const int leftW = (cw - gap) / 2;
    const int rightX = cl + leftW + gap;
    const int rightW = cw - leftW - gap;
    const int comboDropH = S(280);

    // Grupo Vídeo
    int gx = cl, gy = ct, gw = leftW;
    MoveWindow(grpVideo_, gx, gy, gw, S(270), TRUE);
    const int rowH = S(31);
    const int row0 = gy + S(26);
    const int lblX = gx + S(12), lblW = S(168);
    const int ctlX = gx + S(180), ctlW = gw - S(192);
    auto videoRow = [&](int idx, HWND lbl, HWND ctl) {
        int ly = row0 + idx * rowH;
        MoveWindow(lbl, lblX, ly + S(4), lblW, S(20), TRUE);
        MoveWindow(ctl, ctlX, ly, ctlW, comboDropH, TRUE);
    };
    videoRow(0, lblRenderer_, cbRenderer_);
    videoRow(1, lblScale_, cbScale_);
    videoRow(2, lblLook_, cbLook_);
    videoRow(3, lblSharp2d_, cbSharp2d_);
    videoRow(4, lblDeint_, cbDeinterlace_);
    videoRow(5, lblPresent_, cbPresent_);
    int chkY = row0 + 6 * rowH + S(2);
    MoveWindow(chkFullscreen_, gx + S(14), chkY, gw - S(28), S(20), TRUE);
    MoveWindow(chkWidescreen_, gx + S(14), chkY + S(22), gw - S(28), S(20), TRUE);

    // Grupo Áudio
    gx = rightX; gy = ct; gw = rightW;
    MoveWindow(grpAudio_, gx, gy, gw, S(124), TRUE);
    {
        int ly = gy + S(26);
        int lblW2 = S(70);
        int valW = S(48);
        MoveWindow(lblVolume_, gx + S(12), ly + S(6), lblW2, S(20), TRUE);
        int tbX = gx + S(12) + lblW2 + S(4);
        int tbW = gw - S(12) - lblW2 - S(4) - valW - S(14);
        MoveWindow(trackVolume_, tbX, ly, tbW, S(28), TRUE);
        MoveWindow(lblVolumeValue_, gx + gw - S(12) - valW, ly + S(6), valW, S(20), TRUE);
        MoveWindow(chkMute_, gx + S(14), ly + S(34), gw - S(28), S(20), TRUE);
        MoveWindow(chkMuteBg_, gx + S(14), ly + S(56), gw - S(28), S(20), TRUE);
    }

    // Grupo Avançado
    gy = ct + S(134);
    MoveWindow(grpAdv_, gx, gy, gw, S(136), TRUE);
    {
        const int lblW2 = S(168);
        const int cX = gx + S(180), cW = gw - S(192);
        auto advRow = [&](int idx, HWND lbl, HWND ctl) {
            int ly = gy + S(26) + idx * rowH;
            MoveWindow(lbl, gx + S(12), ly + S(4), lblW2, S(20), TRUE);
            MoveWindow(ctl, cX, ly, cW, comboDropH, TRUE);
        };
        advRow(0, lblRunAhead_, cbRunAhead_);
        advRow(1, lblEeSpeed_, cbEeSpeed_);
        advRow(2, lblLanguage_, cbLanguage_);
    }

    // Grupo Arquivos
    gy = ct + S(280);
    MoveWindow(grpFiles_, cl, gy, cw, S(120), TRUE);
    {
        int bx = cl + S(12), by = gy + S(26);
        MoveWindow(btnSave_, bx, by, S(172), S(30), TRUE);
        MoveWindow(btnOpenKeys_, bx + S(182), by, S(132), S(30), TRUE);
        MoveWindow(btnReset_, bx + S(324), by, S(160), S(30), TRUE);
        MoveWindow(lblHint_, cl + S(12), by + S(40), cw - S(24), S(20), TRUE);
        MoveWindow(lblConfirm_, cl + S(12), by + S(64), cw - S(24), S(20), TRUE);
    }
}

void App::layoutLogs(int cl, int ct, int cw, int ch) {
    (void)ch;
    MoveWindow(lblLogs_, cl, ct + S(5), cw - S(500), S(20), TRUE);
    const int bh = S(28);
    MoveWindow(btnLogsOpenDir_, cl + cw - S(430), ct, S(150), bh, TRUE);
    MoveWindow(btnLogsOpenGame_, cl + cw - S(272), ct, S(150), bh, TRUE);
    MoveWindow(btnLogsClear_, cl + cw - S(112), ct, S(112), bh, TRUE);
    int top = ct + S(38);
    int h = (ct + ch) - top;
    if (h < S(80)) h = S(80);
    MoveWindow(logLogsEdit_, cl, top, cw, h, TRUE);
}

void App::layoutAbout(int cl, int ct, int cw, int ch) {
    int h = ch;
    if (h < S(80)) h = S(80);
    MoveWindow(aboutEdit_, cl, ct, cw, h, TRUE);
}

// ---------------------------------------------------------------------------
// Configuração <-> UI
// ---------------------------------------------------------------------------
void App::fillScaleCombo(int rendererIdx, int want) {
    if (!cbScale_) return;
    int maxScale = (rendererIdx == 1) ? 8 : 4;
    SendMessageW(cbScale_, CB_RESETCONTENT, 0, 0);
    for (int s = 1; s <= maxScale; ++s) {
        std::wstring label = std::to_wstring(s) + L"x";
        int idx = (int)SendMessageW(cbScale_, CB_ADDSTRING, 0, (LPARAM)label.c_str());
        SendMessageW(cbScale_, CB_SETITEMDATA, idx, (LPARAM)s);
    }
    int clamped = std::clamp(want, 1, maxScale);
    SendMessageW(cbScale_, CB_SETCURSEL, clamped - 1, 0);
}

int App::scaleFromCombo() {
    if (!cbScale_) return 1;
    int sel = (int)SendMessageW(cbScale_, CB_GETCURSEL, 0, 0);
    if (sel < 0) return 1;
    LRESULT d = SendMessageW(cbScale_, CB_GETITEMDATA, sel, 0);
    return (d >= 1 && d <= 8) ? (int)d : 1;
}

void App::fillEeSpeedCombo(int selected) {
    if (!cbEeSpeed_) return;
    HWND cb = cbEeSpeed_;
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    customEeValue_.clear();
    std::wstring want = std::to_wstring(selected);
    int selectedIdx = -1;
    for (int i = 0; i < countOf(kEeSpeeds); ++i) {
        int idx = (int)SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)kEeSpeeds[i].label);
        SendMessageW(cb, CB_SETITEMDATA, idx, (LPARAM)i);
        if (want == kEeSpeeds[i].value) selectedIdx = idx;
    }
    if (selectedIdx < 0) {
        customEeValue_ = want;
        std::wstring label = want + L"% (personalizado)";
        int idx = (int)SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)label.c_str());
        SendMessageW(cb, CB_SETITEMDATA, idx, (LRESULT)countOf(kEeSpeeds));
        selectedIdx = idx;
    }
    SendMessageW(cb, CB_SETCURSEL, selectedIdx, 0);
}

void App::updateVolumeLabel() {
    if (!trackVolume_ || !lblVolumeValue_) return;
    int pos = (int)SendMessageW(trackVolume_, TBM_GETPOS, 0, 0);
    SetWindowTextW(lblVolumeValue_, (std::to_wstring(pos) + L"%").c_str());
}

void App::applyConfigToUi(const Config& cIn) {
    Config c = cIn;
    normalizeConfig(c);
    suppressIsoChange_ = true;
    SetWindowTextW(isoEdit_, c.iso.c_str());
    suppressIsoChange_ = false;

    selectComboOption(cbRenderer_, kRenderers, countOf(kRenderers), c.renderer);
    int ridx = (int)SendMessageW(cbRenderer_, CB_GETCURSEL, 0, 0);
    fillScaleCombo(ridx, c.scale);
    selectComboOption(cbLook_, kLooks, countOf(kLooks), c.look);
    selectComboOption(cbSharp2d_, kSharp2d, countOf(kSharp2d), c.sharp2d);
    selectComboOption(cbDeinterlace_, kDeinterlace, countOf(kDeinterlace), c.deinterlace);
    selectComboOption(cbPresent_, kPresent, countOf(kPresent), c.presentMode);
    selectComboOption(cbRunAhead_, kRunAhead, countOf(kRunAhead), std::to_wstring(c.runAhead));
    fillEeSpeedCombo(c.eeSpeed);
    selectComboOption(cbLanguage_, kLanguages, countOf(kLanguages), c.language);

    CheckDlgButton(hwnd_, IDC_CFG_WIDESCREEN, c.widescreen ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd_, IDC_CFG_FULLSCREEN, c.fullscreen ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd_, IDC_CFG_MUTE, c.mute ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hwnd_, IDC_CFG_MUTE_BG, c.muteBackground ? BST_CHECKED : BST_UNCHECKED);
    SendMessageW(trackVolume_, TBM_SETPOS, TRUE, c.volume);
    updateVolumeLabel();
    if (lblConfirm_) SetWindowTextW(lblConfirm_, L"");
}

Config App::readUiConfig() {
    Config c = cfg_;
    c.iso = trim(windowText(isoEdit_));
    c.renderer = comboOptionValue(cbRenderer_, kRenderers, countOf(kRenderers));
    c.scale = scaleFromCombo();
    c.widescreen = IsDlgButtonChecked(hwnd_, IDC_CFG_WIDESCREEN) == BST_CHECKED;
    c.fullscreen = IsDlgButtonChecked(hwnd_, IDC_CFG_FULLSCREEN) == BST_CHECKED;
    c.look = comboOptionValue(cbLook_, kLooks, countOf(kLooks));
    c.sharp2d = comboOptionValue(cbSharp2d_, kSharp2d, countOf(kSharp2d));
    c.deinterlace = comboOptionValue(cbDeinterlace_, kDeinterlace, countOf(kDeinterlace));
    c.presentMode = comboOptionValue(cbPresent_, kPresent, countOf(kPresent));
    c.volume = (int)SendMessageW(trackVolume_, TBM_GETPOS, 0, 0);
    c.mute = IsDlgButtonChecked(hwnd_, IDC_CFG_MUTE) == BST_CHECKED;
    c.muteBackground = IsDlgButtonChecked(hwnd_, IDC_CFG_MUTE_BG) == BST_CHECKED;
    c.runAhead = _wtoi(comboOptionValue(cbRunAhead_, kRunAhead, countOf(kRunAhead)).c_str());
    int eeSel = (int)SendMessageW(cbEeSpeed_, CB_GETCURSEL, 0, 0);
    if (eeSel >= 0 && (LRESULT)SendMessageW(cbEeSpeed_, CB_GETITEMDATA, eeSel, 0) == (LRESULT)countOf(kEeSpeeds))
        c.eeSpeed = _wtoi(customEeValue_.c_str());
    else
        c.eeSpeed = _wtoi(comboOptionValue(cbEeSpeed_, kEeSpeeds, countOf(kEeSpeeds)).c_str());
    c.language = comboOptionValue(cbLanguage_, kLanguages, countOf(kLanguages));
    normalizeConfig(c);
    return c;
}

void App::refreshIsoStatus() {
    if (!isoStatus_) return;
    std::wstring path = trim(windowText(isoEdit_));
    lastIso_ = validateIso(path);
    if (lastIso_.valid) {
        std::wstring t = L"ISO válida · 10.000 Bullets · " + lastIso_.serial + L" · " + (lastIso_.vmode.empty() ? L"VMODE não informado" : lastIso_.vmode);
        if (!lastIso_.version.empty()) t += L" · VER " + lastIso_.version;
        t += L" · " + formatBytes(lastIso_.sizeBytes);
        if (!lastIso_.volumeId.empty()) t += L" · volume \"" + lastIso_.volumeId + L"\"";
        isoState_ = 1;
        isoStatusText_ = t;
    } else {
        isoState_ = 2;
        isoStatusText_ = lastIso_.error.empty() ? L"ISO inválida." : lastIso_.error;
    }
    SetWindowTextW(isoStatus_, isoStatusText_.c_str());
    refreshRunnerStatus();
    InvalidateRect(isoStatus_, nullptr, TRUE);
}

void App::refreshRunnerStatus() {
    if (!runnerStatus_) return;
    Paths p = paths_;
    if (lastIso_.valid) {
        std::wstring elf = elfPathFor(p, lastIso_);
        bool runner = fileExists(p.runnerExe);
        bool elfOk = !elf.empty() && fileExists(elf);
        runnerReady_ = runner && elfOk;
        if (runnerReady_) {
            runnerState_ = 1;
            runnerStatusText_ = L"Port compilado: " + p.runnerExe;
        } else if (runner) {
            runnerState_ = 2;
            runnerStatusText_ = L"Runner encontrado, mas o executável do jogo ainda não foi extraído da ISO — use \"Preparar / Compilar\".";
        } else {
            runnerState_ = 2;
            runnerStatusText_ = L"Port ainda não compilado para esta ISO — clique em \"Preparar / Compilar\".";
        }
    } else {
        runnerReady_ = false;
        runnerState_ = 0;
        runnerStatusText_ = L"Selecione uma ISO válida para verificar se o port já foi compilado.";
    }
    SetWindowTextW(runnerStatus_, runnerStatusText_.c_str());
    InvalidateRect(runnerStatus_, nullptr, TRUE);
}

void App::setHomeStatus(const std::wstring& s) {
    if (statusHome_) SetWindowTextW(statusHome_, s.c_str());
}

void App::setIsoTextAndPersist(const std::wstring& iso) {
    suppressIsoChange_ = true;
    SetWindowTextW(isoEdit_, iso.c_str());
    suppressIsoChange_ = false;
    refreshIsoStatus();
    Config c = readUiConfig();
    cfg_ = c;
    saveConfig(paths_.configPath, c);
}

void App::updateControls() {
    if (!btnPlay_) return;
    const wchar_t* playText = gameRunning_ ? L"Encerrar jogo" : (buildRunning_ ? L"Compilando..." : L"Jogar");
    SetWindowTextW(btnPlay_, playText);
    EnableWindow(btnPlay_, !buildRunning_);
    EnableWindow(btnBuild_, !buildRunning_ && !gameRunning_);
    EnableWindow(btnCancel_, buildRunning_);
    EnableWindow(btnBrowse_, !buildRunning_);
    EnableWindow(btnDetect_, !buildRunning_);
    EnableWindow(isoEdit_, !buildRunning_);
    if (progress_) {
        SendMessageW(progress_, PBM_SETMARQUEE, buildRunning_ ? TRUE : FALSE, 0);
        if (!buildRunning_) SendMessageW(progress_, PBM_SETPOS, 0, 0);
    }
    InvalidateRect(btnPlay_, nullptr, TRUE);
}

void App::persistConfigQuietly() {
    if (!isoEdit_ || !cbRenderer_) return;
    Config c = readUiConfig();
    cfg_ = c;
    saveConfig(paths_.configPath, c);
    if (!paths_.savesDir.empty()) {
        ensureDir(paths_.savesDir);
        writeKeysIni(paths_.keysIniPath, c);
    }
}

// ---------------------------------------------------------------------------
// Ações
// ---------------------------------------------------------------------------
void App::onBrowseIso() {
    if (buildRunning_) return;
    std::wstring cur = trim(windowText(isoEdit_));
    std::wstring initialDir = cur.empty() ? L"" : parentDir(cur);
    std::vector<wchar_t> fileBuf(32768, L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter = L"Imagens de disco de PlayStation 2 (*.iso)\0*.iso\0Todos os arquivos (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = fileBuf.data();
    ofn.nMaxFile = (DWORD)fileBuf.size();
    ofn.lpstrInitialDir = initialDir.empty() ? nullptr : initialDir.c_str();
    ofn.lpstrTitle = L"Selecione a ISO de 10.000 Bullets (PAL, SLES-53481)";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn)) {
        setIsoTextAndPersist(fileBuf.data());
        SetWindowTextW(lblConfirm_, L"ISO selecionada e gravada em launcher.ini.");
        setHomeStatus(L"ISO selecionada. Clique em Jogar (ou Preparar / Compilar se ainda não compilou).");
    }
}

void App::onDetectIso() {
    if (buildRunning_) return;
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    std::wstring cur = trim(windowText(isoEdit_));
    std::wstring found = findLikelyIso(cur);
    SetCursor(old);
    if (found.empty()) {
        MessageBoxW(hwnd_,
                    L"Nenhuma ISO válida de 10.000 Bullets (PAL, SLES-53481) foi encontrada automaticamente.\n\n"
                    L"Use \"Procurar...\" para indicar o arquivo .iso manualmente.",
                    kGameTitle, MB_OK | MB_ICONINFORMATION);
        return;
    }
    setIsoTextAndPersist(found);
    setHomeStatus(L"ISO encontrada: " + found);
}

void App::startBuild() {
    if (buildRunning_ || gameRunning_) return;
    Config cfg = readUiConfig();
    if (cfg.iso.empty()) {
        MessageBoxW(hwnd_, L"Selecione a ISO de 10.000 Bullets (PAL, SLES-53481) antes de compilar.", kGameTitle, MB_OK | MB_ICONWARNING);
        showTab(0);
        return;
    }
    IsoInfo iso = validateIso(cfg.iso);
    if (!iso.valid) {
        refreshIsoStatus();
        MessageBoxW(hwnd_, (L"Não é possível compilar:\n\n" + iso.error).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        showTab(0);
        return;
    }
    if (!fileExists(paths_.buildScript)) {
        MessageBoxW(hwnd_, (L"Script de compilação não encontrado:\n" + paths_.buildScript).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    cfg_ = cfg;
    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    std::wstring err;
    if (!saveConfig(paths_.configPath, cfg, &err)) logLine(L"Falha ao gravar launcher.ini: " + err);
    if (!writeKeysIni(paths_.keysIniPath, cfg, &err)) logLine(L"Falha ao gravar keys.ini: " + err);

    lastBuildLog_ = joinPath(paths_.logsDir, formatTimestamp(L"build") + L".log");
    std::wstring cmd = buildGameCommand(paths_, cfg.iso, lastBuildLog_);
    logLine(L"=== Preparação/compilação iniciada ===");
    logLine(L"ISO: " + cfg.iso);
    logLine(L"Log detalhado do build: " + lastBuildLog_);
    logLine(L"Comando: " + cmd);

    buildRunner_ = std::make_unique<ProcessRunner>();
    buildRunning_ = true;
    setHomeStatus(L"Compilando o port a partir da ISO... isso pode levar alguns minutos na primeira vez.");
    if (lblConfirm_) SetWindowTextW(lblConfirm_, L"");
    updateControls();

    HWND hwnd = hwnd_;
    bool ok = buildRunner_->start(cmd, paths_.rootDir, {},
                                  [this](const std::wstring& line) { enqueueOutput(line); },
                                  [this, hwnd](int code) {
                                      if (!closing_.load()) PostMessageW(hwnd, WM_APP_BUILD_DONE, (WPARAM)code, 0);
                                  });
    if (!ok) {
        buildRunning_ = false;
        buildRunner_.reset();
        logLine(L"Falha ao iniciar o processo de compilação (powershell.exe).");
        setHomeStatus(L"Falha ao iniciar a compilação. Verifique se o PowerShell está disponível.");
        updateControls();
        MessageBoxW(hwnd_, L"Não foi possível iniciar o processo de compilação (powershell.exe).", kGameTitle, MB_OK | MB_ICONERROR);
    }
}

void App::cancelBuild() {
    if (!buildRunning_ || !buildRunner_) return;
    if (MessageBoxW(hwnd_, L"Cancelar a compilação em andamento?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    logLine(L"Cancelamento solicitado pelo usuário...");
    setHomeStatus(L"Cancelando compilação...");
    buildRunner_->cancel();
}

void App::startGame() {
    if (buildRunning_ || gameRunning_) return;
    Config cfg = readUiConfig();
    if (cfg.iso.empty()) {
        MessageBoxW(hwnd_, L"Selecione a ISO de 10.000 Bullets (PAL, SLES-53481) antes de jogar.", kGameTitle, MB_OK | MB_ICONWARNING);
        showTab(0);
        return;
    }
    IsoInfo iso = validateIso(cfg.iso);
    if (!iso.valid) {
        refreshIsoStatus();
        MessageBoxW(hwnd_, (L"Não é possível jogar:\n\n" + iso.error).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        showTab(0);
        return;
    }
    cfg_ = cfg;
    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    std::wstring err;
    if (!saveConfig(paths_.configPath, cfg, &err)) logLine(L"Falha ao gravar launcher.ini: " + err);
    if (!writeKeysIni(paths_.keysIniPath, cfg, &err)) {
        logLine(L"Falha ao gravar keys.ini: " + err);
        MessageBoxW(hwnd_, (L"Não foi possível gravar saves\\keys.ini:\n" + err).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }

    Paths p = resolvePaths(exePath_, paths_.configPath, cfg);
    LaunchPlan plan = buildLaunchPlan(p, cfg, iso, true);
    if (!plan.ok) {
        std::wstring ask = plan.error + L"\n\nDeseja preparar e compilar o port agora?";
        if (MessageBoxW(hwnd_, ask.c_str(), kGameTitle, MB_YESNO | MB_ICONQUESTION) == IDYES) startBuild();
        return;
    }

    std::wstring cmd = quoteArg(plan.exe) + L" " + plan.args;
    logLine(L"=== Jogo iniciado ===");
    logLine(L"Comando: " + cmd);
    if (lblConfirm_) SetWindowTextW(lblConfirm_, L"");

    gameRunner_ = std::make_unique<ProcessRunner>();
    gameRunning_ = true;
    setHomeStatus(L"Jogo em execução — use F1 na janela do jogo para o menu rápido (salvar, carregar, tela, som, teclas, sair).");
    updateControls();

    HWND hwnd = hwnd_;
    bool ok = gameRunner_->start(cmd, plan.workDir, plan.env,
                                 [this](const std::wstring& line) { enqueueOutput(line); },
                                 [this, hwnd](int code) {
                                     if (!closing_.load()) PostMessageW(hwnd, WM_APP_GAME_DONE, (WPARAM)code, 0);
                                 });
    if (!ok) {
        gameRunning_ = false;
        gameRunner_.reset();
        logLine(L"Falha ao iniciar o ps2run.exe.");
        setHomeStatus(L"Falha ao iniciar o jogo. Veja a aba Logs.");
        updateControls();
        MessageBoxW(hwnd_, (L"Não foi possível iniciar o jogo:\n" + plan.exe).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
    }
}

void App::stopGame() {
    if (!gameRunning_ || !gameRunner_) return;
    if (MessageBoxW(hwnd_, L"Encerrar o jogo em execução?", kGameTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    logLine(L"Encerramento do jogo solicitado pelo usuário...");
    setHomeStatus(L"Encerrando o jogo...");
    gameRunner_->cancel();
}

void App::onBuildDone(int code) {
    if (buildRunner_) {
        buildRunner_->wait();
        buildRunner_.reset();
    }
    buildRunning_ = false;
    if (code == 0) {
        logLine(L"=== Compilação concluída com sucesso ===");
        setHomeStatus(L"Compilação concluída. Clique em Jogar para iniciar o jogo.");
        if (lblConfirm_) SetWindowTextW(lblConfirm_, L"");
    } else {
        logLine(L"=== Compilação falhou (código " + std::to_wstring(code) + L") ===");
        setHomeStatus(L"Falha na compilação (código " + std::to_wstring(code) + L"). Veja a aba Logs ou o log do build.");
    }
    refreshRunnerStatus();
    updateControls();
}

void App::onGameDone(int code) {
    if (gameRunner_) {
        gameRunner_->wait();
        gameRunner_.reset();
    }
    gameRunning_ = false;
    logLine(L"=== Jogo encerrado (código " + std::to_wstring(code) + L") ===");
    if (code == 0) setHomeStatus(L"Jogo encerrado normalmente.");
    else setHomeStatus(L"Jogo encerrado com código " + std::to_wstring(code) + L" — veja os logs se algo falhou.");
    updateControls();
}

void App::saveSettings() {
    Config c = readUiConfig();
    cfg_ = c;
    ensureDir(paths_.savesDir);
    std::wstring err;
    bool ok = saveConfig(paths_.configPath, c, &err);
    if (ok) ok = writeKeysIni(paths_.keysIniPath, c, &err);
    if (lblConfirm_) {
        if (ok) {
            SYSTEMTIME st{};
            GetLocalTime(&st);
            wchar_t buf[128];
            swprintf(buf, 128, L"Configurações salvas em launcher.ini e saves\\keys.ini às %02d:%02d:%02d.", st.wHour, st.wMinute, st.wSecond);
            SetWindowTextW(lblConfirm_, buf);
        } else {
            SetWindowTextW(lblConfirm_, (L"Falha ao salvar: " + err).c_str());
        }
    }
    setHomeStatus(ok ? L"Configurações salvas." : L"Falha ao salvar configurações — veja os logs.");
    refreshIsoStatus();
}

void App::openKeysIni() {
    Config c = readUiConfig();
    cfg_ = c;
    ensureDir(paths_.savesDir);
    std::wstring err;
    saveConfig(paths_.configPath, c, &err);
    if (!writeKeysIni(paths_.keysIniPath, c, &err)) {
        MessageBoxW(hwnd_, (L"Não foi possível gravar saves\\keys.ini:\n" + err).c_str(), kGameTitle, MB_OK | MB_ICONERROR);
        return;
    }
    openPath(paths_.keysIniPath);
}

void App::resetDefaults() {
    Config d = defaultConfig();
    d.iso = trim(windowText(isoEdit_));
    d.name = cfg_.name;
    applyConfigToUi(d);
    if (lblConfirm_) SetWindowTextW(lblConfirm_, L"Padrões restaurados na tela (clique em \"Salvar configurações\" para gravar).");
}

void App::openPath(const std::wstring& path) {
    HINSTANCE r = ShellExecuteW(hwnd_, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd_, (L"Não foi possível abrir:\n" + path).c_str(), kGameTitle, MB_OK | MB_ICONWARNING);
    }
}

void App::openLogsFolder() {
    ensureDir(paths_.logsDir);
    openPath(paths_.logsDir);
}

std::wstring App::findLatestGameLog() {
    std::wstring best;
    fs::file_time_type bestTime{};
    std::error_code ec;
    for (fs::directory_iterator it(fs::path(paths_.logsDir), ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code ec2;
        if (!it->is_regular_file(ec2)) continue;
        std::wstring name = toLower(it->path().filename().wstring());
        if (name.rfind(L"ps2run_", 0) != 0 || name.size() < 10 || name.substr(name.size() - 4) != L".log") continue;
        auto t = it->last_write_time(ec2);
        if (ec2) continue;
        if (best.empty() || t > bestTime) {
            best = it->path().wstring();
            bestTime = t;
        }
    }
    return best;
}

void App::openLatestGameLog() {
    std::wstring log = findLatestGameLog();
    if (log.empty()) {
        std::wstring msg = L"Nenhum log do jogo (ps2run_*.log) foi encontrado em:\n";
        msg += paths_.logsDir;
        msg += L"\n\nEle é criado quando o jogo é iniciado.";
        MessageBoxW(hwnd_, msg.c_str(), kGameTitle, MB_OK | MB_ICONINFORMATION);
        return;
    }
    openPath(log);
}

// ---------------------------------------------------------------------------
// Log
// ---------------------------------------------------------------------------
void App::appendToEdit(HWND edit, const std::wstring& text) {
    if (!edit || text.empty()) return;
    int len = GetWindowTextLengthW(edit);
    if (len > 500000) {
        std::wstring all = windowText(edit);
        if (all.size() > 300000) all = all.substr(all.size() - 300000);
        SetWindowTextW(edit, all.c_str());
        len = GetWindowTextLengthW(edit);
    }
    SendMessageW(edit, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(edit, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
}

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
        if (clean.size() > 4000) clean.resize(4000);
        block += ts;
        block += clean;
        block += L"\r\n";
    }
    if (sessionFile_.is_open()) {
        sessionFile_.write(utf8Of(block).data(), (std::streamsize)utf8Of(block).size());
        sessionFile_.flush();
    }
    appendToEdit(logHomeEdit_, block);
    appendToEdit(logLogsEdit_, block);
}

// ---------------------------------------------------------------------------
// Processos
// ---------------------------------------------------------------------------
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

void App::drawPlayButton(const DRAWITEMSTRUCT* dis) {
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    COLORREF bg;
    if (disabled) bg = RGB(160, 163, 170);
    else if (gameRunning_) bg = pressed ? RGB(30, 41, 59) : RGB(51, 65, 85);
    else bg = pressed ? RGB(140, 20, 20) : RGB(185, 28, 28);
    HBRUSH br = CreateSolidBrush(bg);
    FillRect(dis->hDC, &dis->rcItem, br);
    DeleteObject(br);
    wchar_t text[64] = L"";
    GetWindowTextW(dis->hwndItem, text, 64);
    HGDIOBJ old = SelectObject(dis->hDC, fontPlay_);
    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, RGB(255, 255, 255));
    RECT tr = dis->rcItem;
    DrawTextW(dis->hDC, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dis->hDC, old);
    if (dis->itemState & ODS_FOCUS) DrawFocusRect(dis->hDC, &dis->rcItem);
}

// ---------------------------------------------------------------------------
// Mensagens
// ---------------------------------------------------------------------------
LRESULT App::onCreate() {
    dpi_ = 96;
    if (HDC hdc = GetDC(hwnd_)) {
        dpi_ = GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(hwnd_, hdc);
    }
    if (dpi_ <= 0) dpi_ = 96;
    scale_ = (double)dpi_ / 96.0;

    std::wstring configPath = configPathOverride_.empty() ? joinPath(parentDir(exePath_), L"launcher.ini") : configPathOverride_;
    Config loaded;
    std::wstring loadErr;
    bool loadOk = loadConfig(configPath, loaded, &loadErr);
    cfg_ = loaded;
    paths_ = resolvePaths(exePath_, configPath, cfg_);

    ensureDir(paths_.savesDir);
    ensureDir(paths_.logsDir);
    sessionLogPath_ = joinPath(paths_.logsDir, formatTimestamp(L"launcher") + L".log");
    sessionFile_.open(fs::path(sessionLogPath_), std::ios::binary | std::ios::app);

    createFonts();
    createControls();

    if (loaded.iso.empty() || !validateIso(loaded.iso).valid) {
        std::wstring found = findLikelyIso(loaded.iso);
        if (!found.empty()) {
            loaded.iso = found;
            cfg_ = loaded;
            normalizeConfig(cfg_);
            saveConfig(configPath, cfg_);
        }
    }
    cfg_ = loaded;
    normalizeConfig(cfg_);
    paths_ = resolvePaths(exePath_, configPath, cfg_);

    applyConfigToUi(cfg_);
    refreshIsoStatus();
    updateControls();
    showTab(0);
    layout();

    if (!fileExists(paths_.keysIniPath)) writeKeysIni(paths_.keysIniPath, cfg_);

    logLine(L"BulletsRecomp Launcher " + std::wstring(kLauncherVersion) + L" iniciado.");
    if (!loadOk) logLine(L"Falha ao ler launcher.ini: " + loadErr);
    logLine(L"Pasta do launcher: " + paths_.rootDir);
    logLine(L"Arquivo de log da sessão: " + sessionLogPath_);
    if (lastIso_.valid) logLine(L"ISO selecionada: " + cfg_.iso);
    else logLine(L"ISO ainda não selecionada ou inválida.");
    setHomeStatus(L"Pronto. Selecione a ISO PAL de 10.000 Bullets e clique em Preparar / Compilar ou Jogar.");
    return 0;
}

void App::onCommand(int id, int code, HWND ctl) {
    switch (id) {
        case IDC_ISO_EDIT:
            if (code == EN_CHANGE && !suppressIsoChange_) refreshIsoStatus();
            break;
        case IDC_ISO_BROWSE:
            if (code == BN_CLICKED) onBrowseIso();
            break;
        case IDC_ISO_DETECT:
            if (code == BN_CLICKED) onDetectIso();
            break;
        case IDC_BTN_PLAY:
            if (code == BN_CLICKED) {
                if (gameRunning_) stopGame();
                else startGame();
            }
            break;
        case IDC_BTN_BUILD:
            if (code == BN_CLICKED) startBuild();
            break;
        case IDC_BTN_CANCEL:
            if (code == BN_CLICKED) cancelBuild();
            break;
        case IDC_CFG_RENDERER:
            if (code == CBN_SELCHANGE) {
                int cur = scaleFromCombo();
                int ridx = (int)SendMessageW(cbRenderer_, CB_GETCURSEL, 0, 0);
                fillScaleCombo(ridx, cur);
            }
            break;
        case IDC_CFG_SAVE:
            if (code == BN_CLICKED) saveSettings();
            break;
        case IDC_CFG_OPEN_KEYS:
            if (code == BN_CLICKED) openKeysIni();
            break;
        case IDC_CFG_RESET:
            if (code == BN_CLICKED) resetDefaults();
            break;
        case IDC_LOGS_OPEN_DIR:
            if (code == BN_CLICKED) openLogsFolder();
            break;
        case IDC_LOGS_OPEN_GAME:
            if (code == BN_CLICKED) openLatestGameLog();
            break;
        case IDC_LOGS_CLEAR:
            if (code == BN_CLICKED) SetWindowTextW(logLogsEdit_, L"");
            break;
        default:
            (void)ctl;
            break;
    }
}

LRESULT App::handleMessage(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            return onCreate();

        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) layout();
            return 0;

        case WM_GETMINMAXINFO: {
            auto* mmi = (MINMAXINFO*)lp;
            RECT r = {0, 0, S(860), S(620)};
            AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
            mmi->ptMinTrackSize.x = r.right - r.left;
            mmi->ptMinTrackSize.y = r.bottom - r.top;
            return 0;
        }

        case WM_NOTIFY: {
            const NMHDR* nm = (const NMHDR*)lp;
            if (nm && nm->hwndFrom == tabs_ && nm->code == TCN_SELCHANGE) {
                int sel = TabCtrl_GetCurSel(tabs_);
                if (sel >= 0 && sel < 4) {
                    activeTab_ = sel;
                    updatePageVisibility();
                }
                return 0;
            }
            break;
        }

        case WM_COMMAND:
            onCommand((int)LOWORD(wp), (int)HIWORD(wp), (HWND)lp);
            return 0;

        case WM_HSCROLL:
            if ((HWND)lp == trackVolume_) updateVolumeLabel();
            return 0;

        case WM_DRAWITEM: {
            const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)lp;
            if (dis && dis->CtlID == IDC_BTN_PLAY) {
                drawPlayButton(dis);
                return TRUE;
            }
            break;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wp;
            HWND ctl = (HWND)lp;
            int id = ctl ? GetDlgCtrlID(ctl) : 0;
            if (ctl == logHomeEdit_ || ctl == logLogsEdit_ || ctl == aboutEdit_) {
                SetTextColor(hdc, RGB(17, 24, 39));
                SetBkColor(hdc, RGB(255, 255, 255));
                SetBkMode(hdc, OPAQUE);
                return (LRESULT)(INT_PTR)GetStockObject(WHITE_BRUSH);
            }
            HBRUSH bg = GetSysColorBrush(COLOR_BTNFACE);
            if (id == IDC_TITLE) {
                SetTextColor(hdc, RGB(185, 28, 28));
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            if (id == IDC_SUBTITLE) {
                SetTextColor(hdc, RGB(75, 85, 99));
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            if (id == IDC_ISO_STATUS) {
                COLORREF col = isoState_ == 1 ? RGB(21, 128, 61) : isoState_ == 2 ? RGB(185, 28, 28) : RGB(55, 65, 81);
                SetTextColor(hdc, col);
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            if (id == IDC_RUNNER_STATUS) {
                COLORREF col = runnerState_ == 1 ? RGB(21, 128, 61) : runnerState_ == 2 ? RGB(146, 64, 14) : RGB(75, 85, 99);
                SetTextColor(hdc, col);
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            if (id == IDC_CFG_CONFIRM) {
                SetTextColor(hdc, RGB(21, 128, 61));
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            if (id == IDC_CFG_HINT || id == IDC_STATUS_HOME || id == IDC_LBL_ISO || id == IDC_LBL_ACTIVITY || id == IDC_LOGS_LABEL) {
                SetTextColor(hdc, RGB(55, 65, 81));
                SetBkMode(hdc, TRANSPARENT);
                return (LRESULT)(INT_PTR)bg;
            }
            // Demais estáticos (rótulos, grupos e checkboxes): comportamento padrão do Windows,
            // que respeita o tema e evita faixas de fundo atrás dos textos.
            return DefWindowProcW(hwnd_, msg, wp, lp);
        }

        case WM_APP_LOG:
            logPosted_.store(false);
            flushPendingOutput();
            return 0;

        case WM_APP_BUILD_DONE:
            flushPendingOutput();
            onBuildDone((int)wp);
            return 0;

        case WM_APP_GAME_DONE:
            flushPendingOutput();
            onGameDone((int)wp);
            return 0;

        case WM_CLOSE:
            if (!confirmClose()) return 0;
            closing_.store(true);
            if (buildRunner_) {
                buildRunner_->cancel();
                buildRunner_->wait();
                buildRunner_.reset();
            }
            if (gameRunner_) {
                gameRunner_->cancel();
                gameRunner_->wait();
                gameRunner_.reset();
            }
            buildRunning_ = false;
            gameRunning_ = false;
            persistConfigQuietly();
            if (sessionFile_.is_open()) {
                sessionFile_.write(utf8Of(L"[launcher] encerrado\r\n").data(), (std::streamsize)utf8Of(L"[launcher] encerrado\r\n").size());
                sessionFile_.flush();
            }
            DestroyWindow(hwnd_);
            return 0;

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

App::~App() {
    if (buildRunner_) { buildRunner_->cancel(); buildRunner_->wait(); }
    if (gameRunner_) { gameRunner_->cancel(); gameRunner_->wait(); }
    if (sessionFile_.is_open()) sessionFile_.close();
    auto delFont = [](HFONT& f) { if (f) { DeleteObject(f); f = nullptr; } };
    delFont(fontUi_); delFont(fontBold_); delFont(fontTitle_); delFont(fontSubtitle_); delFont(fontMono_); delFont(fontPlay_);
    if (iconSmall_) DestroyIcon(iconSmall_);
    if (iconBig_) DestroyIcon(iconBig_);
}

bool App::create(int nCmdShow, std::wstring& error) {
    (void)nCmdShow;
    iconBig_ = (HICON)LoadImageW(hinst_, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    iconSmall_ = (HICON)LoadImageW(hinst_, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    if (!iconBig_) iconBig_ = LoadIconW(nullptr, IDI_APPLICATION);
    if (!iconSmall_) iconSmall_ = LoadIconW(nullptr, IDI_APPLICATION);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &App::WndProc;
    wc.hInstance = hinst_;
    wc.hIcon = iconBig_;
    wc.hIconSm = iconSmall_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = L"BulletsRecompLauncherWindow";
    if (!RegisterClassExW(&wc)) {
        error = L"Falha ao registrar a classe da janela.";
        return false;
    }

    RECT r = {0, 0, 900, 660};
    AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
    int w = r.right - r.left, h = r.bottom - r.top;
    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + ((wa.right - wa.left) - w) / 2;
    int y = wa.top + ((wa.bottom - wa.top) - h) / 2;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, appTitle().c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                x, y, w, h, nullptr, nullptr, hinst_, this);
    if (!hwnd) {
        error = L"Falha ao criar a janela do launcher.";
        return false;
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

    std::wstring exePath = getExe();
    std::wstring exeDir = parentDir(exePath);

    bool reportPresent = false, configPresent = false;
    std::wstring reportPath, configOverride;
    if (argv) {
        reportPath = parseArgValue(argc, argv, L"--report", reportPresent);
        configOverride = parseArgValue(argc, argv, L"--config", configPresent);
    }

    bool selftest = false;
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            if (wcscmp(argv[i], L"--selftest") == 0) selftest = true;
        }
    }

    int rc = 0;
    if (selftest) {
        rc = br::runSelfTest(exeDir, configPresent ? configOverride : L"", reportPath);
        if (argv) LocalFree(argv);
        return rc;
    }

    if (argv) LocalFree(argv);

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TAB_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icc);

    App app(hInstance, exePath, configPresent ? configOverride : L"");
    std::wstring error;
    if (!app.create(nCmdShow, error)) {
        MessageBoxW(nullptr, error.c_str(), L"10.000 Bullets — BulletsRecomp", MB_OK | MB_ICONERROR);
        return 1;
    }
    ShowWindow(app.hwnd(), nCmdShow);
    UpdateWindow(app.hwnd());
    return app.run();
}
