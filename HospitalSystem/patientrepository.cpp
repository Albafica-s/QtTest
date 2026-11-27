#include "patientrepository.h"

#include "database.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

namespace {

Patient patientFromQuery(const QSqlQuery &query)
{
    Patient patient;
    patient.id = query.value(0).toString();
    patient.idCard = query.value(1).toString();
    patient.name = query.value(2).toString();
    patient.sex = query.value(3).toInt();
    patient.dob = query.value(4).toString();
    patient.height = query.value(5).toDouble();
    patient.weight = query.value(6).toDouble();
    patient.mobile = query.value(7).toString();
    patient.age = query.value(8).toInt();
    patient.createdTimestamp = query.value(9).toString();
    return patient;
}

QString localizedError(const QSqlError &error)
{
    const QString text = error.text();
    if (text.contains(QLatin1String("UNIQUE"), Qt::CaseInsensitive))
        return QStringLiteral("身份证号已存在，不能重复录入");
    return text;
}

} // namespace

bool PatientRepository::validate(const Patient &patient, QString *error)
{
    if (patient.idCard.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("身份证号不能为空");
        return false;
    }

    const QRegularExpression idCardPattern(
        QStringLiteral("^(\\d{15}|\\d{17}[0-9Xx])$"));
    if (!idCardPattern.match(patient.idCard.trimmed()).hasMatch()) {
        if (error)
            *error = QStringLiteral("身份证号格式不正确（15 位或 18 位）");
        return false;
    }

    if (patient.name.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("姓名不能为空");
        return false;
    }

    if (patient.sex != 0 && patient.sex != 1) {
        if (error)
            *error = QStringLiteral("性别取值不正确");
        return false;
    }

    if (patient.age < 0 || patient.age > 150) {
        if (error)
            *error = QStringLiteral("年龄应在 0～150 之间");
        return false;
    }

    if (patient.height < 0.0 || patient.height > 300.0) {
        if (error)
            *error = QStringLiteral("身高应在 0～300 之间");
        return false;
    }

    if (patient.weight < 0.0 || patient.weight > 500.0) {
        if (error)
            *error = QStringLiteral("体重应在 0～500 之间");
        return false;
    }

    const QString mobile = patient.mobile.trimmed();
    if (!mobile.isEmpty()) {
        const QRegularExpression mobilePattern(QStringLiteral("^1\\d{10}$"));
        if (!mobilePattern.match(mobile).hasMatch()) {
            if (error)
                *error = QStringLiteral("手机号应为 11 位数字");
            return false;
        }
    }

    return true;
}

QVector<Patient> PatientRepository::search(const QString &keyword, QString *error)
{
    QVector<Patient> patients;
    if (!Database::instance().isOpen()) {
        if (error)
            *error = QStringLiteral("数据库未连接");
        return patients;
    }

    const QString trimmed = keyword.trimmed();
    QSqlQuery query(Database::instance().connection());

    if (trimmed.isEmpty()) {
        query.prepare(QStringLiteral(
            "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
            "CREATEDTIMESTAMP FROM Patient ORDER BY CREATEDTIMESTAMP DESC"));
    } else {
        query.prepare(QStringLiteral(
            "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
            "CREATEDTIMESTAMP FROM Patient "
            "WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ? "
            "ORDER BY CREATEDTIMESTAMP DESC"));
        const QString pattern = QStringLiteral("%") + trimmed + QStringLiteral("%");
        query.addBindValue(pattern);
        query.addBindValue(pattern);
        query.addBindValue(pattern);
    }

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return patients;
    }

    while (query.next())
        patients.append(patientFromQuery(query));
    return patients;
}

int PatientRepository::count(QString *error)
{
    QSqlQuery query(Database::instance().connection());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient"))) {
        if (error)
            *error = query.lastError().text();
        return 0;
    }
    query.next();
    return query.value(0).toInt();
}

bool PatientRepository::add(Patient patient, QString *error)
{
    if (!validate(patient, error))
        return false;

    QString checkError;
    const bool duplicated = idCardExists(patient.idCard, QString(), &checkError);
    if (!checkError.isEmpty()) {
        if (error)
            *error = checkError;
        return false;
    }
    if (duplicated) {
        if (error)
            *error = QStringLiteral("身份证号已存在，不能重复录入");
        return false;
    }

    patient.id = QStringLiteral("P")
                 + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12).toUpper();
    patient.createdTimestamp = QDateTime::currentDateTime()
                                   .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
        "CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(patient.id);
    query.addBindValue(patient.idCard.trimmed());
    query.addBindValue(patient.name.trimmed());
    query.addBindValue(patient.sex);
    query.addBindValue(patient.dob);
    query.addBindValue(patient.height);
    query.addBindValue(patient.weight);
    query.addBindValue(patient.mobile.trimmed());
    query.addBindValue(patient.age);
    query.addBindValue(patient.createdTimestamp);

    if (!query.exec()) {
        if (error)
            *error = localizedError(query.lastError());
        return false;
    }
    return true;
}

bool PatientRepository::update(const Patient &patient, QString *error)
{
    if (!validate(patient, error))
        return false;

    QString checkError;
    const bool duplicated = idCardExists(patient.idCard, patient.id, &checkError);
    if (!checkError.isEmpty()) {
        if (error)
            *error = checkError;
        return false;
    }
    if (duplicated) {
        if (error)
            *error = QStringLiteral("身份证号已存在，不能重复录入");
        return false;
    }

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, HEIGHT = ?, "
        "WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    query.addBindValue(patient.idCard.trimmed());
    query.addBindValue(patient.name.trimmed());
    query.addBindValue(patient.sex);
    query.addBindValue(patient.dob);
    query.addBindValue(patient.height);
    query.addBindValue(patient.weight);
    query.addBindValue(patient.mobile.trimmed());
    query.addBindValue(patient.age);
    query.addBindValue(patient.id);

    if (!query.exec()) {
        if (error)
            *error = localizedError(query.lastError());
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (error)
            *error = QStringLiteral("记录不存在，可能已被其他操作删除");
        return false;
    }
    return true;
}

bool PatientRepository::remove(const QString &id, QString *error)
{
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(id);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (error)
            *error = QStringLiteral("记录不存在，删除失败");
        return false;
    }
    return true;
}

bool PatientRepository::idCardExists(const QString &idCard, const QString &exceptId,
                                     QString *error)
{
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    query.addBindValue(idCard.trimmed());
    query.addBindValue(exceptId);

    if (!query.exec()) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    query.next();
    return query.value(0).toInt() > 0;
}
