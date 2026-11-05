#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H

#include <QDialog>

class QCheckBox;
class QLineEdit;

class ReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReplaceDialog(QWidget *parent = nullptr);

    QString searchText() const;
    QString replaceText() const;
    bool caseSensitive() const;
    void setSearchText(const QString &text);

signals:
    void replaceRequested();
    void replaceAllRequested();

private:
    QLineEdit *m_searchEdit;
    QLineEdit *m_replaceEdit;
    QCheckBox *m_caseCheckBox;
};

#endif // REPLACEDIALOG_H
