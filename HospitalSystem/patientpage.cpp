#include "patientpage.h"

#include "database.h"
#include "patientdialog.h"
#include "patientmodel.h"
#include "patientrepository.h"
#include "sexdelegate.h"

#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlRecord>
#include <QTableView>
#include <QVBoxLayout>

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
    , m_searchEdit(new QLineEdit(this))
    , m_tableView(new QTableView(this))
    , m_hintLabel(new QLabel(this))
{
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(tr("按姓名、身份证号或手机号搜索"));
    m_searchEdit->setClearButtonEnabled(true);

    auto *backButton = new QPushButton(tr("← 返回"), this);
    backButton->setObjectName(QStringLiteral("backButton"));
    backButton->setFlat(true);

    auto *title = new QLabel(tr("患者管理"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *searchButton = new QPushButton(tr("查找"), this);
    auto *addButton = new QPushButton(tr("添加"), this);
    auto *editButton = new QPushButton(tr("修改"), this);
    auto *deleteButton = new QPushButton(tr("删除"), this);
    searchButton->setObjectName(QStringLiteral("searchButton"));
    addButton->setObjectName(QStringLiteral("addButton"));
    editButton->setObjectName(QStringLiteral("editButton"));
    deleteButton->setObjectName(QStringLiteral("deleteButton"));

    auto *headerRow = new QHBoxLayout;
    headerRow->addWidget(backButton);
    headerRow->addWidget(title, 1);
    auto *balance = new QWidget(this);
    balance->setFixedWidth(backButton->sizeHint().width());
    headerRow->addWidget(balance);

    auto *toolRow = new QHBoxLayout;
    toolRow->addWidget(m_searchEdit, 1);
    toolRow->addWidget(searchButton);
    toolRow->addWidget(addButton);
    toolRow->addWidget(editButton);
    toolRow->addWidget(deleteButton);

    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));
    m_hintLabel->setStyleSheet(QStringLiteral("color: #5f6368;"));

    m_tableView->setObjectName(QStringLiteral("patientTable"));
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked
                                 | QAbstractItemView::SelectedClicked
                                 | QAbstractItemView::EditKeyPressed);
    m_tableView->setItemDelegateForColumn(PatientModel::SexColumn, new SexDelegate(this));
    m_tableView->verticalHeader()->setVisible(false);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setAlternatingRowColors(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 16);
    layout->addLayout(headerRow);
    layout->addSpacing(6);
    layout->addLayout(toolRow);
    layout->addWidget(m_hintLabel);
    layout->addWidget(m_tableView, 1);

    connect(backButton, &QPushButton::clicked, this, &PatientPage::backRequested);
    connect(searchButton, &QPushButton::clicked, this, &PatientPage::search);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::search);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);
    connect(editButton, &QPushButton::clicked, this, &PatientPage::editPatient);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::deletePatient);

    updateHint();
}

void PatientPage::setKeyword(const QString &keyword)
{
    m_searchEdit->setText(keyword);
}

QString PatientPage::keyword() const
{
    return m_searchEdit->text().trimmed();
}

void PatientPage::ensureModel()
{
    if (m_model)
        return;

    // 数据库打开之后才能创建模型；主窗口在 openDatabase() 里触发第一次 reload。
    const QSqlDatabase database = Database::instance().connection();
    if (!database.isValid() || !database.isOpen())
        return;

    m_model = new PatientModel(database, this);
    m_tableView->setModel(m_model);
}

void PatientPage::reload()
{
    ensureModel();
    if (m_model)
        m_model->setKeyword(keyword());
    updateHint();
}

void PatientPage::search()
{
    reload();
    if (m_model && m_model->rowCount() == 0 && !keyword().isEmpty())
        emit statusMessage(tr("没有找到与“%1”匹配的患者").arg(keyword()));
}

int PatientPage::selectedRow() const
{
    const QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return -1;
    return selected.first().row();
}

bool PatientPage::currentPatient(Patient &patient) const
{
    if (!m_model)
        return false;

    const int row = selectedRow();
    if (row < 0)
        return false;

    const QSqlRecord record = m_model->record(row);
    patient.id = record.value(PatientModel::IdColumn).toString();
    patient.idCard = record.value(PatientModel::IdCardColumn).toString();
    patient.name = record.value(PatientModel::NameColumn).toString();
    patient.sex = record.value(PatientModel::SexColumn).toInt();
    patient.dob = record.value(PatientModel::DobColumn).toString();
    patient.height = record.value(PatientModel::HeightColumn).toDouble();
    patient.weight = record.value(PatientModel::WeightColumn).toDouble();
    patient.mobile = record.value(PatientModel::MobileColumn).toString();
    patient.age = record.value(PatientModel::AgeColumn).toInt();
    patient.createdTimestamp = record.value(PatientModel::CreatedColumn).toString();
    return true;
}

void PatientPage::addPatient()
{
    PatientDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!PatientRepository::add(dialog.patient(), &error)) {
        QMessageBox::warning(this, tr("添加失败"), error);
        return;
    }

    m_searchEdit->clear(); // 清空过滤条件，确保新记录可见
    reload();
    emit statusMessage(tr("患者添加成功"));
}

void PatientPage::editPatient()
{
    Patient patient;
    if (!currentPatient(patient)) {
        QMessageBox::information(this, tr("修改患者"), tr("请先选择一条患者记录"));
        return;
    }

    PatientDialog dialog(this);
    dialog.setEditMode(true);
    dialog.setPatient(patient);
    if (dialog.exec() != QDialog::Accepted)
        return;

    Patient updated = dialog.patient();
    updated.id = patient.id; // ID 不允许修改

    QString error;
    if (!PatientRepository::update(updated, &error)) {
        QMessageBox::warning(this, tr("修改失败"), error);
        return;
    }

    reload();
    emit statusMessage(tr("患者信息已更新"));
}

void PatientPage::deletePatient()
{
    Patient patient;
    if (!currentPatient(patient)) {
        QMessageBox::information(this, tr("删除患者"), tr("请先选择一条患者记录"));
        return;
    }

    const QMessageBox::StandardButton button = QMessageBox::question(
        this, tr("删除患者"),
        tr("确定删除患者「%1」吗？删除后无法恢复。").arg(patient.name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (button != QMessageBox::Yes)
        return;

    QString error;
    if (!PatientRepository::remove(patient.id, &error)) {
        QMessageBox::warning(this, tr("删除失败"), error);
        return;
    }

    reload();
    emit statusMessage(tr("已删除患者「%1」").arg(patient.name));
}

void PatientPage::updateHint()
{
    const int rows = m_model ? m_model->rowCount() : 0;
    if (rows == 0) {
        if (!keyword().isEmpty()) {
            m_hintLabel->setText(tr("未找到匹配的患者，请更换关键字"));
            m_hintLabel->setStyleSheet(QStringLiteral("color: #c5221f;"));
        } else {
            m_hintLabel->setText(tr("暂无患者记录"));
            m_hintLabel->setStyleSheet(QStringLiteral("color: #5f6368;"));
        }
        return;
    }

    m_hintLabel->setText(tr("共 %1 条记录").arg(rows));
    m_hintLabel->setStyleSheet(QStringLiteral("color: #5f6368;"));
}
