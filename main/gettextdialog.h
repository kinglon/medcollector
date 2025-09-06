#ifndef GETTEXTDIALOG_H
#define GETTEXTDIALOG_H

#include <QDialog>

namespace Ui {
class GetTextDialog;
}

class GetTextDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GetTextDialog(QWidget *parent = nullptr);
    ~GetTextDialog();

public:
    void initCtrl();

public:
    // 字段名称和值
    QString m_name;
    QString m_value;

private:
    Ui::GetTextDialog *ui;
};

#endif // GETTEXTDIALOG_H
