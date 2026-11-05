#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>

class QCheckBox;
class QLineEdit;

class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(QWidget *parent = nullptr);

    QString searchText() const;
    bool caseSensitive() const;
    void setSearchText(const QString &text);

signals:
    void findRequested();

private:
    QLineEdit *m_searchEdit;
    QCheckBox *m_caseCheckBox;
};

#endif // FINDDIALOG_H
