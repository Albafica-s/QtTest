#include "clientwindow.h"
#include "theme.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatClient"));

    QTranslator translator;
    if (translator.load(QLocale::Chinese, QStringLiteral("qt"), QStringLiteral("_"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    applyAppTheme(app);

    ClientWindow window;
    window.show();
    return app.exec();
}
