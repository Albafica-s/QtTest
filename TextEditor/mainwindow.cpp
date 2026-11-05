#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "aboutdialog.h"
#include "codeeditor.h"
#include "finddialog.h"
#include "replacedialog.h"

#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLabel>
#include <QMessageBox>
#include <QStatusBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_statusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusLabel);

    createConnections();

    updateWindowTitle();
    updateStatusBar();
    updateCopyActions(false);
    updatePasteAction();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::createConnections()
{
    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::newFile);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFile);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::saveFile);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);

    connect(ui->actionUndo, &QAction::triggered, ui->editor, &QPlainTextEdit::undo);
    connect(ui->actionRedo, &QAction::triggered, ui->editor, &QPlainTextEdit::redo);
    connect(ui->actionCut, &QAction::triggered, ui->editor, &QPlainTextEdit::cut);
    connect(ui->actionCopy, &QAction::triggered, ui->editor, &QPlainTextEdit::copy);
    connect(ui->actionPaste, &QAction::triggered, ui->editor, &QPlainTextEdit::paste);
    connect(ui->actionSelectAll, &QAction::triggered, ui->editor, &QPlainTextEdit::selectAll);

    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::showFindDialog);
    connect(ui->actionReplace, &QAction::triggered, this, &MainWindow::showReplaceDialog);

    connect(ui->actionWordWrap, &QAction::toggled, this, [this](bool checked) {
        ui->editor->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth
                                            : QPlainTextEdit::NoWrap);
    });
    connect(ui->actionLineNumbers, &QAction::toggled,
            ui->editor, &CodeEditor::setLineNumbersVisible);
    connect(ui->actionIncreaseFont, &QAction::triggered, this, [this] { changeFontSize(1); });
    connect(ui->actionDecreaseFont, &QAction::triggered, this, [this] { changeFontSize(-1); });
    connect(ui->actionFontColor, &QAction::triggered, this, &MainWindow::changeFontColor);
    connect(ui->actionBackgroundColor, &QAction::triggered,
            this, &MainWindow::changeBackgroundColor);

    connect(ui->actionToolBar, &QAction::toggled, ui->mainToolBar, &QToolBar::setVisible);
    connect(ui->actionStatusBar, &QAction::toggled, ui->statusbar, &QStatusBar::setVisible);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::showAbout);

    // 编辑动作的可用状态跟随编辑器的实际能力，而不是一直保持可点。
    connect(ui->editor, &QPlainTextEdit::undoAvailable, ui->actionUndo, &QAction::setEnabled);
    connect(ui->editor, &QPlainTextEdit::redoAvailable, ui->actionRedo, &QAction::setEnabled);
    connect(ui->editor, &QPlainTextEdit::copyAvailable,
            this, &MainWindow::updateCopyActions);
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged,
            this, &MainWindow::updatePasteAction);

    connect(ui->editor, &QPlainTextEdit::textChanged, this, &MainWindow::updateStatusBar);
    connect(ui->editor, &QPlainTextEdit::cursorPositionChanged,
            this, &MainWindow::updateStatusBar);
    connect(ui->editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::updateWindowTitle);
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    ui->editor->clear();
    setCurrentFile(QString(), false);
}

bool MainWindow::openFile()
{
    if (!maybeSave())
        return false;

    const QString path = QFileDialog::getOpenFileName(
        this, tr("打开文件"), QString(), tr("文本文件 (*.txt);;所有文件 (*.*)"));
    if (path.isEmpty())
        return false;

    QString error;
    if (!loadFromFile(path, &error)) {
        QMessageBox::warning(this, tr("打开文件"), error);
        return false;
    }
    return true;
}

bool MainWindow::saveFile()
{
    if (m_filePath.isEmpty())
        return saveFileAs();

    QString error;
    if (!saveToFile(m_filePath, &error)) {
        QMessageBox::warning(this, tr("保存文件"), error);
        return false;
    }
    return true;
}

bool MainWindow::saveFileAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("另存为"), m_filePath, tr("文本文件 (*.txt);;所有文件 (*.*)"));
    if (path.isEmpty())
        return false;

    QString error;
    if (!saveToFile(path, &error)) {
        QMessageBox::warning(this, tr("保存文件"), error);
        return false;
    }
    return true;
}

bool MainWindow::maybeSave()
{
    if (!ui->editor->document()->isModified())
        return true;

    const QMessageBox::StandardButton button = QMessageBox::warning(
        this, tr("简单文本编辑器"), tr("文档已修改，是否保存更改？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (button == QMessageBox::Save)
        return saveFile();
    if (button == QMessageBox::Cancel)
        return false;
    return true; // 不保存，直接继续
}

bool MainWindow::loadFromFile(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage)
            *errorMessage = tr("无法打开文件“%1”：%2").arg(path, file.errorString());
        return false;
    }

    const QByteArray data = file.readAll();
    file.close();

    if (data.contains('\0')) {
        if (errorMessage)
            *errorMessage = tr("“%1”不是文本文件，无法打开。").arg(QFileInfo(path).fileName());
        return false;
    }

    // 优先按 UTF-8 解码，出现替换字符说明不是 UTF-8，退回本地编码（中文 Windows 为 GBK）。
    QString text = QString::fromUtf8(data);
    if (text.contains(QChar::ReplacementCharacter))
        text = QString::fromLocal8Bit(data);

    ui->editor->setPlainText(text);
    setCurrentFile(path, false);
    return true;
}

bool MainWindow::saveToFile(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage)
            *errorMessage = tr("无法保存文件“%1”：%2").arg(path, file.errorString());
        return false;
    }

    const QByteArray data = ui->editor->toPlainText().toUtf8();
    const qint64 written = file.write(data);
    file.close();

    if (written != data.size()) {
        if (errorMessage)
            *errorMessage = tr("写入文件“%1”时出错。").arg(path);
        return false;
    }

    setCurrentFile(path, false);
    return true;
}

bool MainWindow::findNext(const QString &text, bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;

    QTextDocument *document = ui->editor->document();
    QTextCursor found = document->find(text, ui->editor->textCursor(), flags);
    if (found.isNull()) {
        // 从光标往后找不到时从头再找一次，实现回绕。
        QTextCursor start(document);
        found = document->find(text, start, flags);
    }
    if (found.isNull())
        return false;

    ui->editor->setTextCursor(found);
    return true;
}

bool MainWindow::replaceCurrent(const QString &text, const QString &replacement,
                                bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    QTextCursor cursor = ui->editor->textCursor();
    const QString selected = cursor.selectedText();
    const Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive
                                                          : Qt::CaseInsensitive;

    if (!cursor.hasSelection() || QString::compare(selected, text, sensitivity) != 0) {
        if (!findNext(text, caseSensitive))
            return false;
        cursor = ui->editor->textCursor();
    }

    cursor.insertText(replacement);
    ui->editor->setTextCursor(cursor);
    findNext(text, caseSensitive); // 继续选中下一处，方便连续替换
    return true;
}

int MainWindow::replaceAll(const QString &text, const QString &replacement, bool caseSensitive)
{
    if (text.isEmpty())
        return 0;

    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;

    QTextDocument *document = ui->editor->document();
    QTextCursor cursor(document);
    int count = 0;

    cursor.beginEditBlock();
    for (;;) {
        const QTextCursor found = document->find(text, cursor, flags);
        if (found.isNull())
            break;
        QTextCursor replaceCursor = found;
        replaceCursor.insertText(replacement);
        cursor = replaceCursor;
        ++count;
    }
    cursor.endEditBlock();

    return count;
}

QString MainWindow::editorText() const
{
    return ui->editor->toPlainText();
}

void MainWindow::setEditorText(const QString &text)
{
    ui->editor->setPlainText(text);
    ui->editor->document()->setModified(false);
    updateWindowTitle();
    updateStatusBar();
}

void MainWindow::setCurrentFile(const QString &path, bool modified)
{
    m_filePath = path;
    ui->editor->document()->setModified(modified);
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    const QString name = m_filePath.isEmpty() ? tr("无标题")
                                              : QFileInfo(m_filePath).fileName();
    setWindowTitle(tr("%1[*] - 简单文本编辑器").arg(name));
    setWindowModified(ui->editor->document()->isModified());
}

void MainWindow::updateStatusBar()
{
    const QTextCursor cursor = ui->editor->textCursor();
    const int line = cursor.blockNumber() + 1;
    const int column = cursor.positionInBlock() + 1;
    const int characters = qMax(0, ui->editor->document()->characterCount() - 1);

    m_statusLabel->setText(tr("行 %1，列 %2    字符数 %3")
                               .arg(line)
                               .arg(column)
                               .arg(characters));
}

void MainWindow::updateCopyActions(bool available)
{
    ui->actionCopy->setEnabled(available);
    ui->actionCut->setEnabled(available);
}

void MainWindow::updatePasteAction()
{
    ui->actionPaste->setEnabled(ui->editor->canPaste());
}

void MainWindow::changeFontSize(int delta)
{
    QFont font = ui->editor->currentCharFormat().font();
    int size = font.pointSize();
    if (size <= 0)
        size = ui->editor->font().pointSize();
    if (size <= 0)
        size = 11;
    size = qBound(6, size + delta, 72);

    QTextCharFormat format;
    format.setFontPointSize(size);
    applyCharFormat(format);
}

void MainWindow::applyCharFormat(const QTextCharFormat &format)
{
    QTextCursor cursor = ui->editor->textCursor();
    if (!cursor.hasSelection())
        cursor.select(QTextCursor::Document); // 没有选中内容时作用于整篇文档

    cursor.mergeCharFormat(format);
    ui->editor->mergeCurrentCharFormat(format);
}

void MainWindow::changeFontColor()
{
    QColor initial = ui->editor->currentCharFormat().foreground().color();
    if (!initial.isValid())
        initial = ui->editor->palette().color(QPalette::Text);

    const QColor color = QColorDialog::getColor(initial, this, tr("字体颜色"));
    if (!color.isValid())
        return;

    QTextCharFormat format;
    format.setForeground(color);
    applyCharFormat(format);
}

void MainWindow::changeBackgroundColor()
{
    const QColor color = QColorDialog::getColor(ui->editor->palette().color(QPalette::Base),
                                                this, tr("背景颜色"));
    if (!color.isValid())
        return;

    QPalette palette = ui->editor->palette();
    palette.setColor(QPalette::Base, color);
    ui->editor->setPalette(palette);
}

void MainWindow::showFindDialog()
{
    if (!m_findDialog) {
        m_findDialog = new FindDialog(this);
        connect(m_findDialog, &FindDialog::findRequested, this, &MainWindow::doFind);
    }

    const QString selected = ui->editor->textCursor().selectedText();
    if (!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator))
        m_findDialog->setSearchText(selected);

    m_findDialog->show();
    m_findDialog->raise();
    m_findDialog->activateWindow();
}

void MainWindow::showReplaceDialog()
{
    if (!m_replaceDialog) {
        m_replaceDialog = new ReplaceDialog(this);
        connect(m_replaceDialog, &ReplaceDialog::replaceRequested,
                this, &MainWindow::doReplace);
        connect(m_replaceDialog, &ReplaceDialog::replaceAllRequested,
                this, &MainWindow::doReplaceAll);
    }

    const QString selected = ui->editor->textCursor().selectedText();
    if (!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator))
        m_replaceDialog->setSearchText(selected);

    m_replaceDialog->show();
    m_replaceDialog->raise();
    m_replaceDialog->activateWindow();
}

void MainWindow::doFind()
{
    if (m_findDialog->searchText().isEmpty())
        return;

    if (!findNext(m_findDialog->searchText(), m_findDialog->caseSensitive())) {
        QMessageBox::information(this, tr("查找"),
                                 tr("未找到“%1”。").arg(m_findDialog->searchText()));
    }
}

void MainWindow::doReplace()
{
    if (m_replaceDialog->searchText().isEmpty())
        return;

    const bool replaced = replaceCurrent(m_replaceDialog->searchText(),
                                         m_replaceDialog->replaceText(),
                                         m_replaceDialog->caseSensitive());
    if (!replaced) {
        QMessageBox::information(this, tr("替换"),
                                 tr("未找到“%1”。").arg(m_replaceDialog->searchText()));
    }
}

void MainWindow::doReplaceAll()
{
    if (m_replaceDialog->searchText().isEmpty())
        return;

    const int count = replaceAll(m_replaceDialog->searchText(),
                                 m_replaceDialog->replaceText(),
                                 m_replaceDialog->caseSensitive());
    if (count == 0) {
        QMessageBox::information(this, tr("替换全部"),
                                 tr("未找到“%1”。").arg(m_replaceDialog->searchText()));
        return;
    }

    QMessageBox::information(this, tr("替换全部"),
                             tr("已替换 %1 处。").arg(count));
}

void MainWindow::showAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
