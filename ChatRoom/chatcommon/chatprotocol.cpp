#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

namespace ChatProtocol {

QJsonObject makeLogin(const QString &nickname)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login"));
    object.insert(QStringLiteral("text"), nickname);
    return object;
}

QJsonObject makeLoginResult(bool ok, const QString &reason, const QStringList &users)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("loginResult"));
    object.insert(QStringLiteral("ok"), ok);
    if (!ok)
        object.insert(QStringLiteral("reason"), reason);
    object.insert(QStringLiteral("users"), QJsonArray::fromStringList(users));
    return object;
}

QJsonObject makeNewUser(const QString &nickname)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("newUser"));
    object.insert(QStringLiteral("username"), nickname);
    return object;
}

QJsonObject makeQuit(const QString &nickname)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("quit"));
    object.insert(QStringLiteral("username"), nickname);
    return object;
}

QJsonObject makeUserList(const QStringList &users)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("userList"));
    object.insert(QStringLiteral("users"), QJsonArray::fromStringList(users));
    return object;
}

QJsonObject makeMessage(const QString &sender, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("message"));
    object.insert(QStringLiteral("sender"), sender);
    object.insert(QStringLiteral("text"), text);
    return object;
}

QJsonObject makePrivateMessage(const QString &sender, const QString &to, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("private"));
    object.insert(QStringLiteral("sender"), sender);
    object.insert(QStringLiteral("to"), to);
    object.insert(QStringLiteral("text"), text);
    return object;
}

QJsonObject makeSystem(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("system"));
    object.insert(QStringLiteral("text"), text);
    return object;
}

QJsonObject makeError(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("error"));
    object.insert(QStringLiteral("text"), text);
    return object;
}

QByteArray serialize(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
}

QString type(const QJsonObject &object)
{
    return object.value(QStringLiteral("type")).toString();
}

bool parse(const QByteArray &frame, QJsonObject *object, QString *error)
{
    if (!object)
        return false;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(frame, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = parseError.error != QJsonParseError::NoError
                         ? parseError.errorString()
                         : QStringLiteral("不是 JSON 对象");
        return false;
    }

    *object = document.object();
    return true;
}

QList<QByteArray> takeFrames(QByteArray *buffer)
{
    QList<QByteArray> frames;
    if (!buffer)
        return frames;

    int newlineIndex = buffer->indexOf('\n');
    while (newlineIndex >= 0) {
        const QByteArray frame = buffer->left(newlineIndex).trimmed();
        if (!frame.isEmpty())
            frames.append(frame);
        buffer->remove(0, newlineIndex + 1);
        newlineIndex = buffer->indexOf('\n');
    }
    return frames;
}

} // namespace ChatProtocol
