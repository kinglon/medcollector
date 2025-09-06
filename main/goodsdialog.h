#ifndef GOODSDIALOG_H
#define GOODSDIALOG_H

#include <QDialog>
#include <QJsonObject>

namespace Ui {
class GoodsDialog;
}

class GoodsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GoodsDialog(QWidget *parent = nullptr);
    ~GoodsDialog();

public:
    void initCtrl();

public:
    QJsonObject m_goodsDataJsonObject;

private:
    Ui::GoodsDialog *ui;
};

#endif // GOODSDIALOG_H
