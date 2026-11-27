#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableView;
class PatientModel;
struct Patient;

// 患者管理页：搜索、添加、修改、删除，表格数据来自 PatientModel。
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);

    PatientModel *model() const { return m_model; }
    void setKeyword(const QString &keyword);
    QString keyword() const;
    void reload();

signals:
    void backRequested();
    void statusMessage(const QString &message);

private:
    void search();
    void addPatient();
    void editPatient();
    void deletePatient();
    void ensureModel();
    void updateHint();
    int selectedRow() const;
    bool currentPatient(Patient &patient) const;

    QLineEdit *m_searchEdit;
    QTableView *m_tableView;
    QLabel *m_hintLabel;
    PatientModel *m_model = nullptr;
};

#endif // PATIENTPAGE_H
