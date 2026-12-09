# QtTest —— Qt 应用程序开发实验

| 实验 | 目录 | 内容 |
| --- | --- | --- |
| 实验一 | [Calculator/](Calculator/) | 带键盘事件的计算器 |
| 实验二 | [TextEditor/](TextEditor/) | 简单文本编辑器 |
| 实验三 | [HospitalSystem/](HospitalSystem/) | QtSQL 数据库与 View/Model 的医院诊疗系统 |
| 实验四 | [ChatRoom/](ChatRoom/) | 多线程多用户聊天室（客户端/服务器） |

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

## 实验三：医院诊疗系统用户信息管理

基于 Qt SQL（SQLite）+ QStackedWidget + QSqlTableModel 的小型诊疗系统：
登录后在欢迎页进入患者管理，完成列表、查询、添加、修改、删除，表格中的性别列由自定义代理显示和编辑。

![医院诊疗系统主界面](docs/screenshots/lab3/04-patient-list.png)

### 功能

- 登录校验：用户名密码错误时给出提示，数据库未连接时禁用登录
- 患者管理：列表、按姓名/身份证号/手机号模糊查询、无结果提示
- 新增 / 修改：表单校验（必填项、身份证格式、手机号格式、重复身份证号）
- 删除：二次确认，删除后表格自动刷新
- 自定义代理：性别列显示为“男/女”，双击可用下拉框修改并立即写回数据库
- 界面任意位置显示开发者学号与姓名（状态栏右侧）
- 数据库连接失败、查询无结果都有明确提示

### 目录结构

```
HospitalSystem/
├── CMakeLists.txt
├── main.cpp                程序入口
├── appinfo.h               开发者学号、姓名常量
├── database.h/.cpp         数据库连接、建表与初始数据
├── patientrepository.h/.cpp  数据访问层（QSqlQuery 增删改查、字段校验）
├── patientmodel.h/.cpp     QSqlTableModel 子类（表格数据与查询过滤）
├── sexdelegate.h/.cpp      性别列的自定义代理
├── loginpage.h/.cpp        登录页
├── homepage.h/.cpp         欢迎页（三个功能入口）
├── patientpage.h/.cpp      患者管理页
├── patientdialog.h/.cpp    添加/修改对话框
├── mainwindow.h/.cpp       页面切换与状态栏
├── theme.h/.cpp            统一浅色调色板
├── style.qss               界面样式表
├── data/hospital.db        示例数据库（程序首次运行也会自动创建）
├── tests/tst_hospital.cpp  QtTest 单元测试
└── tools/capture_screenshots.cpp  报告截图生成工具
```

### 构建与运行

用 Qt Creator 打开 `HospitalSystem/CMakeLists.txt`，选择 Qt 6.9.2 MinGW 套件构建运行。

```bash
cmake -S HospitalSystem -B build/hospital -G Ninja       -DCMAKE_PREFIX_PATH=D:/Qt/6.9.2/mingw_64       -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build/hospital
./build/hospital/HospitalSystem.exe
```

首次运行会在程序目录下生成 `hospital.db` 并写入初始数据，默认账号 `admin`，密码 `123456`。

### 测试

```bash
cd build/hospital
ctest --output-on-failure
```

### 数据库表

| 表 | 说明 |
| --- | --- |
| `User` | 登录用户（ID、全名、用户名、密码） |
| `Patient` | 患者信息（编号、身份证、姓名、性别、出生日期、身高、体重、手机号、年龄、建档时间） |
| `Department` / `Doctor` | 科室与医生（选做功能，本次仅建表） |
| `History` | 操作日志（选做功能，本次仅建表） |

## 实验四：多线程多用户聊天室

CMake subdirs 工程，分为 `chatcommon`（JSON 协议）、`chatserver`、`chatclient` 三部分。
服务器用 QThreadPool 为每个连接分配工作线程，客户端与服务器之间按行传输 JSON 消息。

![聊天室客户端](docs/screenshots/lab4/02-client-chat.png)

### 功能

- 客户端登录（昵称唯一），登录失败有明确提示
- 广播消息：所有在线客户端都能收到，发送者自己也看到
- 私聊：在“发送给”下拉框选择用户，消息由服务器中转，只有目标能看到
- 在线用户列表实时同步：有人加入、退出时所有客户端都会刷新
- 服务器端线程池：每个连接一个工作线程，连接之间互不阻塞
- 服务器日志：连接、登录、JSON 原文、广播目标、私聊路由都有记录
- 服务器启停、客户端断开、连接失败都有提示

### 目录结构

```
ChatRoom/
├── CMakeLists.txt              subdirs 顶层工程
├── chatcommon/                 客户端与服务器共用的 JSON 协议、界面主题
│   ├── chatprotocol.h/.cpp
│   └── theme.h/.cpp
├── chatserver/
│   ├── chatserver.h/.cpp       QTcpServer 子类：登录、广播、私聊路由
│   ├── clientsession.h/.cpp    每个连接的会话与线程池任务
│   ├── serverwindow.h/.cpp     服务器界面与日志
│   └── main.cpp
├── chatclient/
│   ├── chatclient.h/.cpp       客户端网络层
│   ├── clientwindow.h/.cpp     登录页 + 聊天页
│   ├── appinfo.h               开发者学号、姓名（显示在标题栏）
│   └── main.cpp
├── tests/tst_chat.cpp          协议与多客户端集成测试
└── tools/capture_screenshots.cpp  报告截图生成工具
```

### 构建与运行

```bash
cmake -S ChatRoom -B build/chatroom -G Ninja \
      -DCMAKE_PREFIX_PATH=D:/Qt/6.9.2/mingw_64 \
      -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build/chatroom
```

先运行 `ChatServer.exe`，点“启动服务器”（默认端口 8888）；再运行多个 `ChatClient.exe`，
服务器地址填 `127.0.0.1`，输入不同昵称登录即可互相聊天。

### 消息协议

每条消息是一个 JSON 对象，以换行符结尾：

| type | 字段 | 说明 |
| --- | --- | --- |
| `login` | `text` | 客户端请求登录，`text` 为昵称 |
| `loginResult` | `ok`、`reason`、`users` | 服务器返回登录结果与在线用户 |
| `newUser` / `quit` | `username` | 有用户加入 / 退出 |
| `userList` | `users` | 当前在线用户列表 |
| `message` | `sender`、`text` | 广播消息 |
| `private` | `sender`、`to`、`text` | 私聊消息 |
| `system` / `error` | `text` | 系统提示 |

### 测试

```bash
cd build/chatroom
ctest --output-on-failure
```
