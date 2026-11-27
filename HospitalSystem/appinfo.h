#ifndef APPINFO_H
#define APPINFO_H

#include <QString>

// 开发者信息：界面状态栏和关于页都会显示，只在这里改一处。
namespace AppInfo {

inline QString studentId() { return QStringLiteral("2024414290314"); }
inline QString studentName() { return QStringLiteral("黎宇轩"); }

inline QString developerText()
{
    return QStringLiteral("学号：%1    姓名：%2").arg(studentId(), studentName());
}

} // namespace AppInfo

#endif // APPINFO_H
