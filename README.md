# QtTest —— Qt 应用程序开发实验

| 实验 | 目录 | 内容 |
| --- | --- | --- |
| 实验一 | [Calculator/](Calculator/) | 带键盘事件的计算器 |
| 实验二 | [TextEditor/](TextEditor/) | 简单文本编辑器 |

## 实验一：带键盘事件的计算器

使用 Qt 6 Widgets 实现的两操作数计算器，支持鼠标按键和键盘输入，两种输入方式复用同一套状态机。

![计算器主界面](docs/screenshots/01-main.png)

### 功能

- 加、减、乘、除四则运算
- 小数输入（同一操作数只允许一个小数点）
- 退格（⌫）和清除（C）
- 键盘输入：数字键（含小键盘）、`+` `-` `*` `/`、`Enter`/`=`、`Backspace`、`Esc`/`Delete`
- 连续运算、结果后继续输入、连续操作符、除零提示
- QSS 深色主题

### 目录结构

```
Calculator/
├── CMakeLists.txt
├── main.cpp              程序入口
├── calculator.h/.cpp     计算器窗口与输入状态机
├── calculator.ui         Qt Designer 界面文件
├── style.qss             界面样式表
├── resources.qrc         样式资源
├── tests/tst_calculator.cpp   QtTest 单元测试
└── tools/capture_screenshots.cpp  报告截图生成工具
docs/screenshots/         实验报告截图
```

### 构建与运行

用 Qt Creator 打开 `Calculator/CMakeLists.txt`，选择 Qt 6.9.2 MinGW 套件构建运行。

命令行方式：

```bash
cmake -S Calculator -B build -G Ninja \
      -DCMAKE_PREFIX_PATH=D:/Qt/6.9.2/mingw_64 \
      -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build
./build/Calculator.exe
```

### 测试

```bash
cd build
ctest --output-on-failure
```

### 键盘映射

| 按键 | 功能 |
| --- | --- |
| `0`–`9`（主键盘/小键盘） | 输入数字 |
| `.` / `,` | 小数点 |
| `+` `-` `*` `/` | 运算符 |
| `Enter` / `=` | 计算结果 |
| `Backspace` | 退格 |
| `Esc` / `Delete` | 清除 |

鼠标按键与键盘按键都会转换为统一的按键码，由 `Calculator::handleKey()` 处理，
因此两种输入方式的行为完全一致。

## 实验二：简单文本编辑器

基于 QMainWindow 的多窗口文本编辑器：菜单栏与工具栏通过 Action 分组，
编辑区使用从 `QPlainTextEdit` 派生的 `CodeEditor`，在 Designer 中通过「提升为」接入。

![文本编辑器主界面](docs/screenshots/lab2/01-main.png)

### 功能

- 文件：新建、打开、保存、另存为，按修改状态自动在标题显示 `*`
- 编辑：撤销、重做、剪切、复制、粘贴、全选，动作可用状态跟随选区与剪贴板
- 查找 / 替换：支持区分大小写、回绕查找、连续替换、全部替换并统计处数
- 格式：增大/减小字号、字体颜色、背景颜色、自动换行开关
- 视图：工具栏、状态栏、行号显示开关
- 关闭已修改文档时提示保存；打开不存在的文件或二进制文件时给出提示

### 目录结构

```
TextEditor/
├── CMakeLists.txt
├── main.cpp              程序入口
├── mainwindow.h/.cpp     主窗口：文件、编辑、格式、视图各项功能
├── mainwindow.ui         Qt Designer 界面（QPlainTextEdit 提升为 CodeEditor）
├── codeeditor.h/.cpp     带行号的编辑器控件（QPlainTextEdit 派生）
├── finddialog.h/.cpp     查找对话框
├── replacedialog.h/.cpp  替换对话框
├── aboutdialog.h/.cpp    关于对话框
├── theme.h/.cpp          统一浅色调色板并加载 style.qss
├── style.qss             界面样式表
├── resources.qrc         样式资源
├── tests/tst_texteditor.cpp       QtTest 单元测试
└── tools/capture_screenshots.cpp  报告截图生成工具
```

### 构建与运行

用 Qt Creator 打开 `TextEditor/CMakeLists.txt`，选择 Qt 6.9.2 MinGW 套件构建运行。

```bash
cmake -S TextEditor -B build/texteditor -G Ninja \
      -DCMAKE_PREFIX_PATH=D:/Qt/6.9.2/mingw_64 \
      -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build/texteditor
./build/texteditor/TextEditor.exe
```

### 测试

```bash
cd build/texteditor
ctest --output-on-failure
```

### 快捷键

| 按键 | 功能 |
| --- | --- |
| `Ctrl+N` / `Ctrl+O` / `Ctrl+S` / `Ctrl+Shift+S` | 新建 / 打开 / 保存 / 另存为 |
| `Ctrl+Z` / `Ctrl+Y` | 撤销 / 重做 |
| `Ctrl+X` / `Ctrl+C` / `Ctrl+V` / `Ctrl+A` | 剪切 / 复制 / 粘贴 / 全选 |
| `Ctrl+F` / `Ctrl+H` | 查找 / 替换 |
| `Ctrl+=` / `Ctrl+-` | 增大 / 减小字号 |
