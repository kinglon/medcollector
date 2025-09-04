#pragma once

#include <QString>
#include <QVector>
#include <QMap>
#include <QJsonArray>
#include <QJsonObject>
#include <Windows.h>

// 平台ID值
#define PLATFORM_ID_JINGDONG    1
#define PLATFORM_ID_TAOBAO      2
#define PLATFORM_ID_YAOSHIBANG  3

class ProductManager
{
protected:
    ProductManager();

public:
    static ProductManager* getInstance();

    void load();

    void addProduct(const QString& productName, QJsonObject& platformJsonObject);

    void updateProduct(const QString& productName, QJsonObject& platformJsonObject);

    void deleteProduct(const QString& productName, const QString& platformName);

    // 获取含productName的产品
    QJsonArray getProductList(const QString& productName);

    // 获取指定产品名称、指定平台的产品，返回platform对象
    QJsonObject getProduct(const QString& productName, const QString& platformName);

    // 获取产品ID，找不到返回0
    int getProductId(const QString& productName);
    QString getProductName(int productId);

    // 获取平台ID，找不到返回0
    int getPlatformIdByName(const QString& name);    
    // 获取平台名称
    QString getPlatformNameById(int platformId);

private:
    void save();

public:
    // 读写配置文件同步锁
    HANDLE m_mutex = NULL;

    QJsonArray m_productJsonArray;

    // 平台列表
    QMap<QString, int> m_platformList;
};
