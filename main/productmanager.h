#pragma once

#include <QString>
#include <QVector>
#include <QMap>
#include <QJsonArray>
#include <QJsonObject>
#include <Windows.h>

class ProductManager
{
protected:
    ProductManager();

public:
    static ProductManager* getInstance();

    void addProduct(const QString& productName, QJsonObject& platformJsonObject);

    void updateProduct(const QString& productName, QJsonObject& platformJsonObject);

    void deleteProduct(const QString& productName, const QString& platformName);

    // 获取含productName的产品
    QJsonArray getProductList(const QString& productName);

    // 获取指定产品名称、指定平台的产品，返回platform对象
    QJsonObject getProduct(const QString& productName, const QString& platformName);

private:
    void load();

    void save();

    int getPlatformIdByName(const QString& name);

public:
    // 读写配置文件同步锁
    HANDLE m_mutex = NULL;

    QJsonArray m_productJsonArray;

    // 平台列表
    QMap<QString, int> m_platformList;
};
