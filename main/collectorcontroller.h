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

private slots:
    void onTimer();

private:
    bool isCollectorRun();

private:
    QString m_collectorRootPath;
};

#endif // COLLECTORCONTROLLER_H
