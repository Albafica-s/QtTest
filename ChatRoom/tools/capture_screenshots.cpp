// 生成实验报告截图，保存到 docs/screenshots/lab4/。
// 只是辅助工具，不参与聊天室本身的构建逻辑。

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QListWidget>
#include <QLibraryInfo>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QThread>
#include <QTranslator>

#include <functional>

#include "chatclient.h"
#include "chatserver.h"
#include "clientwindow.h"
#include "serverwindow.h"
#include "theme.h"

namespace {

const QString kOutputDir = QStringLiteral("docs/screenshots/lab4");

void save(const QPixmap &pixmap, const QString &fileName)
{
    pixmap.save(QDir(kOutputDir).filePath(fileName));
}

bool waitFor(const std::function<bool()> &predicate, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QApplication::processEvents();
        if (predicate())
            return true;
        QThread::msleep(30);
    }
    return predicate();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QTranslator translator;
    if (translator.load(QLocale::Chinese, QStringLiteral("qt"), QStringLiteral("_"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    applyAppTheme(app);
    QDir().mkpath(kOutputDir);

    ServerWindow serverWindow;
    serverWindow.resize(760, 560);
    serverWindow.show();
    QString startError;
    if (!serverWindow.server()->start(8899, &startError)) {
        if (!serverWindow.server()->start(0, &startError))
            return 1;
    }
    const quint16 port = serverWindow.server()->serverPort();
    QApplication::processEvents();

    // 1. 登录页
    auto *loginWindow = new ClientWindow;
    loginWindow->setLoginDefaults(QStringLiteral("127.0.0.1"), port, QStringLiteral("小明"));
    loginWindow->show();
    QApplication::processEvents();
    save(loginWindow->grab(), QStringLiteral("01-client-login.png"));
    delete loginWindow;

    // 三个客户端上线
    auto *first = new ClientWindow;
    auto *second = new ClientWindow;
    auto *third = new ClientWindow;
    first->setLoginDefaults(QStringLiteral("127.0.0.1"), port, QStringLiteral("小明"));
    second->setLoginDefaults(QStringLiteral("127.0.0.1"), port, QStringLiteral("小红"));
    third->setLoginDefaults(QStringLiteral("127.0.0.1"), port, QStringLiteral("小刚"));

    first->show();
    second->show();
    third->show();
    first->login();
    second->login();
    third->login();

    waitFor([&] { return first->client()->isLoggedIn()
                         && second->client()->isLoggedIn()
                         && third->client()->isLoggedIn(); });

    first->client()->sendMessage(QStringLiteral("大家好，我是小明"));
    waitFor([&] { return second->findChild<QPlainTextEdit *>(QStringLiteral("chatView"))
                         ->toPlainText()
                         .contains(QStringLiteral("大家好")); });

    second->client()->sendMessage(QStringLiteral("你好，小明"));
    waitFor([&] { return first->findChild<QPlainTextEdit *>(QStringLiteral("chatView"))
                         ->toPlainText()
                         .contains(QStringLiteral("你好，小明")); });

    third->client()->sendMessage(QStringLiteral("我也在，晚上开会吗"));
    waitFor([&] { return first->findChild<QPlainTextEdit *>(QStringLiteral("chatView"))
                         ->toPlainText()
                         .contains(QStringLiteral("晚上开会吗")); });

    QApplication::processEvents();
    save(first->grab(), QStringLiteral("02-client-chat.png"));
    save(serverWindow.grab(), QStringLiteral("03-server-running.png"));

    // 私聊：小明发给小红
    first->client()->sendPrivateMessage(QStringLiteral("小红"),
                                        QStringLiteral("资料我已经发你邮箱了"));
    waitFor([&] { return second->findChild<QPlainTextEdit *>(QStringLiteral("chatView"))
                         ->toPlainText()
                         .contains(QStringLiteral("资料我已经发你邮箱了")); });
    QApplication::processEvents();
    save(second->grab(), QStringLiteral("04-private-chat.png"));

    // 客户端退出（点击“退出”按钮走正常的登出流程，不弹断开提示），用户列表变化
    third->findChild<QPushButton *>(QStringLiteral("logoutButton"))->click();
    waitFor([&] { return !third->client()->isConnected(); });
    waitFor([&] { return first->findChild<QListWidget *>(QStringLiteral("userList"))
                         ->count() == 2; });
    QApplication::processEvents();
    save(first->grab(), QStringLiteral("05-user-list-after-quit.png"));
    save(serverWindow.grab(), QStringLiteral("06-server-log.png"));

    // 先让其余客户端正常登出，再关闭窗口和服务器，避免断开提示框阻塞工具
    first->findChild<QPushButton *>(QStringLiteral("logoutButton"))->click();
    second->findChild<QPushButton *>(QStringLiteral("logoutButton"))->click();
    waitFor([&] { return !first->client()->isConnected()
                         && !second->client()->isConnected(); });

    delete first;
    delete second;
    delete third;
    QApplication::processEvents();

    serverWindow.server()->stop();
    QApplication::processEvents();
    save(serverWindow.grab(), QStringLiteral("07-server-stopped.png"));

    return 0;
}
