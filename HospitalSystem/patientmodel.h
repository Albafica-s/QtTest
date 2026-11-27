#ifndef PATIENTMODEL_H
#define PATIENTMODEL_H

#include <QSqlDatabase>
#include <QSqlTableModel>

// View/Model 结构中的 Model：把 Patient 表映射成表格数据，并提供查询过滤。
class PatientModel : public QSqlTableModel
{
    Q_OBJECT

public:
    enum Column {
        IdColumn = 0,
        IdCardColumn,
        NameColumn,
        SexColumn,
        DobColumn,
        HeightColumn,
        WeightColumn,
        MobileColumn,
        AgeColumn,
        CreatedColumn,
        ColumnCount
    };

    // 模型必须在数据库打开之后创建，QSqlTableModel 不能在运行时更换连接。
    explicit PatientModel(const QSqlDatabase &database, QObject *parent = nullptr);

    void setKeyword(const QString &keyword);
    QString keyword() const { return m_keyword; }
    void refresh();

    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    QString m_keyword;
};

#endif // PATIENTMODEL_H
