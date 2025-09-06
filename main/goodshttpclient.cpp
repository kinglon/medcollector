#include "goodshttpclient.h"
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include "settingmanager.h"

GoodsHttpClient::GoodsHttpClient(QObject *parent)
    : SyncHttpClient{parent}
{

}

bool GoodsHttpClient::getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode)
{
    if (reply->error() != QNetworkReply::NoError)
    {
        qCritical("failed to send request, error: %d", reply->error());
        m_lastError = QString::fromWCharArray(L"发送请求失败，错误码：%d", reply->error());
        return false;
    }

    QByteArray data = reply->readAll();
    QJsonDocument jsonDocument = QJsonDocument::fromJson(data);
    if (jsonDocument.isNull() || jsonDocument.isEmpty())
    {
        qCritical("response data is not valid json");
        m_lastError = QString::fromWCharArray(L"解析数据失败");
        return false;
    }

    QJsonObject root = jsonDocument.object();
    errorCode = root["code"].toInt();
    if (errorCode == 200)
    {
        if (root.contains("data"))
        {
            dataObj = root["data"].toObject();
        }
        return true;
    }
    else
    {
        m_lastError = root["message"].toString();
        qCritical("response error: %s", m_lastError.toStdString().c_str());
        return false;
    }
}

bool GoodsHttpClient::createExportTask(QJsonObject& searchCondition, QString& taskId)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/goodses/export/"));

    addCommonHeader(request);

    QByteArray requestData = QJsonDocument(searchCondition).toJson();
    QNetworkReply* reply = m_networkAccessManager.post(request, requestData);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    if (success)
    {
        taskId = dataJsonObject["task_id"].toString();
    }

    return success;
}

bool GoodsHttpClient::deleteExportTask(const QString& taskId)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/goodses/export/" + taskId + "/"));

    addCommonHeader(request);

    QNetworkReply* reply = m_networkAccessManager.deleteResource(request);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    return success;
}

bool GoodsHttpClient::getExportTask(const QString& taskId, QJsonObject& taskJsonObject)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/goodses/export/" + taskId + "/"));


    addCommonHeader(request);

    QNetworkReply* reply = m_networkAccessManager.get(request);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    if (success)
    {
        taskJsonObject = dataJsonObject;
    }

    return success;
}

QUrlQuery GoodsHttpClient::jsonObjectToUrlQuery(const QJsonObject &jsonObject, bool encode)
{
    QUrlQuery query;

    for (auto it = jsonObject.begin(); it != jsonObject.end(); ++it) {
        const QString key = encode ? QUrl::toPercentEncoding(it.key()) : it.key();
        QString valueStr;
        const QJsonValue value = it.value();

        if (value.isString()) {
            valueStr = encode ? QUrl::toPercentEncoding(value.toString()) : value.toString();
        } else if (value.isDouble()) {
            valueStr = QString::number(value.toInt());
        } else if (value.isBool()) {
            valueStr = value.toBool() ? "true" : "false";
        }

        query.addQueryItem(key, valueStr);
    }

    return query;
}

bool GoodsHttpClient::getGoods(QJsonObject& searchCondition, QJsonObject& goodsListJsonObject)
{
    QNetworkRequest request;
    QUrlQuery query = jsonObjectToUrlQuery(searchCondition);
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/goodses/?"+query.toString()));

    addCommonHeader(request);

    QNetworkReply* reply = m_networkAccessManager.get(request);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    if (success)
    {
        goodsListJsonObject = dataJsonObject;
    }

    return success;
}

bool GoodsHttpClient::updateGoods(int goodsId, const QJsonObject& goodsDataJsonObject)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+QString("/app/v1/goodses/%1/").arg(goodsId)));

    addCommonHeader(request);

    QByteArray requestData = QJsonDocument(goodsDataJsonObject).toJson();
    QNetworkReply* reply = m_networkAccessManager.put(request, requestData);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    return success;
}

bool GoodsHttpClient::setGoodsStdPrice(const QJsonObject& goodsDataJsonObject)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+QString("/app/v1/goodses/set_std_price/")));

    addCommonHeader(request);

    QByteArray requestData = QJsonDocument(goodsDataJsonObject).toJson();
    QNetworkReply* reply = m_networkAccessManager.post(request, requestData);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    return success;
}

bool GoodsHttpClient::summarizeGoodsSpecific(QJsonObject& searchCondition, QJsonArray& goodsSpecificJsonArray)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/goodses/summary/product_specific/"));

    addCommonHeader(request);

    QByteArray requestData = QJsonDocument(searchCondition).toJson();
    QNetworkReply* reply = m_networkAccessManager.post(request, requestData);

    waitForResponse();

    QJsonObject dataJsonObject;
    int errorCode = 200;
    bool success = getDataObject(reply, dataJsonObject, errorCode);

    reply->deleteLater();

    if (success)
    {
        goodsSpecificJsonArray = dataJsonObject["list"].toArray();
    }

    return success;
}
