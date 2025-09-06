#include "settingdialog.h"
#include "ui_settingdialog.h"
#include "settingmanager.h"
#include "uiutil.h"

SettingDialog::SettingDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SettingDialog)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint | Qt::WindowMinimizeButtonHint);
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);

    initCtrl();
}

SettingDialog::~SettingDialog()
{
    delete ui;
}

void SettingDialog::initCtrl()
{
    const QJsonObject& settingJsonObject = SettingManager::getInstance()->m_settingJsonObject;
    ui->lineEditCollectorCount->setText(QString::number(settingJsonObject["collector_count"].toInt()));
    ui->lineEditJingDongCount->setText(QString::number(settingJsonObject["jingdong_count"].toInt()));
    ui->lineEditTaoBaoCount->setText(QString::number(settingJsonObject["taobao_count"].toInt()));
    ui->lineEditYaoShiBangCount->setText(QString::number(settingJsonObject["yaoshibang_count"].toInt()));

    connect(ui->pushButtonCancel, &QPushButton::clicked, this, &QDialog::close);
    connect(ui->pushButtonOk, &QPushButton::clicked, this, [this]() {
        int collectorCount = ui->lineEditCollectorCount->text().toInt();
        int jingDongCount = ui->lineEditJingDongCount->text().toInt();
        int taoBaoCount = ui->lineEditTaoBaoCount->text().toInt();
        int yaoShiBangCount = ui->lineEditYaoShiBangCount->text().toInt();
        if (collectorCount <= 0 || jingDongCount <= 0 || taoBaoCount <= 0 || yaoShiBangCount <= 0)
        {
            UiUtil::showTip(QString::fromWCharArray(L"输入不是有效数字"));
            return;
        }

        if (m_collectorController == nullptr)
        {
            return;
        }

        if (m_collectorController->isCollectorRun())
        {
            UiUtil::showTip(QString::fromWCharArray(L"请结束采集器"));
            return;
        }

        SettingManager::getInstance()->m_settingJsonObject["collector_count"] = collectorCount;
        SettingManager::getInstance()->m_settingJsonObject["jingdong_count"] = jingDongCount;
        SettingManager::getInstance()->m_settingJsonObject["taobao_count"] = taoBaoCount;
        SettingManager::getInstance()->m_settingJsonObject["yaoshibang_count"] = yaoShiBangCount;
        SettingManager::getInstance()->save();

        done(QDialog::Accepted);
    });
}
