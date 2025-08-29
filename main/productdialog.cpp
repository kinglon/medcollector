#include "productdialog.h"
#include "ui_productdialog.h"
#include "productmanager.h"
#include "uiutil.h"

ProductDialog::ProductDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ProductDialog)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint | Qt::WindowMinimizeButtonHint);
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);

    initCtrls();
    updateCtrls();
}

ProductDialog::~ProductDialog()
{
    delete ui;
}

void ProductDialog::initCtrls()
{
    QStringList platformList = ProductManager::getInstance()->m_platformList.keys();
    ui->comboBoxPlatformName->addItems(platformList);

    connect(ui->pushButtonCancel, &QPushButton::clicked, this, &QDialog::close);
    connect(ui->pushButtonOk, &QPushButton::clicked, this, &ProductDialog::onOkButton);
}

void ProductDialog::updateCtrls()
{
    if (!m_editMode)
    {
        // 添加时保留默认即可
        return;
    }

    ui->lineEditProductName->setText(m_productName);
    ui->comboBoxPlatformName->setCurrentText(m_platformJsonObject["name"].toString());

    int seconds = m_platformJsonObject["day_collect_time"].toInt();
    ui->timeEdit->setTime(QTime::fromMSecsSinceStartOfDay(seconds*1000));

    ui->checkBoxEnable->setChecked(m_platformJsonObject["enable"].toBool());

    ui->lineEditProductName->setEnabled(false);
    ui->comboBoxPlatformName->setEnabled(false);
}

void ProductDialog::onOkButton()
{
    m_productName = ui->lineEditProductName->text();
    if (m_productName.isEmpty())
    {
        UiUtil::showTip(QString::fromWCharArray(L"请填写产品"));
        return;
    }

    QString platformName = ui->comboBoxPlatformName->currentText();
    if (platformName.isEmpty())
    {
        UiUtil::showTip(QString::fromWCharArray(L"请选择平台"));
        return;
    }

    m_platformJsonObject = QJsonObject();
    m_platformJsonObject["name"] = platformName;
    m_platformJsonObject["day_collect_time"] = ui->timeEdit->time().msecsSinceStartOfDay()/1000;
    m_platformJsonObject["enable"] = ui->checkBoxEnable->isChecked();

    done(QDialog::Accepted);
}
