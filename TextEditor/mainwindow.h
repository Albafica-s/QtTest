#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextCharFormat>

class CodeEditor;
class FindDialog;
class ReplaceDialog;
class QLabel;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // 不带界面的读写接口：菜单动作和单元测试共用，避免测试触发模态对话框。
    bool loadFromFile(const QString &path, QString *errorMessage = nullptr);
    bool saveToFile(const QString &path, QString *errorMessage = nullptr);

    // 查找、替换接口，返回是否找到 / 替换处数。
    bool findNext(const QString &text, bool caseSensitive);
    bool replaceCurrent(const QString &text, const QString &replacement, bool caseSensitive);
    int replaceAll(const QString &text, const QString &replacement, bool caseSensitive);

    QString editorText() const;
    void setEditorText(const QString &text); // 设置内容并标记为未修改
    QString currentFilePath() const { return m_filePath; }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void createConnections();
    void newFile();
    bool openFile();
    bool saveFile();
    bool saveFileAs();
    bool maybeSave();
    void setCurrentFile(const QString &path, bool modified);
    void updateWindowTitle();
    void updateStatusBar();
    void updateCopyActions(bool available);
    void updatePasteAction();
    void changeFontSize(int delta);
    void applyCharFormat(const QTextCharFormat &format);
    void changeFontColor();
    void changeBackgroundColor();
    void showFindDialog();
    void showReplaceDialog();
    void doFind();
    void doReplace();
    void doReplaceAll();
    void showAbout();

    Ui::MainWindow *ui;
    QString m_filePath;
    QLabel *m_statusLabel;
    FindDialog *m_findDialog = nullptr;
    ReplaceDialog *m_replaceDialog = nullptr;
};

#endif // MAINWINDOW_H
