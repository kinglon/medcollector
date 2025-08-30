#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>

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

private slots:
    void onCtrlDShortcut();

    void onAddButton();

    void onSearchButton();

    void onImportShopButton();

    void onEditProductTableView(int row);
    void onDeleteProductTableView(int row);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    Ui::MainWindow *ui;

    QShortcut* m_ctrlDShortcut = nullptr;

    QStandardItemModel m_productViewModel;
};
#endif // MAINWINDOW_H
