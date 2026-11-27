#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>

#include "patientrepository.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

// 添加 / 修改患者信息的表单，保存前做字段校验。
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientDialog(QWidget *parent = nullptr);

    void setEditMode(bool editMode);
    void setPatient(const Patient &patient);
    Patient patient() const;

protected:
    void accept() override;

private:
    bool m_editMode = false;
    QLineEdit *m_idEdit;
    QLineEdit *m_nameEdit;
    QLineEdit *m_idCardEdit;
    QComboBox *m_sexCombo;
    QDateEdit *m_dobEdit;
    QDoubleSpinBox *m_heightSpin;
    QDoubleSpinBox *m_weightSpin;
    QLineEdit *m_mobileEdit;
    QSpinBox *m_ageSpin;
};

#endif // PATIENTDIALOG_H
