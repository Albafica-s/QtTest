#include "clientwindow.h"

#include "appinfo.h"
#include "chatclient.h"

#include <QColor>
#include <QComboBox>
#include <QFormLayout>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
    , m_client(new ChatClient(this))
    , m_stack(new QStackedWidget(this))
{
    setWindowTitle(tr("聊天室客户端"));
    resize(780, 560);

    m_loginPage = createLoginPage();
    m_chatPage = createChatPage();
    m_stack->addWidget(m_loginPage);
    m_stack->addWidget(m_chatPage);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_stack);

    connect(m_client, &ChatClient::loginSucceeded, this, &ClientWindow::handleLoginSucceeded);
    connect(m_client, &ChatClient::loginFailed, this, &ClientWindow::handleLoginFailed);
    connect(m_client, &ChatClient::disconnected, this, &ClientWindow::handleDisconnected);
    connect(m_client, &ChatClient::errorOccurred, this, &ClientWindow::handleError);
    connect(m_client, &ChatClient::usersChanged, this, &ClientWindow::updateUsers);
    connect(m_client, &ChatClient::systemMessage, this, &ClientWindow::appendSystem);

    connect(m_client, &ChatClient::messageReceived, this,
            [this](const QString &sender, const QString &text) {
                appendLine(tr("%1：%2").arg(sender, text));
            });
    connect(m_client, &ChatClient::privateMessageReceived, this,
            [this](const QString &sender, const QString &to, const QString &text) {
                if (sender == m_client->nickname())
                    appendLine(tr("[私聊 → %1] %2").arg(to, text));
                else
                    appendLine(tr("[私聊] %1：%2").arg(sender, text));
            });

    setLoginDefaults(QStringLiteral("127.0.0.1"), 8888, QString());
}

QLabel *ClientWindow::createBanner()
{
    auto *banner = new QLabel(AppInfo::bannerText(), this);
    banner->setObjectName(QStringLiteral("banner"));
    banner->setStyleSheet(QStringLiteral(
        "background-color: #0f9d76; color: white; font-size: 17pt; "
        "font-weight: bold; padding: 10px 14px;"));
    return banner;
}

QWidget *ClientWindow::createLoginPage()
{
    auto *page = new QWidget(this);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_hostEdit = new QLineEdit(page);
    m_hostEdit->setObjectName(QStringLiteral("hostEdit"));
    m_portSpin = new QSpinBox(page);
    m_portSpin->setObjectName(QStringLiteral("portSpin"));
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(8888);
    m_nicknameEdit = new QLineEdit(page);
    m_nicknameEdit->setObjectName(QStringLiteral("nicknameEdit"));
    m_nicknameEdit->setPlaceholderText(tr("请输入昵称"));

    form->addRow(tr("服务器地址："), m_hostEdit);
    form->addRow(tr("端口："), m_portSpin);
    form->addRow(tr("昵称："), m_nicknameEdit);

    m_loginButton = new QPushButton(tr("登录聊天室"), page);
    m_loginButton->setObjectName(QStringLiteral("loginButton"));
    m_loginButton->setMinimumHeight(34);

    m_loginMessage = new QLabel(page);
    m_loginMessage->setObjectName(QStringLiteral("loginMessage"));
    m_loginMessage->setMinimumHeight(22);
    m_loginMessage->setAlignment(Qt::AlignCenter);

    auto *panel = new QWidget(page);
    panel->setObjectName(QStringLiteral("loginPanel"));
    panel->setMaximumWidth(420);
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->addLayout(form);
    panelLayout->addWidget(m_loginButton);
    panelLayout->addWidget(m_loginMessage);

    auto *central = new QVBoxLayout;
    central->addStretch(1);
    central->addWidget(panel, 0, Qt::AlignHCenter);
    central->addStretch(2);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(createBanner());
    layout->addLayout(central);

    connect(m_loginButton, &QPushButton::clicked, this, &ClientWindow::attemptLogin);
    connect(m_nicknameEdit, &QLineEdit::returnPressed, this, &ClientWindow::attemptLogin);
    return page;
}

QWidget *ClientWindow::createChatPage()
{
    auto *page = new QWidget(this);

    m_chatView = new QPlainTextEdit(page);
    m_chatView->setObjectName(QStringLiteral("chatView"));
    m_chatView->setReadOnly(true);
    m_chatView->setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));

    m_userList = new QListWidget(page);
    m_userList->setObjectName(QStringLiteral("userList"));
    m_userList->setMaximumWidth(180);

    auto *splitter = new QSplitter(Qt::Horizontal, page);
    splitter->addWidget(m_chatView);
    splitter->addWidget(m_userList);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    m_targetCombo = new QComboBox(page);
    m_targetCombo->setObjectName(QStringLiteral("targetCombo"));
    m_targetCombo->addItem(tr("所有人"), QString());

    m_inputEdit = new QLineEdit(page);
    m_inputEdit->setObjectName(QStringLiteral("inputEdit"));
    m_inputEdit->setPlaceholderText(tr("输入消息，回车发送"));

    m_sendButton = new QPushButton(tr("发送"), page);
    m_sendButton->setObjectName(QStringLiteral("sendButton"));
    auto *logoutButton = new QPushButton(tr("退出"), page);
    logoutButton->setObjectName(QStringLiteral("logoutButton"));

    auto *bottomRow = new QHBoxLayout;
    bottomRow->addWidget(new QLabel(tr("发送给："), page));
    bottomRow->addWidget(m_targetCombo);
    bottomRow->addWidget(m_inputEdit, 1);
    bottomRow->addWidget(m_sendButton);
    bottomRow->addWidget(logoutButton);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(createBanner());
    auto *content = new QVBoxLayout;
    content->setContentsMargins(10, 10, 10, 10);
    content->addWidget(splitter, 1);
    content->addLayout(bottomRow);
    layout->addLayout(content);

    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::sendCurrentInput);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ClientWindow::sendCurrentInput);
    connect(logoutButton, &QPushButton::clicked, this, [this] {
        m_loggingOut = true;
        m_client->disconnectFromServer();
        showLoginPage();
    });
    connect(m_userList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        const QString name = item->text();
        for (int i = 0; i < m_targetCombo->count(); ++i) {
            if (m_targetCombo->itemData(i).toString() == name) {
                m_targetCombo->setCurrentIndex(i);
                break;
            }
        }
    });

    return page;
}

void ClientWindow::setLoginDefaults(const QString &host, quint16 port, const QString &nickname)
{
    m_hostEdit->setText(host);
    m_portSpin->setValue(port);
    if (!nickname.isEmpty())
        m_nicknameEdit->setText(nickname);
}

void ClientWindow::login()
{
    attemptLogin();
}

void ClientWindow::attemptLogin()
{
    const QString host = m_hostEdit->text().trimmed();
    const QString nickname = m_nicknameEdit->text().trimmed();

    if (host.isEmpty() || nickname.isEmpty()) {
        m_loginMessage->setStyleSheet(QStringLiteral("color: #c5221f;"));
        m_loginMessage->setText(tr("请填写服务器地址和昵称"));
        return;
    }

    m_loginButton->setEnabled(false);
    m_loginMessage->setStyleSheet(QStringLiteral("color: #5f6368;"));
    m_loginMessage->setText(tr("正在连接服务器…"));

    m_client->connectToServer(host, static_cast<quint16>(m_portSpin->value()), nickname);
}

void ClientWindow::handleLoginSucceeded(const QStringList &users)
{
    m_loggingOut = false;
    m_loginButton->setEnabled(true);
    m_loginMessage->clear();

    m_chatView->clear();
    setWindowTitle(tr("%1 - 聊天室").arg(m_client->nickname()));
    m_stack->setCurrentWidget(m_chatPage);
    appendSystem(tr("已加入聊天室"));
    updateUsers(users);
    m_inputEdit->setFocus();
}

void ClientWindow::handleLoginFailed(const QString &reason)
{
    m_loginButton->setEnabled(true);
    m_loginMessage->setStyleSheet(QStringLiteral("color: #c5221f;"));
    m_loginMessage->setText(reason);
}

void ClientWindow::handleDisconnected()
{
    if (m_loggingOut) {
        m_loggingOut = false;
        return;
    }

    if (m_stack->currentWidget() == m_chatPage) {
        appendSystem(tr("与服务器的连接已断开"));
        QMessageBox::warning(this, tr("连接断开"),
                             tr("与服务器的连接已断开，请重新登录。"));
        showLoginPage();
    }
}

void ClientWindow::handleError(const QString &message)
{
    if (m_client->isLoggedIn()) {
        appendSystem(message);
    } else {
        m_loginButton->setEnabled(true);
        m_loginMessage->setStyleSheet(QStringLiteral("color: #c5221f;"));
        m_loginMessage->setText(message);
    }
}

void ClientWindow::showLoginPage()
{
    m_stack->setCurrentWidget(m_loginPage);
    m_loginButton->setEnabled(true);
    setWindowTitle(tr("聊天室客户端"));
}

void ClientWindow::updateUsers(const QStringList &users)
{
    const QString currentTarget = m_targetCombo->currentData().toString();

    m_userList->clear();
    for (const QString &user : users) {
        const bool isSelf = (user == m_client->nickname());
        auto *item = new QListWidgetItem(isSelf ? user + QStringLiteral("*") : user, m_userList);
        if (isSelf)
            item->setForeground(QColor(QStringLiteral("#188038")));
    }

    // 重建“发送给”下拉框：所有人 + 在线用户
    m_targetCombo->blockSignals(true);
    m_targetCombo->clear();
    m_targetCombo->addItem(tr("所有人"), QString());
    for (const QString &user : users)
        m_targetCombo->addItem(user, user);

    const int index = m_targetCombo->findData(currentTarget);
    m_targetCombo->setCurrentIndex(index >= 0 ? index : 0);
    m_targetCombo->blockSignals(false);

    m_userList->setToolTip(tr("在线用户 %1 人").arg(users.size()));
}

void ClientWindow::sendCurrentInput()
{
    const QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty())
        return;

    const QString target = m_targetCombo->currentData().toString();
    if (target.isEmpty())
        m_client->sendMessage(text);
    else
        m_client->sendPrivateMessage(target, text);

    m_inputEdit->clear();
}

void ClientWindow::appendLine(const QString &text)
{
    m_chatView->appendPlainText(text);
    emit messageArrived(text);
}

void ClientWindow::appendSystem(const QString &text)
{
    m_chatView->appendPlainText(QStringLiteral("—— %1 ——").arg(text));
    emit messageArrived(text);
}
