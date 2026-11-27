#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

// 数据库连接与建库逻辑集中在这里（单例），界面层不直接拼 SQL。
class Database
{
public:
    static Database &instance();

    // 打开数据库；文件不存在时 SQLite 会自动创建，随后建表并写入初始数据。
    bool open(const QString &filePath);
    void close();
    bool isOpen() const;

    QString lastError() const { return m_lastError; }
    QSqlDatabase connection() const;

    // 校验用户名和密码，成功后返回用户全名。
    bool authenticate(const QString &username, const QString &password,
                      QString *fullName, QString *error = nullptr);

    // 程序目录下的 hospital.db。
    static QString defaultDatabasePath();

private:
    Database() = default;
    ~Database() = default;

    bool ensureSchema(QString *error);
    bool seedData(QString *error);
    bool exec(const QString &sql, QString *error);

    QString m_lastError;
};

#endif // DATABASE_H
