#include "gettextdialog.h"
#include "ui_gettextdialog.h"

GetTextDialog::GetTextDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::GetTextDialog)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint | Qt::WindowMinimizeButtonHint);
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);
}

GetTextDialog::~GetTextDialog()
{
    delete ui;
}

void GetTextDialog::initCtrl()
{
    ui->label->setText(m_name);

    connect(ui->pushButtonCancel, &QPushButton::clicked, this, &QDialog::close);
    connect(ui->pushButtonOk, &QPushButton::clicked, this, [this]() {
        m_value = ui->lineEdit->text();
        done(QDialog::Accepted);
    });
}
