#include <QtTest>

#include <QJsonObject>
#include <QSignalSpy>
#include <QTcpServer>

#include "chatclient.h"
#include "chatprotocol.h"
#include "chatserver.h"

class TestChat : public QObject
{
    Q_OBJECT

private slots:
    void protocolRoundTrip();
    void protocolRejectsInvalidJson();
    void takeFramesSplitsLines();
    void serverStartsAndStops();
    void broadcastReachesAllClients();
    void userListUpdatesOnJoinAndQuit();
    void duplicateNicknameRejected();
    void privateMessageOnlyReachesTarget();
    void offlinePrivateMessageReportsError();
    void serverStopDisconnectsClients();
    void connectFailureReportsError();

private:
    bool startServer(ChatServer &server, quint16 *port);
    bool login(ChatClient &client, quint16 port, const QString &nickname);
};

bool TestChat::startServer(ChatServer &server, quint16 *port)
{
    QString error;
    if (!server.start(0, &error)) {
        qWarning("server start failed: %s", qPrintable(error));
        return false;
    }
    *port = server.serverPort();
    return true;
}

bool TestChat::login(ChatClient &client, quint16 port, const QString &nickname)
{
    QSignalSpy ok(&client, &ChatClient::loginSucceeded);
    QSignalSpy failed(&client, &ChatClient::loginFailed);

    client.connectToServer(QStringLiteral("127.0.0.1"), port, nickname);

    for (int i = 0; i < 100; ++i) {
        if (ok.count() > 0)
            return true;
        if (failed.count() > 0)
            return false;
        QTest::qWait(20);
    }
    return false;
}

void TestChat::protocolRoundTrip()
{
    const QJsonObject login = ChatProtocol::makeLogin(QStringLiteral("小明"));
    QCOMPARE(ChatProtocol::type(login), QStringLiteral("login"));

    QJsonObject parsed;
    QVERIFY(ChatProtocol::parse(ChatProtocol::serialize(login), &parsed));
    QCOMPARE(parsed.value(QStringLiteral("text")).toString(), QStringLiteral("小明"));

    const QJsonObject users = ChatProtocol::makeUserList({QStringLiteral("a"), QStringLiteral("b")});
    QCOMPARE(users.value(QStringLiteral("users")).toArray().size(), 2);

    const QJsonObject privateMessage =
        ChatProtocol::makePrivateMessage(QStringLiteral("a"), QStringLiteral("b"),
                                         QStringLiteral("悄悄话"));
    QCOMPARE(privateMessage.value(QStringLiteral("to")).toString(), QStringLiteral("b"));
}

void TestChat::protocolRejectsInvalidJson()
{
    QJsonObject object;
    QString error;
    QVERIFY(!ChatProtocol::parse(QByteArray("{not json"), &object, &error));
    QVERIFY(!error.isEmpty());

    // 合法 JSON 但不是对象，同样拒绝。
    QVERIFY(!ChatProtocol::parse(QByteArray("[1,2,3]"), &object));
}

void TestChat::takeFramesSplitsLines()
{
    QByteArray buffer = "first\nsecond\npartial";
    const QList<QByteArray> frames = ChatProtocol::takeFrames(&buffer);
    QCOMPARE(frames.size(), 2);
    QCOMPARE(frames.at(0), QByteArray("first"));
    QCOMPARE(frames.at(1), QByteArray("second"));
    QCOMPARE(buffer, QByteArray("partial"));

    buffer.append("\n");
    const QList<QByteArray> rest = ChatProtocol::takeFrames(&buffer);
    QCOMPARE(rest.size(), 1);
    QCOMPARE(rest.at(0), QByteArray("partial"));
    QVERIFY(buffer.isEmpty());
}

void TestChat::serverStartsAndStops()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));
    QVERIFY(server.isRunning());
    QVERIFY(port > 0);

    QSignalSpy stoppedSpy(&server, &ChatServer::stopped);
    server.stop();
    QCOMPARE(stoppedSpy.count(), 1);
    QVERIFY(!server.isRunning());
}

void TestChat::broadcastReachesAllClients()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient first;
    ChatClient second;
    QVERIFY(login(first, port, QStringLiteral("u1")));
    QVERIFY(login(second, port, QStringLiteral("u2")));

    QSignalSpy spyFirst(&first, &ChatClient::messageReceived);
    QSignalSpy spySecond(&second, &ChatClient::messageReceived);

    first.sendMessage(QStringLiteral("大家好"));

    QTRY_COMPARE_WITH_TIMEOUT(spyFirst.count(), 1, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(spySecond.count(), 1, 5000);
    QCOMPARE(spySecond.first().at(0).toString(), QStringLiteral("u1"));
    QCOMPARE(spySecond.first().at(1).toString(), QStringLiteral("大家好"));
}

void TestChat::userListUpdatesOnJoinAndQuit()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient first;
    QVERIFY(login(first, port, QStringLiteral("u1")));
    QSignalSpy usersSpy(&first, &ChatClient::usersChanged);

    ChatClient second;
    QVERIFY(login(second, port, QStringLiteral("u2")));

    QTRY_VERIFY_WITH_TIMEOUT(usersSpy.count() >= 1, 5000);
    QCOMPARE(usersSpy.last().at(0).toStringList(),
             (QStringList{QStringLiteral("u1"), QStringLiteral("u2")}));

    second.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(usersSpy.count() >= 2, 5000);
    QCOMPARE(usersSpy.last().at(0).toStringList(), QStringList{QStringLiteral("u1")});
    QCOMPARE(server.onlineUsers(), QStringList{QStringLiteral("u1")});
}

void TestChat::duplicateNicknameRejected()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient first;
    QVERIFY(login(first, port, QStringLiteral("same")));

    ChatClient second;
    QSignalSpy failedSpy(&second, &ChatClient::loginFailed);
    second.connectToServer(QStringLiteral("127.0.0.1"), port, QStringLiteral("same"));

    QTRY_COMPARE_WITH_TIMEOUT(failedSpy.count(), 1, 5000);
    QVERIFY(failedSpy.first().at(0).toString().contains(QStringLiteral("已被占用")));
    QCOMPARE(server.onlineUsers(), QStringList{QStringLiteral("same")});
}

void TestChat::privateMessageOnlyReachesTarget()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient first;
    ChatClient second;
    ChatClient third;
    QVERIFY(login(first, port, QStringLiteral("u1")));
    QVERIFY(login(second, port, QStringLiteral("u2")));
    QVERIFY(login(third, port, QStringLiteral("u3")));

    QSignalSpy targetSpy(&second, &ChatClient::privateMessageReceived);
    QSignalSpy otherSpy(&third, &ChatClient::privateMessageReceived);
    QSignalSpy broadcastSpy(&third, &ChatClient::messageReceived);

    first.sendPrivateMessage(QStringLiteral("u2"), QStringLiteral("只给你看"));

    QTRY_COMPARE_WITH_TIMEOUT(targetSpy.count(), 1, 5000);
    QCOMPARE(targetSpy.first().at(0).toString(), QStringLiteral("u1"));
    QCOMPARE(targetSpy.first().at(2).toString(), QStringLiteral("只给你看"));

    QTest::qWait(200); // 给广播留出时间，确认第三个人没有收到
    QCOMPARE(otherSpy.count(), 0);
    QCOMPARE(broadcastSpy.count(), 0);
}

void TestChat::offlinePrivateMessageReportsError()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient client;
    QVERIFY(login(client, port, QStringLiteral("u1")));

    QSignalSpy errorSpy(&client, &ChatClient::errorOccurred);
    client.sendPrivateMessage(QStringLiteral("ghost"), QStringLiteral("在吗"));

    QTRY_COMPARE_WITH_TIMEOUT(errorSpy.count(), 1, 5000);
    QVERIFY(errorSpy.first().at(0).toString().contains(QStringLiteral("不在线")));
}

void TestChat::serverStopDisconnectsClients()
{
    ChatServer server;
    quint16 port = 0;
    QVERIFY(startServer(server, &port));

    ChatClient client;
    QVERIFY(login(client, port, QStringLiteral("u1")));

    QSignalSpy disconnectedSpy(&client, &ChatClient::disconnected);
    server.stop();

    QTRY_COMPARE_WITH_TIMEOUT(disconnectedSpy.count(), 1, 5000);
    QVERIFY(!client.isLoggedIn());
}

void TestChat::connectFailureReportsError()
{
    // 先占用一个端口再释放，保证这个端口短期内没有服务在监听。
    quint16 closedPort = 0;
    {
        QTcpServer temporary;
        QVERIFY(temporary.listen(QHostAddress::LocalHost, 0));
        closedPort = temporary.serverPort();
        temporary.close();
    }

    ChatClient client;
    QSignalSpy errorSpy(&client, &ChatClient::errorOccurred);
    client.connectToServer(QStringLiteral("127.0.0.1"), closedPort, QStringLiteral("u1"));

    QTRY_COMPARE_WITH_TIMEOUT(errorSpy.count(), 1, 8000);
    QVERIFY(errorSpy.first().at(0).toString().contains(QStringLiteral("连接")));
}

QTEST_MAIN(TestChat)
#include "tst_chat.moc"
