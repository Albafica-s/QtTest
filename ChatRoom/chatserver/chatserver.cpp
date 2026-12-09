#include "chatserver.h"

#include "chatprotocol.h"
#include "clientsession.h"

#include <QJsonArray>
#include <QThreadPool>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
}

ChatServer::~ChatServer()
{
    close();
    const auto ids = m_sessions.keys();
    for (qint64 id : ids) {
        if (ClientSession *client = session(id))
            client->closeSession();
    }
    m_sessions.clear();

    // 等工作线程把会话跑完再销毁服务器对象，避免任务里残留指向它的指针。
    QThreadPool::globalInstance()->waitForDone(3000);
}

bool ChatServer::start(quint16 port, QString *error)
{
    if (isListening())
        return true;

    if (!listen(QHostAddress::Any, port)) {
        if (error)
            *error = errorString();
        log(tr("服务器启动失败：%1").arg(errorString()));
        return false;
    }

    log(tr("服务器已启动，监听端口 %1").arg(serverPort()));
    emit started(serverPort());
    return true;
}

void ChatServer::stop()
{
    if (!isListening() && m_sessions.isEmpty())
        return;

    close(); // 停止监听

    const auto ids = m_sessions.keys();
    for (qint64 id : ids) {
        if (ClientSession *client = session(id))
            client->closeSession();
    }

    m_sessions.clear();
    m_sessionNames.clear();
    m_users.clear();

    log(tr("服务器已停止，所有客户端连接已断开"));
    emit usersChanged(QStringList());
    emit stopped();

    QThreadPool::globalInstance()->waitForDone(3000);
}

QStringList ChatServer::onlineUsers() const
{
    QStringList users = m_users.keys();
    users.sort();
    return users;
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    const qint64 sessionId = m_nextSessionId++;
    log(tr("新连接 #%1，交给线程池处理").arg(sessionId));

    // 真正的 socket 由工作线程里的 SessionTask 创建，服务器线程不碰它。
    QThreadPool::globalInstance()->start(new SessionTask(socketDescriptor, sessionId, this));
}

void ChatServer::attachSession(qint64 sessionId, ClientSession *session)
{
    m_sessions.insert(sessionId, session);
    log(tr("连接 #%1 已就绪").arg(sessionId));
}

ClientSession *ChatServer::session(qint64 id) const
{
    return m_sessions.value(id).data();
}

void ChatServer::sendTo(qint64 id, const QJsonObject &object)
{
    if (ClientSession *client = session(id))
        client->sendText(ChatProtocol::serialize(object));
}

void ChatServer::broadcast(const QJsonObject &object, qint64 exceptId)
{
    const QByteArray frame = ChatProtocol::serialize(object);
    const auto ids = m_sessions.keys();
    for (qint64 id : ids) {
        if (id == exceptId)
            continue;
        if (ClientSession *client = session(id))
            client->sendText(frame);
    }
}

void ChatServer::broadcastUserList()
{
    broadcast(ChatProtocol::makeUserList(onlineUsers()));
}

void ChatServer::log(const QString &text)
{
    emit logMessage(text);
}

void ChatServer::handleFrame(qint64 sessionId, const QByteArray &frame)
{
    log(tr("收到 #%1: %2").arg(sessionId).arg(QString::fromUtf8(frame)));

    QJsonObject object;
    QString error;
    if (!ChatProtocol::parse(frame, &object, &error)) {
        sendTo(sessionId, ChatProtocol::makeError(tr("消息格式错误：%1").arg(error)));
        return;
    }

    const QString messageType = ChatProtocol::type(object);

    if (!m_sessionNames.contains(sessionId)) {
        if (messageType == QLatin1String("login")) {
            handleLogin(sessionId, object);
            return;
        }
        sendTo(sessionId, ChatProtocol::makeError(tr("请先登录")));
        return;
    }

    if (messageType == QLatin1String("message")) {
        handleChatMessage(sessionId, object);
    } else if (messageType == QLatin1String("private")) {
        handlePrivateMessage(sessionId, object);
    } else if (messageType == QLatin1String("quit")) {
        if (ClientSession *client = session(sessionId))
            client->closeSession();
    } else {
        sendTo(sessionId, ChatProtocol::makeError(tr("未知消息类型：%1").arg(messageType)));
    }
}

void ChatServer::handleLogin(qint64 sessionId, const QJsonObject &object)
{
    const QString nickname = object.value(QStringLiteral("text")).toString().trimmed();

    if (nickname.isEmpty()) {
        sendTo(sessionId, ChatProtocol::makeLoginResult(
                             false, tr("昵称不能为空"), QStringList()));
        return;
    }

    if (m_users.contains(nickname)) {
        sendTo(sessionId, ChatProtocol::makeLoginResult(
                             false, tr("昵称“%1”已被占用").arg(nickname), QStringList()));
        log(tr("拒绝重复昵称：%1").arg(nickname));
        return;
    }

    m_sessionNames.insert(sessionId, nickname);
    m_users.insert(nickname, sessionId);

    const QStringList users = onlineUsers();
    sendTo(sessionId, ChatProtocol::makeLoginResult(true, QString(), users));
    broadcast(ChatProtocol::makeNewUser(nickname), sessionId);
    broadcastUserList();
    emit usersChanged(users);

    log(tr("用户 %1 上线（连接 #%2），当前在线 %3 人")
            .arg(nickname).arg(sessionId).arg(users.size()));
}

void ChatServer::handleChatMessage(qint64 sessionId, const QJsonObject &object)
{
    const QString sender = m_sessionNames.value(sessionId);
    const QString text = object.value(QStringLiteral("text")).toString();
    if (text.isEmpty())
        return;

    broadcast(ChatProtocol::makeMessage(sender, text));
    log(tr("广播消息 [%1] 给 %2 个客户端：%3")
            .arg(sender).arg(m_sessions.size()).arg(text));
}

void ChatServer::handlePrivateMessage(qint64 sessionId, const QJsonObject &object)
{
    const QString sender = m_sessionNames.value(sessionId);
    const QString to = object.value(QStringLiteral("to")).toString().trimmed();
    const QString text = object.value(QStringLiteral("text")).toString();

    if (to.isEmpty() || text.isEmpty())
        return;

    if (!m_users.contains(to)) {
        sendTo(sessionId, ChatProtocol::makeError(tr("用户“%1”不在线").arg(to)));
        log(tr("私聊失败：%1 → %2（对方不在线）").arg(sender, to));
        return;
    }

    const QJsonObject message = ChatProtocol::makePrivateMessage(sender, to, text);
    sendTo(m_users.value(to), message);
    sendTo(sessionId, message); // 发给发送者一份，界面上显示为“我 → 对方”
    log(tr("私聊消息 %1 → %2：%3").arg(sender, to, text));
}

void ChatServer::handleSessionFinished(qint64 sessionId)
{
    m_sessions.remove(sessionId);
    const QString nickname = m_sessionNames.take(sessionId);

    if (nickname.isEmpty()) {
        log(tr("连接 #%1 已关闭").arg(sessionId));
        return;
    }

    m_users.remove(nickname);
    broadcast(ChatProtocol::makeQuit(nickname));
    broadcastUserList();
    emit usersChanged(onlineUsers());

    log(tr("用户 %1 下线（连接 #%2），当前在线 %3 人")
            .arg(nickname).arg(sessionId).arg(m_users.size()));
}
