#include <QtTest>

#include <QSqlError>
#include <QSqlRecord>
#include <QTemporaryDir>

#include "database.h"
#include "patientmodel.h"
#include "patientrepository.h"
#include "sexdelegate.h"

class TestHospital : public QObject
{
    Q_OBJECT

private slots:
    void cleanup(); // 每个用例结束后关闭数据库连接，临时目录才能被删除
    void databaseCreatesSchemaAndSeedsData();
    void authenticateAcceptsSeededAccount();
    void authenticateRejectsWrongPassword();
    void openInvalidPathFails();
    void addPatientInsertsRecord();
    void addPatientRejectsEmptyName();
    void addPatientRejectsDuplicateIdCard();
    void searchFiltersByName();
    void searchReturnsEmptyWhenNoMatch();
    void updatePatientChangesFields();
    void removePatientDeletesRecord();
    void modelRefreshesAfterRepositoryChange();
    void modelOnlyAllowsSexEditing();
    void sexDelegateDisplaysChinese();

private:
    QTemporaryDir m_dir;

    bool openTempDatabase()
    {
        m_dir = QTemporaryDir();
        return m_dir.isValid()
               && Database::instance().open(m_dir.filePath(QStringLiteral("test.db")));
    }

    Patient makePatient(const QString &name, const QString &idCard) const
    {
        Patient patient;
        patient.name = name;
        patient.idCard = idCard;
        patient.sex = 1;
        patient.dob = QStringLiteral("1990-01-01");
        patient.height = 175.0;
        patient.weight = 70.0;
        patient.mobile = QStringLiteral("13800001234");
        patient.age = 30;
        return patient;
    }
};

void TestHospital::cleanup()
{
    Database::instance().close();
    m_dir.remove();
}

void TestHospital::databaseCreatesSchemaAndSeedsData()
{
    QVERIFY(openTempDatabase());
    QVERIFY(Database::instance().isOpen());
    QVERIFY(PatientRepository::count() >= 6);
}

void TestHospital::authenticateAcceptsSeededAccount()
{
    QVERIFY(openTempDatabase());

    QString fullName;
    QString error;
    QVERIFY(Database::instance().authenticate(QStringLiteral("admin"),
                                              QStringLiteral("123456"),
                                              &fullName, &error));
    QCOMPARE(fullName, QStringLiteral("系统管理员"));
}

void TestHospital::authenticateRejectsWrongPassword()
{
    QVERIFY(openTempDatabase());

    QString fullName;
    QString error;
    QVERIFY(!Database::instance().authenticate(QStringLiteral("admin"),
                                               QStringLiteral("wrong"),
                                               &fullName, &error));
    QVERIFY(error.contains(QStringLiteral("用户名或密码错误")));
    QVERIFY(fullName.isEmpty());
}

void TestHospital::openInvalidPathFails()
{
    // 目录不存在时 SQLite 无法创建数据库文件。
    const QString invalidPath =
        QStringLiteral("Z:/definitely_missing_directory/hospital.db");
    QVERIFY(!Database::instance().open(invalidPath));
    QVERIFY(!Database::instance().lastError().isEmpty());
    QVERIFY(!Database::instance().isOpen());
}

void TestHospital::addPatientInsertsRecord()
{
    QVERIFY(openTempDatabase());

    const int before = PatientRepository::count();
    QString error;
    QVERIFY2(PatientRepository::add(makePatient(QStringLiteral("测试患者"),
                                                QStringLiteral("110101199001011234")),
                                    &error),
             qPrintable(error));
    QCOMPARE(PatientRepository::count(), before + 1);

    const QVector<Patient> found = PatientRepository::search(QStringLiteral("测试患者"));
    QCOMPARE(found.size(), 1);
    QCOMPARE(found.first().sex, 1);
    QVERIFY(!found.first().id.isEmpty());
    QVERIFY(!found.first().createdTimestamp.isEmpty());
}

void TestHospital::addPatientRejectsEmptyName()
{
    QVERIFY(openTempDatabase());

    const int before = PatientRepository::count();
    QString error;
    QVERIFY(!PatientRepository::add(makePatient(QString(), QStringLiteral("110101199001011234")),
                                    &error));
    QVERIFY(error.contains(QStringLiteral("姓名不能为空")));
    QCOMPARE(PatientRepository::count(), before);
}

void TestHospital::addPatientRejectsDuplicateIdCard()
{
    QVERIFY(openTempDatabase());

    // 种子数据中已存在这个身份证号。
    QString error;
    QVERIFY(!PatientRepository::add(
        makePatient(QStringLiteral("重复身份证"), QStringLiteral("441900199001011234")),
        &error));
    QVERIFY(error.contains(QStringLiteral("身份证号已存在")));
}

void TestHospital::searchFiltersByName()
{
    QVERIFY(openTempDatabase());

    QVERIFY(PatientRepository::add(makePatient(QStringLiteral("欧阳锋"),
                                               QStringLiteral("110101199001011234"))));

    const QVector<Patient> matched = PatientRepository::search(QStringLiteral("欧阳"));
    QCOMPARE(matched.size(), 1);
    QCOMPARE(matched.first().name, QStringLiteral("欧阳锋"));

    const QVector<Patient> all = PatientRepository::search(QString());
    QVERIFY(all.size() >= 7);
}

void TestHospital::searchReturnsEmptyWhenNoMatch()
{
    QVERIFY(openTempDatabase());

    QVERIFY(PatientRepository::search(QStringLiteral("不存在的患者")).isEmpty());
}

void TestHospital::updatePatientChangesFields()
{
    QVERIFY(openTempDatabase());

    QString error;
    QVERIFY2(PatientRepository::add(makePatient(QStringLiteral("旧名字"),
                                                QStringLiteral("110101199001011234")),
                                    &error),
             qPrintable(error));

    QVector<Patient> found = PatientRepository::search(QStringLiteral("旧名字"));
    QCOMPARE(found.size(), 1);

    Patient patient = found.first();
    patient.name = QStringLiteral("新名字");
    patient.age = 45;
    QVERIFY2(PatientRepository::update(patient, &error), qPrintable(error));

    QVERIFY(PatientRepository::search(QStringLiteral("旧名字")).isEmpty());
    const QVector<Patient> updated = PatientRepository::search(QStringLiteral("新名字"));
    QCOMPARE(updated.size(), 1);
    QCOMPARE(updated.first().age, 45);
    QCOMPARE(updated.first().id, patient.id);
}

void TestHospital::removePatientDeletesRecord()
{
    QVERIFY(openTempDatabase());

    QString error;
    QVERIFY2(PatientRepository::add(makePatient(QStringLiteral("待删除"),
                                                QStringLiteral("110101199001011234")),
                                    &error),
             qPrintable(error));

    const QVector<Patient> found = PatientRepository::search(QStringLiteral("待删除"));
    QCOMPARE(found.size(), 1);
    const QString id = found.first().id;

    QVERIFY2(PatientRepository::remove(id, &error), qPrintable(error));
    QVERIFY(PatientRepository::search(QStringLiteral("待删除")).isEmpty());

    // 重复删除同一 ID 应失败，而不是静默成功。
    QVERIFY(!PatientRepository::remove(id, &error));
    QVERIFY(error.contains(QStringLiteral("记录不存在")));
}

void TestHospital::modelRefreshesAfterRepositoryChange()
{
    QVERIFY(openTempDatabase());

    PatientModel model(Database::instance().connection());
    const int before = model.rowCount();
    QVERIFY(before >= 6);

    QVERIFY(PatientRepository::add(makePatient(QStringLiteral("模型测试"),
                                               QStringLiteral("110101199001011234"))));
    model.select();
    QCOMPARE(model.rowCount(), before + 1);

    model.setKeyword(QStringLiteral("模型测试"));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.index(0, PatientModel::NameColumn).data().toString(),
             QStringLiteral("模型测试"));

    model.setKeyword(QStringLiteral("绝对不存在的关键字"));
    QCOMPARE(model.rowCount(), 0);
}

void TestHospital::modelOnlyAllowsSexEditing()
{
    QVERIFY(openTempDatabase());

    PatientModel model(Database::instance().connection());
    QVERIFY(model.rowCount() > 0);

    const QModelIndex sexIndex = model.index(0, PatientModel::SexColumn);
    const QModelIndex nameIndex = model.index(0, PatientModel::NameColumn);
    QVERIFY(model.flags(sexIndex) & Qt::ItemIsEditable);
    QVERIFY(!(model.flags(nameIndex) & Qt::ItemIsEditable));
}

void TestHospital::sexDelegateDisplaysChinese()
{
    SexDelegate delegate;
    QCOMPARE(delegate.displayText(1, QLocale()), QStringLiteral("男"));
    QCOMPARE(delegate.displayText(0, QLocale()), QStringLiteral("女"));
}

QTEST_MAIN(TestHospital)
#include "tst_hospital.moc"
