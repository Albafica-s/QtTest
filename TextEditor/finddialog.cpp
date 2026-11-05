#include "finddialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent)
    , m_searchEdit(new QLineEdit(this))
    , m_caseCheckBox(new QCheckBox(tr("区分大小写"), this))
{
    setWindowTitle(tr("查找"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);

    auto *form = new QHBoxLayout;
    form->addWidget(new QLabel(tr("查找内容："), this));
    form->addWidget(m_searchEdit, 1);
    layout->addLayout(form);

    layout->addWidget(m_caseCheckBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    QPushButton *findButton = buttons->addButton(tr("查找下一个"), QDialogButtonBox::ActionRole);
    layout->addWidget(buttons);

    connect(findButton, &QPushButton::clicked, this, &FindDialog::findRequested);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &FindDialog::findRequested);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
}

QString FindDialog::searchText() const
{
    return m_searchEdit->text();
}

bool FindDialog::caseSensitive() const
{
    return m_caseCheckBox->isChecked();
}

void FindDialog::setSearchText(const QString &text)
{
    m_searchEdit->setText(text);
    m_searchEdit->selectAll();
}
