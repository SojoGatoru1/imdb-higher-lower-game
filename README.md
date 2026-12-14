# Higher or Lower: IMDb Rating Game

A desktop game written in C++17 with an FLTK interface. You see two movies with their posters. The left one shows its IMDb rating, and you guess whether the right one is rated higher or lower. Three wrong guesses and the game is over.

It started as a console project for my data structures course, and the sorting and searching code from that version is still the core of the game.

## Features

- Poster cards for all 32 built-in movies (the posters are in `assets/posters/`)
- 3 lives, up to 20 rounds, score and best streak
- Player profiles: each name gets its own save file, so you can quit and continue the same game
- A scoreboard and a history of the correct answers
- VS mode for two players who take turns on the same computer, with a results screen and a saved results list
- Admin login with a dashboard that lists saved players and imports extra movies from a CSV file
- Resizable windows

## Data structures and algorithms

The logic lives in `src/game_logic.cpp`:

- merge sort to rank the movies by rating
- insertion sort for the movie list by name
- binary search to look a movie up by name
- `std::vector` for the remaining movies and the answer history

## Build

You need a C++17 compiler, CMake 3.15 or newer, and FLTK 1.3 or newer.

On Windows with MSYS2 (UCRT64 shell):

```
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-fltk
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
./build/imdb_higher_lower_gui.exe
```

Run the program from the project root, because it looks for `assets/posters/` and `extra_movies.csv` relative to the working directory. The program also checks one folder up.

On Linux, install FLTK from your package manager (for example `libfltk1.3-dev` on Debian or Ubuntu) and use the same cmake commands without the `-G` option.

## Adding posters

Put an image in `assets/posters/` named after the movie in lowercase, with every run of other characters replaced by one underscore. For example, `Schindler's List` becomes `schindler_s_list.jpg`. PNG, JPG, JPEG and BMP all work. A movie without a poster gets a placeholder.

## Adding movies

Add a line to `extra_movies.csv` with the title and the rating:

```
Movie Title,8.4
```

Admins can also import a CSV from the dashboard. An optional OMDb loader exists too. It is off by default and needs libcurl and your own API key (`cmake -DUSE_CURL=ON`).

## Admin account

The first run creates `admin/admin_config.txt` with the ID `admin` and the password `imdb123`. The password is stored as plain text, which is fine for a class project but not for anything real. Change it before you share a build.

## Save files

Saves go to `saves/`: one `<player>.sav` per player, plus `.hist` files for history and VS results. The folder is ignored by git.

## License

MIT. See `LICENSE`.
