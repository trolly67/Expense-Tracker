#include <FL/Fl.H>
#include <FL/Fl_Window.H>

int main(int argc, char** argv) {
    Fl_Window window(900, 600, "Expense Tracker");
    window.end();
    window.show(argc, argv);
    return Fl::run();
}
