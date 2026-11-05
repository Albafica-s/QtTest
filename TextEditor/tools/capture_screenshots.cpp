// 生成实验报告用的界面截图，保存到 docs/screenshots/lab2/。
// 只是辅助工具，不参与编辑器本身的构建逻辑。

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QTranslator>

#include "aboutdialog.h"
#include "codeeditor.h"
#include "finddialog.h"
#include "mainwindow.h"
#include "replacedialog.h"
#include "theme.h"

namespace {

const QString kOutputDir = QStringLiteral("docs/screenshots/lab2");

QString sampleText()
{
    return QStringLiteral(
        "Qt 实验二：简单文本编辑器\n"
        "\n"
        "这是一个支持文件读写、查找替换、字体设置\n"
        "和行号显示的文本编辑器。\n"
        "\n"
        "1. 文件：新建、打开、保存、另存为\n"
        "2. 编辑：撤销、重做、剪切、复制、粘贴\n"
        "3. 格式：字体大小、颜色、背景色、自动换行\n"
        "4. 视图：工具栏、状态栏、行号\n"
        "\n"
        "按 Ctrl+F 打开查找窗口，Ctrl+H 打开替换窗口。\n");
}

void save(const QPixmap &pixmap, const QString &fileName)
{
    pixmap.save(QDir(kOutputDir).filePath(fileName));
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QTranslator translator;
    if (translator.load(QLocale::Chinese, QStringLiteral("qt"), QStringLiteral("_"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    applyAppTheme(app);

    QDir().mkpath(kOutputDir);

    MainWindow window;
    window.resize(960, 680);
    window.setEditorText(sampleText());

    CodeEditor *editor = window.findChild<CodeEditor *>(QStringLiteral("editor"));
    if (editor) {
        QTextCursor cursor = editor->textCursor();
        cursor.movePosition(QTextCursor::End);
        editor->setTextCursor(cursor);
    }

    window.show();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("01-main.png"));

    // 关闭行号和自动换行，展示两个开关的效果。
    window.findChild<QAction *>(QStringLiteral("actionLineNumbers"))->trigger();
    window.findChild<QAction *>(QStringLiteral("actionWordWrap"))->trigger();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("02-line-numbers-off.png"));
    window.findChild<QAction *>(QStringLiteral("actionLineNumbers"))->trigger();
    window.findChild<QAction *>(QStringLiteral("actionWordWrap"))->trigger();

    FindDialog findDialog(&window);
    findDialog.setSearchText(QStringLiteral("文本编辑器"));
    findDialog.show();
    QApplication::processEvents();
    save(findDialog.grab(), QStringLiteral("03-find-dialog.png"));
    findDialog.close();

    ReplaceDialog replaceDialog(&window);
    replaceDialog.setSearchText(QStringLiteral("文本编辑器"));
    replaceDialog.show();
    QApplication::processEvents();
    save(replaceDialog.grab(), QStringLiteral("04-replace-dialog.png"));
    replaceDialog.close();

    AboutDialog aboutDialog(&window);
    aboutDialog.show();
    QApplication::processEvents();
    save(aboutDialog.grab(), QStringLiteral("05-about.png"));
    aboutDialog.close();

    QMessageBox savePrompt(QMessageBox::Warning, QStringLiteral("简单文本编辑器"),
                           QStringLiteral("文档已修改，是否保存更改？"),
                           QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                           &window);
    savePrompt.show();
    QApplication::processEvents();
    save(savePrompt.grab(), QStringLiteral("06-save-prompt.png"));
    savePrompt.close();

    QMessageBox notFound(QMessageBox::Information, QStringLiteral("查找"),
                         QStringLiteral("未找到“Qt 实验三”。"), QMessageBox::Ok, &window);
    notFound.show();
    QApplication::processEvents();
    save(notFound.grab(), QStringLiteral("07-find-not-found.png"));
    notFound.close();

    return 0;
}
