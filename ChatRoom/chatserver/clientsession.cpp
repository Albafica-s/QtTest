#include "clientsession.h"

#include "chatserver.h"
#include "chatprotocol.h"

#include <QEventLoop>
#include <QMetaObject>
#include <QTcpSocket>

ClientSession::ClientSession(qintptr socketDescriptor, qint64 sessionId, QObject *parent)
    : QObject(parent)
    , m_socketDescriptor(socketDescriptor)
    , m_sessionId(sessionId)
{
}

ClientSession::~ClientSession()
{
    if (m_socket) {
        m_socket->disconnect(this);
        delete m_socket;
        m_socket = nullptr;
    }
}

bool ClientSession::openSocket()
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(m_socketDescriptor)) {
        delete m_socket;
        m_socket = nullptr;
        return false;
    }

    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::readAvailableData);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::finish);
    return true;
}

void ClientSession::runEventLoop()
{
    QEventLoop loop;
    m_eventLoop = &loop;
    if (!m_finished)
        loop.exec();
    m_eventLoop = nullptr;
}

void ClientSession::sendText(const QByteArray &frame)
{
    const QPointer<ClientSession> guard(this);
    QMetaObject::invokeMethod(this, [guard, frame] {
        if (!guard || !guard->m_socket)
            return;
        if (guard->m_socket->state() == QAbstractSocket::ConnectedState) {
            guard->m_socket->write(frame);
            guard->m_socket->flush();
        }
    }, Qt::QueuedConnection);
}

void ClientSession::closeSession()
{
    const QPointer<ClientSession> guard(this);
    QMetaObject::invokeMethod(this, [guard] {
        if (!guard || guard->m_finished)
            return;
        if (guard->m_socket)
            guard->m_socket->disconnectFromHost();
        guard->finish();
    }, Qt::QueuedConnection);
}

void ClientSession::readAvailableData()
{
    if (!m_socket)
        return;

    m_buffer.append(m_socket->readAll());
    const QList<QByteArray> frames = ChatProtocol::takeFrames(&m_buffer);
    for (const QByteArray &frame : frames)
        emit frameReceived(m_sessionId, frame);
}

void ClientSession::finish()
{
    if (m_finished)
        return;

    m_finished = true;
    emit sessionFinished(m_sessionId);
    if (m_eventLoop)
        m_eventLoop->quit();
}

SessionTask::SessionTask(qintptr socketDescriptor, qint64 sessionId, ChatServer *server)
    : m_socketDescriptor(socketDescriptor)
    , m_sessionId(sessionId)
    , m_server(server)
{
    setAutoDelete(true);
}

void SessionTask::run()
{
    if (!m_server)
        return;

    // 在工作线程里创建，线程归属才是工作线程。
    auto *session = new ClientSession(m_socketDescriptor, m_sessionId);
    if (!session->openSocket()) {
        delete session;
        return;
    }

    ChatServer *server = m_server.data();
    if (!server) {
        delete session;
        return;
    }
    QObject::connect(session, &ClientSession::frameReceived,
                     server, &ChatServer::handleFrame);
    QObject::connect(session, &ClientSession::sessionFinished,
                     server, &ChatServer::handleSessionFinished);

    // 先把会话登记到服务器（此调用排在所有 frameReceived 之前），再开始收数据。
    QMetaObject::invokeMethod(server, [server, session, id = m_sessionId] {
        server->attachSession(id, session);
    }, Qt::QueuedConnection);

    session->runEventLoop();

    delete session;
}
