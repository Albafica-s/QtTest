#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QList>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// 客户端与服务器之间的 JSON 协议。
// 每条消息是一个 JSON 对象，以换行符结尾（一次 readyRead 可能包含多条）。
namespace ChatProtocol {

QJsonObject makeLogin(const QString &nickname);
QJsonObject makeLoginResult(bool ok, const QString &reason, const QStringList &users);
QJsonObject makeNewUser(const QString &nickname);
QJsonObject makeQuit(const QString &nickname);
QJsonObject makeUserList(const QStringList &users);
QJsonObject makeMessage(const QString &sender, const QString &text);
QJsonObject makePrivateMessage(const QString &sender, const QString &to, const QString &text);
QJsonObject makeSystem(const QString &text);
QJsonObject makeError(const QString &text);

// 序列化时在末尾追加换行，解析时按换行拆帧。
QByteArray serialize(const QJsonObject &object);

// 返回对象里的 "type" 字段，没有则返回空字符串。
QString type(const QJsonObject &object);

// 解析一帧；不是合法 JSON 对象时返回 false 并给出错误信息。
bool parse(const QByteArray &frame, QJsonObject *object, QString *error = nullptr);

// 把接收缓冲区按换行拆成完整的帧，剩余不完整的数据留在 buffer 中。
QList<QByteArray> takeFrames(QByteArray *buffer);

} // namespace ChatProtocol

#endif // CHATPROTOCOL_H
