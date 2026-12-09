#include "chatclient.h"

#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, [this] {
        m_loggedIn = false;
        sendFrame(ChatProtocol::makeLogin(m_nickname));
        emit connected();
    });

    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);

    connect(m_socket, &QTcpSocket::disconnected, this, [this] {
        m_loggedIn = false;
        emit disconnected();
    });

    connect(m_socket, &QTcpSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
                if (m_manualDisconnect)
                    return;
                if (m_socket->state() == QAbstractSocket::ConnectedState)
                    return; // 已连上时的偶发错误交给 disconnected 处理
                emit errorOccurred(tr("连接服务器失败：%1").arg(m_socket->errorString()));
            });
}

ChatClient::~ChatClient()
{
    m_manualDisconnect = true;
    m_socket->abort();
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &nickname)
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_manualDisconnect = true;
        m_socket->abort();
    }

    m_nickname = nickname;
    m_loggedIn = false;
    m_manualDisconnect = false;
    m_buffer.clear();

    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    m_manualDisconnect = true;
    m_loggedIn = false;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->write(ChatProtocol::serialize(ChatProtocol::makeQuit(m_nickname)));
        m_socket->flush();
        m_socket->disconnectFromHost();
    } else {
        m_socket->abort();
        emit disconnected();
    }
}

void ChatClient::sendMessage(const QString &text)
{
    if (!m_loggedIn || text.trimmed().isEmpty())
        return;
    sendFrame(ChatProtocol::makeMessage(m_nickname, text));
}

void ChatClient::sendPrivateMessage(const QString &to, const QString &text)
{
    if (!m_loggedIn || to.isEmpty() || text.trimmed().isEmpty())
        return;
    sendFrame(ChatProtocol::makePrivateMessage(m_nickname, to, text));
}

bool ChatClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::sendFrame(const QJsonObject &object)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(ChatProtocol::serialize(object));
    m_socket->flush();
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    const QList<QByteArray> frames = ChatProtocol::takeFrames(&m_buffer);
    for (const QByteArray &frame : frames) {
        QJsonObject object;
        if (!ChatProtocol::parse(frame, &object)) {
            emit systemMessage(tr("收到无法解析的消息"));
            continue;
        }
        handleFrame(object);
    }
}

void ChatClient::handleFrame(const QJsonObject &object)
{
    const QString messageType = ChatProtocol::type(object);

    if (messageType == QLatin1String("loginResult")) {
        if (object.value(QStringLiteral("ok")).toBool()) {
            m_loggedIn = true;
            const QStringList users =
                object.value(QStringLiteral("users")).toVariant().toStringList();
            emit loginSucceeded(users);
        } else {
            const QString reason = object.value(QStringLiteral("reason")).toString();
            m_manualDisconnect = true;
            m_socket->abort();
            m_manualDisconnect = false;
            emit loginFailed(reason.isEmpty() ? tr("登录被服务器拒绝") : reason);
        }
    } else if (messageType == QLatin1String("userList")) {
        emit usersChanged(object.value(QStringLiteral("users")).toVariant().toStringList());
    } else if (messageType == QLatin1String("newUser")) {
        emit systemMessage(tr("%1 加入了聊天室")
                               .arg(object.value(QStringLiteral("username")).toString()));
    } else if (messageType == QLatin1String("quit")) {
        emit systemMessage(tr("%1 离开了聊天室")
                               .arg(object.value(QStringLiteral("username")).toString()));
    } else if (messageType == QLatin1String("message")) {
        emit messageReceived(object.value(QStringLiteral("sender")).toString(),
                             object.value(QStringLiteral("text")).toString());
    } else if (messageType == QLatin1String("private")) {
        emit privateMessageReceived(object.value(QStringLiteral("sender")).toString(),
                                    object.value(QStringLiteral("to")).toString(),
                                    object.value(QStringLiteral("text")).toString());
    } else if (messageType == QLatin1String("system")) {
        emit systemMessage(object.value(QStringLiteral("text")).toString());
    } else if (messageType == QLatin1String("error")) {
        emit errorOccurred(object.value(QStringLiteral("text")).toString());
    }
}
