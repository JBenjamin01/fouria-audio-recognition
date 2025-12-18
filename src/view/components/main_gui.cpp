#include <QApplication>
#include "AppWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    AppWindow w;
    w.resize(800, 600);
    w.show();
    return app.exec();
}
