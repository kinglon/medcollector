#ifndef PRODUCTDIALOG_H
#define PRODUCTDIALOG_H

#include <QDialog>
#include <QJsonObject>

namespace Ui {
class ProductDialog;
}

class ProductDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ProductDialog(QWidget *parent = nullptr);
    ~ProductDialog();

public:
    // 只调一次
    void initCtrls();

    // 更新控件
    void updateCtrls();

private slots:
    void onOkButton();

private:
    Ui::ProductDialog *ui;

public:
    // 标志是添加，还是编辑
    bool m_editMode = false;

    QString m_productName;

    QJsonObject m_platformJsonObject;
};

#endif // PRODUCTDIALOG_H
