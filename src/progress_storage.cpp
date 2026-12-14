#include "progress_storage.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {
void writeMovie(std::ofstream& out, const Movie& movie) {
    out << movie.name << '\n' << movie.rating << '\n';
}

bool readMovie(std::istream& in, Movie& movie) {
    if (!std::getline(in, movie.name)) return false;
    std::string ratingLine;
    if (!std::getline(in, ratingLine)) return false;
    try {
        movie.rating = std::stod(ratingLine);
    } catch (...) {
        return false;
    }
    return true;
}

void writeMovieVector(std::ofstream& out, const std::vector<Movie>& movies) {
    out << movies.size() << '\n';
    for (const Movie& movie : movies) {
        writeMovie(out, movie);
    }
}

bool readMovieVector(std::istream& in, std::vector<Movie>& movies) {
    movies.clear();
    std::string sizeLine;
    if (!std::getline(in, sizeLine)) return false;
    int count = 0;
    try {
        count = std::stoi(sizeLine);
    } catch (...) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        Movie movie;
        if (!readMovie(in, movie)) return false;
        movies.push_back(movie);
    }
    return true;
}

void writeStringVector(std::ofstream& out, const std::vector<std::string>& values) {
    out << values.size() << '\n';
    for (const std::string& value : values) {
        out << value << '\n';
    }
}

bool readStringVector(std::istream& in, std::vector<std::string>& values) {
    values.clear();
    std::string sizeLine;
    if (!std::getline(in, sizeLine)) return false;
    int count = 0;
    try {
        count = std::stoi(sizeLine);
    } catch (...) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        std::string value;
        if (!std::getline(in, value)) return false;
        values.push_back(value);
    }
    return true;
}

PlayerSaveSummary makeSummary(const GameProgress& progress) {
    PlayerSaveSummary summary;
    summary.playerName = progress.playerName;
    summary.hasSave = true;
    summary.score = progress.score;
    summary.lives = progress.lives;
    summary.roundsPlayed = progress.roundsPlayed;
    summary.maxRounds = progress.maxRounds;
    summary.remainingMovies = static_cast<int>(progress.remaining.size());
    summary.currentMovieName = progress.hasCurrent ? progress.current.name : "No active movie";
    return summary;
}
}

std::string sanitizeFileName(const std::string& text) {
    std::string result;
    for (char ch : text) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
            result.push_back(ch);
        } else if (ch == ' ' || ch == '-' || ch == '_') {
            result.push_back('_');
        }
    }
    if (result.empty()) result = "player";
    return result;
}

std::string getSaveDirectory() {
    fs::create_directories("saves");
    return "saves";
}

std::string getSaveFilePath(const std::string& playerName) {
    return getSaveDirectory() + "/" + sanitizeFileName(playerName) + ".sav";
}

bool savePlayerProgress(const GameProgress& progress, std::string& errorMessage) {
    errorMessage.clear();
    fs::create_directories(getSaveDirectory());

    std::ofstream out(getSaveFilePath(progress.playerName));
    if (!out.is_open()) {
        errorMessage = "Could not open the save file for writing.";
        return false;
    }

    out << progress.playerName << '\n';
    out << progress.lives << '\n';
    out << progress.score << '\n';
    out << progress.roundsPlayed << '\n';
    out << progress.maxRounds << '\n';
    out << progress.hasCurrent << '\n';
    out << progress.hasPendingNext << '\n';
    out << progress.randomSeed << '\n';
    out << progress.drawCounter << '\n';
    writeMovie(out, progress.current);
    writeMovie(out, progress.pendingNext);
    writeMovieVector(out, progress.originalMovies);
    writeMovieVector(out, progress.sortedMovies);
    writeMovieVector(out, progress.remaining);
    writeStringVector(out, progress.correctHistory);

    return true;
}

bool loadPlayerProgress(const std::string& playerName, GameProgress& outProgress, std::string& errorMessage) {
    errorMessage.clear();
    std::ifstream in(getSaveFilePath(playerName));
    if (!in.is_open()) {
        errorMessage = "No saved progress found for this player.";
        return false;
    }

    std::string line;
    outProgress = GameProgress();

    if (!std::getline(in, outProgress.playerName)) return false;
    if (!std::getline(in, line)) return false; outProgress.lives = std::stoi(line);
    if (!std::getline(in, line)) return false; outProgress.score = std::stoi(line);
    if (!std::getline(in, line)) return false; outProgress.roundsPlayed = std::stoi(line);
    if (!std::getline(in, line)) return false; outProgress.maxRounds = std::stoi(line);
    if (!std::getline(in, line)) return false; outProgress.hasCurrent = std::stoi(line) != 0;
    if (!std::getline(in, line)) return false; outProgress.hasPendingNext = std::stoi(line) != 0;
    if (!std::getline(in, line)) return false; outProgress.randomSeed = static_cast<unsigned int>(std::stoul(line));
    if (!std::getline(in, line)) return false; outProgress.drawCounter = std::stoi(line);
    if (!readMovie(in, outProgress.current)) return false;
    if (!readMovie(in, outProgress.pendingNext)) return false;
    if (!readMovieVector(in, outProgress.originalMovies)) return false;
    if (!readMovieVector(in, outProgress.sortedMovies)) return false;
    if (!readMovieVector(in, outProgress.remaining)) return false;
    if (!readStringVector(in, outProgress.correctHistory)) return false;
    return true;
}

bool deletePlayerProgress(const std::string& playerName, std::string& errorMessage) {
    errorMessage.clear();
    std::error_code ec;
    if (!fs::exists(getSaveFilePath(playerName))) {
        errorMessage = "Save file does not exist.";
        return false;
    }
    fs::remove(getSaveFilePath(playerName), ec);
    if (ec) {
        errorMessage = "Could not delete the save file.";
        return false;
    }
    return true;
}

bool hasSavedProgress(const std::string& playerName) {
    return fs::exists(getSaveFilePath(playerName));
}

// ── Per-player completed-game history (.hist) ─────────────────────────────────
// File: saves/<sanitized_name>.hist
// Format: one pipe-delimited line per completed game:
//   score|lives|roundsPlayed|maxRounds|remainingMovies|currentMovieName
// Lines are only ever appended — previous sessions are never lost.

static std::string getHistFilePath(const std::string& playerName) {
    return getSaveDirectory() + "/" + sanitizeFileName(playerName) + ".hist";
}

bool appendCompletedGame(const GameProgress& finishedGame, std::string& errorMessage) {
    errorMessage.clear();
    fs::create_directories(getSaveDirectory());
    std::ofstream out(getHistFilePath(finishedGame.playerName), std::ios::app);
    if (!out.is_open()) { errorMessage = "Could not write history file."; return false; }
    std::string movieName = finishedGame.hasCurrent ? finishedGame.current.name : "No active movie";
    // Sanitize: replace any pipe characters in movie name to avoid parse issues
    for (char& c : movieName) if (c == '|') c = '-';
    out << finishedGame.score << '|'
        << finishedGame.lives << '|'
        << finishedGame.roundsPlayed << '|'
        << finishedGame.maxRounds << '|'
        << static_cast<int>(finishedGame.remaining.size()) << '|'
        << movieName << '\n';
    return true;
}

// Reads all completed-game history entries for a player.
// Returns one PlayerSaveSummary per line (session), oldest first.
static std::vector<PlayerSaveSummary> loadHistorySummaries(const std::string& playerStem,
                                                            const std::string& displayName) {
    std::vector<PlayerSaveSummary> results;
    std::ifstream in(getHistFilePath(playerStem));
    if (!in.is_open()) return results;
    std::string line;
    int sessionIdx = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        ++sessionIdx;
        PlayerSaveSummary s;
        s.basePlayerName = displayName;
        s.hasSave = true;
        // Parse pipe-delimited fields
        std::istringstream ss(line);
        std::string tok;
        auto nextInt = [&](int& val) {
            if (!std::getline(ss, tok, '|')) return;
            try { val = std::stoi(tok); } catch (...) {}
        };
        nextInt(s.score);
        nextInt(s.lives);
        nextInt(s.roundsPlayed);
        nextInt(s.maxRounds);
        nextInt(s.remainingMovies);
        if (std::getline(ss, s.currentMovieName)) {
            // trim trailing \r if present
            if (!s.currentMovieName.empty() && s.currentMovieName.back() == '\r')
                s.currentMovieName.pop_back();
        }
        // Display name: append session number if more than one session exists
        // (we don't know total yet; we'll fix up after the loop)
        s.playerName = displayName;
        s.bestScore  = s.score; // reuse field so sort works
        results.push_back(s);
    }
    // If multiple sessions, suffix each with #N
    if (results.size() > 1) {
        for (int i = 0; i < static_cast<int>(results.size()); ++i)
            results[i].playerName = displayName + " #" + std::to_string(i + 1);
    }
    return results;
}

std::vector<PlayerSaveSummary> listPlayerSaves() {
    std::vector<PlayerSaveSummary> summaries;
    fs::create_directories(getSaveDirectory());

    // Collect unique player stems from .sav, .hist (ignore .best from v8)
    std::vector<std::string> stems;
    for (const auto& entry : fs::directory_iterator(getSaveDirectory())) {
        if (!entry.is_regular_file()) continue;
        const auto ext = entry.path().extension().string();
        if (ext == ".sav" || ext == ".hist") {
            const std::string stem = entry.path().stem().string();
            if (stem != "vs_results")   // vs_results.hist is VS-mode only, not a player file
                stems.push_back(stem);
        }
    }
    std::sort(stems.begin(), stems.end());
    stems.erase(std::unique(stems.begin(), stems.end()), stems.end());

    for (const std::string& stem : stems) {
        // Determine the display name: prefer the name stored inside the .sav;
        // fall back to the stem (sanitized form) if no .sav exists.
        std::string displayName = stem;
        GameProgress inProg;
        std::string error;
        bool hasSav = loadPlayerProgress(stem, inProg, error);
        if (hasSav) displayName = inProg.playerName;

        // Add one row per completed history entry
        std::vector<PlayerSaveSummary> hist = loadHistorySummaries(stem, displayName);
        for (auto& h : hist) summaries.push_back(h);

        // Also add the in-progress .sav row (if it exists and game is not over)
        if (hasSav) {
            PlayerSaveSummary s = makeSummary(inProg);
            s.basePlayerName = displayName;
            summaries.push_back(s);
        }
    }

    std::sort(summaries.begin(), summaries.end(), [](const PlayerSaveSummary& a, const PlayerSaveSummary& b) {
        return a.playerName < b.playerName;
    });
    return summaries;
}

// ── VS Mode results (saves/vs_results.hist) ───────────────────────────────────
// Format (pipe-delimited, one line per game):
//   p1Name|p1Score|p2Name|p2Score|winner|rounds

static std::string getVsResultsFilePath() {
    return getSaveDirectory() + "/vs_results.hist";
}

bool appendVsResult(const std::string& p1Name, int p1Score,
                    const std::string& p2Name, int p2Score,
                    const std::string& winner, int rounds,
                    std::string& errorMessage) {
    errorMessage.clear();
    fs::create_directories(getSaveDirectory());
    std::ofstream out(getVsResultsFilePath(), std::ios::app);
    if (!out.is_open()) { errorMessage = "Could not write VS results file."; return false; }
    auto sanitizePipe = [](std::string s) {
        for (char& c : s) if (c == '|') c = '-';
        return s;
    };
    out << sanitizePipe(p1Name) << '|' << p1Score << '|'
        << sanitizePipe(p2Name) << '|' << p2Score << '|'
        << sanitizePipe(winner) << '|' << rounds << '\n';
    return true;
}

std::vector<VsResultEntry> loadVsResults() {
    std::vector<VsResultEntry> results;
    std::ifstream in(getVsResultsFilePath());
    if (!in.is_open()) return results;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        VsResultEntry e;
        std::istringstream ss(line);
        std::string tok;
        auto nextStr = [&](std::string& val) { if (std::getline(ss, tok, '|')) val = tok; };
        auto nextInt = [&](int& val) {
            if (std::getline(ss, tok, '|')) try { val = std::stoi(tok); } catch (...) {}
        };
        nextStr(e.p1Name); nextInt(e.p1Score);
        nextStr(e.p2Name); nextInt(e.p2Score);
        nextStr(e.winner); nextInt(e.rounds);
        results.push_back(e);
    }
    return results;
}

// getSortedScoreboardEntries: loads all saves and sorts by score desc,
// then rounds played desc, then player name asc (alphabetical tie-breaker).
// DSA: custom comparator sort — O(n log n) via std::sort / introsort.
std::vector<PlayerSaveSummary> getSortedScoreboardEntries() {
    std::vector<PlayerSaveSummary> entries = listPlayerSaves();

    std::sort(entries.begin(), entries.end(),
              [](const PlayerSaveSummary& a, const PlayerSaveSummary& b) {
                  if (a.score != b.score) return a.score > b.score;
                  if (a.roundsPlayed != b.roundsPlayed) return a.roundsPlayed > b.roundsPlayed;
                  return a.playerName < b.playerName;
              });

    return entries;
}
