#include "settingmanager.h"
#include <QFile>
#include "Utility/ImPath.h"
#include "Utility/ImCharset.h"
#include "Utility/LogMacro.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

SettingManager::SettingManager()
{
    load();
    load2();
}

SettingManager* SettingManager::getInstance()
{
    static SettingManager* pInstance = new SettingManager();
	return pInstance;
}

void SettingManager::load()
{
    std::wstring strConfFilePath = CImPath::GetConfPath() + L"configs.json";    
    QFile file(QString::fromStdWString(strConfFilePath));
    if (!file.exists())
    {
        return;
    }

    if (!file.open(QIODevice::ReadOnly))
    {
        LOG_ERROR(L"failed to open the basic configure file : %s", strConfFilePath.c_str());
        return;
    }
    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonData);
    m_settingJsonObject = jsonDocument.object();

    m_logLevel = m_settingJsonObject["log_level"].toInt();
    m_host = m_settingJsonObject["host"].toString();
    m_passwordMd5 = m_settingJsonObject["md"].toString();
}

void SettingManager::load2()
{
    std::wstring strConfFilePath = CImPath::GetDataPath() + L"configs.json";
    QFile file(QString::fromStdWString(strConfFilePath));
    if (!file.exists())
    {
        return;
    }

    if (!file.open(QIODevice::ReadOnly))
    {
        LOG_ERROR(L"failed to open the basic configure file2 : %s", strConfFilePath.c_str());
        return;
    }
    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonData);
    QJsonObject root = jsonDocument.object();
    for (auto it=root.begin(); it!=root.end(); it++)
    {
        m_settingJsonObject[it.key()] = it.value();
    }
}

void SettingManager::save()
{
    m_settingJsonObject["log_level"] = m_logLevel;
    m_settingJsonObject["host"] = m_host;
    m_settingJsonObject["md"] = m_passwordMd5;

    QJsonDocument jsonDocument(m_settingJsonObject);
    QByteArray jsonData = jsonDocument.toJson(QJsonDocument::Indented);
    std::wstring strConfFilePath = CImPath::GetDataPath() + L"configs.json";
    QFile file(QString::fromStdWString(strConfFilePath));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        qCritical("failed to save setting");
        return;
    }
    file.write(jsonData);
    file.close();
}

QString SettingManager::getDefaultPassword()
{
    // 默认：jeric
    QString password;
    password.append((char)('h'+2));
    password.append((char)('g'-2));
    password.append((char)('r'));
    password.append((char)('l'-3));
    password.append((char)('b'+1));
    return password;
}
