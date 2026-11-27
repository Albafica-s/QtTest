#include "homepage.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QPushButton *createEntryButton(const QString &text, const QString &objectName, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(objectName);
    button->setMinimumSize(170, 120);
    button->setMaximumSize(200, 140);
    QFont font = button->font();
    font.setPointSize(font.pointSize() + 3);
    button->setFont(font);
    return button;
}

} // namespace

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
    , m_userLabel(new QLabel(this))
{
    m_userLabel->setObjectName(QStringLiteral("currentUserLabel"));

    auto *logoutButton = new QPushButton(tr("退出登录"), this);
    logoutButton->setObjectName(QStringLiteral("logoutButton"));
    logoutButton->setFlat(true);

    auto *topRow = new QHBoxLayout;
    topRow->addWidget(m_userLabel);
    topRow->addStretch();
    topRow->addWidget(logoutButton);

    auto *title = new QLabel(tr("欢迎使用诊疗测试系统"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 10);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *departmentButton = createEntryButton(tr("科室管理"), QStringLiteral("departmentButton"), this);
    auto *doctorButton = createEntryButton(tr("医生管理"), QStringLiteral("doctorButton"), this);
    auto *patientButton = createEntryButton(tr("患者管理"), QStringLiteral("patientButton"), this);

    departmentButton->setEnabled(false);
    doctorButton->setEnabled(false);
    departmentButton->setToolTip(tr("选做功能，本次实验未实现"));
    doctorButton->setToolTip(tr("选做功能，本次实验未实现"));

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(40);
    buttonRow->addStretch();
    buttonRow->addWidget(departmentButton);
    buttonRow->addWidget(doctorButton);
    buttonRow->addWidget(patientButton);
    buttonRow->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 18, 24, 24);
    layout->addLayout(topRow);
    layout->addSpacing(60);
    layout->addWidget(title);
    layout->addStretch(1);
    layout->addLayout(buttonRow);
    layout->addStretch(2);

    connect(patientButton, &QPushButton::clicked,
            this, &HomePage::patientManagementRequested);
    connect(logoutButton, &QPushButton::clicked, this, &HomePage::logoutRequested);
}

void HomePage::setUser(const QString &fullName)
{
    m_userLabel->setText(tr("当前用户：%1").arg(fullName));
}
