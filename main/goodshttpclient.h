#pragma once

#include <QObject>
#include <QMap>
#include "Utility/SyncHttpClient.h"

class GoodsHttpClient : public SyncHttpClient
{
    Q_OBJECT

public:
    explicit GoodsHttpClient(QObject *parent = nullptr);

    bool createExportTask(QJsonObject& searchCondition, QString& taskId);

    bool getExportTask(const QString& taskId, QJsonObject& taskJsonObject);

    bool deleteExportTask(const QString& taskId);

private:
    bool getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode);

public:
    // 请求失败时，错误信息保存在这里
    QString m_lastError;
};
