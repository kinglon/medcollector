#ifndef SETTINGDIALOG_H
#define SETTINGDIALOG_H

#include <QDialog>
#include "collectorcontroller.h"

namespace Ui {
class SettingDialog;
}

class SettingDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingDialog(QWidget *parent = nullptr);
    ~SettingDialog();

private:
    void initCtrl();

public:
    CollectorController* m_collectorController = nullptr;

private:
    Ui::SettingDialog *ui;
};

#endif // SETTINGDIALOG_H
