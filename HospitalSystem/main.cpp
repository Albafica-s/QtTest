#include "mainwindow.h"
#include "theme.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HospitalSystem"));

    // 标准对话框按钮跟随系统语言显示中文。
    QTranslator translator;
    if (translator.load(QLocale::Chinese, QStringLiteral("qt"), QStringLiteral("_"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    applyAppTheme(app);

    MainWindow window;
    window.show();
    window.openDatabase();

    return app.exec();
}
