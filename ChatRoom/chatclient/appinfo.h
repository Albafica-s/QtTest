#ifndef APPINFO_H
#define APPINFO_H

#include <QString>

// 聊天室标题里显示的开发者信息，只在这里改一处。
namespace AppInfo {

inline QString studentId() { return QStringLiteral("2024414290314"); }
inline QString studentName() { return QStringLiteral("黎宇轩"); }

inline QString bannerText()
{
    return QStringLiteral("%1的聊天室（%2）").arg(studentName(), studentId());
}

} // namespace AppInfo

#endif // APPINFO_H
