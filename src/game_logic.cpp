#include "game_logic.h"

#include <ctime>
#include <functional>
#include <iomanip>
#include <sstream>

/* MERGE SORT */
bool higherMovie(const Movie& a, const Movie& b) {
    if (a.rating != b.rating) return a.rating > b.rating;
    return a.name < b.name;
}

void mergeRange(std::vector<Movie>& a, int l, int mid, int r) {
    std::vector<Movie> left(a.begin() + l, a.begin() + mid + 1);
    std::vector<Movie> right(a.begin() + mid + 1, a.begin() + r + 1);

    int i = 0, j = 0, k = l;
    while (i < static_cast<int>(left.size()) && j < static_cast<int>(right.size())) {
        if (higherMovie(left[i], right[j])) a[k++] = left[i++];
        else a[k++] = right[j++];
    }
    while (i < static_cast<int>(left.size())) a[k++] = left[i++];
    while (j < static_cast<int>(right.size())) a[k++] = right[j++];
}

void mergeSort(std::vector<Movie>& a, int l, int r) {
    if (l >= r) return;
    int mid = l + (r - l) / 2;
    mergeSort(a, l, mid);
    mergeSort(a, mid + 1, r);
    mergeRange(a, l, mid, r);
}

/* INSERTION SORT */
void insertionSortByName(std::vector<Movie>& a) {
    for (int i = 1; i < static_cast<int>(a.size()); i++) {
        Movie key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].name > key.name) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

/* BINARY SEARCH */
int binarySearchByName(const std::vector<Movie>& a, const std::string& name) {
    int lo = 0, hi = static_cast<int>(a.size()) - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (a[mid].name == name) return mid;
        if (a[mid].name < name) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

bool isGuessCorrect(const Movie& current, const Movie& next, char guessHL) {
    if (next.rating == current.rating) return true;
    if (guessHL == 'h') return next.rating > current.rating;
    return next.rating < current.rating;
}

std::string formatRating(double rating) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << rating;
    return out.str();
}

GameSession::GameSession()
    : lives_(3),
      score_(0),
      roundsPlayed_(0),
      maxRounds_(20),
      hasCurrent_(false),
      hasPendingNext_(false),
      randomSeed_(0),
      drawCounter_(0) {
}

int GameSession::nextRandomIndex(int upperBound) {
    if (upperBound <= 0) return 0;
    unsigned int value = randomSeed_ + static_cast<unsigned int>(drawCounter_) * 1103515245u + 12345u;
    drawCounter_++;
    return static_cast<int>(value % static_cast<unsigned int>(upperBound));
}

void GameSession::startNewGame(const std::string& playerName, const std::vector<Movie>& allMovies) {
    playerName_ = playerName.empty() ? "Player" : playerName;
    originalMovies_ = allMovies;

    sortedMovies_ = originalMovies_;
    if (!sortedMovies_.empty()) {
        mergeSort(sortedMovies_, 0, static_cast<int>(sortedMovies_.size()) - 1);
    }

    remaining_ = originalMovies_;
    insertionSortByName(remaining_);

    lives_ = 3;
    score_ = 0;
    roundsPlayed_ = 0;
    correctHistory_.clear();
    hasCurrent_ = false;
    hasPendingNext_ = false;
    drawCounter_ = 0;

    std::hash<std::string> hasher;
    randomSeed_ = static_cast<unsigned int>(hasher(playerName_ + std::to_string(std::time(nullptr))));

    if (!remaining_.empty()) {
        int cidx = nextRandomIndex(static_cast<int>(remaining_.size()));
        current_ = remaining_[cidx];
        remaining_.erase(remaining_.begin() + cidx);
        hasCurrent_ = true;
    }
}

bool GameSession::loadProgress(const GameProgress& progress) {
    if (progress.playerName.empty() || progress.originalMovies.empty()) return false;

    playerName_ = progress.playerName;
    lives_ = progress.lives;
    score_ = progress.score;
    roundsPlayed_ = progress.roundsPlayed;
    maxRounds_ = progress.maxRounds;
    hasCurrent_ = progress.hasCurrent;
    hasPendingNext_ = progress.hasPendingNext;
    randomSeed_ = progress.randomSeed;
    drawCounter_ = progress.drawCounter;
    current_ = progress.current;
    pendingNext_ = progress.pendingNext;
    originalMovies_ = progress.originalMovies;
    sortedMovies_ = progress.sortedMovies;
    remaining_ = progress.remaining;
    correctHistory_ = progress.correctHistory;
    return true;
}

GameProgress GameSession::exportProgress() const {
    GameProgress progress;
    progress.playerName = playerName_;
    progress.lives = lives_;
    progress.score = score_;
    progress.roundsPlayed = roundsPlayed_;
    progress.maxRounds = maxRounds_;
    progress.hasCurrent = hasCurrent_;
    progress.hasPendingNext = hasPendingNext_;
    progress.randomSeed = randomSeed_;
    progress.drawCounter = drawCounter_;
    progress.current = current_;
    progress.pendingNext = pendingNext_;
    progress.originalMovies = originalMovies_;
    progress.sortedMovies = sortedMovies_;
    progress.remaining = remaining_;
    progress.correctHistory = correctHistory_;
    return progress;
}

bool GameSession::hasActiveRound() const {
    return hasCurrent_ && !isGameOver();
}

bool GameSession::isGameOver() const {
    return !hasCurrent_ || lives_ <= 0 || remaining_.empty() || roundsPlayed_ >= maxRounds_;
}

const std::string& GameSession::getPlayerName() const { return playerName_; }
int GameSession::getLives() const { return lives_; }
int GameSession::getScore() const { return score_; }
int GameSession::getRoundsPlayed() const { return roundsPlayed_; }
int GameSession::getMaxRounds() const { return maxRounds_; }
const Movie& GameSession::getCurrentMovie() const { return current_; }
const Movie& GameSession::getPendingNextMovie() const { return pendingNext_; }
const std::vector<std::string>& GameSession::getCorrectHistory() const { return correctHistory_; }
const std::vector<Movie>& GameSession::getSortedMovies() const { return sortedMovies_; }
const std::vector<Movie>& GameSession::getAllMovies() const { return originalMovies_; }
const std::vector<Movie>& GameSession::getRemainingMovies() const { return remaining_; }

bool GameSession::prepareNextRound() {
    if (isGameOver()) return false;
    int nidx = nextRandomIndex(static_cast<int>(remaining_.size()));
    pendingNext_ = remaining_[nidx];
    hasPendingNext_ = true;
    return true;
}

bool GameSession::submitGuess(char guessHL, bool& wasCorrect, Movie& revealedMovie) {
    if (!hasPendingNext_) return false;

    roundsPlayed_++;
    revealedMovie = pendingNext_;
    wasCorrect = isGuessCorrect(current_, pendingNext_, guessHL);

    if (wasCorrect) {
        score_++;
        correctHistory_.push_back(
            current_.name + " -> " + pendingNext_.name +
            " (Next Rating: " + formatRating(pendingNext_.rating) + ")"
        );
        current_ = pendingNext_;
    } else {
        lives_--;
    }

    int pos = binarySearchByName(remaining_, pendingNext_.name);
    if (pos != -1) {
        remaining_.erase(remaining_.begin() + pos);
    }

    hasPendingNext_ = false;
    return true;
}

std::string GameSession::getGameOverReason() const {
    if (lives_ == 0) return "You are out of lives.";
    if (roundsPlayed_ == maxRounds_) return "20 rounds have been played.";
    if (remaining_.empty()) return "You made it through all available movies.";
    return "Game ended.";
}
