#include "importshopcontroller.h"
#include "uiutil.h"
#include "xlsxdocument.h"
#include "xlsxworkbook.h"
#include "shophttpclient.h"

using namespace QXlsx;

void ImportShopThread::run()
{
    QString errorMessage;
    bool success = runInternal(errorMessage);
    if (!m_cancel)
    {
        emit notifyDone(success, errorMessage);
    }
}

bool ImportShopThread::runInternal(QString& errorMessage)
{
    // 加载表格数据
    Document xlsx(m_excelFilePath);
    if (!xlsx.load())
    {
        errorMessage = QString::fromWCharArray(L"加载表格数据失败");
        return false;
    }

    // 解析表格数据
    QVector<QVector<QString>> shopList;
    CellRange range = xlsx.dimension();
    const int columnCount = 3;
    for (int row=2; row <= range.lastRow() && !m_cancel; row++)
    {
        bool blankRow = true;
        QVector<QString> rowContents;
        for (int column=1; column <= columnCount; column++)
        {
            QString cellValue;
            Cell* cell = xlsx.cellAt(row, column);
            if (cell)
            {
                QVariant rawValue = cell->value();
                QString value = rawValue.toString();
                if (rawValue.type() != QVariant::String)
                {
                    value = cell->readValue().toString();
                }
                cellValue = value;
            }

            if (!cellValue.isEmpty())
            {
                blankRow = false;
                rowContents.push_back(cellValue);
            }
        }

        if (blankRow)
        {
            // 遇到空行，直接结束
            break;
        }

        if (rowContents.size() == columnCount)
        {
            shopList.push_back(rowContents);
        }
    }

    if (m_cancel)
    {
        return false;
    }

    // 逐个导入到数据库
    ShopHttpClient httpClient;
    for (int i=0; i<shopList.size() && !m_cancel; i++)
    {
        bool success = false;
        for (int retry=1; retry<=3 && !m_cancel; retry++)
        {
            success = httpClient.createShop(shopList[i][0], shopList[i][1], shopList[i][2]);
            if (success)
            {
                break;
            }
            else
            {
                QThread::sleep(1);
            }
        }

        if (!success)
        {
            errorMessage = QString::fromWCharArray(L"导入数据库失败");
            return false;
        }

        int progress = int((i+1)*1.0f/shopList.size()*100);
        emit notifyProgress(progress);
    }

    if (m_cancel)
    {
        return false;
    }

    return true;
}

ImportShopController::ImportShopController(QObject *parent)
    : QObject{parent}
{

}

void ImportShopController::run()
{
    // 启动工作线程
    ImportShopThread* thread = new ImportShopThread();
    thread->m_excelFilePath = m_excelFilePath;
    connect(thread, &ImportShopThread::notifyProgress, this, &ImportShopController::onNotifyProgress);
    connect(thread, &ImportShopThread::notifyDone, this, &ImportShopController::onNotifyDone);
    connect(thread, &ImportShopThread::finished, thread, &ImportShopThread::deleteLater);
    thread->start();

    // 显示进度窗口
    m_progressDlg = new MyProgressDialog(QString::fromWCharArray(L"加载表格"),
                                         QString::fromWCharArray(L"取消"), 0, 100, m_parentWindow);
    m_progressDlg->setWindowTitle(QString::fromWCharArray(L"导入店铺"));
    connect(m_progressDlg, &MyProgressDialog::canceled, this, [this, thread]() {
        thread->m_cancel = true;
        m_progressDlg->close();
    });
    m_progressDlg->setCanClose();
    m_progressDlg->exec();
    m_progressDlg->deleteLater();
    m_progressDlg = nullptr;

    emit runFinish();
}

void ImportShopController::onNotifyProgress(int value)
{
    if (m_progressDlg)
    {
        m_progressDlg->setLabelText(QString::fromWCharArray(L"导入店铺"));
        m_progressDlg->setValue(value);
    }
}

void ImportShopController::onNotifyDone(bool success, QString errorMessage)
{
    if (m_progressDlg == nullptr)
    {
        return;
    }

    if (!success)
    {
        UiUtil::showTip(errorMessage);
    }
    else
    {
        m_progressDlg->setValue(100);
        UiUtil::showTip(QString::fromWCharArray(L"导入成功"));
    }

    m_progressDlg->close();
}
