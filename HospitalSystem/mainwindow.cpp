#include "mainwindow.h"

#include "appinfo.h"
#include "database.h"
#include "homepage.h"
#include "loginpage.h"
#include "patientpage.h"

#include <QLabel>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_stack(new QStackedWidget(this))
    , m_loginPage(new LoginPage(this))
    , m_homePage(new HomePage(this))
    , m_patientPage(new PatientPage(this))
    , m_userLabel(new QLabel(tr("未登录"), this))
{
    setWindowTitle(tr("医院诊疗系统用户信息管理"));
    resize(960, 640);

    m_stack->addWidget(m_loginPage);
    m_stack->addWidget(m_homePage);
    m_stack->addWidget(m_patientPage);
    setCentralWidget(m_stack);

    statusBar()->addWidget(m_userLabel);
    auto *developerLabel = new QLabel(AppInfo::developerText(), this);
    developerLabel->setObjectName(QStringLiteral("developerLabel"));
    statusBar()->addPermanentWidget(developerLabel);

    connect(m_loginPage, &LoginPage::loginSucceeded, this, &MainWindow::handleLogin);
    connect(m_homePage, &HomePage::patientManagementRequested,
            this, &MainWindow::showPatientPage);
    connect(m_homePage, &HomePage::logoutRequested, this, &MainWindow::handleLogout);
    connect(m_patientPage, &PatientPage::backRequested, this, &MainWindow::showHomePage);
    connect(m_patientPage, &PatientPage::statusMessage, this, [this](const QString &message) {
        statusBar()->showMessage(message, 4000);
    });

    showLoginPage();
}

bool MainWindow::openDatabase(const QString &path)
{
    const QString databasePath = path.isEmpty() ? Database::defaultDatabasePath() : path;

    if (!Database::instance().open(databasePath)) {
        m_loginPage->setDatabaseAvailable(false);
        m_patientPage->reload();
        QMessageBox::critical(
            this, tr("数据库连接失败"),
            tr("无法打开数据库：\n%1\n\n错误信息：%2")
                .arg(databasePath, Database::instance().lastError()));
        return false;
    }

    m_loginPage->setDatabaseAvailable(true);
    m_patientPage->reload();
    statusBar()->showMessage(tr("数据库已连接：%1").arg(databasePath), 5000);
    return true;
}

void MainWindow::showLoginPage()
{
    m_stack->setCurrentWidget(m_loginPage);
    m_userLabel->setText(tr("未登录"));
    m_loginPage->clearInputs();
}

void MainWindow::showHomePage()
{
    m_stack->setCurrentWidget(m_homePage);
}

void MainWindow::showPatientPage()
{
    m_patientPage->reload();
    m_stack->setCurrentWidget(m_patientPage);
}

void MainWindow::handleLogin(const QString &fullName)
{
    m_userLabel->setText(tr("当前用户：%1").arg(fullName));
    m_homePage->setUser(fullName);
    showHomePage();
}

void MainWindow::handleLogout()
{
    showLoginPage();
}
