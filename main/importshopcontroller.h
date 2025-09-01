#ifndef IMPORTSHOPCONTROLLER_H
#define IMPORTSHOPCONTROLLER_H

#include <QObject>
#include <QString>
#include <QThread>
#include "myprogressdialog.h"

// 导入店铺工作线程
class ImportShopThread : public QThread
{
    Q_OBJECT
public:
    explicit ImportShopThread(QObject *parent = nullptr) : QThread(parent) {}

private:
    virtual void run() override;
    bool runInternal(QString& errorMessage);

signals:
    // 百分比，50表示50%
    void notifyProgress(int value);

    void notifyDone(bool success, QString errorMessage);

public:
    QString m_excelFilePath;

    bool m_cancel = false;
};

class ImportShopController : public QObject
{
    Q_OBJECT

public:
    explicit ImportShopController(QObject *parent = nullptr);

    void run();

signals:
    void runFinish();

private slots:
    void onNotifyProgress(int value);

    void onNotifyDone(bool success, QString errorMessage);

public:
    QWidget* m_parentWindow = nullptr;

    QString m_excelFilePath;

private:
    MyProgressDialog* m_progressDlg = nullptr;
};

#endif // IMPORTSHOPCONTROLLER_H
