#include "gui_app.h"
#include <FL/Fl.H>

int main() {
    MovieGameGUI app;
    app.showWelcome();
    return Fl::run();
}
