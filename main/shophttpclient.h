#pragma once

#include <QObject>
#include "Utility/SyncHttpClient.h"

class ShopHttpClient : public SyncHttpClient
{
    Q_OBJECT

public:
    explicit ShopHttpClient(QObject *parent = nullptr);

    bool createShop(const QString& name, const QString& zhuti, const QString& province);

private:
    bool getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode);

public:
    // 请求失败时，错误信息保存在这里
    QString m_lastError;
};
