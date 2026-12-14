#include "movie_loader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#ifdef USE_CURL
#include <curl/curl.h>
#include <regex>
#endif

namespace {
std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }

    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }

    return s.substr(start, end - start);
}

bool movieExistsByName(const std::vector<Movie>& movies, const std::string& name) {
    for (const Movie& movie : movies) {
        if (movie.name == name) return true;
    }
    return false;
}
}

std::vector<Movie> loadMoviesFromCsv(const std::string& filePath) {
    std::vector<Movie> movies;
    std::ifstream file(filePath.c_str());
    if (!file.is_open()) return movies;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::size_t commaPos = line.rfind(',');
        if (commaPos == std::string::npos) continue;

        std::string name = trim(line.substr(0, commaPos));
        std::string ratingText = trim(line.substr(commaPos + 1));

        if (name.empty() || ratingText.empty()) continue;

        try {
            double rating = std::stod(ratingText);
            movies.push_back({name, rating});
        } catch (...) {
            // Ignore malformed rows to keep the loader safe.
        }
    }

    return movies;
}

void appendUniqueMovies(std::vector<Movie>& baseMovies, const std::vector<Movie>& extraMovies) {
    for (const Movie& movie : extraMovies) {
        if (!movieExistsByName(baseMovies, movie.name)) {
            baseMovies.push_back(movie);
        }
    }
}

#ifdef USE_CURL
namespace {
size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    std::size_t realSize = size * nmemb;
    std::string* buffer = static_cast<std::string*>(userp);
    buffer->append(static_cast<char*>(contents), realSize);
    return realSize;
}

bool httpGet(const std::string& url, std::string& response) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    response.clear();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);

    CURLcode result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    return result == CURLE_OK;
}

std::string urlEncode(const std::string& value) {
    CURL* curl = curl_easy_init();
    if (!curl) return value;

    char* encoded = curl_easy_escape(curl, value.c_str(), static_cast<int>(value.size()));
    std::string result = encoded ? encoded : value;

    if (encoded) curl_free(encoded);
    curl_easy_cleanup(curl);
    return result;
}

std::string extractJsonString(const std::string& json, const std::string& key) {
    std::regex re("\"" + key + "\"\\s*:\\s*\"([^\"]*)\"");
    std::smatch match;
    if (std::regex_search(json, match, re) && match.size() > 1) {
        return match[1].str();
    }
    return "";
}
}

bool fetchMoviesFromOMDb(const std::string& apiKey,
                         const std::string& searchText,
                         std::vector<Movie>& outMovies,
                         std::string& errorMessage) {
    outMovies.clear();
    errorMessage.clear();

    if (apiKey.empty()) {
        errorMessage = "OMDb API key is empty.";
        return false;
    }

    if (searchText.empty()) {
        errorMessage = "Search text is empty.";
        return false;
    }

    std::string searchUrl =
        "https://www.omdbapi.com/?apikey=" + urlEncode(apiKey) +
        "&s=" + urlEncode(searchText) + "&type=movie";

    std::string searchResponse;
    if (!httpGet(searchUrl, searchResponse)) {
        errorMessage = "Could not reach OMDb.";
        return false;
    }

    if (searchResponse.find("\"Response\":\"False\"") != std::string::npos) {
        errorMessage = "OMDb returned no movies for that search.";
        return false;
    }

    std::regex idRegex("\"imdbID\"\\s*:\\s*\"([^\"]+)\"");
    auto begin = std::sregex_iterator(searchResponse.begin(), searchResponse.end(), idRegex);
    auto end = std::sregex_iterator();

    for (auto it = begin; it != end; ++it) {
        std::string imdbId = (*it)[1].str();
        std::string detailUrl =
            "https://www.omdbapi.com/?apikey=" + urlEncode(apiKey) +
            "&i=" + urlEncode(imdbId);

        std::string detailResponse;
        if (!httpGet(detailUrl, detailResponse)) continue;
        if (detailResponse.find("\"Response\":\"False\"") != std::string::npos) continue;

        std::string title = extractJsonString(detailResponse, "Title");
        std::string ratingText = extractJsonString(detailResponse, "imdbRating");

        if (title.empty() || ratingText.empty() || ratingText == "N/A") continue;

        try {
            double rating = std::stod(ratingText);
            outMovies.push_back({title, rating});
        } catch (...) {
            // Ignore invalid rating values.
        }
    }

    if (outMovies.empty()) {
        errorMessage = "OMDb search completed, but no usable IMDb ratings were found.";
        return false;
    }

    return true;
}
#endif
