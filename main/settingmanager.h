#pragma once

#include <QString>
#include <QVector>
#include <QJsonObject>

class SettingManager
{
protected:
    SettingManager();

public:
    static SettingManager* getInstance();

    QString getDefaultPassword();

    void save();

private:
    void load();
    void load2(); // 从data目录加载覆盖配置

public:
    int m_logLevel = 2;  // info

    QString m_host;

    QString m_passwordMd5;

    QJsonObject m_settingJsonObject;
};
