#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>
#include "collectorcontroller.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void initCtrls();

    void initProductTableView();
    void updateProductTableView(const QJsonArray& productJsonArray);
    bool getProductByRow(int row, QString& productName, QString& platformName);

private slots:
    void onCtrlDShortcut();

    void onAddButton();

    void onSearchButton();

    void onImportShopButton();

    void onEditProductItem(int row);
    void onDeleteProductItem(int row);
    void onBrowseGoods(int row);
    void onExportGoods(int row);

    void onStartCollectorButton();
    void onLoginButton(QString platformName);
    void onSettingButton();

    void onUpdateProductCollectFinishTime();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    Ui::MainWindow *ui;

    QShortcut* m_ctrlDShortcut = nullptr;

    QStandardItemModel m_productViewModel;

    CollectorController m_collectorController;
};
#endif // MAINWINDOW_H
