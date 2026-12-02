#include "ui/MainWindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <iostream>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("MolForge");
    QApplication::setApplicationDisplayName("MolForge — Chemical Drawing Studio");
    QApplication::setOrganizationName("MolForge Scientific");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setStyle("Fusion");

    QCommandLineParser parser;
    parser.setApplicationDescription("MolForge — Professional Native Desktop Chemical Drawing Studio");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    MolForge::MainWindow window;
    window.show();
    return app.exec();
}
