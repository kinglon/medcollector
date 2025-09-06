#include "goodsdialog.h"
#include "ui_goodsdialog.h"

GoodsDialog::GoodsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::GoodsDialog)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint | Qt::WindowMinimizeButtonHint);
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);
}

GoodsDialog::~GoodsDialog()
{
    delete ui;
}

void GoodsDialog::initCtrl()
{
    ui->checkBoxNotify->setChecked(m_goodsDataJsonObject["notify"].toInt());
    ui->checkBoxZhengGai->setChecked(m_goodsDataJsonObject["zhenggai"].toInt());
    int zhengGaiAt = m_goodsDataJsonObject["zhenggai_at"].toInt();
    if (zhengGaiAt <= 0)
    {
        zhengGaiAt = QDateTime::currentSecsSinceEpoch();
    }
    ui->dateTimeEditZhengGai->setDateTime(QDateTime::fromSecsSinceEpoch(zhengGaiAt));

    connect(ui->pushButtonCancel, &QPushButton::clicked, this, &QDialog::close);
    connect(ui->pushButtonOk, &QPushButton::clicked, this, [this]() {
        m_goodsDataJsonObject = QJsonObject();
        m_goodsDataJsonObject["notify"] = ui->checkBoxNotify->isChecked()?1:0;
        m_goodsDataJsonObject["zhenggai"] = ui->checkBoxZhengGai->isChecked()?1:0;
        if (ui->checkBoxZhengGai->isChecked())
        {
            m_goodsDataJsonObject["zhenggai_at"] = ui->dateTimeEditZhengGai->dateTime().toSecsSinceEpoch();
        }
        else
        {
            m_goodsDataJsonObject["zhenggai_at"] = 0;
        }

        done(QDialog::Accepted);
    });
}
