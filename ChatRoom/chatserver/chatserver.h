#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QPointer>
#include <QStringList>
#include <QTcpServer>

class ClientSession;

// 聊天室服务器：负责用户注册、广播、私聊转发。
// 每个连接由一个 ClientSession 在 QThreadPool 的线程里处理，这里只做协议和路由。
class ChatServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool start(quint16 port, QString *error = nullptr);
    void stop();
    bool isRunning() const { return isListening(); }

    QStringList onlineUsers() const;

    // 由工作线程里的 SessionTask 排队调用：把新会话登记进来。
    void attachSession(qint64 sessionId, ClientSession *session);
    // 会话在工作线程里收到数据 / 结束时发出信号，这里在服务器线程处理。
    void handleFrame(qint64 sessionId, const QByteArray &frame);
    void handleSessionFinished(qint64 sessionId);

signals:
    void started(quint16 port);
    void stopped();
    void logMessage(const QString &text);
    void usersChanged(const QStringList &users);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private:
    void handleLogin(qint64 sessionId, const QJsonObject &object);
    void handleChatMessage(qint64 sessionId, const QJsonObject &object);
    void handlePrivateMessage(qint64 sessionId, const QJsonObject &object);

    ClientSession *session(qint64 id) const;
    void sendTo(qint64 id, const QJsonObject &object);
    void broadcast(const QJsonObject &object, qint64 exceptId = -1);
    void broadcastUserList();
    void log(const QString &text);

    qint64 m_nextSessionId = 1;
    QHash<qint64, QPointer<ClientSession>> m_sessions; // 所有连接
    QHash<qint64, QString> m_sessionNames;             // 会话 → 昵称
    QHash<QString, qint64> m_users;                    // 昵称 → 会话
};

#endif // CHATSERVER_H
