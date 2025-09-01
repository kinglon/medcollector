#include "exportgoodscontroller.h"
#include "uiutil.h"
#include "goodshttpclient.h"
#include "filehttpclient.h"
#include <Windows.h>
#include <QDir>

void ExportGoodsThread::run()
{
    QString errorMessage;
    bool success = runInternal(errorMessage);
    if (!m_cancel)
    {
        emit notifyDone(success, errorMessage);
    }
}

bool ExportGoodsThread::runInternal(QString& errorMessage)
{
    int retryCount = 3;

    // 创建导出商品任务
    emit notifyProgress(2, QString::fromWCharArray(L"创建导出商品任务"));
    GoodsHttpClient goodsHttpClient;
    bool success = false;
    QString taskId;
    for (int i=1; i<=retryCount && !m_cancel; i++)
    {
        success = goodsHttpClient.createExportTask(m_searchConditionJsonObject, taskId);
        if (success)
        {
            break;
        }
        else
        {
            QThread::sleep(1);
        }
    }
    if (m_cancel || !success)
    {
        errorMessage = QString::fromWCharArray(L"创建导出商品任务失败");
        return false;
    }

    // 查看导出进度
    emit notifyProgress(10, QString::fromWCharArray(L"保存商品数据到Excel表格文件"));
    int currentProgress = 0;
    qint64 lastTime = GetTickCount64();
    QString excelFileName;
    while (!m_cancel)
    {
        QThread::sleep(1);

        if (GetTickCount64() - lastTime >= 30000)
        {
            errorMessage = QString::fromWCharArray(L"等待超时");
            return false;
        }

        QJsonObject taskJsonObject;
        if (goodsHttpClient.getExportTask(taskId, taskJsonObject))
        {
            bool finish = taskJsonObject["finish"].toBool();
            bool taskSuccess = taskJsonObject["success"].toBool();
            if (finish)
            {
                if (taskSuccess)
                {
                    excelFileName = taskJsonObject["file_name"].toString();
                    break;
                }
                else
                {
                    qCritical("failed to export goods, error: %s", taskJsonObject["error"].toString().toStdString().c_str());
                    errorMessage = QString::fromWCharArray(L"保存商品数据到Excel表格文件失败");
                    return false;
                }
            }
            else
            {
                int progress = taskJsonObject["progress"].toInt();
                if (progress > currentProgress)
                {
                    currentProgress = progress;
                    lastTime = GetTickCount64();
                    int realProgress = 10 + progress/100.0f*70; // 这个阶段总进度为70
                    emit notifyProgress(realProgress, QString::fromWCharArray(L"保存商品数据到Excel表格文件"));
                }
            }
        }
    }

    if (m_cancel)
    {
        return false;
    }

    // 下载Excel表格文件
    emit notifyProgress(80, QString::fromWCharArray(L"下载Excel表格文件"));
    FileHttpClient fileHttpClient;
    success = false;
    for (int i=1; i<=retryCount && !m_cancel; i++)
    {
        success = fileHttpClient.downloadFile(excelFileName, m_saveFilePath);
        if (success)
        {
            break;
        }
        else
        {
            QThread::sleep(1);
        }
    }

    // 删除任务
    goodsHttpClient.deleteExportTask(taskId);

    if (!success)
    {
        errorMessage = QString::fromWCharArray(L"下载Excel表格文件失败");
        return false;
    }

    return true;
}

ExportGoodsController::ExportGoodsController(QObject *parent)
    : QObject{parent}
{

}

void ExportGoodsController::run()
{
    // 启动工作线程
    ExportGoodsThread* thread = new ExportGoodsThread();
    thread->m_saveFilePath = getSaveFilePath();
    thread->m_searchConditionJsonObject = m_searchConditionJsonObject;
    connect(thread, &ExportGoodsThread::notifyProgress, this, &ExportGoodsController::onNotifyProgress);
    connect(thread, &ExportGoodsThread::notifyDone, this, &ExportGoodsController::onNotifyDone);
    connect(thread, &ExportGoodsThread::finished, thread, &ExportGoodsThread::deleteLater);
    thread->start();

    // 显示进度窗口
    m_progressDlg = new MyProgressDialog(QString::fromWCharArray(L""),
                                         QString::fromWCharArray(L"取消"), 0, 100, m_parentWindow);
    m_progressDlg->setWindowTitle(QString::fromWCharArray(L"导出商品"));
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

void ExportGoodsController::onNotifyProgress(int value, QString workingContent)
{
    if (m_progressDlg)
    {        
        m_progressDlg->setLabelText(workingContent);
        m_progressDlg->setValue(value);
    }
}

void ExportGoodsController::onNotifyDone(bool success, QString errorMessage)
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
        UiUtil::showTip(QString::fromWCharArray(L"导出成功"));
    }

    m_progressDlg->close();
}

QString ExportGoodsController::getSaveFilePath()
{
    QDir saveDir(m_savePath);
    QString fileName = m_productName + "_" + m_platformName + "_" + QDateTime::currentDateTime().toString("yyyyMMdd");
    QString saveFilePath = saveDir.filePath(fileName + ".xlsx");
    if (!QFile(saveFilePath).exists())
    {
        return saveFilePath;
    }

    for (int i=1; i<1000; i++)
    {
        saveFilePath = saveDir.filePath(fileName + QString("(%1)").arg(i) + ".xlsx");
        if (!QFile(saveFilePath).exists())
        {
            break;
        }
    }

    return saveFilePath;
}
