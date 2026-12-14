#ifndef GUI_APP_H
#define GUI_APP_H

#include "game_logic.h"
#include <string>
#include <vector>

class Fl_Widget;
class Fl_Box;
class Fl_Button;
class Fl_Double_Window;
class Fl_Hold_Browser;
class Fl_Input;
class Fl_Multiline_Output;
class Fl_Secret_Input;
class Fl_Image;
class Fl_Value_Slider;

class MovieGameGUI {
public:
    MovieGameGUI();
    ~MovieGameGUI();

    void showWelcome();
    void handleWindowResize(Fl_Double_Window* window, int x, int y, int w, int h);

private:
    // ── User mode ─────────────────────────────────────────────────────────
    // NoneMode  = no name entered, no session — the neutral state after logout
    // Guest = playing without saving (no scoreboard access)
    // Player = named session (scoreboard + history access)
    // Admin  = admin dashboard (scoreboard access)
    enum class UserMode { NoneMode, Guest, Player, Admin };
    UserMode currentUserMode_ = UserMode::NoneMode;

    // ── Multiplayer ───────────────────────────────────────────────────────
    enum class MpMode { BestOf, Knockout };
    bool       mpActive_          = false;
    int        mpCurrentPlayer_   = 0;
    int        mpRoundsTotal_     = 10;
    MpMode     mpMode_            = MpMode::BestOf;
    bool       mpP1Eliminated_    = false;
    bool       mpP2Eliminated_    = false;
    std::string mpP1Name_;
    std::string mpP2Name_;
    GameSession mpSession_[2];
    int         mpStreak_[2]      = {0, 0};
    int         mpBestStreak_[2]  = {0, 0};

    // ── Data ──────────────────────────────────────────────────────────────
    std::vector<Movie> baseMovies_;
    std::vector<Movie> loadedMovies_;
    GameSession        session_;

    // ── Welcome window ────────────────────────────────────────────────────
    Fl_Double_Window* welcomeWindow_;
    Fl_Input*         nameInput_;
    Fl_Box*           welcomeTitleBox_;
    Fl_Box*           welcomeSubtitleBox_;
    Fl_Box*           greetingBox_;
    Fl_Box*           playerStatusBox_;
    Fl_Box*           datasetInfoBox_;
    Fl_Box*           welcomeHintBox_;
    // Layout-managed widget pointers
    Fl_Box*           welcomePlayerCard_;
    Fl_Box*           welcomeNameLbl_;
    Fl_Box*           welcomeSectionLbl_;
    Fl_Button*        welcomeNewGameBtn_;
    Fl_Button*        welcomeGuestBtn_;
    Fl_Button*        welcomeContinueBtn_;
    // Scoreboard button removed from welcome screen — accessible in-game only
    Fl_Button*        welcomeVsBtn_;
    Fl_Button*        welcomeLogoutBtn_;      // NEW: visible only when Player is logged in
    Fl_Box*           welcomeDivider_;
    Fl_Box*           welcomeAdminSectionLbl_;
    Fl_Button*        welcomeAdminBtn_;
    Fl_Button*        welcomeExitBtn_;
    Fl_Box*           welcomeFooterBg_;
    Fl_Box*           welcomeHowToTitle_;
    Fl_Box*           welcomeStep_[4];

    // ── Admin login window ────────────────────────────────────────────────
    Fl_Double_Window* adminLoginWindow_;
    Fl_Input*         adminIdInput_;
    Fl_Secret_Input*  adminPasswordInput_;
    Fl_Box*           adminLoginStatusBox_;

    // ── Multiplayer setup window ──────────────────────────────────────────
    Fl_Double_Window* mpSetupWindow_;
    Fl_Input*         mpP1Input_;
    Fl_Input*         mpP2Input_;
    Fl_Box*           mpRoundsValueBox_;
    Fl_Value_Slider*  mpRoundsSlider_;
    Fl_Box*           mpRulesBox_;
    Fl_Box*           mpSetupStatusBox_;

    // ── Multiplayer pass-device window ────────────────────────────────────
    Fl_Double_Window* mpPassWindow_;
    Fl_Box*           mpPassTitleBox_;
    Fl_Box*           mpPassInstructBox_;

    // ── Multiplayer results window ────────────────────────────────────────
    Fl_Double_Window* mpResultsWindow_;
    Fl_Box*           mpResultsTitleBox_;
    Fl_Box*           mpResultsP1Box_;
    Fl_Box*           mpResultsP2Box_;
    Fl_Box*           mpResultsWinnerBox_;

    // ── Game window ───────────────────────────────────────────────────────
    Fl_Double_Window*    gameWindow_;
    Fl_Box*              gameHeaderBg_;
    Fl_Box*              playerBox_;
    Fl_Box*              scoreBox_;
    Fl_Box*              livesBox_;
    Fl_Box*              roundBox_;
    Fl_Box*              streakBox_;
    Fl_Box*              leftCardBg_;
    Fl_Box*              leftPosterBox_;
    Fl_Image*            leftPosterImage_;
    Fl_Box*              leftTitleBox_;
    Fl_Box*              leftRatingLabelBox_;
    Fl_Box*              leftRatingValueBox_;
    Fl_Box*              vsDividerBox_;
    Fl_Box*              rightCardBg_;
    Fl_Box*              rightPosterBox_;
    Fl_Image*            rightPosterImage_;
    Fl_Box*              rightTitleBox_;
    Fl_Box*              rightQuestionBox_;
    Fl_Box*              questionLabelBox_;
    Fl_Button*           higherButton_;
    Fl_Button*           lowerButton_;
    Fl_Box*              feedbackBox_;
    Fl_Box*              bottomBarBg_;
    Fl_Button*           gameLogoutBtn_;

    // ── Game over window ──────────────────────────────────────────────────
    Fl_Double_Window* gameOverWindow_;
    Fl_Box*           gameOverBg_;
    Fl_Box*           gameOverTitleBox_;
    Fl_Box*           finalScoreBox_;
    Fl_Box*           endReasonBox_;
    Fl_Box*           gameOverStreakBox_;
    Fl_Box*           gameOverRankBox_;

    // ── History window ────────────────────────────────────────────────────
    Fl_Double_Window* historyWindow_;
    Fl_Hold_Browser*  historyBrowser_;

    // ── Admin dashboard window ────────────────────────────────────────────
    Fl_Double_Window* adminWindow_;
    Fl_Hold_Browser*  adminBrowser_;
    Fl_Box*           adminSummaryBox_;
    Fl_Input*         adminCsvPathInput_;
    Fl_Box*           adminCsvStatusBox_;

    // ── Scoreboard window ─────────────────────────────────────────────────
    Fl_Double_Window* scoreboardWindow_;
    Fl_Hold_Browser*  scoreboardBrowser_;
    Fl_Input*         scoreboardSearchInput_;
    Fl_Box*           scoreboardSummaryBox_;

    // ── Multiplayer scoreboard window ─────────────────────────────────────
    Fl_Double_Window* mpScoreboardWindow_;
    Fl_Hold_Browser*  mpScoreboardBrowser_;

    // ── State ─────────────────────────────────────────────────────────────
    std::string currentPlayerName_;
    int         currentStreak_ = 0;
    int         bestStreak_    = 0;

    // ── Build ─────────────────────────────────────────────────────────────
    void buildWelcomeWindow();
    void buildAdminLoginWindow();
    void buildMpSetupWindow();
    void buildMpPassWindow();
    void buildMpResultsWindow();
    void buildMpScoreboardWindow();
    void buildGameWindow();
    void buildGameOverWindow();
    void buildHistoryWindow();
    void buildAdminWindow();
    void buildScoreboardWindow();

    // ── Layout ────────────────────────────────────────────────────────────
    void layoutWelcomeWindow(int w, int h);

    // ── Logic ─────────────────────────────────────────────────────────────
    std::vector<Movie> getAllMoviesForSession() const;
    void updateDatasetInfo();
    void updateWelcomeState();          // also toggles logout button visibility
    void setGreetingMessage(const std::string& text);
    void setWelcomeHint(const std::string& text);
    void setAdminCsvStatus(const std::string& text);

    void startGame(bool continueSavedGame);
    void startGuestGame();
    void handleGuess(char guessHL);
    void showGameScreen();
    void refreshGameScreen();
    void showGameOverScreen();
    void refreshHistoryWindow();
    void refreshAdminWindow();
    void saveCurrentProgress();
    void finishAndClearSave();
    void returnToMainMenu();
    // NEW: clears session, mode → NoneMode, clears name, returns to welcome
    void logoutCurrentUser();

    // ── Admin login ───────────────────────────────────────────────────────
    void showAdminLogin();
    void hideAdminLogin();
    void adminLoginAction();

    // ── Multiplayer ───────────────────────────────────────────────────────
    void showMpSetup();
    void startMpGame();
    void mpBeginPlayerTurn(int player);
    void mpStartPlayerTurn();
    void handleMpGuess(char guessHL);
    void mpEndPlayerTurn();
    void showMpResults();
    void refreshMpGameScreen();
    void refreshMpHistoryWindow();
    void showMpScoreboardWindow();
    void refreshMpScoreboardWindow();
    GameSession& mpCurrentSession();
    const GameSession& mpCurrentSession() const;

    // ── Misc actions ──────────────────────────────────────────────────────
    void loadMoviesFromCsvAction(const std::string& path, bool adminSource);
    void continueGameAction();
    void playerNameChangedAction();
    void adminLoadCsvAction();

    // ── Scoreboard ────────────────────────────────────────────────────────
    void showScoreboardWindow();
    void refreshScoreboardWindow();
    bool canCurrentUserViewScoreboard() const;

    // ── Poster helpers ────────────────────────────────────────────────────
    void refreshMovieCards();
    void clearPosterImages();
    void loadPosterIntoBox(Fl_Box* box,
                           const std::string& posterPath,
                           Fl_Image*& imageHolder,
                           const std::string& fallbackLabel);

    // ── Static callbacks ──────────────────────────────────────────────────
    static void newGameButtonCb(Fl_Widget*, void* data);
    static void guestButtonCb(Fl_Widget*, void* data);
    static void continueButtonCb(Fl_Widget*, void* data);
    static void quitApplicationCb(Fl_Widget*, void* data);   // true quit — welcome only
    static void backToMenuCb(Fl_Widget*, void* data);        // game → menu (saves)
    static void gameOverToMenuCb(Fl_Widget*, void* data);    // game-over → menu
    static void logoutButtonCb(Fl_Widget*, void* data);      // welcome-screen logout
    static void gameLogoutCb(Fl_Widget*, void* data);        // game-screen logout
    static void openAdminLoginCb(Fl_Widget*, void* data);
    static void adminLoginSubmitCb(Fl_Widget*, void* data);
    static void adminLoginCancelCb(Fl_Widget*, void* data);
    static void higherButtonCb(Fl_Widget*, void* data);
    static void lowerButtonCb(Fl_Widget*, void* data);
    static void playAgainButtonCb(Fl_Widget*, void* data);
    static void showHistoryButtonCb(Fl_Widget*, void* data);
    static void closeChildWindowCb(Fl_Widget*, void* data);
    static void adminRefreshButtonCb(Fl_Widget*, void* data);
    static void adminLoadCsvButtonCb(Fl_Widget*, void* data);
    static void nameChangedCb(Fl_Widget*, void* data);
    static void showScoreboardButtonCb(Fl_Widget*, void* data);
    static void refreshScoreboardButtonCb(Fl_Widget*, void* data);
    static void scoreboardSearchChangedCb(Fl_Widget*, void* data);
    static void adminShowScoreboardButtonCb(Fl_Widget*, void* data);
    // Multiplayer
    static void openMpSetupCb(Fl_Widget*, void* data);
    static void mpStartCb(Fl_Widget*, void* data);
    static void mpCancelSetupCb(Fl_Widget*, void* data);
    static void mpRoundsSliderCb(Fl_Widget*, void* data);
    static void mpPassReadyCb(Fl_Widget*, void* data);
    static void mpResultsMenuCb(Fl_Widget*, void* data);
    static void mpResultsScoreboardCb(Fl_Widget*, void* data);
    static void mpResultsPlayAgainCb(Fl_Widget*, void* data);
    static void mpHigherButtonCb(Fl_Widget*, void* data);
    static void mpLowerButtonCb(Fl_Widget*, void* data);
};

#endif
