#include "replacedialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent)
    , m_searchEdit(new QLineEdit(this))
    , m_replaceEdit(new QLineEdit(this))
    , m_caseCheckBox(new QCheckBox(tr("区分大小写"), this))
{
    setWindowTitle(tr("替换"));
    setMinimumWidth(380);

    auto *layout = new QVBoxLayout(this);

    auto *form = new QFormLayout;
    form->addRow(tr("查找内容："), m_searchEdit);
    form->addRow(tr("替换为："), m_replaceEdit);
    layout->addLayout(form);

    layout->addWidget(m_caseCheckBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    QPushButton *replaceButton = buttons->addButton(tr("替换"), QDialogButtonBox::ActionRole);
    QPushButton *replaceAllButton = buttons->addButton(tr("全部替换"),
                                                       QDialogButtonBox::ActionRole);
    layout->addWidget(buttons);

    connect(replaceButton, &QPushButton::clicked, this, &ReplaceDialog::replaceRequested);
    connect(replaceAllButton, &QPushButton::clicked, this, &ReplaceDialog::replaceAllRequested);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &ReplaceDialog::replaceRequested);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
}

QString ReplaceDialog::searchText() const
{
    return m_searchEdit->text();
}

QString ReplaceDialog::replaceText() const
{
    return m_replaceEdit->text();
}

bool ReplaceDialog::caseSensitive() const
{
    return m_caseCheckBox->isChecked();
}

void ReplaceDialog::setSearchText(const QString &text)
{
    m_searchEdit->setText(text);
    m_searchEdit->selectAll();
}
