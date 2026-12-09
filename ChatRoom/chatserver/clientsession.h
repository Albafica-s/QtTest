#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include <QObject>
#include <QPointer>
#include <QRunnable>

class QEventLoop;
class QTcpSocket;
class ChatServer;

// 一个客户端连接对应一个 ClientSession。
// 注意：对象必须由 SessionTask::run() 在 QThreadPool 的工作线程里创建，
// 这样它的线程归属就是工作线程，socket 的读写和排队调用都发生在同一条线程。
class ClientSession : public QObject
{
    Q_OBJECT

public:
    ClientSession(qintptr socketDescriptor, qint64 sessionId, QObject *parent = nullptr);
    ~ClientSession() override;

    bool openSocket();
    void runEventLoop(); // 在当前线程阻塞，直到连接断开或服务器要求关闭

    qint64 sessionId() const { return m_sessionId; }

    // 线程安全：排队到会话所在线程写入 / 关闭。
    void sendText(const QByteArray &frame);
    void closeSession();

signals:
    void frameReceived(qint64 sessionId, const QByteArray &frame);
    void sessionFinished(qint64 sessionId);

private:
    void readAvailableData();
    void finish();

    qintptr m_socketDescriptor;
    qint64 m_sessionId;
    QTcpSocket *m_socket = nullptr;
    QEventLoop *m_eventLoop = nullptr;
    QByteArray m_buffer;
    bool m_finished = false;
};

// 线程池任务：在工作线程里创建 ClientSession，跑完事件循环后销毁。
class SessionTask : public QRunnable
{
public:
    SessionTask(qintptr socketDescriptor, qint64 sessionId, ChatServer *server);

    void run() override;

private:
    qintptr m_socketDescriptor;
    qint64 m_sessionId;
    QPointer<ChatServer> m_server;
};

#endif // CLIENTSESSION_H
