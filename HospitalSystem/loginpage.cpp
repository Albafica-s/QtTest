#include "loginpage.h"

#include "database.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
    , m_usernameEdit(new QLineEdit(this))
    , m_passwordEdit(new QLineEdit(this))
    , m_messageLabel(new QLabel(this))
    , m_loginButton(new QPushButton(tr("登录"), this))
{
    m_usernameEdit->setObjectName(QStringLiteral("usernameEdit"));
    m_passwordEdit->setObjectName(QStringLiteral("passwordEdit"));
    m_messageLabel->setObjectName(QStringLiteral("loginMessage"));
    m_loginButton->setObjectName(QStringLiteral("loginButton"));

    m_usernameEdit->setPlaceholderText(tr("请输入用户名"));
    m_passwordEdit->setPlaceholderText(tr("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_loginButton->setDefault(true);
    m_loginButton->setMinimumHeight(34);

    auto *title = new QLabel(tr("欢迎使用诊疗测试系统"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 8);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);
    form->addRow(tr("用户名："), m_usernameEdit);
    form->addRow(tr("密码："), m_passwordEdit);

    m_messageLabel->setMinimumHeight(22);
    m_messageLabel->setWordWrap(true);

    auto *hint = new QLabel(tr("默认账号：admin    密码：123456"), this);
    hint->setStyleSheet(QStringLiteral("color: #8a8a8a; font-size: 9pt;"));

    auto *column = new QWidget(this);
    column->setFixedWidth(380);
    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->addWidget(title);
    columnLayout->addSpacing(28);
    columnLayout->addLayout(form);
    columnLayout->addWidget(m_messageLabel);
    columnLayout->addSpacing(6);
    columnLayout->addWidget(m_loginButton, 0, Qt::AlignHCenter);
    columnLayout->addSpacing(4);
    columnLayout->addWidget(hint, 0, Qt::AlignHCenter);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->addStretch(2);
    layout->addWidget(column, 0, Qt::AlignHCenter);
    layout->addStretch(3);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginPage::submit);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
    connect(m_usernameEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
}

void LoginPage::setDatabaseAvailable(bool available)
{
    m_databaseAvailable = available;
    m_loginButton->setEnabled(available);
    m_usernameEdit->setEnabled(available);
    m_passwordEdit->setEnabled(available);
    if (!available)
        showMessage(tr("数据库未连接，无法登录"), true);
}

void LoginPage::clearInputs()
{
    m_usernameEdit->clear();
    m_passwordEdit->clear();
    m_usernameEdit->setFocus();
}

void LoginPage::submit()
{
    if (!m_databaseAvailable)
        return;

    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        showMessage(tr("请输入用户名和密码"), true);
        return;
    }

    QString fullName;
    QString error;
    if (!Database::instance().authenticate(username, password, &fullName, &error)) {
        showMessage(error.isEmpty() ? tr("登录失败") : error, true);
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        return;
    }

    showMessage(QString(), false);
    m_passwordEdit->clear();
    emit loginSucceeded(fullName);
}

void LoginPage::showMessage(const QString &message, bool isError)
{
    m_messageLabel->setText(message);
    m_messageLabel->setStyleSheet(isError ? QStringLiteral("color: #c5221f;")
                                          : QStringLiteral("color: #5f6368;"));
}
