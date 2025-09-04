#include "productmanager.h"
#include <QFile>
#include <QDir>
#include "Utility/ImPath.h"
#include "Utility/ImCharset.h"
#include "Utility/LogMacro.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QDateTime>
#include "pathutil.h"

ProductManager::ProductManager()
{
    m_mutex = CreateMutex(nullptr, FALSE, L"Global\\YaoPin_Product_Mutex");
    if (m_mutex == NULL)
    {
        qCritical("failed to create mutex, error: %d", GetLastError());
    }

    m_platformList[QString::fromWCharArray(L"京东")] = PLATFORM_ID_JINGDONG;
    m_platformList[QString::fromWCharArray(L"淘宝")] = PLATFORM_ID_TAOBAO;
    m_platformList[QString::fromWCharArray(L"药师帮")] = PLATFORM_ID_YAOSHIBANG;

    load();
}

ProductManager* ProductManager::getInstance()
{
    static ProductManager* pInstance = new ProductManager();
	return pInstance;
}

void ProductManager::load()
{
    if (m_mutex == NULL)
    {
        return;
    }

    QString strConfFilePath = PathUtil::getCollectorPythonRootPath() + "configs\\product.json";
    QFile file(strConfFilePath);
    if (!file.exists())
    {
        return;
    }    

    if (WaitForSingleObject(m_mutex, 5000) != WAIT_OBJECT_0)
    {
        qCritical("failed to wait for mutex, error: %d", GetLastError());
        return;
    }

    if (file.open(QIODevice::ReadOnly))
    {
        QByteArray jsonData = file.readAll();
        file.close();

        QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonData);
        m_productJsonArray = jsonDocument.array();
    }

    ReleaseMutex(m_mutex);
}

void ProductManager::save()
{
    if (m_mutex == NULL)
    {
        return;
    }

    if (WaitForSingleObject(m_mutex, 5000) != WAIT_OBJECT_0)
    {
        qCritical("failed to wait for mutex, error: %d", GetLastError());
        return;
    }

    QJsonDocument jsonDocument(m_productJsonArray);
    QByteArray jsonData = jsonDocument.toJson(QJsonDocument::Indented);
    QString strConfFilePath = PathUtil::getCollectorPythonRootPath() + "configs\\product.json";
    QFile file(strConfFilePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        file.write(jsonData);
        file.close();
    }

    ReleaseMutex(m_mutex);
}

int ProductManager::getPlatformIdByName(const QString& name)
{
    if (m_platformList.contains(name))
    {
        return m_platformList[name];
    }

    return 0;
}

QString ProductManager::getPlatformNameById(int platformId)
{
    for (auto it=m_platformList.begin(); it!=m_platformList.end(); it++)
    {
        if (it.value() == platformId)
        {
            return it.key();
        }
    }
    return "";
}

void ProductManager::addProduct(const QString& productName, QJsonObject& platformJsonObject)
{
    QString platformName = platformJsonObject["name"].toString();
    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("product name or platform name is empty");
        return;
    }

    platformJsonObject["id"] = getPlatformIdByName(platformName);

    // 检查产品名是否已经存在
    bool productExist = false;
    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        if (m_productJsonArray[i].toObject()["name"] == productName)
        {
            productExist = true;
            break;
        }
    }

    // 产品名称不存在，直接添加
    if (!productExist)
    {
        // utc时间戳+随机数，生成产品id
        int productId = int(QDateTime::currentSecsSinceEpoch()+QRandomGenerator::global()->bounded(1, 10001));
        QJsonObject productJsonObject;
        productJsonObject["id"] = productId;
        productJsonObject["name"] = productName;

        QJsonArray platformJsonArray;
        platformJsonArray.append(platformJsonObject);
        productJsonObject["platform"] = platformJsonArray;

        m_productJsonArray.append(productJsonObject);
        save();
        return;
    }

    // 产品名称存在，平台不存在，直接添加
    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"] != productName)
        {
            continue;
        }

        QJsonArray platformJsonArray = productJsonObject["platform"].toArray();
        bool found = false;
        for (int j=0; j<platformJsonArray.size(); j++)
        {
            if (platformJsonArray[j].toObject()["name"] == platformName)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            platformJsonArray.append(platformJsonObject);
            productJsonObject["platform"] = platformJsonArray;
            m_productJsonArray.replace(i, productJsonObject);
            save();
        }

        break;
    }
}

void ProductManager::updateProduct(const QString& productName, QJsonObject& platformJsonObject)
{
    QString platformName = platformJsonObject["name"].toString();
    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("product name or platform name is empty");
        return;
    }

    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"] != productName)
        {
            continue;
        }

        QJsonArray platformJsonArray = productJsonObject["platform"].toArray();        
        for (int j=0; j<platformJsonArray.size(); j++)
        {
            QJsonObject oldPlatformJsonObject = platformJsonArray[j].toObject();
            if (oldPlatformJsonObject["name"] != platformName)
            {
                continue;
            }

            oldPlatformJsonObject["day_collect_time"] = platformJsonObject["day_collect_time"];
            oldPlatformJsonObject["enable"] = platformJsonObject["enable"];

            platformJsonArray.replace(j, oldPlatformJsonObject);
            productJsonObject["platform"] = platformJsonArray;
            m_productJsonArray.replace(i, productJsonObject);
            save();

            break;
        }

        break;
    }
}

void ProductManager::deleteProduct(const QString& productName, const QString& platformName)
{
    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("product name or platform name is empty");
        return;
    }

    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"] != productName)
        {
            continue;
        }

        QJsonArray platformJsonArray = productJsonObject["platform"].toArray();
        for (int j=0; j<platformJsonArray.size(); j++)
        {
            QJsonObject oldPlatformJsonObject = platformJsonArray[j].toObject();
            if (oldPlatformJsonObject["name"] != platformName)
            {
                continue;
            }

            platformJsonArray.removeAt(j);
            break;
        }

        if (platformJsonArray.isEmpty())
        {
            m_productJsonArray.removeAt(i);
        }
        else
        {
            productJsonObject["platform"] = platformJsonArray;
            m_productJsonArray.replace(i, productJsonObject);
        }

        save();

        break;
    }
}

QJsonArray ProductManager::getProductList(const QString& productName)
{
    if (productName.isEmpty())
    {
        return m_productJsonArray;
    }

    QJsonArray productJsonArray;
    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"].toString().contains(productName))
        {
            productJsonArray.append(productJsonObject);
        }
    }

    return productJsonArray;
}

QJsonObject ProductManager::getProduct(const QString& productName, const QString& platformName)
{
    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("product name or platform name is empty");
        return QJsonObject();
    }

    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"].toString() != productName)
        {
            continue;
        }

        QJsonArray platformJsonArray = productJsonObject["platform"].toArray();
        for (int j=0; j<platformJsonArray.size(); j++)
        {
            QJsonObject oldPlatformJsonObject = platformJsonArray[j].toObject();
            if (oldPlatformJsonObject["name"].toString() == platformName)
            {
                return oldPlatformJsonObject;
            }
        }

        break;
    }

    return QJsonObject();
}

int ProductManager::getProductId(const QString& productName)
{
    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["name"].toString() == productName)
        {
            return productJsonObject["id"].toInt();
        }
    }

    return 0;
}

QString ProductManager::getProductName(int productId)
{
    for (int i=0; i<m_productJsonArray.size(); i++)
    {
        QJsonObject productJsonObject = m_productJsonArray[i].toObject();
        if (productJsonObject["id"].toString() == productId)
        {
            return productJsonObject["name"].toString();
        }
    }

    return "";
}
