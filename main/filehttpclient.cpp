#include "filehttpclient.h"
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include "settingmanager.h"

FileHttpClient::FileHttpClient(QObject *parent)
    : SyncHttpClient{parent}
{

}

bool FileHttpClient::getDataObject(QNetworkReply *reply, QJsonObject& dataObj, int& errorCode)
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

bool FileHttpClient::downloadFile(const QString& filename, const QString& saveFilePath)
{
    QNetworkRequest request;
    request.setUrl(QUrl(SettingManager::getInstance()->m_host+"/app/v1/files/download/"));

    addCommonHeader(request);

    QJsonObject body;
    body["file_name"] = filename;

    QByteArray requestData = QJsonDocument(body).toJson();
    int oldTimeOut = m_networkAccessManager.transferTimeout();
    m_networkAccessManager.setTransferTimeout(180*1000);
    QNetworkReply* reply = m_networkAccessManager.post(request, requestData);

    waitForResponse();

    m_networkAccessManager.setTransferTimeout(oldTimeOut);

    bool success = downloadFileInternal(reply, saveFilePath);

    reply->deleteLater();

    return success;
}

bool FileHttpClient::downloadFileInternal(QNetworkReply *reply, const QString& saveFilePath)
{
    if (reply->error() != QNetworkReply::NoError)
    {
        qCritical("failed to send request, error: %d", reply->error());
        return false;
    }

    QByteArray data;
    if (!getData(reply, data))
    {
        return false;
    }

    QFile file(saveFilePath);
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(data);
        file.close();
        return true;
    }
    else
    {
        qCritical("failed to open file to write: %s", saveFilePath.toStdString().c_str());
        return false;
    }
}
