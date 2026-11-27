#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

class QLabel;

// 欢迎页：三个功能入口，科室与医生管理为选做，此处保留入口但不可用。
class HomePage : public QWidget
{
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

    void setUser(const QString &fullName);

signals:
    void patientManagementRequested();
    void logoutRequested();

private:
    QLabel *m_userLabel;
};

#endif // HOMEPAGE_H
