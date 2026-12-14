cmake_minimum_required(VERSION 3.15)
project(IMDbHigherLowerGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(FLTK REQUIRED)

add_executable(imdb_higher_lower_gui
    src/main.cpp
    src/gui_app.cpp
    src/game_logic.cpp
    src/movie_data.cpp
    src/movie_loader.cpp
    src/progress_storage.cpp
    src/admin_config.cpp
)

target_include_directories(imdb_higher_lower_gui PRIVATE ${FLTK_INCLUDE_DIRS} src)
target_link_libraries(imdb_higher_lower_gui PRIVATE ${FLTK_LIBRARIES} fltk_images)

option(USE_CURL "Enable OMDb API loading through libcurl" OFF)

if(USE_CURL)
    find_package(CURL REQUIRED)
    target_compile_definitions(imdb_higher_lower_gui PRIVATE USE_CURL)
    target_link_libraries(imdb_higher_lower_gui PRIVATE CURL::libcurl)
endif()