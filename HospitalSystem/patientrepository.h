#ifndef PATIENTREPOSITORY_H
#define PATIENTREPOSITORY_H

#include <QString>
#include <QVector>

// 患者记录，字段与 Patient 表一一对应。
struct Patient
{
    QString id;
    QString idCard;
    QString name;
    int sex = 0; // 0 女，1 男
    QString dob;
    double height = 0.0;
    double weight = 0.0;
    QString mobile;
    int age = 0;
    QString createdTimestamp;
};

// 数据访问层：只负责 SQL，不涉及任何界面控件。
class PatientRepository
{
public:
    static bool validate(const Patient &patient, QString *error);

    static QVector<Patient> search(const QString &keyword, QString *error = nullptr);
    static int count(QString *error = nullptr);

    static bool add(Patient patient, QString *error = nullptr); // ID 和时间戳由这里生成
    static bool update(const Patient &patient, QString *error = nullptr);
    static bool remove(const QString &id, QString *error = nullptr);

    static bool idCardExists(const QString &idCard, const QString &exceptId,
                             QString *error = nullptr);
};

#endif // PATIENTREPOSITORY_H
