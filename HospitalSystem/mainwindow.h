#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QStackedWidget;
class HomePage;
class LoginPage;
class PatientPage;

// 主窗口只负责页面切换和状态栏，不直接操作数据库。
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool openDatabase(const QString &path = QString());
    void showLoginPage();
    void showHomePage();
    void showPatientPage();

private:
    void handleLogin(const QString &fullName);
    void handleLogout();

    QStackedWidget *m_stack;
    LoginPage *m_loginPage;
    HomePage *m_homePage;
    PatientPage *m_patientPage;
    QLabel *m_userLabel;
};

#endif // MAINWINDOW_H
