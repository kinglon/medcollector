#ifndef PATHUTIL_H
#define PATHUTIL_H

#include <QString>

class PathUtil
{
public:
    // 获取采集器python脚本根目录，尾部带后斜杠
    static QString getCollectorPythonRootPath();
};

#endif // PATHUTIL_H
