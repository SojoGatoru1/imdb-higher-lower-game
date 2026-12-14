#ifndef MOVIE_LOADER_H
#define MOVIE_LOADER_H

#include "game_logic.h"
#include <string>
#include <vector>

std::vector<Movie> loadMoviesFromCsv(const std::string& filePath);
void appendUniqueMovies(std::vector<Movie>& baseMovies, const std::vector<Movie>& extraMovies);

#ifdef USE_CURL
bool fetchMoviesFromOMDb(const std::string& apiKey,
                         const std::string& searchText,
                         std::vector<Movie>& outMovies,
                         std::string& errorMessage);
#endif

#endif
