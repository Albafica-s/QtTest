#include "patientdialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
    , m_idEdit(new QLineEdit(this))
    , m_nameEdit(new QLineEdit(this))
    , m_idCardEdit(new QLineEdit(this))
    , m_sexCombo(new QComboBox(this))
    , m_dobEdit(new QDateEdit(this))
    , m_heightSpin(new QDoubleSpinBox(this))
    , m_weightSpin(new QDoubleSpinBox(this))
    , m_mobileEdit(new QLineEdit(this))
    , m_ageSpin(new QSpinBox(this))
{
    setWindowTitle(tr("添加患者"));

    m_idEdit->setReadOnly(true);
    m_idEdit->setPlaceholderText(tr("保存时自动生成"));

    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_idCardEdit->setObjectName(QStringLiteral("idCardEdit"));
    m_sexCombo->setObjectName(QStringLiteral("sexCombo"));
    m_mobileEdit->setObjectName(QStringLiteral("mobileEdit"));

    m_sexCombo->addItem(tr("女"), 0);
    m_sexCombo->addItem(tr("男"), 1);

    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDate(QDate(2000, 1, 1));

    m_heightSpin->setRange(0.0, 300.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(tr(" cm"));
    m_heightSpin->setValue(170.0);

    m_weightSpin->setRange(0.0, 500.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(tr(" kg"));
    m_weightSpin->setValue(60.0);

    m_ageSpin->setRange(0, 150);
    m_ageSpin->setValue(30);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    form->addRow(tr("ID："), m_idEdit);
    form->addRow(tr("姓名："), m_nameEdit);
    form->addRow(tr("身份证："), m_idCardEdit);
    form->addRow(tr("性别："), m_sexCombo);
    form->addRow(tr("出生日期："), m_dobEdit);
    form->addRow(tr("身高："), m_heightSpin);
    form->addRow(tr("体重："), m_weightSpin);
    form->addRow(tr("手机号："), m_mobileEdit);
    form->addRow(tr("年龄："), m_ageSpin);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(tr("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &PatientDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &PatientDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    setMinimumWidth(420);
}

void PatientDialog::setEditMode(bool editMode)
{
    m_editMode = editMode;
    setWindowTitle(editMode ? tr("编辑患者信息") : tr("添加患者"));
}

void PatientDialog::setPatient(const Patient &patient)
{
    m_idEdit->setText(patient.id);
    m_nameEdit->setText(patient.name);
    m_idCardEdit->setText(patient.idCard);
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(patient.sex));

    const QDate dob = QDate::fromString(patient.dob, QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);

    m_heightSpin->setValue(patient.height);
    m_weightSpin->setValue(patient.weight);
    m_mobileEdit->setText(patient.mobile);
    m_ageSpin->setValue(patient.age);
}

Patient PatientDialog::patient() const
{
    Patient patient;
    patient.id = m_idEdit->text().trimmed();
    patient.name = m_nameEdit->text().trimmed();
    patient.idCard = m_idCardEdit->text().trimmed();
    patient.sex = m_sexCombo->currentData().toInt();
    patient.dob = m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd"));
    patient.height = m_heightSpin->value();
    patient.weight = m_weightSpin->value();
    patient.mobile = m_mobileEdit->text().trimmed();
    patient.age = m_ageSpin->value();
    return patient;
}

void PatientDialog::accept()
{
    const Patient current = patient();

    QString error;
    if (!PatientRepository::validate(current, &error)) {
        QMessageBox::warning(this, tr("输入有误"), error);
        return;
    }

    QString checkError;
    const bool duplicated = PatientRepository::idCardExists(
        current.idCard, m_editMode ? current.id : QString(), &checkError);
    if (!checkError.isEmpty()) {
        QMessageBox::warning(this, tr("校验失败"), checkError);
        return;
    }
    if (duplicated) {
        QMessageBox::warning(this, tr("输入有误"),
                             tr("身份证号已存在，不能重复录入"));
        return;
    }

    QDialog::accept();
}
