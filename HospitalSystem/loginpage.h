#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

// 登录页：只负责收集输入并调用 Database::authenticate，成功后发出信号。
class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);

    void setDatabaseAvailable(bool available);
    void clearInputs();
    void submit(); // 供按钮和截图工具调用

signals:
    void loginSucceeded(const QString &fullName);

private:
    void showMessage(const QString &message, bool isError);
    bool m_databaseAvailable = true;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLabel *m_messageLabel;
    QPushButton *m_loginButton;
};

#endif // LOGINPAGE_H
