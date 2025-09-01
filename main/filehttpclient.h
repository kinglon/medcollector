#pragma once

#include <QObject>
#include "Utility/SyncHttpClient.h"

class FileHttpClient : public SyncHttpClient
{
    Q_OBJECT

public:
    explicit FileHttpClient(QObject *parent = nullptr);

    bool downloadFile(const QString& filename, const QString& saveFilePath);

private:
    bool getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode);

    bool downloadFileInternal(QNetworkReply *reply, const QString& saveFilePath);

public:
    // 请求失败时，错误信息保存在这里
    QString m_lastError;
};
