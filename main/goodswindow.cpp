#include "goodswindow.h"
#include "ui_goodswindow.h"
#include <QShortcut>
#include "uiutil.h"
#include "goodshttpclient.h"
#include <QMenu>
#include <QMutexLocker>
#include <QFileDialog>
#include <QDesktopServices>
#include "productmanager.h"
#include "exportgoodscontroller.h"
#include "gettextdialog.h"
#include "goodsdialog.h"

static QString ALL_WORD = QString::fromWCharArray(L"全部");
static QString EMPTY_WORD = QString::fromWCharArray(L"空");

void GoodsWorkThread::addTask(const QString& name, const QJsonObject& paramJsonObject)
{
    QMutexLocker lock(&m_mutex);
    m_taskQueue.push_back(GoodsWorkTask(name, paramJsonObject));
}

void GoodsWorkThread::run()
{
    m_goodsHttpClient = new GoodsHttpClient();
    while (!m_stop)
    {
        QMutexLocker lock(&m_mutex);
        if (m_taskQueue.isEmpty())
        {
            lock.unlock();
            QThread::msleep(100);
            continue;
        }

        GoodsWorkTask task = m_taskQueue.front();
        m_taskQueue.pop_front();
        lock.unlock();

        if (task.m_name == "ListGoods")
        {
            onListGoods(task.m_paramJsonObject);
        }
        else if (task.m_name == "SummarizeProductSpecific")
        {
            onSummarizeProductSpecific(task.m_paramJsonObject);
        }
        else if (task.m_name == "UpdateGoods")
        {
            onUpdateGoods(task.m_paramJsonObject["id"].toInt(), task.m_paramJsonObject["goodsData"].toObject());
        }
        else if (task.m_name == "SetStdPrice")
        {
            onSetGoodsStdPrice(task.m_paramJsonObject);
        }
    }
}

void GoodsWorkThread::onListGoods(QJsonObject searchConditionJsonObject)
{
    if (m_goodsHttpClient == nullptr)
    {
        return;
    }

    QJsonObject* goodsListJsonObject = new QJsonObject();
    if (!m_goodsHttpClient->getGoods(searchConditionJsonObject, *goodsListJsonObject))
    {
        delete goodsListJsonObject;
    }
    else
    {
        emit listGoodsFinish(goodsListJsonObject);
    }
}

void GoodsWorkThread::onSummarizeProductSpecific(QJsonObject searchConditionJsonObject)
{
    if (m_goodsHttpClient == nullptr)
    {
        return;
    }

    QJsonArray* goodsSpecificJsonArray = new QJsonArray();
    if (!m_goodsHttpClient->summarizeGoodsSpecific(searchConditionJsonObject, *goodsSpecificJsonArray))
    {
        delete goodsSpecificJsonArray;
    }
    else
    {
        emit summarizeProductSpecificFinish(goodsSpecificJsonArray);
    }
}

void GoodsWorkThread::onUpdateGoods(int goodsId, const QJsonObject& goodsDataJsonObject)
{
    if (m_goodsHttpClient == nullptr)
    {
        return;
    }

    bool success = m_goodsHttpClient->updateGoods(goodsId, goodsDataJsonObject);
    if (success)
    {
        emit updateGoodsFinish();
    }
}

void GoodsWorkThread::onSetGoodsStdPrice(const QJsonObject& goodsDataJsonObject)
{
    if (m_goodsHttpClient == nullptr)
    {
        return;
    }

    bool success = m_goodsHttpClient->setGoodsStdPrice(goodsDataJsonObject);
    if (success)
    {
        emit updateGoodsFinish();
    }
}

GoodsWindow::GoodsWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GoodsWindow)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() | Qt::WindowMaximizeButtonHint);

    m_ctrlDShortcut = new QShortcut(QKeySequence("Ctrl+D"), this);
    connect(m_ctrlDShortcut, &QShortcut::activated, this, &GoodsWindow::onCtrlDShortcut);
}

GoodsWindow::~GoodsWindow()
{
    delete ui;
}

void GoodsWindow::initCtrls()
{    
    initGoodsTableView();

    ui->comboBoxSpecific->addItem(ALL_WORD);
    ui->comboBoxSpecific->setCurrentIndex(0);

    ui->comboBoxChaJia->addItem(ALL_WORD);
    ui->comboBoxChaJia->addItem(QString::fromWCharArray(L"正价"));
    ui->comboBoxChaJia->addItem(QString::fromWCharArray(L"负价"));
    ui->comboBoxChaJia->setCurrentIndex(0);

    connect(ui->searchButton, &QPushButton::clicked, this, &GoodsWindow::onSearchButton);
    connect(ui->pushButtonExport, &QPushButton::clicked, this, &GoodsWindow::onExportButton);
    connect(ui->lastPageButton, &QPushButton::clicked, this, &GoodsWindow::onLastPageButton);
    connect(ui->nextPageButton, &QPushButton::clicked, this, &GoodsWindow::onNextPageButton);

    // 启动工作线程
    m_workThread = new GoodsWorkThread();
    connect(m_workThread, &GoodsWorkThread::finished, m_workThread, &GoodsWorkThread::deleteLater);    
    connect(m_workThread, &GoodsWorkThread::listGoodsFinish, this, &GoodsWindow::onListGoodsFinish);    
    connect(m_workThread, &GoodsWorkThread::updateGoodsFinish, this, &GoodsWindow::onUpdateGoodsFinish);
    connect(m_workThread, &GoodsWorkThread::summarizeProductSpecificFinish, this, &GoodsWindow::onSummarizeProductSpecificFinish);
    m_workThread->start();

    // 立即发起搜索
    onSearchButton();
    doGetSpecificList();
}

void GoodsWindow::initGoodsTableView()
{
    ui->goodsTableView->installEventFilter(this);
    ui->goodsTableView->viewport()->installEventFilter(this);
    ui->goodsTableView->setModel(&m_goodsViewModel);

    m_goodsViewModel.clear();
    if (m_platformId == PLATFORM_ID_YAOSHIBANG)
    {
        m_goodsViewModel.setColumnCount(22);
    }
    else
    {
        m_goodsViewModel.setColumnCount(20);
    }

    int column = 0;
    m_goodsViewModel.setHeaderData(column, Qt::Horizontal, QString::fromWCharArray(L"序号"));
    ui->goodsTableView->setColumnWidth(column, 100);
    column++;
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"采集时间"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"平台"));

    // 药师帮，多一列，生产厂家
    if (m_platformId == PLATFORM_ID_YAOSHIBANG)
    {
        ui->goodsTableView->setColumnWidth(column, 200);
        m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"生产厂家"));
    }
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"商品标题"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"产品名称"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"规格"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"盒数"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"产品编号"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"店铺名称"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"主体"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"省份"));

    // 药师帮，多一列，有效期
    if (m_platformId == PLATFORM_ID_YAOSHIBANG)
    {
        m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"有效期"));
    }

    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"产品价格"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"券后价格"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"标准价"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"是否正价"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"商品链接"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"低价次数"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"是否通知"));
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"是否整改"));
    ui->goodsTableView->setColumnWidth(column, 200);
    m_goodsViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"整改时间"));
}

void GoodsWindow::updateGoodsTableView(QJsonObject& goodsData)
{
    m_goodsViewModel.removeRows(0, m_goodsViewModel.rowCount());
    QJsonArray goodsJsonArray = goodsData["list"].toArray();
    for (int row=0; row<goodsJsonArray.size(); row++)
    {
        const QJsonObject& goods = goodsJsonArray[row].toObject();

        // 序号
        int column = 0;
        int seq = (m_currentPage-1)*m_pageSize+row+1;
        QStandardItem* item = new QStandardItem(QString::number(seq));
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 采集时间
        QString collectTime = QDateTime::fromSecsSinceEpoch(goods["collect_time"].toInt()).toString("yyyy-MM-dd hh:mm");
        item = new QStandardItem(collectTime);
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 平台
        int platformId = goods["platform"].toInt();
        QString platformName = ProductManager::getInstance()->getPlatformNameById(platformId);
        item = new QStandardItem(platformName);
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        if (platformId == PLATFORM_ID_YAOSHIBANG)
        {
            // 生产厂家
            item = new QStandardItem(goods["manufactor"].toString());
            m_goodsViewModel.setItem(row, column++, item);
        }

        // 商品标题
        item = new QStandardItem(goods["goods_title"].toString());
        m_goodsViewModel.setItem(row, column++, item);

        // 产品名称
        item = new QStandardItem(goods["product_name"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 规格
        item = new QStandardItem(goods["product_specific"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 盒数
        item = new QStandardItem(goods["box_count"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 产品编号
        item = new QStandardItem(goods["product_sku"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 店铺名称
        item = new QStandardItem(goods["shop_name"].toString());
        m_goodsViewModel.setItem(row, column++, item);

        // 主体
        item = new QStandardItem(goods["shop_zhuti"].toString());
        m_goodsViewModel.setItem(row, column++, item);

        // 省份
        item = new QStandardItem(goods["shop_province"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        if (platformId == PLATFORM_ID_YAOSHIBANG)
        {
            // 有效期
            item = new QStandardItem(goods["expired_date"].toString());
            item->setTextAlignment(Qt::AlignCenter);
            m_goodsViewModel.setItem(row, column++, item);
        }

        // 产品价格
        item = new QStandardItem(goods["product_price"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 券后价格
        item = new QStandardItem(goods["coupon_price"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 标准价格
        item = new QStandardItem(goods["std_price"].toString());
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 是否正价
        float productPrice = goods["product_price"].toString().toFloat();
        float stdPrice = goods["std_price"].toString().toFloat();
        const float epsilon = 1e-6f;
        if (qAbs(productPrice) > epsilon && qAbs(stdPrice) > epsilon)
        {
            if (stdPrice-productPrice > epsilon)
            {
                item = new QStandardItem(QString::fromWCharArray(L"否"));
                item->setTextAlignment(Qt::AlignCenter);
                m_goodsViewModel.setItem(row, column++, item);
            }
            else
            {
                item = new QStandardItem(QString::fromWCharArray(L"是"));
                item->setTextAlignment(Qt::AlignCenter);
                m_goodsViewModel.setItem(row, column++, item);
            }
        }
        else
        {
            column++;
        }

        // 产品链接
        item = new QStandardItem(goods["product_link"].toString());
        m_goodsViewModel.setItem(row, column++, item);

        // 低价次数
        item = new QStandardItem(QString::number(goods["dijia_count"].toInt()));
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 是否通知
        QString notify = goods["notify"].toInt()?QString::fromWCharArray(L"是"):QString::fromWCharArray(L"否");
        item = new QStandardItem(notify);
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 是否整改
        QString isZhengGai = goods["zhenggai"].toInt()?QString::fromWCharArray(L"是"):QString::fromWCharArray(L"否");
        item = new QStandardItem(isZhengGai);
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        // 整改时间
        QString zhengGai;
        int zhengGaiAt = goods["zhenggai_at"].toInt();
        if (zhengGaiAt > 0)
        {
            zhengGai = QDateTime::fromSecsSinceEpoch(zhengGaiAt).toString("yyyy-MM-dd hh:mm");
        }
        item = new QStandardItem(zhengGai);
        item->setTextAlignment(Qt::AlignCenter);
        m_goodsViewModel.setItem(row, column++, item);

        m_goodsViewModel.setData(m_goodsViewModel.index(row, 0), goods["id"].toInt(), Qt::UserRole);
    }

    int totalPage = (goodsData["total"].toInt()+m_pageSize-1) / m_pageSize;
    ui->lastPageButton->setEnabled(m_currentPage > 1);
    ui->nextPageButton->setEnabled(m_currentPage < totalPage);
    if (goodsJsonArray.size() > 0)
    {
        QString pageNumber = QString("%1/%2").arg(QString::number(m_currentPage),
                                                  QString::number(totalPage));
        ui->pageNumberLabel->setText(pageNumber);
        ui->pageNumberLabel->setVisible(true);
    }
    else
    {
        ui->pageNumberLabel->setVisible(false);
    }
}

void GoodsWindow::onCtrlDShortcut()
{
    //
}

bool GoodsWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->goodsTableView && event->type() == QEvent::ContextMenu)
    {
        QModelIndex index = ui->goodsTableView->currentIndex();
        if (index.isValid())
        {
            QMenu menu;
            menu.addAction(QString::fromWCharArray(L"设置标准价格"));
            menu.addAction(QString::fromWCharArray(L"编辑"));
            menu.addAction(QString::fromWCharArray(L"标记无效"));
            QAction * action = menu.exec(cursor().pos());
            if (action && action->text() == QString::fromWCharArray(L"设置标准价格"))
            {
                onSetStdPrice(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"编辑"))
            {
                onEditGoods(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"标记无效"))
            {
                onMarkInvalidGoods(index.row());
            }
        }
    }
    else if (obj == ui->goodsTableView->viewport() && event->type() == QEvent::MouseButtonDblClick)
    {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        QModelIndex index = ui->goodsTableView->indexAt(mouseEvent->pos());
        if (index.isValid())
        {
            QVariant data = m_goodsViewModel.data(index, Qt::DisplayRole);
            QString text = data.toString();
            if (text.startsWith("http://") || text.startsWith("https://"))
            {
                QDesktopServices::openUrl(QUrl(text));
            }
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

void GoodsWindow::closeEvent(QCloseEvent *event)
{
    ui->goodsTableView->installEventFilter(nullptr);
    ui->goodsTableView->viewport()->installEventFilter(nullptr);

    if (m_workThread)
    {
        m_workThread->stop();
        m_workThread = nullptr;
    }

    event->accept();

    emit windowClosed(); // 发射信号
}

void GoodsWindow::doSearch()
{
    QJsonObject searchConditionJsonObject = m_searchConditionJsonObject;
    searchConditionJsonObject["page"] = m_currentPage;
    searchConditionJsonObject["page_size"] = m_pageSize;
    if (m_workThread)
    {
        m_workThread->addTask("ListGoods", searchConditionJsonObject);
    }
}

void GoodsWindow::onListGoodsFinish(QJsonObject* goodsData)
{
    updateGoodsTableView(*goodsData);
    m_resultGoodsJsonArray = (*goodsData)["list"].toArray();;
    delete goodsData;
}

void GoodsWindow::doGetSpecificList()
{
    QJsonObject searchConditionJsonObject;
    searchConditionJsonObject["product_id"] = m_productId;
    searchConditionJsonObject["platform"] = m_platformId;
    if (m_workThread)
    {
        m_workThread->addTask("SummarizeProductSpecific", searchConditionJsonObject);
    }
}

void GoodsWindow::doEditGoods(int goodsId, const QJsonObject& goodsDataJsonObject)
{
    QJsonObject paramJsonObject;
    paramJsonObject["id"] = goodsId;
    paramJsonObject["goodsData"] = goodsDataJsonObject;
    if (m_workThread)
    {
        m_workThread->addTask("UpdateGoods", paramJsonObject);
    }
}

void GoodsWindow::onSummarizeProductSpecificFinish(QJsonArray* specificJsonArray)
{
    ui->comboBoxSpecific->clear();
    ui->comboBoxSpecific->addItem(ALL_WORD);
    for (int i=0; i<specificJsonArray->size(); i++)
    {
        QString specific = (*specificJsonArray)[i].toString();
        if (specific.isEmpty())
        {
            ui->comboBoxSpecific->addItem(EMPTY_WORD);
        }
        else
        {
            ui->comboBoxSpecific->addItem(specific);
        }
    }

    delete specificJsonArray;
}

void GoodsWindow::onUpdateGoodsFinish()
{
    doSearch();
}

QJsonObject GoodsWindow::makeSearchCondition()
{
    QJsonObject searchConditionJsonObject;
    searchConditionJsonObject["product_id"] = m_productId;
    searchConditionJsonObject["platform"] = m_platformId;

    if (ui->comboBoxSpecific->currentText() != ALL_WORD)
    {
        if (ui->comboBoxSpecific->currentText() == EMPTY_WORD)
        {
            searchConditionJsonObject["product_specific"] = "";
        }
        else
        {
            searchConditionJsonObject["product_specific"] = ui->comboBoxSpecific->currentText();
        }
    }

    if (ui->comboBoxChaJia->currentText() != ALL_WORD)
    {
        searchConditionJsonObject["jiacha"] = ui->comboBoxChaJia->currentIndex();
    }

    return searchConditionJsonObject;
}

void GoodsWindow::onSearchButton()
{
    m_searchConditionJsonObject = makeSearchCondition();

    m_currentPage = 1;

    doSearch();
}

void GoodsWindow::onExportButton()
{
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        QString::fromWCharArray(L"选择保存文件夹"),
        QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );

    if (folderPath.isEmpty())
    {
        return;
    }

    QJsonObject searchConditionJsonObject = makeSearchCondition();

    ExportGoodsController* controller = new ExportGoodsController();
    controller->m_parentWindow = this;
    controller->m_productName = ProductManager::getInstance()->getProductName(m_productId);
    controller->m_platformName = ProductManager::getInstance()->getPlatformNameById(m_platformId);
    controller->m_savePath = folderPath;
    controller->m_searchConditionJsonObject = searchConditionJsonObject;
    connect(controller, &ExportGoodsController::runFinish, this, [controller]() {
        controller->deleteLater();
    }, Qt::QueuedConnection);
    controller->run();
}

void GoodsWindow::onLastPageButton()
{
    m_currentPage -= 1;
    doSearch();
}

void GoodsWindow::onNextPageButton()
{
    m_currentPage += 1;
    doSearch();
}

void GoodsWindow::onMarkInvalidGoods(int row)
{
    int goodsId = m_goodsViewModel.data(m_goodsViewModel.index(row, 0), Qt::UserRole).toInt();
    if (goodsId <= 0)
    {
        return;
    }

    QJsonObject goodsDataJsonObject;
    goodsDataJsonObject["invalid"] = 1;

    doEditGoods(goodsId, goodsDataJsonObject);
}

void GoodsWindow::onEditGoods(int row)
{
    int goodsId = m_goodsViewModel.data(m_goodsViewModel.index(row, 0), Qt::UserRole).toInt();
    if (goodsId <= 0)
    {
        return;
    }

    QJsonObject goodsDataJsonObject;
    for (int i=0; i<m_resultGoodsJsonArray.size(); i++)
    {
        QJsonObject itemJsonObject = m_resultGoodsJsonArray[i].toObject();
        if (itemJsonObject["id"] == goodsId)
        {
            goodsDataJsonObject = itemJsonObject;
            break;
        }
    }
    if (goodsDataJsonObject.empty())
    {
        return;
    }

    GoodsDialog dialog(this);
    dialog.m_goodsDataJsonObject = goodsDataJsonObject;
    dialog.initCtrl();
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    doEditGoods(goodsId, dialog.m_goodsDataJsonObject);
}

void GoodsWindow::onSetStdPrice(int row)
{
    int goodsId = m_goodsViewModel.data(m_goodsViewModel.index(row, 0), Qt::UserRole).toInt();
    if (goodsId <= 0)
    {
        return;
    }

    QJsonObject goodsDataJsonObject;
    for (int i=0; i<m_resultGoodsJsonArray.size(); i++)
    {
        QJsonObject itemJsonObject = m_resultGoodsJsonArray[i].toObject();
        if (itemJsonObject["id"] == goodsId)
        {
            goodsDataJsonObject = itemJsonObject;
            break;
        }
    }
    if (goodsDataJsonObject.empty())
    {
        return;
    }

    GetTextDialog dialog(this);
    dialog.setWindowTitle(QString::fromWCharArray(L"设置"));
    dialog.m_name = QString::fromWCharArray(L"标准价格");
    dialog.initCtrl();
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    bool ok = false;
    dialog.m_value.toFloat(&ok);
    if (!ok)
    {
        UiUtil::showTip(QString::fromWCharArray(L"不是有效的标准价格"));
        return;
    }

    QJsonObject paramJsonObject;
    paramJsonObject["product_id"] = m_productId;
    paramJsonObject["platform"] = m_platformId;
    paramJsonObject["product_specific"] = goodsDataJsonObject["product_specific"].toString();
    paramJsonObject["std_price"] = dialog.m_value;
    if (m_workThread)
    {
        m_workThread->addTask("SetStdPrice", paramJsonObject);
    }
}
