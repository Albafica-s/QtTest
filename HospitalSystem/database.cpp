#include "database.h"

#include <QCoreApplication>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace {

const QString kConnectionName = QStringLiteral("hospital_connection");

} // namespace

Database &Database::instance()
{
    static Database database;
    return database;
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(kConnectionName, false);
}

bool Database::isOpen() const
{
    const QSqlDatabase db = connection();
    return db.isValid() && db.isOpen();
}

QString Database::defaultDatabasePath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("hospital.db"));
}

void Database::close()
{
    {
        QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
        if (db.isValid())
            db.close();
    }
    if (QSqlDatabase::contains(kConnectionName))
        QSqlDatabase::removeDatabase(kConnectionName);
}

bool Database::open(const QString &filePath)
{
    close();
    m_lastError.clear();

    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnectionName);
        db.setDatabaseName(filePath);
        if (!db.open())
            m_lastError = db.lastError().text();
    }

    if (!m_lastError.isEmpty()) {
        close();
        return false;
    }

    if (!ensureSchema(&m_lastError) || !seedData(&m_lastError)) {
        close();
        return false;
    }

    return true;
}

bool Database::exec(const QString &sql, QString *error)
{
    QSqlQuery query(connection());
    if (!query.exec(sql)) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool Database::ensureSchema(QString *error)
{
    // 参考模板给的字段设计，ID 用文本主键，时间戳统一存文本。
    const QStringList statements = {
        QStringLiteral("PRAGMA foreign_keys = ON"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS User ("
                       "ID TEXT PRIMARY KEY, "
                       "FULLNAME TEXT NOT NULL, "
                       "USERNAME TEXT NOT NULL UNIQUE, "
                       "PASSWORD TEXT NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS Patient ("
                       "ID TEXT PRIMARY KEY, "
                       "ID_CARD TEXT NOT NULL UNIQUE, "
                       "NAME TEXT NOT NULL, "
                       "SEX INTEGER NOT NULL DEFAULT 0, "
                       "DOB TEXT, "
                       "HEIGHT REAL, "
                       "WEIGHT REAL, "
                       "MOBILEPHONE TEXT, "
                       "AGE INTEGER, "
                       "CREATEDTIMESTAMP TEXT)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS Department ("
                       "ID TEXT PRIMARY KEY, "
                       "NAME TEXT NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS Doctor ("
                       "ID TEXT PRIMARY KEY, "
                       "EMPLOYEE_NO TEXT, "
                       "NAME TEXT, "
                       "DEPARTMENT_ID TEXT, "
                       "FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID))"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS History ("
                       "ID TEXT PRIMARY KEY, "
                       "USER_ID TEXT, "
                       "EVENT TEXT, "
                       "TIMESTAMP TEXT, "
                       "FOREIGN KEY (USER_ID) REFERENCES User(ID))"),
    };

    for (const QString &sql : statements) {
        if (!exec(sql, error))
            return false;
    }
    return true;
}

bool Database::seedData(QString *error)
{
    QSqlQuery query(connection());

    // 已有用户数据时不重复写入。
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM User"))) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    query.next();
    if (query.value(0).toInt() == 0) {
        QSqlQuery insert(connection());
        insert.prepare(QStringLiteral(
            "INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?, ?)"));
        insert.addBindValue(QStringLiteral("U0001"));
        insert.addBindValue(QStringLiteral("系统管理员"));
        insert.addBindValue(QStringLiteral("admin"));
        insert.addBindValue(QStringLiteral("123456"));
        if (!insert.exec()) {
            if (error)
                *error = insert.lastError().text();
            return false;
        }
    }

    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient"))) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    query.next();
    if (query.value(0).toInt() > 0)
        return true;

    struct Seed {
        const char *id;
        const char *idCard;
        const char *name;
        int sex;
        const char *dob;
        double height;
        double weight;
        const char *mobile;
        int age;
        const char *created;
    };
    const Seed seeds[] = {
        {"P2024001", "441900199001011234", "陈志强", 1, "1990-01-01", 175.0, 68.5, "13800138001", 34, "2026-09-01 09:00:00"},
        {"P2024002", "441900199205052345", "李婉婷", 0, "1992-05-05", 162.0, 52.0, "13900139002", 32, "2026-09-01 09:10:00"},
        {"P2024003", "441900198810103456", "王海燕", 0, "1988-10-10", 158.5, 55.0, "13700137003", 36, "2026-09-01 09:20:00"},
        {"P2024004", "441900200003074567", "赵鹏", 1, "2000-03-07", 180.0, 75.0, "13600136004", 24, "2026-09-01 09:30:00"},
        {"P2024005", "441900199512125678", "周敏", 0, "1995-12-12", 165.0, 58.0, "13500135005", 29, "2026-09-01 09:40:00"},
        {"P2024006", "441900197807196789", "吴建国", 1, "1978-07-19", 172.0, 80.0, "13400134006", 46, "2026-09-01 09:50:00"},
    };

    QSqlQuery insert(connection());
    insert.prepare(QStringLiteral(
        "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
        "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));

    for (const Seed &seed : seeds) {
        insert.addBindValue(QString::fromUtf8(seed.id));
        insert.addBindValue(QString::fromUtf8(seed.idCard));
        insert.addBindValue(QString::fromUtf8(seed.name));
        insert.addBindValue(seed.sex);
        insert.addBindValue(QString::fromUtf8(seed.dob));
        insert.addBindValue(seed.height);
        insert.addBindValue(seed.weight);
        insert.addBindValue(QString::fromUtf8(seed.mobile));
        insert.addBindValue(seed.age);
        insert.addBindValue(QString::fromUtf8(seed.created));
        if (!insert.exec()) {
            if (error)
                *error = insert.lastError().text();
            return false;
        }
    }

    return true;
}

bool Database::authenticate(const QString &username, const QString &password,
                            QString *fullName, QString *error)
{
    if (!isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未连接");
        return false;
    }

    QSqlQuery query(connection());
    query.prepare(QStringLiteral(
        "SELECT FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username.trimmed());
    query.addBindValue(password);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }

    if (!query.next()) {
        if (error)
            *error = QStringLiteral("用户名或密码错误");
        return false;
    }

    if (fullName)
        *fullName = query.value(0).toString();
    return true;
}
