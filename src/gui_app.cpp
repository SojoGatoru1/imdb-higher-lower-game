#include "gui_app.h"

#include "admin_config.h"
#include "movie_data.h"
#include "movie_loader.h"
#include "progress_storage.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Image.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_JPEG_Image.H>
#include <FL/Fl_Multiline_Output.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Secret_Input.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

// ════════════════════════════════════════════════════════════════════════════
// Design tokens
// ════════════════════════════════════════════════════════════════════════════
namespace Design {
    inline Fl_Color rgb(int r, int g, int b) { return fl_rgb_color(r, g, b); }
    inline Fl_Color bg()          { return rgb(18,  22,  36); }
    inline Fl_Color surface()     { return rgb(24,  29,  46); }
    inline Fl_Color card()        { return rgb(32,  38,  58); }
    inline Fl_Color cardAlt()     { return rgb(40,  47,  70); }
    inline Fl_Color statBg()      { return rgb(44,  51,  78); }
    inline Fl_Color inputBg()     { return rgb(28,  34,  52); }
    inline Fl_Color headerBg()    { return rgb(20,  25,  42); }
    inline Fl_Color gold()        { return rgb(245, 197,  66); }
    inline Fl_Color goldDim()     { return rgb(180, 145,  50); }
    inline Fl_Color green()       { return rgb( 72, 175,  80); }
    inline Fl_Color orange()      { return rgb(245, 124,   0); }
    inline Fl_Color red()         { return rgb(200,  50,  50); }
    inline Fl_Color blue()        { return rgb( 74, 144, 217); }
    inline Fl_Color teal()        { return rgb( 42, 160, 140); }
    inline Fl_Color purple()      { return rgb(130,  80, 200); }
    inline Fl_Color streakWarm()  { return rgb( 55,  44,  18); }
    inline Fl_Color textPrimary() { return rgb(230, 235, 245); }
    inline Fl_Color textMuted()   { return rgb(140, 150, 185); }
    inline Fl_Color textFaint()   { return rgb( 80,  90, 120); }
    inline Fl_Color btnPrimary()  { return rgb( 55,  65, 100); }
    inline Fl_Color btnGreen()    { return rgb( 34,  90,  40); }
    inline Fl_Color btnBlue()     { return rgb( 30,  70, 120); }
    inline Fl_Color btnRed()      { return rgb( 90,  30,  30); }
    inline Fl_Color btnAmber()    { return rgb( 90,  75,  20); }
    inline Fl_Color btnGhost()    { return rgb( 38,  44,  65); }
    inline Fl_Color btnPurple()   { return rgb( 70,  30, 120); }
    inline Fl_Color btnSelected() { return rgb( 70, 110, 180); } // mode-select highlight
}

// ════════════════════════════════════════════════════════════════════════════
// Anonymous helpers
// ════════════════════════════════════════════════════════════════════════════
namespace {

class AppWindow : public Fl_Double_Window {
public:
    AppWindow(int w, int h, const char* t, MovieGameGUI* o)
        : Fl_Double_Window(w, h, t), owner_(o) {}
    void resize(int x, int y, int w, int h) override {
        Fl_Double_Window::resize(x, y, w, h);
        if (owner_) owner_->handleWindowResize(this, x, y, w, h);
    }
private:
    MovieGameGUI* owner_;
};

// Flat dark card background
void darkCard(Fl_Box* b, Fl_Color col) {
    b->box(FL_FLAT_BOX);
    b->color(col);
}

// Label-only box (no box border)
void darkLabel(Fl_Box* b, int size, Fl_Color col,
               int font  = FL_HELVETICA,
               int align = FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP) {
    b->box(FL_NO_BOX);
    b->labelfont(font);
    b->labelsize(size);
    b->labelcolor(col);
    b->align(align);
}

// Rounded action button — uses FL_ROUND_UP_BOX for a pill feel
void actionBtn(Fl_Button* b, Fl_Color bgCol, Fl_Color labelCol, int size = 15) {
    b->box(FL_ROUND_UP_BOX);
    b->color(bgCol);
    b->selection_color(fl_lighter(bgCol));
    b->labelcolor(labelCol);
    b->labelfont(FL_HELVETICA_BOLD);
    b->labelsize(size);
    b->down_box(FL_ROUND_DOWN_BOX);
}

// Large Higher/Lower game button with rounded box
void bigBtn(Fl_Button* b, Fl_Color bgCol) {
    b->box(FL_ROUND_UP_BOX);
    b->down_box(FL_ROUND_DOWN_BOX);
    b->color(bgCol);
    b->selection_color(fl_lighter(bgCol));
    b->labelcolor(Design::textPrimary());
    b->labelfont(FL_HELVETICA_BOLD);
    b->labelsize(21);
}

// Small bar / utility button (slightly rounded)
void barBtn(Fl_Button* b, Fl_Color bgCol, Fl_Color labelCol) {
    b->box(FL_ROUND_UP_BOX);
    b->down_box(FL_ROUND_DOWN_BOX);
    b->color(bgCol);
    b->selection_color(fl_lighter(bgCol));
    b->labelcolor(labelCol);
    b->labelfont(FL_HELVETICA_BOLD);
    b->labelsize(13);
}

// Dark-themed input field
void darkInput(Fl_Input* in, int size = 14) {
    in->box(FL_FLAT_BOX);
    in->color(Design::inputBg());
    in->textcolor(Design::textPrimary());
    in->cursor_color(Design::gold());
    in->labelcolor(Design::textMuted());
    in->textsize(size);
}

// ── Utility functions ────────────────────────────────────────────────────
std::string normalizePosterFileName(const std::string& text) {
    std::string result;
    bool lastUnderscore = false;
    for (char ch : text) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
            lastUnderscore = false;
        } else {
            if (!lastUnderscore && !result.empty()) { result.push_back('_'); lastUnderscore = true; }
        }
    }
    while (!result.empty() && result.back() == '_') result.pop_back();
    return result;
}

std::string findPosterPath(const std::string& movieName) {
    namespace fs = std::filesystem;
    const std::vector<std::string> exts = {".png",".jpg",".jpeg",".bmp"};
    const std::string norm = normalizePosterFileName(movieName);
    for (const fs::path& dir : {
            fs::path("assets")/"posters",
            fs::path("..")/"assets"/"posters",
            fs::current_path()/"assets"/"posters",
            fs::current_path()/".."/"assets"/"posters" })
        for (const auto& ext : exts) {
            fs::path p = dir / (norm + ext);
            if (fs::exists(p) && fs::is_regular_file(p)) return fs::absolute(p).string();
        }
    return "";
}

std::string rankBadge(int rank) {
    if (rank == 1) return "[#1] ";
    if (rank == 2) return "[#2] ";
    if (rank == 3) return "[#3] ";
    std::ostringstream s; s << "[#" << rank << "] "; return s.str();
}

std::string truncateTitle(const std::string& s, int maxChars) {
    if (static_cast<int>(s.size()) <= maxChars) return s;
    return s.substr(0, maxChars - 3) + "...";
}

} // namespace

// ════════════════════════════════════════════════════════════════════════════
// Constructor / Destructor
// ════════════════════════════════════════════════════════════════════════════
MovieGameGUI::MovieGameGUI()
    : currentUserMode_(UserMode::NoneMode),
      mpActive_(false), mpCurrentPlayer_(0), mpRoundsTotal_(10),
      mpMode_(MpMode::BestOf), mpP1Eliminated_(false), mpP2Eliminated_(false),
      baseMovies_(getDefaultMovies()),
      welcomeWindow_(nullptr), nameInput_(nullptr),
      welcomeTitleBox_(nullptr), welcomeSubtitleBox_(nullptr),
      greetingBox_(nullptr), playerStatusBox_(nullptr),
      datasetInfoBox_(nullptr), welcomeHintBox_(nullptr),
      welcomePlayerCard_(nullptr), welcomeNameLbl_(nullptr),
      welcomeSectionLbl_(nullptr),
      welcomeNewGameBtn_(nullptr), welcomeGuestBtn_(nullptr),
      welcomeContinueBtn_(nullptr),
      welcomeVsBtn_(nullptr), welcomeLogoutBtn_(nullptr),
      welcomeDivider_(nullptr), welcomeAdminSectionLbl_(nullptr),
      welcomeAdminBtn_(nullptr), welcomeExitBtn_(nullptr),
      welcomeFooterBg_(nullptr), welcomeHowToTitle_(nullptr),
      adminLoginWindow_(nullptr), adminIdInput_(nullptr),
      adminPasswordInput_(nullptr), adminLoginStatusBox_(nullptr),
      mpSetupWindow_(nullptr), mpP1Input_(nullptr), mpP2Input_(nullptr),
      mpRoundsValueBox_(nullptr), mpRoundsSlider_(nullptr),
      mpRulesBox_(nullptr), mpSetupStatusBox_(nullptr),
      mpPassWindow_(nullptr), mpPassTitleBox_(nullptr), mpPassInstructBox_(nullptr),
      mpResultsWindow_(nullptr), mpResultsTitleBox_(nullptr),
      mpResultsP1Box_(nullptr), mpResultsP2Box_(nullptr), mpResultsWinnerBox_(nullptr),
      gameWindow_(nullptr), gameHeaderBg_(nullptr),
      playerBox_(nullptr), scoreBox_(nullptr), livesBox_(nullptr),
      roundBox_(nullptr), streakBox_(nullptr),
      leftCardBg_(nullptr), leftPosterBox_(nullptr), leftPosterImage_(nullptr),
      leftTitleBox_(nullptr), leftRatingLabelBox_(nullptr), leftRatingValueBox_(nullptr),
      vsDividerBox_(nullptr),
      rightCardBg_(nullptr), rightPosterBox_(nullptr), rightPosterImage_(nullptr),
      rightTitleBox_(nullptr), rightQuestionBox_(nullptr),
      questionLabelBox_(nullptr), higherButton_(nullptr), lowerButton_(nullptr),
      feedbackBox_(nullptr), bottomBarBg_(nullptr), gameLogoutBtn_(nullptr),
      gameOverWindow_(nullptr), gameOverBg_(nullptr), gameOverTitleBox_(nullptr),
      finalScoreBox_(nullptr), endReasonBox_(nullptr),
      gameOverStreakBox_(nullptr), gameOverRankBox_(nullptr),
      historyWindow_(nullptr), historyBrowser_(nullptr),
      adminWindow_(nullptr), adminBrowser_(nullptr), adminSummaryBox_(nullptr),
      adminCsvPathInput_(nullptr), adminCsvStatusBox_(nullptr),
      scoreboardWindow_(nullptr), scoreboardBrowser_(nullptr),
      scoreboardSearchInput_(nullptr), scoreboardSummaryBox_(nullptr),
      mpScoreboardWindow_(nullptr), mpScoreboardBrowser_(nullptr),
      currentStreak_(0), bestStreak_(0)
{
    mpStreak_[0] = mpStreak_[1] = 0;
    mpBestStreak_[0] = mpBestStreak_[1] = 0;
    for (int i = 0; i < 4; ++i) welcomeStep_[i] = nullptr;

    Fl::scheme("gtk+");
    loadAdminCredentials();
    buildWelcomeWindow();
    buildAdminLoginWindow();
    buildMpSetupWindow();
    buildMpPassWindow();
    buildMpResultsWindow();
    buildMpScoreboardWindow();
    buildGameWindow();
    buildGameOverWindow();
    buildHistoryWindow();
    buildAdminWindow();
    buildScoreboardWindow();
    updateDatasetInfo();
    setGreetingMessage("Enter your name below, or play as a guest.");
    setWelcomeHint("Progress is saved automatically after every round.");
    updateWelcomeState();
}

MovieGameGUI::~MovieGameGUI() {
    clearPosterImages();
    delete mpScoreboardWindow_;
    delete scoreboardWindow_;
    delete adminWindow_;
    delete historyWindow_;
    delete gameOverWindow_;
    delete gameWindow_;
    delete mpResultsWindow_;
    delete mpPassWindow_;
    delete mpSetupWindow_;
    delete adminLoginWindow_;
    delete welcomeWindow_;
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Welcome window
// All widgets that need repositioning on resize are kept as member pointers.
// layoutWelcomeWindow() is called on every resize event.
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildWelcomeWindow() {
    const int W = 900, H = 580;
    welcomeWindow_ = new AppWindow(W, H, "Higher or Lower: IMDb Rating Game", this);
    welcomeWindow_->color(Design::surface());
    welcomeWindow_->size_range(780, 520);

    // Full-window dark background (always 0,0,W,H — resized in layout)
    Fl_Box* bgFill = new Fl_Box(0, 0, W, H, "");
    darkCard(bgFill, Design::surface());

    // ── Header bar ───────────────────────────────────────────────────────
    Fl_Box* headerBg = new Fl_Box(0, 0, W, 72, "");
    darkCard(headerBg, Design::headerBg());

    welcomeTitleBox_ = new Fl_Box(28, 8, 660, 36, "Higher or Lower: IMDb Rating Game");
    darkLabel(welcomeTitleBox_, 24, Design::gold(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    welcomeSubtitleBox_ = new Fl_Box(28, 42, 580, 24,
        "Guess which movie has the higher IMDb rating");
    darkLabel(welcomeSubtitleBox_, 13, Design::textMuted(), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    datasetInfoBox_ = new Fl_Box(720, 24, 166, 26, "");
    datasetInfoBox_->box(FL_NO_BOX);
    darkLabel(datasetInfoBox_, 13, Design::goldDim(), FL_HELVETICA_BOLD,
              FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);

    // ── Player card ──────────────────────────────────────────────────────
    welcomePlayerCard_ = new Fl_Box(28, 88, 844, 106, "");
    darkCard(welcomePlayerCard_, Design::card());

    welcomeNameLbl_ = new Fl_Box(52, 106, 120, 26, "Player Name");
    darkLabel(welcomeNameLbl_, 14, Design::textMuted(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    nameInput_ = new Fl_Input(182, 104, 290, 32);
    darkInput(nameInput_, 15);
    nameInput_->callback(nameChangedCb, this);
    nameInput_->when(FL_WHEN_CHANGED | FL_WHEN_ENTER_KEY_ALWAYS);

    greetingBox_ = new Fl_Box(498, 96, 356, 44, "");
    greetingBox_->box(FL_FLAT_BOX);
    greetingBox_->color(Design::statBg());
    greetingBox_->labelfont(FL_HELVETICA);
    greetingBox_->labelsize(13);
    greetingBox_->labelcolor(Design::textMuted());
    greetingBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    playerStatusBox_ = new Fl_Box(52, 152, 800, 30, "");
    darkLabel(playerStatusBox_, 13, Design::textFaint(), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    // ── "Start Playing" section ───────────────────────────────────────────
    welcomeSectionLbl_ = new Fl_Box(28, 206, 200, 22, "Start Playing");
    darkLabel(welcomeSectionLbl_, 13, Design::textMuted(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    // Four primary game buttons: New Game | Play as Guest | Continue Game | VS Mode
    // (Scoreboard is accessible only from inside an active game session)
    welcomeNewGameBtn_ = new Fl_Button(28, 234, 186, 48, "New Game");
    actionBtn(welcomeNewGameBtn_, Design::btnGreen(), Design::textPrimary(), 15);
    welcomeNewGameBtn_->callback(newGameButtonCb, this);

    welcomeGuestBtn_ = new Fl_Button(226, 234, 186, 48, "Play as Guest");
    actionBtn(welcomeGuestBtn_, Design::btnPrimary(), Design::textPrimary(), 15);
    welcomeGuestBtn_->callback(guestButtonCb, this);

    welcomeContinueBtn_ = new Fl_Button(424, 234, 186, 48, "Continue Game");
    actionBtn(welcomeContinueBtn_, Design::btnBlue(), Design::textPrimary(), 15);
    welcomeContinueBtn_->callback(continueButtonCb, this);

    welcomeVsBtn_ = new Fl_Button(622, 234, 186, 48, "VS Mode");
    actionBtn(welcomeVsBtn_, Design::btnPurple(), Design::rgb(200, 160, 255), 15);
    welcomeVsBtn_->callback(openMpSetupCb, this);

    // Logout button — starts hidden; shown only when a named player is active
    welcomeLogoutBtn_ = new Fl_Button(28, 292, 160, 36, "Logout");
    actionBtn(welcomeLogoutBtn_, Design::btnGhost(), Design::rgb(255, 180, 100), 13);
    welcomeLogoutBtn_->callback(logoutButtonCb, this);
    welcomeLogoutBtn_->hide();   // hidden until a player logs in

    welcomeHintBox_ = new Fl_Box(200, 292, 672, 26, "");
    darkLabel(welcomeHintBox_, 13, Design::textFaint(), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    // ── Divider ───────────────────────────────────────────────────────────
    welcomeDivider_ = new Fl_Box(28, 330, 844, 2, "");
    darkCard(welcomeDivider_, Design::statBg());

    // ── Admin + Exit row ──────────────────────────────────────────────────
    welcomeAdminSectionLbl_ = new Fl_Box(28, 344, 200, 22, "Administration");
    darkLabel(welcomeAdminSectionLbl_, 13, Design::textMuted(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    welcomeAdminBtn_ = new Fl_Button(28, 372, 172, 42, "Admin Login");
    actionBtn(welcomeAdminBtn_, Design::btnAmber(), Design::gold(), 14);
    welcomeAdminBtn_->callback(openAdminLoginCb, this);

    welcomeExitBtn_ = new Fl_Button(700, 372, 172, 42, "Exit");
    actionBtn(welcomeExitBtn_, Design::btnRed(), Design::rgb(255, 170, 170), 14);
    welcomeExitBtn_->callback(quitApplicationCb, this);

    // ── How-to-play footer ────────────────────────────────────────────────
    welcomeFooterBg_ = new Fl_Box(0, 426, W, 154, "");
    darkCard(welcomeFooterBg_, Design::card());

    welcomeHowToTitle_ = new Fl_Box(28, 436, 300, 24, "How to play");
    darkLabel(welcomeHowToTitle_, 14, Design::gold(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    const char* steps[4] = {
        "1.  Enter your player name  (or play as a guest, or use VS Mode for two players).",
        "2.  You are shown two movies — the left one has its IMDb rating revealed.",
        "3.  Guess whether the right movie's rating is HIGHER or LOWER.",
        "4.  Correct answer = +1 score.  Wrong answer = -1 life.  You start with 3 lives."
    };
    for (int i = 0; i < 4; ++i) {
        welcomeStep_[i] = new Fl_Box(28, 466 + i * 26, 840, 22, steps[i]);
        darkLabel(welcomeStep_[i], 13, Design::textMuted(), FL_HELVETICA,
                  FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    }

    welcomeWindow_->end();
    welcomeWindow_->resizable(welcomeWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Layout: Welcome window  — called every time the window is resized.
// All widgets are repositioned relative to (w, h).
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::layoutWelcomeWindow(int w, int h) {
    const int PAD  = 24;          // outer horizontal padding
    const int GAPX = 8;           // gap between buttons
    const int CARD_H_PLAYER = 106;
    const int HDR_H          = 72;
    const int BTN_H          = 48;
    const int FOOTER_H       = 154;

    // ── Header ────────────────────────────────────────────────────────────
    welcomeTitleBox_->resize(PAD + 4, 8, w - PAD * 2 - 200, 36);
    welcomeSubtitleBox_->resize(PAD + 4, 42, w - PAD * 2 - 200, 24);
    datasetInfoBox_->resize(w - 200, 24, 186, 26);

    // ── Player card ───────────────────────────────────────────────────────
    const int cardY  = HDR_H + 16;
    const int cardX  = PAD;
    const int cardW  = w - PAD * 2;
    welcomePlayerCard_->resize(cardX, cardY, cardW, CARD_H_PLAYER);
    welcomeNameLbl_->resize(cardX + 24, cardY + 18, 120, 26);

    // Input: fixed width up to available space
    const int inputX = cardX + 24 + 130;
    const int inputW = std::min(290, (cardW - 130 - 24 - 24) / 2);
    nameInput_->resize(inputX, cardY + 16, inputW, 32);

    // Greeting pill: fills right portion of player card
    const int greetX = inputX + inputW + 12;
    const int greetW = std::max(100, cardX + cardW - greetX - 12);
    greetingBox_->resize(greetX, cardY + 8, greetW, 44);

    // Status line below card
    playerStatusBox_->resize(cardX + 24, cardY + CARD_H_PLAYER + 6, cardW - 48, 28);

    // ── Start Playing section ─────────────────────────────────────────────
    const int sectY    = cardY + CARD_H_PLAYER + 42;
    welcomeSectionLbl_->resize(cardX, sectY, 200, 22);

    // Four game buttons in one row: New Game | Play as Guest | Continue Game | VS Mode
    const int btnRowY  = sectY + 26;
    const int totalGap = GAPX * 3;
    const int btnW     = (cardW - totalGap) / 4;
    welcomeNewGameBtn_->resize (cardX,                      btnRowY, btnW, BTN_H);
    welcomeGuestBtn_->resize   (cardX + (btnW + GAPX),     btnRowY, btnW, BTN_H);
    welcomeContinueBtn_->resize(cardX + (btnW + GAPX) * 2, btnRowY, btnW, BTN_H);
    welcomeVsBtn_->resize      (cardX + (btnW + GAPX) * 3, btnRowY,
                                cardW - (btnW + GAPX) * 3, BTN_H);

    // Logout button (small, left-aligned below button row, visible only when Player)
    const int logoutY = btnRowY + BTN_H + 6;
    welcomeLogoutBtn_->resize(cardX, logoutY, 160, 34);

    // Hint line sits to the right of the logout button (or full-width when logout hidden)
    welcomeHintBox_->resize(cardX + 172, logoutY + 4, cardW - 172, 24);

    // ── Divider ───────────────────────────────────────────────────────────
    const int divY = logoutY + 34 + 12;   // below logout/hint row
    welcomeDivider_->resize(cardX, divY, cardW, 2);

    // ── Admin + Exit row ──────────────────────────────────────────────────
    const int adminRowLblY = divY + 10;
    const int adminRowBtnY = adminRowLblY + 28;
    welcomeAdminSectionLbl_->resize(cardX, adminRowLblY, 200, 22);
    welcomeAdminBtn_->resize(cardX,         adminRowBtnY, 172, 42);
    welcomeExitBtn_->resize (cardX + cardW - 172, adminRowBtnY, 172, 42);

    // ── Footer ────────────────────────────────────────────────────────────
    // Ensure the footer never overlaps the Admin/Exit buttons above it.
    const int adminRowBottom = adminRowBtnY + 42 + 8;  // bottom of admin buttons + gap
    const int footerY = std::max(h - FOOTER_H, adminRowBottom);
    welcomeFooterBg_->resize(0, footerY, w, FOOTER_H);
    welcomeHowToTitle_->resize(PAD + 4, footerY + 10, 300, 24);
    for (int i = 0; i < 4; ++i)
        welcomeStep_[i]->resize(PAD + 4, footerY + 40 + i * 26, w - PAD * 2, 22);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Admin login window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildAdminLoginWindow() {
    adminLoginWindow_ = new AppWindow(480, 320, "Admin Login", this);
    adminLoginWindow_->color(Design::surface());

    Fl_Box* bg = new Fl_Box(0, 0, 480, 320, "");
    darkCard(bg, Design::surface());

    Fl_Box* hdr = new Fl_Box(0, 0, 480, 58, "");
    darkCard(hdr, Design::headerBg());

    Fl_Box* title = new Fl_Box(22, 10, 436, 38, "Admin Login");
    darkLabel(title, 22, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    Fl_Box* formCard = new Fl_Box(20, 70, 440, 150, "");
    darkCard(formCard, Design::card());

    Fl_Box* idLbl = new Fl_Box(44, 90, 100, 28, "Admin ID");
    darkLabel(idLbl, 14, Design::textMuted(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    adminIdInput_ = new Fl_Input(154, 88, 280, 32);
    darkInput(adminIdInput_, 14);

    Fl_Box* passLbl = new Fl_Box(44, 140, 100, 28, "Password");
    darkLabel(passLbl, 14, Design::textMuted(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    adminPasswordInput_ = new Fl_Secret_Input(154, 138, 280, 32);
    darkInput(adminPasswordInput_, 14);

    adminLoginStatusBox_ = new Fl_Box(44, 182, 396, 30, "");
    darkLabel(adminLoginStatusBox_, 13, Design::rgb(220, 80, 80), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    Fl_Button* loginBtn = new Fl_Button(154, 236, 160, 44, "Login");
    actionBtn(loginBtn, Design::btnAmber(), Design::gold(), 16);
    loginBtn->callback(adminLoginSubmitCb, this);

    Fl_Button* cancelBtn = new Fl_Button(326, 236, 134, 44, "Cancel");
    actionBtn(cancelBtn, Design::btnGhost(), Design::textMuted(), 14);
    cancelBtn->callback(adminLoginCancelCb, this);

    adminLoginWindow_->end();
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Multiplayer setup window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildMpSetupWindow() {
    mpSetupWindow_ = new AppWindow(560, 420, "VS Mode Setup", this);
    mpSetupWindow_->color(Design::surface());
    mpSetupWindow_->size_range(400, 340);

    Fl_Box* bg = new Fl_Box(0, 0, 560, 420, "");
    darkCard(bg, Design::surface());

    Fl_Box* hdr = new Fl_Box(0, 0, 560, 58, "");
    darkCard(hdr, Design::headerBg());
    Fl_Box* title = new Fl_Box(22, 10, 516, 38, "VS Mode — Local Multiplayer");
    darkLabel(title, 20, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    // Player names
    Fl_Box* formCard = new Fl_Box(20, 66, 520, 198, "");
    darkCard(formCard, Design::card());

    Fl_Box* p1Lbl = new Fl_Box(44, 84, 100, 26, "Player 1");
    darkLabel(p1Lbl, 14, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    mpP1Input_ = new Fl_Input(154, 82, 340, 30);
    darkInput(mpP1Input_, 14);
    mpP1Input_->value("Player 1");

    Fl_Box* p2Lbl = new Fl_Box(44, 128, 100, 26, "Player 2");
    darkLabel(p2Lbl, 14, Design::purple(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    mpP2Input_ = new Fl_Input(154, 126, 340, 30);
    darkInput(mpP2Input_, 14);
    mpP2Input_->value("Player 2");

    // Rounds row
    Fl_Box* roundsLbl = new Fl_Box(44, 174, 100, 26, "Rounds");
    darkLabel(roundsLbl, 14, Design::textMuted(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    mpRoundsSlider_ = new Fl_Value_Slider(154, 172, 270, 28);
    mpRoundsSlider_->type(FL_HORIZONTAL);
    mpRoundsSlider_->range(5, 20);
    mpRoundsSlider_->step(1);
    mpRoundsSlider_->value(10);
    mpRoundsSlider_->color(Design::statBg());
    mpRoundsSlider_->selection_color(Design::blue());
    mpRoundsSlider_->labelcolor(Design::textPrimary());
    mpRoundsSlider_->textcolor(Design::textPrimary());
    mpRoundsSlider_->textsize(13);
    mpRoundsSlider_->callback(mpRoundsSliderCb, this);

    mpRoundsValueBox_ = new Fl_Box(438, 172, 80, 28, "10 rounds");
    darkLabel(mpRoundsValueBox_, 13, Design::textPrimary(), FL_HELVETICA_BOLD,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    // ── Rules explanation (replaces game mode selection) ──────────────────
    Fl_Box* rulesCard = new Fl_Box(20, 272, 520, 74, "");
    darkCard(rulesCard, Design::card());

    mpRulesBox_ = new Fl_Box(36, 278, 490, 62,
        "Rules: Both players take turns guessing whether the next movie has a higher or lower "
        "IMDb rating. The player with the most correct answers after the selected number of rounds wins.");
    darkLabel(mpRulesBox_, 12, Design::textMuted(), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    // Status / error
    mpSetupStatusBox_ = new Fl_Box(20, 350, 520, 20, "");
    darkLabel(mpSetupStatusBox_, 13, Design::rgb(220, 80, 80), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    // Buttons — centered: (560 - 200 - 16 - 160) / 2 = 92 each side
    Fl_Button* startBtn = new Fl_Button(92, 374, 200, 42, "Start VS Game");
    actionBtn(startBtn, Design::btnGreen(), Design::textPrimary(), 15);
    startBtn->callback(mpStartCb, this);

    Fl_Button* cancelBtn = new Fl_Button(308, 374, 160, 42, "Cancel");
    actionBtn(cancelBtn, Design::btnGhost(), Design::textMuted(), 14);
    cancelBtn->callback(mpCancelSetupCb, this);

    mpSetupWindow_->end();
    mpSetupWindow_->resizable(mpSetupWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Multiplayer pass-device prompt window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildMpPassWindow() {
    mpPassWindow_ = new AppWindow(500, 260, "Pass Device", this);
    mpPassWindow_->color(Design::surface());

    Fl_Box* bg = new Fl_Box(0, 0, 500, 260, "");
    darkCard(bg, Design::surface());

    Fl_Box* hdr = new Fl_Box(0, 0, 500, 58, "");
    darkCard(hdr, Design::headerBg());

    mpPassTitleBox_ = new Fl_Box(22, 10, 456, 38, "");
    darkLabel(mpPassTitleBox_, 22, Design::gold(), FL_HELVETICA_BOLD,
              FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    Fl_Box* card = new Fl_Box(20, 70, 460, 128, "");
    darkCard(card, Design::card());

    mpPassInstructBox_ = new Fl_Box(40, 88, 420, 72, "");
    darkLabel(mpPassInstructBox_, 15, Design::textMuted(), FL_HELVETICA,
              FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    Fl_Button* readyBtn = new Fl_Button(160, 206, 180, 44, "I'm Ready  \xe2\x96\xb6");
    actionBtn(readyBtn, Design::btnGreen(), Design::textPrimary(), 15);
    readyBtn->callback(mpPassReadyCb, this);

    mpPassWindow_->end();
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Multiplayer results window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildMpResultsWindow() {
    mpResultsWindow_ = new AppWindow(560, 360, "VS Mode — Results", this);
    mpResultsWindow_->color(Design::surface());

    Fl_Box* bg = new Fl_Box(0, 0, 560, 360, "");
    darkCard(bg, Design::surface());

    Fl_Box* hdr = new Fl_Box(0, 0, 560, 58, "");
    darkCard(hdr, Design::headerBg());

    mpResultsTitleBox_ = new Fl_Box(22, 10, 516, 38, "VS Mode Results");
    darkLabel(mpResultsTitleBox_, 22, Design::gold(), FL_HELVETICA_BOLD,
              FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    // Two score cards side by side
    Fl_Box* p1Card = new Fl_Box(20, 70, 240, 160, "");
    darkCard(p1Card, Design::card());

    mpResultsP1Box_ = new Fl_Box(20, 70, 240, 160, "");
    mpResultsP1Box_->box(FL_NO_BOX);
    mpResultsP1Box_->labelfont(FL_HELVETICA_BOLD);
    mpResultsP1Box_->labelsize(16);
    mpResultsP1Box_->labelcolor(Design::gold());
    mpResultsP1Box_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    Fl_Box* p2Card = new Fl_Box(300, 70, 240, 160, "");
    darkCard(p2Card, Design::card());

    mpResultsP2Box_ = new Fl_Box(300, 70, 240, 160, "");
    mpResultsP2Box_->box(FL_NO_BOX);
    mpResultsP2Box_->labelfont(FL_HELVETICA_BOLD);
    mpResultsP2Box_->labelsize(16);
    mpResultsP2Box_->labelcolor(Design::purple());
    mpResultsP2Box_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    mpResultsWinnerBox_ = new Fl_Box(20, 240, 520, 50, "");
    mpResultsWinnerBox_->box(FL_FLAT_BOX);
    mpResultsWinnerBox_->color(Design::streakWarm());
    mpResultsWinnerBox_->labelfont(FL_HELVETICA_BOLD);
    mpResultsWinnerBox_->labelsize(22);
    mpResultsWinnerBox_->labelcolor(Design::gold());
    mpResultsWinnerBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    // Three buttons evenly spaced: (560 - 160*3 - 16*2) / 2 = 24px each side
    Fl_Button* menuBtn = new Fl_Button(24, 302, 160, 44, "Main Menu");
    actionBtn(menuBtn, Design::btnGhost(), Design::textMuted(), 14);
    menuBtn->callback(mpResultsMenuCb, this);

    Fl_Button* sbBtn = new Fl_Button(200, 302, 160, 44, "Scoreboard");
    actionBtn(sbBtn, Design::statBg(), Design::teal(), 14);
    sbBtn->callback(mpResultsScoreboardCb, this);

    Fl_Button* againBtn = new Fl_Button(376, 302, 160, 44, "Play Again");
    actionBtn(againBtn, Design::btnGreen(), Design::textPrimary(), 14);
    againBtn->callback(mpResultsPlayAgainCb, this);

    mpResultsWindow_->end();
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Multiplayer scoreboard window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildMpScoreboardWindow() {
    mpScoreboardWindow_ = new AppWindow(720, 440, "VS Mode — Scoreboard", this);
    mpScoreboardWindow_->color(Design::surface());
    mpScoreboardWindow_->size_range(560, 340);

    Fl_Box* bg = new Fl_Box(0, 0, 720, 440, ""); darkCard(bg, Design::surface());
    Fl_Box* hdr = new Fl_Box(0, 0, 720, 56, ""); darkCard(hdr, Design::headerBg());
    Fl_Box* titleBox = new Fl_Box(24, 10, 680, 36, "VS Mode — Scoreboard");
    darkLabel(titleBox, 22, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    Fl_Box* colHdr = new Fl_Box(20, 64, 680, 24,
        "  Rank  |  Player                         |  Score  |  Rounds  |  Result");
    darkCard(colHdr, Design::statBg());
    colHdr->labelfont(FL_HELVETICA_BOLD);
    colHdr->labelsize(12);
    colHdr->labelcolor(Design::textMuted());
    colHdr->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    mpScoreboardBrowser_ = new Fl_Hold_Browser(20, 92, 680, 300);
    mpScoreboardBrowser_->color(Design::card());
    mpScoreboardBrowser_->textcolor(Design::textPrimary());
    mpScoreboardBrowser_->textfont(FL_HELVETICA);
    mpScoreboardBrowser_->textsize(13);
    mpScoreboardBrowser_->selection_color(Design::statBg());

    Fl_Button* closeBtn = new Fl_Button(290, 400, 140, 32, "Close");
    barBtn(closeBtn, Design::statBg(), Design::textMuted());
    closeBtn->callback(closeChildWindowCb, mpScoreboardWindow_);

    mpScoreboardWindow_->end();
    mpScoreboardWindow_->resizable(mpScoreboardWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Game window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildGameWindow() {
    gameWindow_ = new AppWindow(1100, 700, "Higher or Lower: IMDb Rating Game", this);
    gameWindow_->color(Design::bg());
    gameWindow_->size_range(900, 600);

    gameHeaderBg_ = new Fl_Box(0, 0, 1100, 60, "");
    darkCard(gameHeaderBg_, Design::headerBg());

    playerBox_ = new Fl_Box(14, 10, 210, 40, "");
    darkCard(playerBox_, Design::statBg());
    playerBox_->labelfont(FL_HELVETICA_BOLD);
    playerBox_->labelsize(14);
    playerBox_->labelcolor(Design::textPrimary());
    playerBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    scoreBox_ = new Fl_Box(236, 10, 140, 40, "");
    darkCard(scoreBox_, Design::statBg());
    scoreBox_->labelfont(FL_HELVETICA_BOLD);
    scoreBox_->labelsize(16);
    scoreBox_->labelcolor(Design::gold());
    scoreBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    livesBox_ = new Fl_Box(388, 10, 130, 40, "");
    darkCard(livesBox_, Design::statBg());
    livesBox_->labelfont(FL_HELVETICA_BOLD);
    livesBox_->labelsize(16);
    livesBox_->labelcolor(Design::rgb(239, 83, 80));
    livesBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    roundBox_ = new Fl_Box(530, 10, 160, 40, "");
    darkCard(roundBox_, Design::statBg());
    roundBox_->labelfont(FL_HELVETICA_BOLD);
    roundBox_->labelsize(14);
    roundBox_->labelcolor(Design::textMuted());
    roundBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    streakBox_ = new Fl_Box(702, 10, 200, 40, "");
    darkCard(streakBox_, Design::streakWarm());
    streakBox_->labelfont(FL_HELVETICA_BOLD);
    streakBox_->labelsize(14);
    streakBox_->labelcolor(Design::gold());
    streakBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    leftCardBg_ = new Fl_Box(20, 70, 420, 450, "");
    darkCard(leftCardBg_, Design::card());

    leftPosterBox_ = new Fl_Box(30, 80, 400, 250, "");
    darkCard(leftPosterBox_, Design::bg());
    leftPosterBox_->labelsize(13);
    leftPosterBox_->labelcolor(Design::textMuted());
    leftPosterBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    leftTitleBox_ = new Fl_Box(30, 338, 400, 52, "");
    darkCard(leftTitleBox_, Design::card());
    leftTitleBox_->labelfont(FL_HELVETICA_BOLD);
    leftTitleBox_->labelsize(17);
    leftTitleBox_->labelcolor(Design::textPrimary());
    leftTitleBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    leftRatingLabelBox_ = new Fl_Box(30, 396, 400, 22, "IMDb RATING");
    darkCard(leftRatingLabelBox_, Design::card());
    leftRatingLabelBox_->labelfont(FL_HELVETICA_BOLD);
    leftRatingLabelBox_->labelsize(11);
    leftRatingLabelBox_->labelcolor(Design::textMuted());
    leftRatingLabelBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    leftRatingValueBox_ = new Fl_Box(30, 420, 400, 86, "");
    darkCard(leftRatingValueBox_, Design::card());
    leftRatingValueBox_->labelfont(FL_HELVETICA_BOLD);
    leftRatingValueBox_->labelsize(54);
    leftRatingValueBox_->labelcolor(Design::gold());
    leftRatingValueBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    vsDividerBox_ = new Fl_Box(458, 230, 84, 84, "VS");
    darkCard(vsDividerBox_, Design::bg());
    vsDividerBox_->labelfont(FL_HELVETICA_BOLD);
    vsDividerBox_->labelsize(28);
    vsDividerBox_->labelcolor(Design::statBg());
    vsDividerBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    rightCardBg_ = new Fl_Box(660, 70, 420, 450, "");
    darkCard(rightCardBg_, Design::card());

    rightPosterBox_ = new Fl_Box(670, 80, 400, 250, "");
    darkCard(rightPosterBox_, Design::bg());
    rightPosterBox_->labelsize(13);
    rightPosterBox_->labelcolor(Design::textMuted());
    rightPosterBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    rightTitleBox_ = new Fl_Box(670, 338, 400, 52, "");
    darkCard(rightTitleBox_, Design::card());
    rightTitleBox_->labelfont(FL_HELVETICA_BOLD);
    rightTitleBox_->labelsize(17);
    rightTitleBox_->labelcolor(Design::textPrimary());
    rightTitleBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    Fl_Box* rightRatingLbl = new Fl_Box(670, 396, 400, 22, "IMDb RATING");
    darkCard(rightRatingLbl, Design::card());
    rightRatingLbl->labelfont(FL_HELVETICA_BOLD);
    rightRatingLbl->labelsize(11);
    rightRatingLbl->labelcolor(Design::textMuted());
    rightRatingLbl->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    rightQuestionBox_ = new Fl_Box(670, 420, 400, 86, "?");
    darkCard(rightQuestionBox_, Design::card());
    rightQuestionBox_->labelfont(FL_HELVETICA_BOLD);
    rightQuestionBox_->labelsize(72);
    rightQuestionBox_->labelcolor(Design::textMuted());
    rightQuestionBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    questionLabelBox_ = new Fl_Box(440, 538, 220, 34, "Is the rating...");
    darkCard(questionLabelBox_, Design::bg());
    questionLabelBox_->labelfont(FL_HELVETICA_BOLD);
    questionLabelBox_->labelsize(14);
    questionLabelBox_->labelcolor(Design::textMuted());
    questionLabelBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    higherButton_ = new Fl_Button(300, 578, 220, 58, "HIGHER  \xe2\x96\xb2");
    bigBtn(higherButton_, Design::green());
    higherButton_->callback(higherButtonCb, this);

    lowerButton_ = new Fl_Button(580, 578, 220, 58, "LOWER  \xe2\x96\xbc");
    bigBtn(lowerButton_, Design::orange());
    lowerButton_->callback(lowerButtonCb, this);

    feedbackBox_ = new Fl_Box(20, 644, 1060, 36, "");
    darkCard(feedbackBox_, Design::surface());
    feedbackBox_->labelfont(FL_HELVETICA_BOLD);
    feedbackBox_->labelsize(14);
    feedbackBox_->labelcolor(Design::textPrimary());
    feedbackBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    bottomBarBg_ = new Fl_Box(0, 682, 1100, 18, "");
    darkCard(bottomBarBg_, Design::headerBg());

    Fl_Button* histBtn = new Fl_Button(20, 648, 118, 28, "History");
    barBtn(histBtn, Design::statBg(), Design::textMuted());
    histBtn->callback(showHistoryButtonCb, this);

    Fl_Button* sbBtn = new Fl_Button(146, 648, 128, 28, "Scoreboard");
    barBtn(sbBtn, Design::statBg(), Design::teal());
    sbBtn->callback(showScoreboardButtonCb, this);

    Fl_Button* menuBtn = new Fl_Button(950, 648, 130, 28, "\xe2\x86\x90 Main Menu");
    barBtn(menuBtn, Design::btnRed(), Design::rgb(255, 160, 160));
    menuBtn->callback(backToMenuCb, this);

    gameLogoutBtn_ = new Fl_Button(812, 648, 130, 28, "Logout");
    barBtn(gameLogoutBtn_, Design::btnGhost(), Design::rgb(255, 180, 100));
    gameLogoutBtn_->callback(gameLogoutCb, this);

    gameWindow_->end();
    gameWindow_->resizable(gameWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Game over window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildGameOverWindow() {
    gameOverWindow_ = new AppWindow(660, 440, "Game Over", this);
    gameOverWindow_->color(Design::surface());
    gameOverWindow_->size_range(560, 380);

    gameOverBg_ = new Fl_Box(0, 0, 660, 440, "");
    darkCard(gameOverBg_, Design::surface());

    gameOverTitleBox_ = new Fl_Box(60, 26, 540, 54, "GAME OVER");
    darkCard(gameOverTitleBox_, Design::surface());
    gameOverTitleBox_->labelfont(FL_HELVETICA_BOLD);
    gameOverTitleBox_->labelsize(38);
    gameOverTitleBox_->labelcolor(Design::red());
    gameOverTitleBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    finalScoreBox_ = new Fl_Box(60, 90, 540, 52, "");
    darkCard(finalScoreBox_, Design::card());
    finalScoreBox_->labelfont(FL_HELVETICA_BOLD);
    finalScoreBox_->labelsize(22);
    finalScoreBox_->labelcolor(Design::gold());
    finalScoreBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    endReasonBox_ = new Fl_Box(60, 150, 540, 44, "");
    darkCard(endReasonBox_, Design::surface());
    endReasonBox_->labelfont(FL_HELVETICA);
    endReasonBox_->labelsize(15);
    endReasonBox_->labelcolor(Design::textMuted());
    endReasonBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    gameOverStreakBox_ = new Fl_Box(60, 202, 540, 34, "");
    darkCard(gameOverStreakBox_, Design::streakWarm());
    gameOverStreakBox_->labelfont(FL_HELVETICA_BOLD);
    gameOverStreakBox_->labelsize(15);
    gameOverStreakBox_->labelcolor(Design::gold());
    gameOverStreakBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    gameOverRankBox_ = new Fl_Box(60, 244, 540, 30, "");
    darkCard(gameOverRankBox_, Design::surface());
    gameOverRankBox_->labelfont(FL_HELVETICA_BOLD);
    gameOverRankBox_->labelsize(14);
    gameOverRankBox_->labelcolor(Design::blue());
    gameOverRankBox_->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    Fl_Button* histBtn = new Fl_Button(50, 302, 135, 44, "History");
    actionBtn(histBtn, Design::statBg(), Design::textMuted(), 14);
    histBtn->callback(showHistoryButtonCb, this);

    Fl_Button* sbBtn = new Fl_Button(200, 302, 140, 44, "Scoreboard");
    actionBtn(sbBtn, Design::statBg(), Design::teal(), 14);
    sbBtn->callback(showScoreboardButtonCb, this);

    Fl_Button* playAgainBtn = new Fl_Button(356, 302, 140, 44, "Play Again");
    actionBtn(playAgainBtn, Design::btnGreen(), Design::textPrimary(), 14);
    playAgainBtn->callback(playAgainButtonCb, this);

    Fl_Button* menuBtn = new Fl_Button(512, 302, 120, 44, "Main Menu");
    actionBtn(menuBtn, Design::btnRed(), Design::rgb(255, 160, 160), 13);
    menuBtn->callback(gameOverToMenuCb, this);

    gameOverWindow_->end();
    gameOverWindow_->resizable(gameOverWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: History window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildHistoryWindow() {
    historyWindow_ = new AppWindow(760, 480, "Correct Answers History", this);
    historyWindow_->color(Design::surface());
    historyWindow_->size_range(620, 380);

    Fl_Box* bg = new Fl_Box(0, 0, 760, 480, ""); darkCard(bg, Design::surface());
    Fl_Box* hdr = new Fl_Box(0, 0, 760, 56, ""); darkCard(hdr, Design::headerBg());
    Fl_Box* titleBox = new Fl_Box(24, 10, 700, 36, "Correct Answers History");
    darkLabel(titleBox, 22, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    historyBrowser_ = new Fl_Hold_Browser(20, 64, 720, 372);
    historyBrowser_->color(Design::card());
    historyBrowser_->textcolor(Design::textPrimary());
    historyBrowser_->textfont(FL_HELVETICA);
    historyBrowser_->textsize(14);
    historyBrowser_->selection_color(Design::statBg());

    Fl_Button* closeBtn = new Fl_Button(310, 442, 140, 32, "Close");
    barBtn(closeBtn, Design::statBg(), Design::textMuted());
    closeBtn->callback(closeChildWindowCb, historyWindow_);

    historyWindow_->end();
    historyWindow_->resizable(historyWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Admin dashboard window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildAdminWindow() {
    adminWindow_ = new AppWindow(940, 612, "Admin Dashboard", this);
    adminWindow_->color(Design::surface());
    adminWindow_->size_range(800, 540);

    Fl_Box* bg = new Fl_Box(0, 0, 940, 612, ""); darkCard(bg, Design::surface());
    Fl_Box* hdr = new Fl_Box(0, 0, 940, 58, ""); darkCard(hdr, Design::headerBg());
    Fl_Box* titleBox = new Fl_Box(24, 10, 860, 38, "Admin Dashboard");
    darkLabel(titleBox, 24, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    adminSummaryBox_ = new Fl_Box(20, 66, 900, 30, "");
    darkCard(adminSummaryBox_, Design::statBg());
    adminSummaryBox_->labelfont(FL_HELVETICA_BOLD);
    adminSummaryBox_->labelsize(13);
    adminSummaryBox_->labelcolor(Design::textPrimary());
    adminSummaryBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    adminBrowser_ = new Fl_Hold_Browser(20, 104, 900, 316);
    adminBrowser_->color(Design::card());
    adminBrowser_->textcolor(Design::textPrimary());
    adminBrowser_->textsize(13);
    adminBrowser_->selection_color(Design::statBg());

    Fl_Box* csvLbl = new Fl_Box(20, 432, 148, 28, "Extra Movies CSV");
    darkLabel(csvLbl, 13, Design::textMuted(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    adminCsvPathInput_ = new Fl_Input(172, 430, 440, 30);
    darkInput(adminCsvPathInput_, 13);
    adminCsvPathInput_->value("extra_movies.csv");

    Fl_Button* loadCsvBtn = new Fl_Button(622, 428, 120, 34, "Load CSV");
    actionBtn(loadCsvBtn, Design::btnBlue(), Design::textPrimary(), 13);
    loadCsvBtn->callback(adminLoadCsvButtonCb, this);

    Fl_Button* refreshBtn = new Fl_Button(752, 428, 80, 34, "Refresh");
    actionBtn(refreshBtn, Design::btnGhost(), Design::textMuted(), 13);
    refreshBtn->callback(adminRefreshButtonCb, this);

    adminCsvStatusBox_ = new Fl_Box(20, 472, 900, 26, "");
    darkLabel(adminCsvStatusBox_, 12, Design::textFaint(), FL_HELVETICA,
              FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    Fl_Button* sbBtn = new Fl_Button(20, 514, 200, 36, "View Scoreboard");
    actionBtn(sbBtn, Design::statBg(), Design::teal(), 13);
    sbBtn->callback(adminShowScoreboardButtonCb, this);

    Fl_Button* closeBtn = new Fl_Button(790, 514, 130, 36, "Close");
    actionBtn(closeBtn, Design::btnGhost(), Design::textMuted(), 13);
    closeBtn->callback(closeChildWindowCb, adminWindow_);

    adminWindow_->end();
    adminWindow_->resizable(adminWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Build: Scoreboard window
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::buildScoreboardWindow() {
    scoreboardWindow_ = new AppWindow(980, 580, "Player Scoreboard", this);
    scoreboardWindow_->color(Design::surface());
    scoreboardWindow_->size_range(820, 480);

    Fl_Box* bg = new Fl_Box(0, 0, 980, 580, ""); darkCard(bg, Design::surface());
    Fl_Box* hdr = new Fl_Box(0, 0, 980, 58, ""); darkCard(hdr, Design::headerBg());
    Fl_Box* titleBox = new Fl_Box(24, 10, 700, 38, "Player Scoreboard");
    darkLabel(titleBox, 24, Design::gold(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    scoreboardSummaryBox_ = new Fl_Box(20, 66, 940, 32, "");
    darkCard(scoreboardSummaryBox_, Design::statBg());
    scoreboardSummaryBox_->labelfont(FL_HELVETICA_BOLD);
    scoreboardSummaryBox_->labelsize(13);
    scoreboardSummaryBox_->labelcolor(Design::textPrimary());
    scoreboardSummaryBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    Fl_Box* searchLbl = new Fl_Box(20, 108, 68, 26, "Filter:");
    darkLabel(searchLbl, 13, Design::textMuted(), FL_HELVETICA_BOLD, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    scoreboardSearchInput_ = new Fl_Input(90, 106, 290, 30);
    darkInput(scoreboardSearchInput_, 13);
    scoreboardSearchInput_->callback(scoreboardSearchChangedCb, this);
    scoreboardSearchInput_->when(FL_WHEN_CHANGED);

    Fl_Box* colHdr = new Fl_Box(20, 144, 940, 24,
        "  Rank  |  Player                      |  Score  |  Lives  |  Rounds  |  Max  |  Remaining  |  Current Movie");
    darkCard(colHdr, Design::statBg());
    colHdr->labelfont(FL_HELVETICA_BOLD);
    colHdr->labelsize(12);
    colHdr->labelcolor(Design::textMuted());
    colHdr->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    scoreboardBrowser_ = new Fl_Hold_Browser(20, 168, 940, 362);
    scoreboardBrowser_->color(Design::card());
    scoreboardBrowser_->textcolor(Design::textPrimary());
    scoreboardBrowser_->textfont(FL_HELVETICA);
    scoreboardBrowser_->textsize(13);
    scoreboardBrowser_->selection_color(Design::statBg());

    Fl_Button* refreshBtn = new Fl_Button(20, 538, 130, 30, "Refresh");
    barBtn(refreshBtn, Design::statBg(), Design::textMuted());
    refreshBtn->callback(refreshScoreboardButtonCb, this);

    Fl_Button* closeBtn = new Fl_Button(828, 538, 130, 30, "Close");
    barBtn(closeBtn, Design::btnRed(), Design::rgb(255, 160, 160));
    closeBtn->callback(closeChildWindowCb, scoreboardWindow_);

    scoreboardWindow_->end();
    scoreboardWindow_->resizable(scoreboardWindow_);
}

// ════════════════════════════════════════════════════════════════════════════
// Data helpers
// ════════════════════════════════════════════════════════════════════════════
std::vector<Movie> MovieGameGUI::getAllMoviesForSession() const {
    std::vector<Movie> combined = baseMovies_;
    appendUniqueMovies(combined, loadedMovies_);
    return combined;
}

void MovieGameGUI::updateDatasetInfo() {
    std::ostringstream out;
    out << getAllMoviesForSession().size() << " movies";
    datasetInfoBox_->copy_label(out.str().c_str());
    datasetInfoBox_->redraw();
}

void MovieGameGUI::setGreetingMessage(const std::string& text) {
    greetingBox_->copy_label(text.c_str());
    greetingBox_->redraw();
}

void MovieGameGUI::setWelcomeHint(const std::string& text) {
    welcomeHintBox_->copy_label(text.c_str());
    welcomeHintBox_->redraw();
}

void MovieGameGUI::setAdminCsvStatus(const std::string& text) {
    adminCsvStatusBox_->copy_label(text.c_str());
    adminCsvStatusBox_->redraw();
}

void MovieGameGUI::updateWelcomeState() {
    const std::string player = nameInput_->value();

    // ── No name typed — neutral state ────────────────────────────────────
    if (player.empty()) {
        // Only reset mode if not already in a privileged session
        if (currentUserMode_ == UserMode::NoneMode || currentUserMode_ == UserMode::Guest) {
            currentUserMode_ = UserMode::NoneMode;
        }
        playerStatusBox_->copy_label(
            "Enter a player name to save progress, or play as a guest.");
        playerStatusBox_->redraw();
        setGreetingMessage("Enter your name below, or choose a play mode above.");
        setWelcomeHint("");
        // Hide logout: no player is logged in
        if (welcomeLogoutBtn_) welcomeLogoutBtn_->hide();
        if (welcomeWindow_) welcomeWindow_->redraw();
        return;
    }

    // ── Named player ─────────────────────────────────────────────────────
    // Only promote to Player when a name is present AND not already Admin
    if (currentUserMode_ != UserMode::Admin) {
        currentUserMode_ = UserMode::Player;
    }

    std::ostringstream greet;
    greet << "Welcome back, " << player << "!";
    setGreetingMessage(greet.str());

    if (hasSavedProgress(player)) {
        GameProgress progress;
        std::string error;
        if (loadPlayerProgress(player, progress, error)) {
            std::ostringstream info;
            info << "Save found \xe2\x80\x94 Score: " << progress.score
                 << "   Lives: " << progress.lives
                 << "   Round: " << progress.roundsPlayed << "/" << progress.maxRounds;
            playerStatusBox_->copy_label(info.str().c_str());
            setWelcomeHint("Saved game found. Click Continue Game to resume, or New Game to start fresh.");
        } else {
            playerStatusBox_->copy_label("A save file exists but could not be read.");
            setWelcomeHint("");
        }
    } else {
        playerStatusBox_->copy_label(
            "No saved progress for this player. Start a New Game to begin.");
        setWelcomeHint("Progress is saved automatically after every round.");
    }
    playerStatusBox_->redraw();

    // Welcome-screen logout button is intentionally not shown (removed from start page)
    if (welcomeLogoutBtn_) {
        welcomeLogoutBtn_->hide();
    }
    if (welcomeWindow_) welcomeWindow_->redraw();
}

// ════════════════════════════════════════════════════════════════════════════
// Admin login helpers
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::showAdminLogin() {
    if (adminIdInput_)        adminIdInput_->value("");
    if (adminPasswordInput_)  adminPasswordInput_->value("");
    if (adminLoginStatusBox_) adminLoginStatusBox_->copy_label("");
    adminLoginWindow_->show();
}

void MovieGameGUI::hideAdminLogin() { adminLoginWindow_->hide(); }

void MovieGameGUI::adminLoginAction() {
    if (!verifyAdminLogin(adminIdInput_->value(), adminPasswordInput_->value())) {
        adminLoginStatusBox_->copy_label("Incorrect ID or password. Please try again.");
        adminLoginStatusBox_->redraw();
        return;
    }
    currentUserMode_ = UserMode::Admin;
    // Admin is not a named player — hide the logout button on the welcome screen
    if (welcomeLogoutBtn_) welcomeLogoutBtn_->hide();
    hideAdminLogin();
    refreshAdminWindow();
    adminWindow_->show();
}

// ════════════════════════════════════════════════════════════════════════════
// Navigation
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::returnToMainMenu() {
    if (!mpActive_) saveCurrentProgress();
    mpActive_ = false;
    gameWindow_->hide();
    gameOverWindow_->hide();
    historyWindow_->hide();
    mpPassWindow_->hide();
    mpResultsWindow_->hide();
    if (scoreboardWindow_) scoreboardWindow_->hide();
    updateWelcomeState();
    welcomeWindow_->show();
}

// ════════════════════════════════════════════════════════════════════════════
// Logout
// Saves in-progress game if a named player session is active, clears all
// session state, resets mode to NoneMode, clears the name input, and returns
// to the welcome screen in a fully logged-out neutral state.
// Does NOT close the application.
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::logoutCurrentUser() {
    // 1. Save any in-flight progress (no-op for Guest)
    if (!mpActive_) saveCurrentProgress();
    mpActive_ = false;

    // 2. Close all game/overlay windows
    if (gameWindow_)       gameWindow_->hide();
    if (gameOverWindow_)   gameOverWindow_->hide();
    if (historyWindow_)    historyWindow_->hide();
    if (scoreboardWindow_) scoreboardWindow_->hide();
    if (adminWindow_)      adminWindow_->hide();
    if (mpPassWindow_)     mpPassWindow_->hide();
    if (mpResultsWindow_)  mpResultsWindow_->hide();

    // 3. Reset session state
    currentPlayerName_.clear();
    currentStreak_ = 0;
    bestStreak_    = 0;

    // 4. Return to neutral — not Guest, not Player, not Admin
    currentUserMode_ = UserMode::NoneMode;

    // 5. Clear the name input field so the welcome screen is blank
    if (nameInput_) nameInput_->value("");

    // 6. Refresh welcome screen and show it
    updateWelcomeState();    // hides logout button, resets greeting
    if (welcomeWindow_) welcomeWindow_->show();
}

// ════════════════════════════════════════════════════════════════════════════
// Multiplayer session accessor
// ════════════════════════════════════════════════════════════════════════════
GameSession& MovieGameGUI::mpCurrentSession() {
    return mpSession_[mpCurrentPlayer_];
}
const GameSession& MovieGameGUI::mpCurrentSession() const {
    return mpSession_[mpCurrentPlayer_];
}

// ════════════════════════════════════════════════════════════════════════════
// Multiplayer flow
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::showMpSetup() {
    if (mpSetupStatusBox_) mpSetupStatusBox_->copy_label("");
    mpSetupWindow_->show();
}

void MovieGameGUI::startMpGame() {
    // Validate names
    std::string n1 = mpP1Input_->value();
    std::string n2 = mpP2Input_->value();
    if (n1.empty() || n2.empty()) {
        mpSetupStatusBox_->copy_label("Please enter names for both players.");
        mpSetupStatusBox_->redraw();
        return;
    }
    if (n1 == n2) {
        mpSetupStatusBox_->copy_label("Player names must be different.");
        mpSetupStatusBox_->redraw();
        return;
    }
    mpP1Name_ = n1;
    mpP2Name_ = n2;
    mpRoundsTotal_ = static_cast<int>(mpRoundsSlider_->value());
    mpCurrentPlayer_ = 0;
    mpP1Eliminated_ = false;
    mpP2Eliminated_ = false;
    mpStreak_[0] = mpStreak_[1] = 0;
    mpBestStreak_[0] = mpBestStreak_[1] = 0;
    mpActive_ = true;

    // Start both sessions with the same movie pool (same DSA algorithms)
    const std::vector<Movie> movies = getAllMoviesForSession();
    mpSession_[0].startNewGame(mpP1Name_, movies);
    mpSession_[1].startNewGame(mpP2Name_, movies);
    // Override maxRounds to match slider
    // We must reload with a custom max — use GameProgress to set it
    for (int i = 0; i < 2; ++i) {
        GameProgress gp = mpSession_[i].exportProgress();
        gp.maxRounds = mpRoundsTotal_;
        mpSession_[i].loadProgress(gp);
    }

    mpSetupWindow_->hide();
    mpBeginPlayerTurn(0);  // show "pass device" for P1
}

void MovieGameGUI::mpBeginPlayerTurn(int player) {
    // Show pass-device prompt so the other player looks away
    mpCurrentPlayer_ = player;
    const std::string name = (player == 0) ? mpP1Name_ : mpP2Name_;

    std::ostringstream title;
    title << (player == 0 ? "Player 1" : "Player 2") << "'s Turn";
    mpPassTitleBox_->copy_label(title.str().c_str());

    std::ostringstream instruct;
    instruct << "Pass the device to " << name << ".\n"
             << "When " << name << " is ready, click the button below.";
    mpPassInstructBox_->copy_label(instruct.str().c_str());

    mpPassWindow_->show();
}

void MovieGameGUI::mpStartPlayerTurn() {
    // Called after the pass-device "I'm Ready" button
    mpPassWindow_->hide();

    GameSession& sess = mpCurrentSession();
    if (!sess.exportProgress().hasPendingNext) {
        sess.prepareNextRound();
    }
    refreshMpGameScreen();
    gameWindow_->show();
}

void MovieGameGUI::handleMpGuess(char guessHL) {
    GameSession& sess = mpCurrentSession();
    bool wasCorrect = false;
    Movie revealedMovie;
    if (!sess.submitGuess(guessHL, wasCorrect, revealedMovie)) return;

    const int p = mpCurrentPlayer_;
    if (wasCorrect) {
        ++mpStreak_[p];
        if (mpStreak_[p] > mpBestStreak_[p]) mpBestStreak_[p] = mpStreak_[p];
    } else {
        mpStreak_[p] = 0;
    }

    // Feedback
    std::ostringstream fb;
    if (wasCorrect) {
        fb << "\xe2\x9c\x94  Correct!  "
           << revealedMovie.name << "  \xe2\x80\x94  " << formatRating(revealedMovie.rating);
        if (mpStreak_[p] >= 3) fb << "   \xf0\x9f\x94\xa5 Streak: " << mpStreak_[p] << "!";
    } else {
        fb << "\xe2\x9c\x98  Wrong!  "
           << revealedMovie.name << "  \xe2\x80\x94  " << formatRating(revealedMovie.rating)
           << "  (-1 life)";
    }
    feedbackBox_->copy_label(fb.str().c_str());
    feedbackBox_->labelcolor(wasCorrect ? Design::green() : Design::red());
    feedbackBox_->redraw();

    // Popup
    std::ostringstream popup;
    popup << revealedMovie.name << "\nIMDb Rating: " << formatRating(revealedMovie.rating)
          << "\n\n" << (wasCorrect ? "\xe2\x9c\x94 Correct!" : "\xe2\x9c\x98 Incorrect!");
    fl_message("%s", popup.str().c_str());

    mpEndPlayerTurn();
}

void MovieGameGUI::mpEndPlayerTurn() {
    GameSession& sess = mpCurrentSession();
    const int p = mpCurrentPlayer_;
    const bool turnOver = sess.isGameOver();

    if (turnOver) {
        gameWindow_->hide();
        // Check if both players have finished
        const bool p0Done = mpSession_[0].isGameOver();
        const bool p1Done = mpSession_[1].isGameOver();

        if (p == 0 && !p1Done) {
            // P1 just finished — let P2 play
            mpBeginPlayerTurn(1);
        } else {
            // Both done
            showMpResults();
        }
    } else {
        // Prepare next round for this player
        sess.prepareNextRound();
        refreshMpGameScreen();
        gameWindow_->redraw();
    }
}

void MovieGameGUI::showMpResults() {
    gameWindow_->hide();
    mpPassWindow_->hide();

    const int s0 = mpSession_[0].getScore();
    const int s1 = mpSession_[1].getScore();

    // Build result strings for each player
    auto buildResult = [&](int p) -> std::string {
        std::ostringstream s;
        const GameSession& sess = mpSession_[p];
        const std::string& name = (p == 0) ? mpP1Name_ : mpP2Name_;
        s << name << "\n\n"
          << "Score: " << sess.getScore() << "\n"
          << "Lives: " << sess.getLives() << "\n"
          << "Rounds: " << sess.getRoundsPlayed() << "/" << mpRoundsTotal_ << "\n"
          << "Best Streak: " << mpBestStreak_[p];
        return s.str();
    };

    mpResultsP1Box_->copy_label(buildResult(0).c_str());
    mpResultsP2Box_->copy_label(buildResult(1).c_str());

    // Determine winner (Best Of only)
    std::string winner = (s0 > s1) ? mpP1Name_ + " wins!" :
                         (s1 > s0) ? mpP2Name_ + " wins!" : "It's a tie!";

    mpResultsWinnerBox_->copy_label(winner.c_str());

    // Persist VS result so the MP scoreboard can show it later
    std::string vsErr;
    appendVsResult(mpP1Name_, s0, mpP2Name_, s1, winner, mpRoundsTotal_, vsErr);

    mpResultsWindow_->show();
}

void MovieGameGUI::refreshMpGameScreen() {
    if (gameLogoutBtn_) gameLogoutBtn_->hide();

    const GameSession& sess = mpCurrentSession();
    const int p = mpCurrentPlayer_;
    const std::string& name = (p == 0) ? mpP1Name_ : mpP2Name_;

    std::ostringstream pt;
    pt << (p == 0 ? "P1: " : "P2: ") << name;
    playerBox_->copy_label(pt.str().c_str());
    playerBox_->color(p == 0 ? Design::statBg() : Design::rgb(50, 30, 80));
    playerBox_->redraw();

    std::ostringstream st; st << "Score: " << sess.getScore();
    scoreBox_->copy_label(st.str().c_str());

    std::ostringstream lt; lt << "\xe2\x9d\xa4  " << sess.getLives();
    livesBox_->copy_label(lt.str().c_str());

    std::ostringstream rt;
    rt << "Round " << (sess.getRoundsPlayed() + 1) << "/" << mpRoundsTotal_;
    roundBox_->copy_label(rt.str().c_str());

    std::ostringstream skt;
    skt << "\xf0\x9f\x94\xa5 " << mpStreak_[p] << "   Best: " << mpBestStreak_[p];
    streakBox_->copy_label(skt.str().c_str());

    feedbackBox_->copy_label("Does the right movie have a HIGHER or LOWER IMDb rating?");
    feedbackBox_->labelcolor(Design::textMuted());
    feedbackBox_->redraw();

    // Redirect higher/lower buttons to MP callbacks
    higherButton_->callback(mpHigherButtonCb, this);
    lowerButton_->callback(mpLowerButtonCb, this);

    // Load poster cards from the active MP session
    const Movie& cur = sess.getCurrentMovie();
    loadPosterIntoBox(leftPosterBox_, findPosterPath(cur.name), leftPosterImage_,
                      "No poster\nassets/posters/");
    leftTitleBox_->copy_label(truncateTitle(cur.name, 34).c_str());
    leftRatingValueBox_->copy_label(formatRating(cur.rating).c_str());
    leftTitleBox_->redraw();
    leftRatingValueBox_->redraw();

    const Movie& nxt = sess.getPendingNextMovie();
    loadPosterIntoBox(rightPosterBox_, findPosterPath(nxt.name), rightPosterImage_,
                      "No poster\nassets/posters/");
    rightTitleBox_->copy_label(truncateTitle(nxt.name, 34).c_str());
    rightTitleBox_->redraw();
    rightQuestionBox_->copy_label("?");
    rightQuestionBox_->redraw();

    gameWindow_->redraw();
}

// ════════════════════════════════════════════════════════════════════════════
// Single-player game flow
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::startGame(bool continueSavedGame) {
    currentPlayerName_ = nameInput_->value();
    if (currentPlayerName_.empty()) { fl_alert("Please enter a player name first."); return; }
    currentUserMode_ = UserMode::Player;
    currentStreak_ = 0; bestStreak_ = 0;
    mpActive_ = false;

    if (continueSavedGame && hasSavedProgress(currentPlayerName_)) {
        GameProgress progress;
        std::string error;
        if (!loadPlayerProgress(currentPlayerName_, progress, error) ||
            !session_.loadProgress(progress)) {
            fl_alert("Could not continue the saved game."); return;
        }
    } else {
        session_.startNewGame(currentPlayerName_, getAllMoviesForSession());
        saveCurrentProgress();
    }

    if (session_.isGameOver()) { showGameOverScreen(); return; }
    if (!session_.exportProgress().hasPendingNext) session_.prepareNextRound();
    saveCurrentProgress();
    showGameScreen();
}

void MovieGameGUI::startGuestGame() {
    currentUserMode_ = UserMode::Guest;
    currentPlayerName_ = "Guest";
    currentStreak_ = 0; bestStreak_ = 0;
    mpActive_ = false;
    // Hide logout for guest — guests don't have a session to log out of
    if (welcomeLogoutBtn_) welcomeLogoutBtn_->hide();
    session_.startNewGame("Guest", getAllMoviesForSession());
    session_.prepareNextRound();
    showGameScreen();
}

void MovieGameGUI::continueGameAction() {
    if (std::string(nameInput_->value()).empty()) { fl_alert("Enter a player name first."); return; }
    if (!hasSavedProgress(nameInput_->value())) { fl_alert("No saved progress exists for this player yet."); return; }
    startGame(true);
}

void MovieGameGUI::saveCurrentProgress() {
    // Only a fully logged-in named player has saves; guard against Guest and NoneMode
    if (currentUserMode_ != UserMode::Player || mpActive_) return;
    if (session_.getPlayerName().empty()) return;
    std::string error;
    savePlayerProgress(session_.exportProgress(), error);
}

void MovieGameGUI::finishAndClearSave() {
    if (currentUserMode_ != UserMode::Player || mpActive_) return;
    std::string error;
    deletePlayerProgress(session_.getPlayerName(), error);
}

void MovieGameGUI::handleGuess(char guessHL) {
    bool wasCorrect = false;
    Movie revealedMovie;
    if (!session_.submitGuess(guessHL, wasCorrect, revealedMovie)) return;

    if (wasCorrect) { ++currentStreak_; if (currentStreak_ > bestStreak_) bestStreak_ = currentStreak_; }
    else            { currentStreak_ = 0; }

    std::ostringstream fb;
    if (wasCorrect) {
        fb << "\xe2\x9c\x94  Correct!  "
           << revealedMovie.name << "  \xe2\x80\x94  " << formatRating(revealedMovie.rating);
        if (currentStreak_ >= 3) fb << "   \xf0\x9f\x94\xa5 Streak: " << currentStreak_ << "!";
    } else {
        fb << "\xe2\x9c\x98  Wrong!  "
           << revealedMovie.name << "  \xe2\x80\x94  " << formatRating(revealedMovie.rating)
           << "  (You lost 1 life)";
    }
    feedbackBox_->copy_label(fb.str().c_str());
    feedbackBox_->labelcolor(wasCorrect ? Design::green() : Design::orange());
    feedbackBox_->redraw();

    std::ostringstream popup;
    popup << revealedMovie.name << "\nIMDb Rating: " << formatRating(revealedMovie.rating)
          << "\n\n" << (wasCorrect ? "\xe2\x9c\x94 Correct!" : "\xe2\x9c\x98 Incorrect!");
    if (wasCorrect && currentStreak_ >= 3) popup << "\nStreak: " << currentStreak_;
    fl_message("%s", popup.str().c_str());

    if (session_.isGameOver()) {
        // Append this completed session to the player's persistent history (.hist)
        if (currentUserMode_ == UserMode::Player && !mpActive_) {
            std::string err;
            appendCompletedGame(session_.exportProgress(), err);
        }
        finishAndClearSave();  // remove in-progress .sav so Continue Game isn't offered
        if (scoreboardWindow_ && scoreboardWindow_->shown()) refreshScoreboardWindow();
        showGameOverScreen();
        return;
    }

    session_.prepareNextRound();
    saveCurrentProgress();
    if (scoreboardWindow_ && scoreboardWindow_->shown()) refreshScoreboardWindow();
    refreshGameScreen();
}

void MovieGameGUI::showGameScreen() {
    mpActive_ = false;
    welcomeWindow_->hide();
    gameOverWindow_->hide();
    // Re-wire buttons to single-player callbacks
    higherButton_->callback(higherButtonCb, this);
    lowerButton_->callback(lowerButtonCb, this);
    refreshGameScreen();
    gameWindow_->show();
}

// ════════════════════════════════════════════════════════════════════════════
// Poster helpers
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::clearPosterImages() {
    if (leftPosterBox_)  leftPosterBox_->image(nullptr);
    if (rightPosterBox_) rightPosterBox_->image(nullptr);
    delete leftPosterImage_;  leftPosterImage_  = nullptr;
    delete rightPosterImage_; rightPosterImage_ = nullptr;
}

void MovieGameGUI::loadPosterIntoBox(Fl_Box* box, const std::string& path,
                                     Fl_Image*& holder, const std::string& fallback) {
    if (!box) return;
    box->image(nullptr);
    delete holder; holder = nullptr;

    if (path.empty()) { box->copy_label(fallback.c_str()); box->redraw(); return; }

    Fl_Image* loaded = nullptr;
    std::string lower = path;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower.size() >= 4 && lower.substr(lower.size()-4) == ".png")
        loaded = new Fl_PNG_Image(path.c_str());
    else
        loaded = new Fl_JPEG_Image(path.c_str());

    if (!loaded || loaded->w() <= 0 || loaded->h() <= 0) {
        delete loaded; box->copy_label("Poster\ncould not\nbe loaded"); box->redraw(); return;
    }

    int bw = box->w()-4, bh = box->h()-4;
    double scale = std::min(static_cast<double>(bw)/loaded->w(), static_cast<double>(bh)/loaded->h());
    int tw = std::max(1, static_cast<int>(loaded->w()*scale));
    int th = std::max(1, static_cast<int>(loaded->h()*scale));
    Fl_Image* scaled = loaded->copy(tw, th);
    delete loaded;

    if (!scaled) { box->copy_label("Poster\ncould not\nbe scaled"); box->redraw(); return; }

    holder = scaled;
    box->copy_label("");
    box->image(holder);
    box->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
    box->redraw();
}

void MovieGameGUI::refreshMovieCards() {
    const Movie& cur = session_.getCurrentMovie();
    loadPosterIntoBox(leftPosterBox_, findPosterPath(cur.name), leftPosterImage_,
                      "No poster\nassets/posters/");
    leftTitleBox_->copy_label(truncateTitle(cur.name, 34).c_str());
    leftRatingValueBox_->copy_label(formatRating(cur.rating).c_str());
    leftTitleBox_->redraw();
    leftRatingValueBox_->redraw();

    const Movie& nxt = session_.getPendingNextMovie();
    loadPosterIntoBox(rightPosterBox_, findPosterPath(nxt.name), rightPosterImage_,
                      "No poster\nassets/posters/");
    rightTitleBox_->copy_label(truncateTitle(nxt.name, 34).c_str());
    rightTitleBox_->redraw();
    rightQuestionBox_->copy_label("?");
    rightQuestionBox_->redraw();
}

// ════════════════════════════════════════════════════════════════════════════
// Refresh helpers (single-player)
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::refreshGameScreen() {
    if (gameLogoutBtn_) gameLogoutBtn_->show();

    std::ostringstream pt; pt << session_.getPlayerName();
    if (currentUserMode_ == UserMode::Guest) pt << " (Guest)";
    playerBox_->copy_label(pt.str().c_str());
    playerBox_->color(Design::statBg());

    std::ostringstream st; st << "Score: " << session_.getScore();
    scoreBox_->copy_label(st.str().c_str());

    std::ostringstream lt; lt << "\xe2\x9d\xa4  " << session_.getLives();
    livesBox_->copy_label(lt.str().c_str());

    std::ostringstream rt;
    rt << "Round " << (session_.getRoundsPlayed()+1) << " / " << session_.getMaxRounds();
    roundBox_->copy_label(rt.str().c_str());

    std::ostringstream skt;
    skt << "\xf0\x9f\x94\xa5 " << currentStreak_ << "   Best: " << bestStreak_;
    streakBox_->copy_label(skt.str().c_str());

    if (session_.getRoundsPlayed() == 0) {
        feedbackBox_->copy_label("Does the right movie have a HIGHER or LOWER IMDb rating?");
        feedbackBox_->labelcolor(Design::textMuted());
        feedbackBox_->redraw();
    }

    refreshMovieCards();
    gameWindow_->redraw();
}

void MovieGameGUI::showGameOverScreen() {
    gameWindow_->hide();
    std::ostringstream score;
    score << session_.getPlayerName() << "  \xe2\x80\x94  Final Score: " << session_.getScore();
    finalScoreBox_->copy_label(score.str().c_str());
    endReasonBox_->copy_label(session_.getGameOverReason().c_str());

    std::ostringstream streak;
    streak << "Best streak: " << bestStreak_ << " correct in a row";
    gameOverStreakBox_->copy_label(streak.str().c_str());

    if (currentUserMode_ == UserMode::Player) {
        auto entries = getSortedScoreboardEntries();
        int rank = -1;
        for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
            const std::string& mn = entries[i].basePlayerName.empty()
                                    ? entries[i].playerName : entries[i].basePlayerName;
            if (mn == currentPlayerName_) { rank = i+1; break; }
        }
        if (rank > 0) {
            std::ostringstream rk; rk << "Scoreboard rank: #" << rank;
            gameOverRankBox_->copy_label(rk.str().c_str());
        } else { gameOverRankBox_->copy_label(""); }
    } else {
        // Guest or no-user: score is not saved
        gameOverRankBox_->copy_label(
            currentUserMode_ == UserMode::Guest
            ? "Guest session \xe2\x80\x94 score not saved to scoreboard."
            : "");
    }

    gameOverWindow_->show();
}

void MovieGameGUI::refreshHistoryWindow() {
    historyBrowser_->clear();
    const std::vector<std::string>& h = session_.getCorrectHistory();
    if (h.empty()) { historyBrowser_->add("No correct answers yet."); return; }
    for (int i = 0; i < static_cast<int>(h.size()); ++i) {
        std::ostringstream line; line << (i+1) << ")   " << h[i];
        historyBrowser_->add(line.str().c_str());
    }
}

void MovieGameGUI::refreshAdminWindow() {
    adminBrowser_->clear();
    std::vector<PlayerSaveSummary> saves = getSortedScoreboardEntries();
    std::ostringstream summary;
    summary << "  Active saves: " << saves.size()
            << "   |   Dataset: " << getAllMoviesForSession().size() << " movies";
    adminSummaryBox_->copy_label(summary.str().c_str());
    adminSummaryBox_->redraw();
    if (saves.empty()) { adminBrowser_->add("No saved player progress exists yet."); return; }
    for (int i = 0; i < static_cast<int>(saves.size()); ++i) {
        const PlayerSaveSummary& s = saves[i];
        std::ostringstream line;
        line << rankBadge(i+1) << s.playerName
             << "  |  Score: " << s.score << "  |  Lives: " << s.lives
             << "  |  Round: " << s.roundsPlayed << "/" << s.maxRounds
             << "  |  Remaining: " << s.remainingMovies << "  |  " << s.currentMovieName;
        adminBrowser_->add(line.str().c_str());
    }
}

// ════════════════════════════════════════════════════════════════════════════
// Multiplayer history / scoreboard
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::refreshMpHistoryWindow() {
    historyBrowser_->clear();
    historyWindow_->copy_label("VS Mode — Round History");

    bool anyContent = false;
    for (int p = 0; p < 2; ++p) {
        const std::string& name = (p == 0) ? mpP1Name_ : mpP2Name_;
        const std::vector<std::string>& h = mpSession_[p].getCorrectHistory();
        std::ostringstream header;
        header << (p == 0 ? "@B60" : "@B60") << "--- " << name
               << " (" << h.size() << " correct) ---";
        historyBrowser_->add(header.str().c_str());
        if (h.empty()) {
            historyBrowser_->add("  (no correct answers)");
        } else {
            for (int i = 0; i < static_cast<int>(h.size()); ++i) {
                std::ostringstream line; line << "  " << (i+1) << ")  " << h[i];
                historyBrowser_->add(line.str().c_str());
                anyContent = true;
            }
        }
    }
    (void)anyContent;
}

void MovieGameGUI::refreshMpScoreboardWindow() {
    if (!mpScoreboardBrowser_) return;
    mpScoreboardBrowser_->clear();

    std::vector<VsResultEntry> results = loadVsResults();
    if (results.empty()) {
        mpScoreboardBrowser_->add("No VS Mode games recorded yet.");
        return;
    }

    struct MpEntry { std::string name; int score; int rounds; std::string result; };

    for (int i = 0; i < static_cast<int>(results.size()); ++i) {
        const VsResultEntry& e = results[i];

        // Blank spacer between sessions (not before the first)
        if (i > 0) mpScoreboardBrowser_->add(" ");

        // Session header bar
        std::ostringstream hdr;
        hdr << "@B60@b  \xe2\x94\x80\xe2\x94\x80 Game " << (i + 1)
            << "  \xe2\x80\x94  " << e.p1Name << " vs " << e.p2Name
            << "  (" << e.rounds << " rounds)"
            << "  \xe2\x80\x94  " << e.winner;
        mpScoreboardBrowser_->add(hdr.str().c_str());

        // Determine result labels
        std::string r1, r2;
        if      (e.p1Score > e.p2Score) { r1 = "Win";  r2 = "Loss"; }
        else if (e.p2Score > e.p1Score) { r1 = "Loss"; r2 = "Win";  }
        else                            { r1 = "Tie";  r2 = "Tie";  }

        // Sort the two players by score (winner on top), then name asc on tie
        std::vector<MpEntry> pair = {
            {e.p1Name, e.p1Score, e.rounds, r1},
            {e.p2Name, e.p2Score, e.rounds, r2}
        };
        std::sort(pair.begin(), pair.end(), [](const MpEntry& a, const MpEntry& b) {
            return a.score != b.score ? a.score > b.score : a.name < b.name;
        });

        for (int j = 0; j < 2; ++j) {
            const MpEntry& p = pair[j];
            std::ostringstream line;
            line << "    " << rankBadge(j + 1);
            std::string pad = p.name;
            while (static_cast<int>(pad.size()) < 22) pad += ' ';
            line << pad << "  Score: " << p.score
                 << "  Rounds: " << p.rounds
                 << "  Result: " << p.result;
            mpScoreboardBrowser_->add(line.str().c_str());
        }
    }
}

void MovieGameGUI::showMpScoreboardWindow() {
    refreshMpScoreboardWindow();
    mpScoreboardWindow_->show();
}

// ════════════════════════════════════════════════════════════════════════════
// Scoreboard
// ════════════════════════════════════════════════════════════════════════════
bool MovieGameGUI::canCurrentUserViewScoreboard() const {
    // Players and admins can always view the scoreboard.
    // Guests and unauthenticated (NoneMode) users cannot.
    return currentUserMode_ == UserMode::Player || currentUserMode_ == UserMode::Admin;
}

void MovieGameGUI::showScoreboardWindow() {
    if (!canCurrentUserViewScoreboard()) {
        fl_message("Please login as a player or admin to view the scoreboard.");
        return;
    }
    refreshScoreboardWindow();
    scoreboardWindow_->show();
}

void MovieGameGUI::refreshScoreboardWindow() {
    if (!scoreboardBrowser_) return;
    scoreboardBrowser_->clear();
    std::vector<PlayerSaveSummary> entries = getSortedScoreboardEntries();

    std::string filter;
    if (scoreboardSearchInput_) {
        filter = scoreboardSearchInput_->value();
        std::transform(filter.begin(), filter.end(), filter.begin(),
                       [](unsigned char c){ return std::tolower(c); });
    }

    int total = static_cast<int>(entries.size()), highest = 0, myRank = -1;
    double avg = 0.0;
    for (int i = 0; i < total; ++i) {
        if (entries[i].score > highest) highest = entries[i].score;
        avg += entries[i].score;
        const std::string& matchName = entries[i].basePlayerName.empty()
                                       ? entries[i].playerName : entries[i].basePlayerName;
        if (matchName == currentPlayerName_ && currentUserMode_ == UserMode::Player && myRank < 0)
            myRank = i+1;
    }
    if (total > 0) avg /= total;

    std::ostringstream summary;
    summary << "  Players: " << total << "   |   Highest: " << highest << "   |   Avg: ";
    if (total > 0) { summary.precision(1); summary << std::fixed << avg; }
    else           { summary << "\xe2\x80\x94"; }
    if (myRank >= 0) summary << "   |   Your rank: #" << myRank;
    scoreboardSummaryBox_->copy_label(summary.str().c_str());
    scoreboardSummaryBox_->redraw();

    if (entries.empty()) { scoreboardBrowser_->add("No player saves found."); return; }

    int rank = 0, myLine = 0, lineCount = 0;
    for (const PlayerSaveSummary& s : entries) {
        if (!filter.empty()) {
            std::string nl = s.playerName;
            std::transform(nl.begin(), nl.end(), nl.begin(),
                           [](unsigned char c){ return std::tolower(c); });
            if (nl.find(filter) == std::string::npos) continue;
        }
        ++rank; ++lineCount;
        std::ostringstream line;
        line << rankBadge(rank);
        bool isMe = (currentUserMode_ == UserMode::Player &&
                     (!s.basePlayerName.empty() ? s.basePlayerName : s.playerName) == currentPlayerName_);
        if (isMe) { line << "\xe2\x96\xba "; myLine = lineCount; }
        std::string pad = s.playerName;
        while (static_cast<int>(pad.size()) < 22) pad += ' ';
        line << pad << "  Score: " << s.score << "  Lives: " << s.lives
             << "  Rounds: " << s.roundsPlayed << "/" << s.maxRounds
             << "  Remaining: " << s.remainingMovies << "  | " << s.currentMovieName;
        scoreboardBrowser_->add(line.str().c_str());
    }
    // Highlight the current player's row using the browser's selection_color (dark navy),
    // replacing the old pink @B254 background with a subtle dark selection style.
    if (myLine > 0) scoreboardBrowser_->select(myLine);
}

// ════════════════════════════════════════════════════════════════════════════
// Misc actions
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::loadMoviesFromCsvAction(const std::string& path, bool adminSource) {
    std::vector<Movie> loaded = loadMoviesFromCsv(path);
    if (loaded.empty()) {
        const std::string msg = "No valid CSV movies loaded. Format: Movie Name,8.4";
        if (adminSource) setAdminCsvStatus(msg); else setWelcomeHint(msg); return;
    }
    std::size_t before = getAllMoviesForSession().size();
    appendUniqueMovies(loadedMovies_, loaded);
    std::size_t after = getAllMoviesForSession().size();
    std::ostringstream out; out << "CSV loaded — added " << (after - before) << " new movie(s).";
    if (adminSource) setAdminCsvStatus(out.str()); else setWelcomeHint(out.str());
    updateDatasetInfo();
    refreshAdminWindow();
    if (scoreboardWindow_ && scoreboardWindow_->shown()) refreshScoreboardWindow();
}

void MovieGameGUI::playerNameChangedAction() { updateWelcomeState(); }
void MovieGameGUI::adminLoadCsvAction()      { loadMoviesFromCsvAction(adminCsvPathInput_->value(), true); }
void MovieGameGUI::showWelcome()             { welcomeWindow_->show(); }

// ════════════════════════════════════════════════════════════════════════════
// Resize handler
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::handleWindowResize(Fl_Double_Window* window, int, int, int w, int h) {
    if (window == welcomeWindow_) {
        // Delegate all welcome-window repositioning to layoutWelcomeWindow()
        layoutWelcomeWindow(w, h);
        welcomeWindow_->redraw();

    } else if (window == gameWindow_) {
        const int margin = 20, vsW = 84;
        const int cardW  = (w - 2*margin - vsW) / 2;
        const int cardH  = std::min(460, h - 170);
        const int postH  = static_cast<int>(cardH * 0.53);
        const int lX = margin, rX = margin + cardW + vsW;
        const int vsX = margin + cardW, vsY = 70 + cardH/2 - 42, cY = 70;
        const int titleY = cY + postH + 12;

        gameHeaderBg_->resize(0, 0, w, 60);
        leftCardBg_->resize(lX, cY, cardW, cardH);
        leftPosterBox_->resize(lX+8, cY+8, cardW-16, postH);
        leftTitleBox_->resize(lX+8, titleY, cardW-16, 48);
        leftRatingLabelBox_->resize(lX+8, titleY+52, cardW-16, 20);
        leftRatingValueBox_->resize(lX+8, titleY+74, cardW-16, cardH-postH-86);
        vsDividerBox_->resize(vsX, vsY, vsW, 84);
        rightCardBg_->resize(rX, cY, cardW, cardH);
        rightPosterBox_->resize(rX+8, cY+8, cardW-16, postH);
        rightTitleBox_->resize(rX+8, titleY, cardW-16, 48);
        rightQuestionBox_->resize(rX+8, titleY+52, cardW-16, cardH-postH-54);

        const int btnY = cY+cardH+16, btnH = std::min(58, h-btnY-58);
        const int btnW = 210, mid = w/2;
        questionLabelBox_->resize(mid-110, btnY-34, 220, 30);
        higherButton_->resize(mid-btnW-10, btnY, btnW, btnH);
        lowerButton_->resize(mid+10, btnY, btnW, btnH);
        feedbackBox_->resize(margin, btnY+btnH+6, w-2*margin, 34);
        bottomBarBg_->resize(0, h-18, w, 18);

        if (mpActive_) {
            if (mpCurrentSession().hasActiveRound()) refreshMpGameScreen();
        } else {
            if (session_.hasActiveRound()) refreshMovieCards();
        }

    } else if (window == adminWindow_) {
        adminSummaryBox_->resize(20, 66, w-40, 30);
        adminBrowser_->resize(20, 104, w-40, h-308);
        adminCsvStatusBox_->resize(20, h-140, w-40, 26);

    } else if (window == scoreboardWindow_) {
        scoreboardSummaryBox_->resize(20, 66, w-40, 32);
        scoreboardBrowser_->resize(20, 168, w-40, h-216);
    }
}

// ════════════════════════════════════════════════════════════════════════════
// Static callbacks
// ════════════════════════════════════════════════════════════════════════════
void MovieGameGUI::newGameButtonCb(Fl_Widget*, void* d)       { static_cast<MovieGameGUI*>(d)->startGame(false); }
void MovieGameGUI::guestButtonCb(Fl_Widget*, void* d)         { static_cast<MovieGameGUI*>(d)->startGuestGame(); }
void MovieGameGUI::continueButtonCb(Fl_Widget*, void* d)      { static_cast<MovieGameGUI*>(d)->continueGameAction(); }
void MovieGameGUI::quitApplicationCb(Fl_Widget*, void*)       { std::exit(0); }
void MovieGameGUI::backToMenuCb(Fl_Widget*, void* d)          { static_cast<MovieGameGUI*>(d)->returnToMainMenu(); }
void MovieGameGUI::logoutButtonCb(Fl_Widget*, void* d)        { static_cast<MovieGameGUI*>(d)->logoutCurrentUser(); }
void MovieGameGUI::gameLogoutCb(Fl_Widget*, void* d)          { static_cast<MovieGameGUI*>(d)->logoutCurrentUser(); }
void MovieGameGUI::gameOverToMenuCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->gameOverWindow_->hide();
    app->historyWindow_->hide();
    if (app->scoreboardWindow_) app->scoreboardWindow_->hide();
    // updateWelcomeState will show/hide the logout button based on current mode
    app->updateWelcomeState();
    app->welcomeWindow_->show();
}
void MovieGameGUI::openAdminLoginCb(Fl_Widget*, void* d)      { static_cast<MovieGameGUI*>(d)->showAdminLogin(); }
void MovieGameGUI::adminLoginSubmitCb(Fl_Widget*, void* d)    { static_cast<MovieGameGUI*>(d)->adminLoginAction(); }
void MovieGameGUI::adminLoginCancelCb(Fl_Widget*, void* d)    { static_cast<MovieGameGUI*>(d)->hideAdminLogin(); }
void MovieGameGUI::higherButtonCb(Fl_Widget*, void* d)        { static_cast<MovieGameGUI*>(d)->handleGuess('h'); }
void MovieGameGUI::lowerButtonCb(Fl_Widget*, void* d)         { static_cast<MovieGameGUI*>(d)->handleGuess('l'); }
void MovieGameGUI::mpHigherButtonCb(Fl_Widget*, void* d)      { static_cast<MovieGameGUI*>(d)->handleMpGuess('h'); }
void MovieGameGUI::mpLowerButtonCb(Fl_Widget*, void* d)       { static_cast<MovieGameGUI*>(d)->handleMpGuess('l'); }
void MovieGameGUI::playAgainButtonCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->gameOverWindow_->hide();
    // Guest and NoneMode (no saved session) both restart as guest
    if (app->currentUserMode_ == UserMode::Player) app->startGame(false);
    else                                            app->startGuestGame();
}
void MovieGameGUI::showHistoryButtonCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    if (app->mpActive_) {
        app->refreshMpHistoryWindow();
    } else {
        app->refreshHistoryWindow();
        app->historyWindow_->copy_label("Correct Answers History");
    }
    app->historyWindow_->show();
}
void MovieGameGUI::closeChildWindowCb(Fl_Widget*, void* d)    { static_cast<Fl_Double_Window*>(d)->hide(); }
void MovieGameGUI::adminRefreshButtonCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->refreshAdminWindow();
    if (app->scoreboardWindow_ && app->scoreboardWindow_->shown()) app->refreshScoreboardWindow();
}
void MovieGameGUI::adminLoadCsvButtonCb(Fl_Widget*, void* d)  { static_cast<MovieGameGUI*>(d)->adminLoadCsvAction(); }
void MovieGameGUI::nameChangedCb(Fl_Widget*, void* d)         { static_cast<MovieGameGUI*>(d)->playerNameChangedAction(); }
void MovieGameGUI::showScoreboardButtonCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    if (app->mpActive_) app->showMpScoreboardWindow();
    else                app->showScoreboardWindow();
}
void MovieGameGUI::refreshScoreboardButtonCb(Fl_Widget*, void* d){ static_cast<MovieGameGUI*>(d)->refreshScoreboardWindow(); }
void MovieGameGUI::scoreboardSearchChangedCb(Fl_Widget*, void* d){ static_cast<MovieGameGUI*>(d)->refreshScoreboardWindow(); }
void MovieGameGUI::adminShowScoreboardButtonCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->refreshScoreboardWindow();
    app->scoreboardWindow_->show();
}
// Multiplayer callbacks
void MovieGameGUI::openMpSetupCb(Fl_Widget*, void* d)         { static_cast<MovieGameGUI*>(d)->showMpSetup(); }
void MovieGameGUI::mpStartCb(Fl_Widget*, void* d)             { static_cast<MovieGameGUI*>(d)->startMpGame(); }
void MovieGameGUI::mpCancelSetupCb(Fl_Widget*, void* d)       { static_cast<MovieGameGUI*>(d)->mpSetupWindow_->hide(); }
void MovieGameGUI::mpRoundsSliderCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    int val = static_cast<int>(app->mpRoundsSlider_->value());
    std::ostringstream s; s << val << " rounds";
    app->mpRoundsValueBox_->copy_label(s.str().c_str());
    app->mpRoundsValueBox_->redraw();
}
void MovieGameGUI::mpPassReadyCb(Fl_Widget*, void* d)         { static_cast<MovieGameGUI*>(d)->mpStartPlayerTurn(); }
void MovieGameGUI::mpResultsMenuCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->mpResultsWindow_->hide();
    app->mpActive_ = false;
    app->updateWelcomeState();
    app->welcomeWindow_->show();
}
void MovieGameGUI::mpResultsScoreboardCb(Fl_Widget*, void* d) {
    static_cast<MovieGameGUI*>(d)->showMpScoreboardWindow();
}
void MovieGameGUI::mpResultsPlayAgainCb(Fl_Widget*, void* d) {
    MovieGameGUI* app = static_cast<MovieGameGUI*>(d);
    app->mpResultsWindow_->hide();
    app->showMpSetup();
}
