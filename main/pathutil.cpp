#include "pathutil.h"
#include "Utility/ImPath.h"
#include <QFile>

QString PathUtil::getCollectorPythonRootPath()
{
    static QString collectorRootPath;
    if (!collectorRootPath.isEmpty())
    {
        return collectorRootPath;
    }

    // 获取采集器python脚本的目录
    collectorRootPath = QString::fromStdWString(CImPath::GetSoftInstallPath() + L"python\\");
    if (!QFile(collectorRootPath + "main.py").exists())
    {
        collectorRootPath = QString::fromStdWString(CImPath::GetSoftInstallPath() + L"..\\..\\..\\..\\python\\");
        if (!QFile(collectorRootPath + "main.py").exists())
        {
            qCritical("failed to get the collector root path");
            collectorRootPath = "";
        }
    }

    return collectorRootPath;
}
