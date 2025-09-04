#ifndef GOODSWINDOW_H
#define GOODSWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>
#include "goodshttpclient.h"
#include <QJsonObject>
#include <QThread>
#include <QCloseEvent>

QT_BEGIN_NAMESPACE
namespace Ui { class GoodsWindow; }
QT_END_NAMESPACE

class GoodsWorkThread : public QThread
{
    Q_OBJECT
public:
    explicit GoodsWorkThread(QObject *parent = nullptr) : QThread(parent) {}

signals:
    // 信号处理需释放goodsData
    void listGoodsFinish(QJsonObject* goodsData);

    // 信号处理需释放specificJsonArray
    void summarizeProductSpecificFinish(QJsonArray* specificJsonArray);

public slots:
    // 信号处理需释放searchConditionJsonObject
    void onListGoods(QJsonObject* searchConditionJsonObject);

    // 信号处理需释放searchConditionJsonObject
    void onSummarizeProductSpecific(QJsonObject* searchConditionJsonObject);

private:
    GoodsHttpClient m_goodsHttpClient;
};

class GoodsWindow : public QMainWindow
{
    Q_OBJECT

public:
    GoodsWindow(QWidget *parent = nullptr);
    ~GoodsWindow();

    void initCtrls();

private:
    void initGoodsTableView();

    // 更新商品列表和翻页
    void updateGoodsTableView(QJsonObject& goodsData);

private slots:
    void onCtrlDShortcut();

    void onSearchButton();

    void onLastPageButton();

    void onNextPageButton();

    // 信号处理需释放goodsData
    void onListGoodsFinish(QJsonObject* goodsData);

    // 信号处理需释放specificJsonArray
    void onSummarizeProductSpecificFinish(QJsonArray* specificJsonArray);

    // 标记商品无效
    void onMarkInvalidGoods(int row);

private:
    void doSearch();

    void doGetSpecificList();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

    void closeEvent(QCloseEvent *event) override;

signals:
    void windowClosed(); // 自定义信号，表示窗口关闭

    // 信号处理需释放searchConditionJsonObject
    void listGoods(QJsonObject* searchConditionJsonObject);

    // 信号处理需释放searchConditionJsonObject
    void summarizeProductSpecific(QJsonObject* searchConditionJsonObject);

public:
    int m_productId = 0;

    int m_platformId = 0;

private:
    Ui::GoodsWindow *ui;

    QShortcut* m_ctrlDShortcut = nullptr;

    QStandardItemModel m_goodsViewModel;

    QJsonObject m_searchConditionJsonObject;

    int m_currentPage = 1;
    int m_pageSize = 27;

    GoodsWorkThread* m_workThread = nullptr;
};
#endif // GOODSWINDOW_H
