#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>

class ChatClient;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;

// 客户端界面：登录页和聊天页放在 QStackedWidget 里。
class ClientWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);

    ChatClient *client() const { return m_client; }
    void setLoginDefaults(const QString &host, quint16 port, const QString &nickname);
    void login(); // 供截图工具触发登录

signals:
    void messageArrived(const QString &line); // 截图工具用来等待界面更新

private:
    QWidget *createLoginPage();
    QWidget *createChatPage();
    QLabel *createBanner();

    void attemptLogin();
    void handleLoginSucceeded(const QStringList &users);
    void handleLoginFailed(const QString &reason);
    void handleDisconnected();
    void handleError(const QString &message);
    void sendCurrentInput();
    void updateUsers(const QStringList &users);
    void appendLine(const QString &text);
    void appendSystem(const QString &text);
    void showLoginPage();

    ChatClient *m_client;
    QStackedWidget *m_stack;
    QWidget *m_loginPage = nullptr;
    QWidget *m_chatPage = nullptr;

    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;
    QLineEdit *m_nicknameEdit = nullptr;
    QPushButton *m_loginButton = nullptr;
    QLabel *m_loginMessage = nullptr;

    QPlainTextEdit *m_chatView = nullptr;
    QListWidget *m_userList = nullptr;
    QComboBox *m_targetCombo = nullptr;
    QLineEdit *m_inputEdit = nullptr;
    QPushButton *m_sendButton = nullptr;

    bool m_loggingOut = false;
};

#endif // CLIENTWINDOW_H
