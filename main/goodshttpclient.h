#pragma once

#include <QObject>
#include <QMap>
#include <QUrlQuery>
#include "Utility/SyncHttpClient.h"

class GoodsHttpClient : public SyncHttpClient
{
    Q_OBJECT

public:
    explicit GoodsHttpClient(QObject *parent = nullptr);

    // 商品管理
    bool getGoods(QJsonObject& searchCondition, QJsonObject& goodsListJsonObject);
    bool updateGoods(int goodsId, const QJsonObject& goodsDataJsonObject);
    bool setGoodsStdPrice(const QJsonObject& goodsDataJsonObject);

    // 导出商品相关
    bool createExportTask(QJsonObject& searchCondition, QString& taskId);
    bool getExportTask(const QString& taskId, QJsonObject& taskJsonObject);
    bool deleteExportTask(const QString& taskId);

    // 统计相关
    bool summarizeGoodsSpecific(QJsonObject& searchCondition, QJsonArray& goodsSpecificJsonArray);

private:
    bool getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode);

    QUrlQuery jsonObjectToUrlQuery(const QJsonObject &jsonObject, bool encode = true);

public:
    // 请求失败时，错误信息保存在这里
    QString m_lastError;
};
