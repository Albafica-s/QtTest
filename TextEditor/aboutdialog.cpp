#include "aboutdialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QLabel>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("关于"));

    auto *layout = new QVBoxLayout(this);

    auto *title = new QLabel(tr("简单文本编辑器"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    title->setFont(titleFont);

    auto *version = new QLabel(tr("版本 1.0"), this);
    auto *description = new QLabel(
        tr("Qt 应用程序开发 实验二\n"
           "支持文件读写、撤销重做、查找替换、字体与行号设置。"),
        this);

    layout->addWidget(title);
    layout->addWidget(version);
    layout->addSpacing(8);
    layout->addWidget(description);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
}
