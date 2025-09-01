#pragma once

#include <QObject>
#include <QString>
#include <QThread>
#include <QJsonObject>
#include "myprogressdialog.h"

// 导入店铺工作线程
class ExportGoodsThread : public QThread
{
    Q_OBJECT
public:
    explicit ExportGoodsThread(QObject *parent = nullptr) : QThread(parent) {}

private:
    virtual void run() override;
    bool runInternal(QString& errorMessage);

signals:
    // 百分比，50表示50%
    void notifyProgress(int value, QString workingContent);

    void notifyDone(bool success, QString errorMessage);

public:
    QString m_saveFilePath;

    QJsonObject m_searchConditionJsonObject;

    bool m_cancel = false;
};

class ExportGoodsController : public QObject
{
    Q_OBJECT

public:
    explicit ExportGoodsController(QObject *parent = nullptr);

    void run();

signals:
    void runFinish();

private slots:
    void onNotifyProgress(int value, QString workingContent);

    void onNotifyDone(bool success, QString errorMessage);

private:
    QString getSaveFilePath();

public:
    QWidget* m_parentWindow = nullptr;

    QString m_savePath;

    QString m_productName;

    QString m_platformName;

    QJsonObject m_searchConditionJsonObject;

private:
    MyProgressDialog* m_progressDlg = nullptr;
};
