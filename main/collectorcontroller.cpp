#include "collectorcontroller.h"
#include <QTimer>
#include <Windows.h>
#include <QProcess>
#include "Utility/ImPath.h"
#include <QFile>
#include "pathutil.h"

// 采集器命名互斥体
#define COLLECTOR_MUTEX_NAME L"YaoPin_Collector_SingleInstance_Mutex"

// 登录程序命名互斥体
#define LOGIN_MUTEX_NAME L"YaoPin_Login_SingleInstance_Mutex"

CollectorController::CollectorController(QObject *parent)
    : QObject{parent}
{    
    m_collectorRootPath = PathUtil::getCollectorPythonRootPath();
}

void CollectorController::run()
{
    // QTimer* timer = new QTimer(this);
    // connect(timer, &QTimer::timeout, this, &CollectorController::onTimer);
    // timer->start(30000);
    // onTimer();
}

bool CollectorController::login(const QString& platformName)
{
    if (m_collectorRootPath.isEmpty())
    {
        qCritical("the collector root path is empty");
        return false;
    }

    QString batPath = m_collectorRootPath + QString::fromWCharArray(L"%1登录.bat").arg(platformName);
    QProcess pythonProcess;
    return pythonProcess.startDetached(batPath);
}

void CollectorController::onTimer()
{
    if (!isCollectorRun())
    {
        startCollector();
    }
}

bool CollectorController::isCollectorRun()
{
    HANDLE mutex = OpenMutex(SYNCHRONIZE, FALSE, COLLECTOR_MUTEX_NAME);
    bool run = mutex != NULL;
    CloseHandle(mutex);
    return run;
}

bool CollectorController::isLoginRun()
{
    HANDLE mutex = OpenMutex(SYNCHRONIZE, FALSE, LOGIN_MUTEX_NAME);
    bool run = mutex != NULL;
    CloseHandle(mutex);
    return run;
}

bool CollectorController::startCollector()
{
    if (m_collectorRootPath.isEmpty())
    {
        qCritical("the collector root path is empty");
        return false;
    }

    QString batPath = m_collectorRootPath + QString::fromWCharArray(L"运行.bat");
    QProcess pythonProcess;
    bool success = pythonProcess.startDetached(batPath);
    if (success)
    {
        qInfo("successful to start collector");
    }
    else
    {
        qCritical("failed to start collector");
    }

    return success;
}
