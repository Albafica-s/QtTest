#include "patientmodel.h"

#include "database.h"


PatientModel::PatientModel(const QSqlDatabase &database, QObject *parent)
    : QSqlTableModel(parent, database)
{
    setTable(QStringLiteral("Patient"));
    // 单元格编辑后立即写回数据库；只有性别列开放编辑（配合自定义代理的下拉框）。
    setEditStrategy(QSqlTableModel::OnFieldChange);
    setSort(CreatedColumn, Qt::DescendingOrder);
    select();
}

void PatientModel::setKeyword(const QString &keyword)
{
    m_keyword = keyword.trimmed();

    if (m_keyword.isEmpty()) {
        setFilter(QString());
    } else {
        // setFilter 不支持参数绑定，手动把单引号转义，避免拼接出非法 SQL。
        QString escaped = m_keyword;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        setFilter(QStringLiteral("NAME LIKE '%1%' OR ID_CARD LIKE '%1%' "
                                 "OR MOBILEPHONE LIKE '%1%'")
                      .arg(escaped));
    }
    select();
}

void PatientModel::refresh()
{
    select();
}

Qt::ItemFlags PatientModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags itemFlags = QSqlTableModel::flags(index);
    if (!index.isValid())
        return itemFlags;

    if (index.column() == SexColumn)
        return itemFlags | Qt::ItemIsEditable;

    return itemFlags & ~Qt::ItemIsEditable;
}

QVariant PatientModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case IdColumn:
            return QStringLiteral("编号");
        case IdCardColumn:
            return QStringLiteral("身份证号");
        case NameColumn:
            return QStringLiteral("姓名");
        case SexColumn:
            return QStringLiteral("性别");
        case DobColumn:
            return QStringLiteral("出生日期");
        case HeightColumn:
            return QStringLiteral("身高(cm)");
        case WeightColumn:
            return QStringLiteral("体重(kg)");
        case MobileColumn:
            return QStringLiteral("手机号");
        case AgeColumn:
            return QStringLiteral("年龄");
        case CreatedColumn:
            return QStringLiteral("建档时间");
        default:
            break;
        }
    }
    return QSqlTableModel::headerData(section, orientation, role);
}
