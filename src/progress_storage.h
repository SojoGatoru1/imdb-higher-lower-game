#ifndef PROGRESS_STORAGE_H
#define PROGRESS_STORAGE_H

#include "game_logic.h"
#include <string>
#include <vector>

struct PlayerSaveSummary {
    std::string playerName;     // display name (may include session suffix, e.g. "erfan #2")
    std::string basePlayerName; // raw login name, used for isMe matching
    bool hasSave = false;
    int score = 0;
    int lives = 0;
    int roundsPlayed = 0;
    int maxRounds = 20;
    int remainingMovies = 0;
    std::string currentMovieName;
    int bestScore = -1;         // kept for compatibility; unused in display
};

std::string sanitizeFileName(const std::string& text);
std::string getSaveDirectory();
std::string getSaveFilePath(const std::string& playerName);

bool savePlayerProgress(const GameProgress& progress, std::string& errorMessage);
bool loadPlayerProgress(const std::string& playerName, GameProgress& outProgress, std::string& errorMessage);
bool deletePlayerProgress(const std::string& playerName, std::string& errorMessage);
bool hasSavedProgress(const std::string& playerName);

// Appends one completed-game record to the player's .hist file (one line per session).
// Never overwrites previous entries — all completed sessions are preserved.
bool appendCompletedGame(const GameProgress& finishedGame, std::string& errorMessage);

std::vector<PlayerSaveSummary> listPlayerSaves();

// ── VS Mode results ────────────────────────────────────────────────────────
struct VsResultEntry {
    std::string p1Name;
    int         p1Score = 0;
    std::string p2Name;
    int         p2Score = 0;
    std::string winner;
    int         rounds = 0;
};

// Appends one VS game result to saves/vs_results.hist (pipe-delimited, append-only).
bool appendVsResult(const std::string& p1Name, int p1Score,
                    const std::string& p2Name, int p2Score,
                    const std::string& winner, int rounds,
                    std::string& errorMessage);

// Loads all VS game results from saves/vs_results.hist, oldest first.
std::vector<VsResultEntry> loadVsResults();

// Returns all player saves sorted by score desc, then rounds played desc, then name asc
// DSA: std::sort with custom comparator — O(n log n)
std::vector<PlayerSaveSummary> getSortedScoreboardEntries();

#endif
