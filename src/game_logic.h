#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include <string>
#include <vector>

struct Movie {
    std::string name;
    double rating;
};

struct GameProgress {
    std::string playerName;
    int lives = 3;
    int score = 0;
    int roundsPlayed = 0;
    int maxRounds = 20;
    bool hasCurrent = false;
    bool hasPendingNext = false;
    unsigned int randomSeed = 0;
    int drawCounter = 0;
    Movie current;
    Movie pendingNext;
    std::vector<Movie> originalMovies;
    std::vector<Movie> sortedMovies;
    std::vector<Movie> remaining;
    std::vector<std::string> correctHistory;
};

/* EXACT DSA ALGORITHMS PRESERVED FROM THE ORIGINAL CONSOLE PROJECT */
bool higherMovie(const Movie& a, const Movie& b);
void mergeRange(std::vector<Movie>& a, int l, int mid, int r);
void mergeSort(std::vector<Movie>& a, int l, int r);
void insertionSortByName(std::vector<Movie>& a);
int binarySearchByName(const std::vector<Movie>& a, const std::string& name);
bool isGuessCorrect(const Movie& current, const Movie& next, char guessHL);
std::string formatRating(double rating);

class GameSession {
public:
    GameSession();

    void startNewGame(const std::string& playerName, const std::vector<Movie>& allMovies);
    bool loadProgress(const GameProgress& progress);
    GameProgress exportProgress() const;

    bool hasActiveRound() const;
    bool isGameOver() const;

    const std::string& getPlayerName() const;
    int getLives() const;
    int getScore() const;
    int getRoundsPlayed() const;
    int getMaxRounds() const;

    const Movie& getCurrentMovie() const;
    const Movie& getPendingNextMovie() const;
    const std::vector<std::string>& getCorrectHistory() const;
    const std::vector<Movie>& getSortedMovies() const;
    const std::vector<Movie>& getAllMovies() const;
    const std::vector<Movie>& getRemainingMovies() const;

    bool prepareNextRound();
    bool submitGuess(char guessHL, bool& wasCorrect, Movie& revealedMovie);
    std::string getGameOverReason() const;

private:
    std::string playerName_;

    std::vector<Movie> originalMovies_;
    std::vector<Movie> sortedMovies_;
    std::vector<Movie> remaining_;
    std::vector<std::string> correctHistory_;

    Movie current_;
    Movie pendingNext_;

    int lives_;
    int score_;
    int roundsPlayed_;
    int maxRounds_;
    bool hasCurrent_;
    bool hasPendingNext_;
    unsigned int randomSeed_;
    int drawCounter_;

    int nextRandomIndex(int upperBound);
};

#endif
