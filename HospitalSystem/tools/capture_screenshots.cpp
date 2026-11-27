// 生成实验报告截图，保存到 docs/screenshots/lab3/。
// 只是辅助工具，不参与程序本身的构建逻辑。

#include <QApplication>
#include <QDir>
#include <QLineEdit>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTranslator>

#include "database.h"
#include "mainwindow.h"
#include "patientdialog.h"
#include "patientrepository.h"
#include "theme.h"

namespace {

const QString kOutputDir = QStringLiteral("docs/screenshots/lab3");

void save(const QPixmap &pixmap, const QString &fileName)
{
    pixmap.save(QDir(kOutputDir).filePath(fileName));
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

    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;

    MainWindow window;
    window.resize(1000, 660);
    window.show();
    QApplication::processEvents();

    const QString databasePath = dir.filePath(QStringLiteral("hospital_demo.db"));
    if (!window.openDatabase(databasePath))
        return 1;
    window.statusBar()->clearMessage();
    QApplication::processEvents();

    // 1. 登录页
    save(window.grab(), QStringLiteral("01-login.png"));

    // 2. 错误密码提示
    auto *usernameEdit = window.findChild<QLineEdit *>(QStringLiteral("usernameEdit"));
    auto *passwordEdit = window.findChild<QLineEdit *>(QStringLiteral("passwordEdit"));
    auto *loginButton = window.findChild<QPushButton *>(QStringLiteral("loginButton"));
    usernameEdit->setText(QStringLiteral("admin"));
    passwordEdit->setText(QStringLiteral("000000"));
    loginButton->click();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("02-login-error.png"));

    // 3. 正确登录后的欢迎页
    passwordEdit->setText(QStringLiteral("123456"));
    loginButton->click();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("03-home.png"));

    // 4. 患者列表
    window.findChild<QPushButton *>(QStringLiteral("patientButton"))->click();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("04-patient-list.png"));

    // 5. 按关键字查询
    auto *searchEdit = window.findChild<QLineEdit *>(QStringLiteral("searchEdit"));
    auto *searchButton = window.findChild<QPushButton *>(QStringLiteral("searchButton"));
    searchEdit->setText(QStringLiteral("李"));
    searchButton->click();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("05-search-result.png"));

    // 6. 查询无结果
    searchEdit->setText(QStringLiteral("不存在的患者"));
    searchButton->click();
    QApplication::processEvents();
    save(window.grab(), QStringLiteral("06-no-result.png"));

    // 7. 添加患者对话框
    PatientDialog addDialog(&window);
    auto *nameEdit = addDialog.findChild<QLineEdit *>(QStringLiteral("nameEdit"));
    auto *idCardEdit = addDialog.findChild<QLineEdit *>(QStringLiteral("idCardEdit"));
    auto *mobileEdit = addDialog.findChild<QLineEdit *>(QStringLiteral("mobileEdit"));
    nameEdit->setText(QStringLiteral("孙丽"));
    idCardEdit->setText(QStringLiteral("441900199808081234"));
    mobileEdit->setText(QStringLiteral("13812345678"));
    addDialog.show();
    QApplication::processEvents();
    save(addDialog.grab(), QStringLiteral("07-add-dialog.png"));
    addDialog.close();

    // 8. 修改患者对话框（用已有记录填充）
    const QVector<Patient> patients = PatientRepository::search(QStringLiteral("陈志强"));
    PatientDialog editDialog(&window);
    editDialog.setEditMode(true);
    if (!patients.isEmpty())
        editDialog.setPatient(patients.first());
    editDialog.show();
    QApplication::processEvents();
    save(editDialog.grab(), QStringLiteral("08-edit-dialog.png"));
    editDialog.close();

    // 9. 删除确认
    QMessageBox deleteConfirm(QMessageBox::Question, QStringLiteral("删除患者"),
                              QStringLiteral("确定删除患者「陈志强」吗？删除后无法恢复。"),
                              QMessageBox::Yes | QMessageBox::No, &window);
    deleteConfirm.show();
    QApplication::processEvents();
    save(deleteConfirm.grab(), QStringLiteral("09-delete-confirm.png"));
    deleteConfirm.close();

    // 10. 数据库连接失败提示
    QMessageBox dbError(QMessageBox::Critical, QStringLiteral("数据库连接失败"),
                        QStringLiteral("无法打开数据库：\nD:/data/hospital.db\n\n"
                                       "错误信息：unable to open database file"),
                        QMessageBox::Ok, &window);
    dbError.show();
    QApplication::processEvents();
    save(dbError.grab(), QStringLiteral("10-db-error.png"));
    dbError.close();

    return 0;
}
