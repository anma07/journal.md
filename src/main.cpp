#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

#include <cstdlib>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("journal.md");
    app.setApplicationName("journal.md");
    app.setDesktopFileName("io.github.anma07.journal");
    app.setWindowIcon(QIcon(":/io.github.anma07.journal.svg"));

    QQmlApplicationEngine engine;
    engine.loadFromModule("Journal", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}
