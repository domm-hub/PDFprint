#include <QApplication>
#include "VibePrinter.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Set application-wide font with fallback (Inter at the end)
    QFont font;
    font.setFamilies({"Segoe UI", "Helvetica Neue", "Arial", "Inter", "sans-serif"});
    font.setPointSize(10);
    app.setFont(font);
    
    VibePrinter window;
    window.show();
    
    return app.exec();
}
