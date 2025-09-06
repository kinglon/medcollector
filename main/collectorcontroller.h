#ifndef COLLECTORCONTROLLER_H
#define COLLECTORCONTROLLER_H

#include <QObject>
#include <QString>

class CollectorController : public QObject
{
    Q_OBJECT

public:
    explicit CollectorController(QObject *parent = nullptr);

    void run();

    bool login(const QString& platformName);

    bool startCollector();

    // 检查采集器是否运行
    bool isCollectorRun();

    // 检查登录程序是否运行
    bool isLoginRun();

private slots:
    void onTimer();

private:
    QString m_collectorRootPath;
};

#endif // COLLECTORCONTROLLER_H
