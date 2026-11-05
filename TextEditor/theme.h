#ifndef THEME_H
#define THEME_H

class QApplication;

// 统一设置浅色调色板和 style.qss。
// 系统处于深色模式时，QSS 里的白色背景会和调色板中的白字冲突，必须显式指定调色板。
void applyAppTheme(QApplication &app);

#endif // THEME_H
