#include "serverwindow.h"

#include "chatserver.h"

#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
    , m_server(new ChatServer(this))
    , m_portSpin(new QSpinBox(this))
    , m_toggleButton(new QPushButton(tr("启动服务器"), this))
    , m_statusLabel(new QLabel(this))
    , m_logView(new QPlainTextEdit(this))
{
    setWindowTitle(tr("聊天室服务器"));
    resize(760, 560);

    m_portSpin->setObjectName(QStringLiteral("portSpin"));
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(8888);
    m_toggleButton->setObjectName(QStringLiteral("toggleButton"));
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_logView->setObjectName(QStringLiteral("logView"));
    m_logView->setReadOnly(true);
    m_logView->setFont(QFont(QStringLiteral("Consolas"), 9));

    auto *title = new QLabel(tr("多线程聊天室服务器"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);

    auto *controlRow = new QHBoxLayout;
    controlRow->addWidget(new QLabel(tr("端口："), this));
    controlRow->addWidget(m_portSpin);
    controlRow->addWidget(m_toggleButton);
    controlRow->addSpacing(12);
    controlRow->addWidget(m_statusLabel, 1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 14);
    layout->addWidget(title);
    layout->addLayout(controlRow);
    layout->addWidget(new QLabel(tr("服务器日志："), this));
    layout->addWidget(m_logView, 1);

    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::toggleServer);
    connect(m_server, &ChatServer::logMessage, this, &ServerWindow::appendLog);
    connect(m_server, &ChatServer::started, this, [this](quint16) { updateState(); });
    connect(m_server, &ChatServer::stopped, this, &ServerWindow::updateState);
    connect(m_server, &ChatServer::usersChanged, this, [this](const QStringList &users) {
        appendLog(tr("在线用户（%1）：%2").arg(users.size()).arg(users.join(QStringLiteral("、"))));
    });

    updateState();
}

void ServerWindow::toggleServer()
{
    if (m_server->isRunning()) {
        m_server->stop();
        return;
    }

    QString error;
    if (!m_server->start(static_cast<quint16>(m_portSpin->value()), &error)) {
        QMessageBox::warning(this, tr("启动失败"),
                             tr("无法监听端口 %1：%2").arg(m_portSpin->value()).arg(error));
    }
}

void ServerWindow::updateState()
{
    const bool running = m_server->isRunning();
    m_toggleButton->setText(running ? tr("停止服务器") : tr("启动服务器"));
    if (running)
        m_portSpin->setValue(m_server->serverPort()); // 端口 0 时显示实际端口
    m_portSpin->setEnabled(!running);
    m_statusLabel->setText(running
                               ? tr("● 正在监听端口 %1").arg(m_server->serverPort())
                               : tr("● 未启动"));
    m_statusLabel->setStyleSheet(running ? QStringLiteral("color: #188038;")
                                         : QStringLiteral("color: #c5221f;"));
}

void ServerWindow::appendLog(const QString &text)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_logView->appendPlainText(QStringLiteral("[%1] %2").arg(time, text));
}
