#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class ChatServer;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

// 服务器界面：端口设置、启停按钮、运行日志。
class ServerWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);

    ChatServer *server() const { return m_server; }

private:
    void toggleServer();
    void appendLog(const QString &text);
    void updateState();

    ChatServer *m_server;
    QSpinBox *m_portSpin;
    QPushButton *m_toggleButton;
    QLabel *m_statusLabel;
    QPlainTextEdit *m_logView;
};

#endif // SERVERWINDOW_H
