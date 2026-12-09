#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QStringList>

class QJsonObject;
class QTcpSocket;

// 客户端网络层：负责连接、登录、收发 JSON，并把协议消息转成信号。
// 界面不直接接触 socket。
class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);
    ~ChatClient() override;

    void connectToServer(const QString &host, quint16 port, const QString &nickname);
    void disconnectFromServer();
    void sendMessage(const QString &text);
    void sendPrivateMessage(const QString &to, const QString &text);

    bool isConnected() const;
    bool isLoggedIn() const { return m_loggedIn; }
    QString nickname() const { return m_nickname; }

signals:
    void connected();
    void loginSucceeded(const QStringList &users);
    void loginFailed(const QString &reason);
    void disconnected();
    void usersChanged(const QStringList &users);
    void messageReceived(const QString &sender, const QString &text);
    void privateMessageReceived(const QString &sender, const QString &to, const QString &text);
    void systemMessage(const QString &text);
    void errorOccurred(const QString &message);

private:
    void onReadyRead();
    void handleFrame(const QJsonObject &object);
    void sendFrame(const QJsonObject &object);

    QTcpSocket *m_socket;
    QString m_nickname;
    QByteArray m_buffer;
    bool m_loggedIn = false;
    bool m_manualDisconnect = false;
};

#endif // CHATCLIENT_H
