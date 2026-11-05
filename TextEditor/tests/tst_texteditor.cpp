#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QTemporaryDir>
#include <QTextCursor>

#include "codeeditor.h"
#include "mainwindow.h"

class TestTextEditor : public QObject
{
    Q_OBJECT

private slots:
    void newDocumentStartsEmptyAndUnmodified();
    void saveAndLoadRoundTrip();
    void loadMissingFileKeepsState();
    void loadBinaryFileRejected();
    void modifiedStateFollowsEditsAndSave();
    void findNextWrapsAround();
    void findRespectsCaseSensitivity();
    void replaceAllCountsMatches();
    void replaceCurrentSelectsNextMatch();
    void copyAndCutEnabledOnlyWithSelection();
    void lineNumberAreaWidthGrowsWithDigits();
    void toggleWordWrapAndLineNumbers();
    void undoRedoActionsFollowDocumentState();

private:
    CodeEditor *editorOf(MainWindow &window) const
    {
        return window.findChild<CodeEditor *>(QStringLiteral("editor"));
    }
};

void TestTextEditor::newDocumentStartsEmptyAndUnmodified()
{
    MainWindow window;
    QCOMPARE(window.editorText(), QString());
    QVERIFY(!window.isWindowModified());
    QVERIFY(window.windowTitle().contains(QStringLiteral("无标题")));
}

void TestTextEditor::saveAndLoadRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("note.txt"));

    MainWindow writer;
    writer.setEditorText(QStringLiteral("第一行\n第二行"));
    QVERIFY(writer.saveToFile(path));
    QCOMPARE(writer.currentFilePath(), path);
    QVERIFY(!writer.isWindowModified());

    MainWindow reader;
    QString error;
    QVERIFY(reader.loadFromFile(path, &error));
    QCOMPARE(reader.editorText(), QStringLiteral("第一行\n第二行"));
    QVERIFY(reader.windowTitle().contains(QStringLiteral("note.txt")));
    QVERIFY(!reader.isWindowModified());
}

void TestTextEditor::loadMissingFileKeepsState()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    MainWindow window;
    window.setEditorText(QStringLiteral("原有内容"));

    QString error;
    QVERIFY(!window.loadFromFile(dir.filePath(QStringLiteral("不存在.txt")), &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(window.editorText(), QStringLiteral("原有内容"));
    QVERIFY(window.currentFilePath().isEmpty());
}

void TestTextEditor::loadBinaryFileRejected()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("binary.bin"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray("abc\0def", 7));
    file.close();

    MainWindow window;
    QString error;
    QVERIFY(!window.loadFromFile(path, &error));
    QVERIFY(error.contains(QStringLiteral("不是文本文件")));
}

void TestTextEditor::modifiedStateFollowsEditsAndSave()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("draft.txt"));

    MainWindow window;
    window.setEditorText(QStringLiteral("abc"));
    QVERIFY(!window.isWindowModified());

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);
    editor->insertPlainText(QStringLiteral("d"));
    QVERIFY(window.isWindowModified());

    QVERIFY(window.saveToFile(path));
    QVERIFY(!window.isWindowModified());
}

void TestTextEditor::findNextWrapsAround()
{
    MainWindow window;
    window.setEditorText(QStringLiteral("alpha beta gamma alpha"));

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);
    QTextCursor cursor = editor->textCursor();
    cursor.movePosition(QTextCursor::End);
    editor->setTextCursor(cursor);

    QVERIFY(window.findNext(QStringLiteral("alpha"), false));
    QCOMPARE(editor->textCursor().selectionStart(), 0); // 从末尾回绕到开头
}

void TestTextEditor::findRespectsCaseSensitivity()
{
    MainWindow window;
    window.setEditorText(QStringLiteral("Alpha alpha"));

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);

    QVERIFY(window.findNext(QStringLiteral("alpha"), true));
    QCOMPARE(editor->textCursor().selectionStart(), 6);

    QVERIFY(!window.findNext(QStringLiteral("ALPHA"), true));
    QVERIFY(window.findNext(QStringLiteral("ALPHA"), false));
    QCOMPARE(editor->textCursor().selectionStart(), 0);
}

void TestTextEditor::replaceAllCountsMatches()
{
    MainWindow window;
    window.setEditorText(QStringLiteral("cat cat dog Cat"));

    QCOMPARE(window.replaceAll(QStringLiteral("cat"), QStringLiteral("bird"), false), 3);
    QCOMPARE(window.editorText(), QStringLiteral("bird bird dog bird"));
}

void TestTextEditor::replaceCurrentSelectsNextMatch()
{
    MainWindow window;
    window.setEditorText(QStringLiteral("one two one"));

    QVERIFY(window.replaceCurrent(QStringLiteral("one"), QStringLiteral("1"), false));
    QCOMPARE(window.editorText(), QStringLiteral("1 two one"));

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);
    QVERIFY(editor->textCursor().hasSelection());
    QCOMPARE(editor->textCursor().selectedText(), QStringLiteral("one"));
}

void TestTextEditor::copyAndCutEnabledOnlyWithSelection()
{
    MainWindow window;
    window.setEditorText(QStringLiteral("hello"));

    QAction *copyAction = window.findChild<QAction *>(QStringLiteral("actionCopy"));
    QAction *cutAction = window.findChild<QAction *>(QStringLiteral("actionCut"));
    QVERIFY(copyAction);
    QVERIFY(cutAction);
    QVERIFY(!copyAction->isEnabled());
    QVERIFY(!cutAction->isEnabled());

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);
    editor->selectAll();

    QVERIFY(copyAction->isEnabled());
    QVERIFY(cutAction->isEnabled());
}

void TestTextEditor::lineNumberAreaWidthGrowsWithDigits()
{
    MainWindow window;
    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);

    const int narrow = editor->lineNumberAreaWidth();

    QString text;
    for (int i = 0; i < 120; ++i)
        text += QStringLiteral("line\n");
    window.setEditorText(text);

    QVERIFY(editor->lineNumberAreaWidth() > narrow);
}

void TestTextEditor::toggleWordWrapAndLineNumbers()
{
    MainWindow window;
    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);

    QAction *wordWrap = window.findChild<QAction *>(QStringLiteral("actionWordWrap"));
    QAction *lineNumbers = window.findChild<QAction *>(QStringLiteral("actionLineNumbers"));
    QVERIFY(wordWrap);
    QVERIFY(lineNumbers);

    QCOMPARE(editor->lineWrapMode(), QPlainTextEdit::WidgetWidth);
    wordWrap->trigger();
    QCOMPARE(editor->lineWrapMode(), QPlainTextEdit::NoWrap);

    QVERIFY(editor->lineNumbersVisible());
    lineNumbers->trigger();
    QVERIFY(!editor->lineNumbersVisible());
    lineNumbers->trigger();
    QVERIFY(editor->lineNumbersVisible());
}

void TestTextEditor::undoRedoActionsFollowDocumentState()
{
    MainWindow window;
    window.setEditorText(QString());

    QAction *undoAction = window.findChild<QAction *>(QStringLiteral("actionUndo"));
    QAction *redoAction = window.findChild<QAction *>(QStringLiteral("actionRedo"));
    QVERIFY(undoAction);
    QVERIFY(redoAction);
    QVERIFY(!undoAction->isEnabled());
    QVERIFY(!redoAction->isEnabled());

    CodeEditor *editor = editorOf(window);
    QVERIFY(editor);
    editor->insertPlainText(QStringLiteral("abc"));
    QVERIFY(undoAction->isEnabled());

    undoAction->trigger();
    QCOMPARE(window.editorText(), QString());
    QVERIFY(!undoAction->isEnabled());
    QVERIFY(redoAction->isEnabled());
}

QTEST_MAIN(TestTextEditor)
#include "tst_texteditor.moc"
