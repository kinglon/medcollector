#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QShortcut>
#include "uiutil.h"
#include <QMenu>
#include <QTimer>
#include <QFileDialog>
#include <QJsonObject>
#include "productmanager.h"
#include "productdialog.h"
#include "importshopcontroller.h"
#include "exportgoodscontroller.h"
#include "goodswindow.h"
#include "settingdialog.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);

    initCtrls();

    m_ctrlDShortcut = new QShortcut(QKeySequence("Ctrl+D"), this);
    connect(m_ctrlDShortcut, &QShortcut::activated, this, &MainWindow::onCtrlDShortcut);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initCtrls()
{    
    initProductTableView();

    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::onAddButton);
    connect(ui->searchButton, &QPushButton::clicked, this, &MainWindow::onSearchButton);
    connect(ui->pushButtonImportShop, &QPushButton::clicked, this, &MainWindow::onImportShopButton);
    connect(ui->pushButtonSetting, &QPushButton::clicked, this, &MainWindow::onSettingButton);

    connect(ui->pushButtonJingDongLogin, &QPushButton::clicked, this, [this]() {
        onLoginButton(QString::fromWCharArray(L"京东"));
    });
    connect(ui->pushButtonTaoBaoLogin, &QPushButton::clicked, this, [this]() {
        onLoginButton(QString::fromWCharArray(L"淘宝"));
    });
    connect(ui->pushButtonYaoShiBangLogin, &QPushButton::clicked, this, [this]() {
        onLoginButton(QString::fromWCharArray(L"药师帮"));
    });

    connect(ui->pushButtonStartCollector, &QPushButton::clicked, this, &MainWindow::onStartCollectorButton);

    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::onUpdateProductCollectFinishTime);
    timer->start(5000);
}

void MainWindow::initProductTableView()
{
    ui->productTableView->installEventFilter(this);
    ui->productTableView->setModel(&m_productViewModel);

    m_productViewModel.clear();
    m_productViewModel.setColumnCount(5);
    int column = 0;
    m_productViewModel.setHeaderData(column, Qt::Horizontal, QString::fromWCharArray(L"产品名称"));
    ui->productTableView->setColumnWidth(column, 300);
    column++;
    m_productViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"平台"));
    m_productViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"状态"));
    m_productViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"时间"));
    ui->productTableView->setColumnWidth(column, 200);
    m_productViewModel.setHeaderData(column++, Qt::Horizontal, QString::fromWCharArray(L"最新采集时间"));

    updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
}

void MainWindow::updateProductTableView(const QJsonArray& productJsonArray)
{
    m_productViewModel.removeRows(0, m_productViewModel.rowCount());
    int row = 0;
    for (int productIndex = 0; productIndex < productJsonArray.size(); productIndex++)
    {
        QJsonObject productJsonObject = productJsonArray[productIndex].toObject();
        QString productName = productJsonObject["name"].toString();
        QJsonArray platformJsonArray = productJsonObject["platform"].toArray();
        for (int platformIndex = 0; platformIndex < platformJsonArray.size(); platformIndex++)
        {
            QJsonObject platformJsonObject = platformJsonArray[platformIndex].toObject();

            int column = 0;
            QStandardItem* item = new QStandardItem(productName);
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, column++, item);

            item = new QStandardItem(platformJsonObject["name"].toString());
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, column++, item);

            item = new QStandardItem(platformJsonObject["enable"].toBool()?QString::fromWCharArray(L"开启"):QString::fromWCharArray(L"关闭"));
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, column++, item);

            int seconds = platformJsonObject["day_collect_time"].toInt();
            int hour = seconds/3600;
            int minute = seconds % 3600 / 60;
            QString timeString = QString::asprintf("%02d", hour) + ":" + QString::asprintf("%02d", minute);
            item = new QStandardItem(timeString);
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, column++, item);

            QString utcString;
            if (platformJsonObject.contains("finish_collect_time"))
            {
                int utcTs = platformJsonObject["finish_collect_time"].toInt();
                utcString = QDateTime::fromSecsSinceEpoch(utcTs).toString("yyyy-MM-dd hh:mm");
            }
            item = new QStandardItem(utcString);
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, column++, item);

            row++;
        }
    }
}

void MainWindow::onCtrlDShortcut()
{
    //
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->productTableView && event->type() == QEvent::ContextMenu)
    {
        QModelIndex index = ui->productTableView->currentIndex();
        if (index.isValid())
        {
            QMenu menu;           
            menu.addAction(QString::fromWCharArray(L"浏览商品"));
            menu.addAction(QString::fromWCharArray(L"导出商品"));
            menu.addAction(QString::fromWCharArray(L"编辑产品"));
            menu.addAction(QString::fromWCharArray(L"删除产品"));
            QAction * action = menu.exec(cursor().pos());
            if (action && action->text() == QString::fromWCharArray(L"编辑产品"))
            {
                onEditProductItem(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"删除产品"))
            {
                onDeleteProductItem(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"浏览商品"))
            {
                onBrowseGoods(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"导出商品"))
            {
                onExportGoods(index.row());
            }
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onAddButton()
{
    ProductDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
    {
        ProductManager::getInstance()->addProduct(dialog.m_productName, dialog.m_platformJsonObject);
        updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
    }
}

void MainWindow::onSettingButton()
{
    SettingDialog dialog(this);
    dialog.m_collectorController = &m_collectorController;
    dialog.exec();
}

void MainWindow::onSearchButton()
{
    QString productName = ui->productNameEdit->text();
    if (productName.isEmpty())
    {
        updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
    }
    else
    {
        updateProductTableView(ProductManager::getInstance()->getProductList(productName));
    }
}

bool MainWindow::getProductByRow(int row, QString& productName, QString& platformName)
{
    QStandardItem* item = m_productViewModel.item(row, 0);
    if (item)
    {
        productName = item->text();
    }

    item = m_productViewModel.item(row, 1);
    if (item)
    {
        platformName = item->text();
    }

    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("failed to get product, product name: %s, platform: %s",
                  productName.toStdString().c_str(),
                  platformName.toStdString().c_str());
        return false;
    }

    return true;
}

void MainWindow::onEditProductItem(int row)
{
    QString productName;
    QString platformName;
    if (!getProductByRow(row, productName, platformName))
    {
        return;
    }

    QJsonObject platformJsonObject = ProductManager::getInstance()->getProduct(productName, platformName);
    ProductDialog dialog(this);
    dialog.m_editMode = true;
    dialog.m_productName = productName;
    dialog.m_platformJsonObject = platformJsonObject;
    dialog.updateCtrls();
    if (dialog.exec() == QDialog::Accepted)
    {
        ProductManager::getInstance()->updateProduct(dialog.m_productName, dialog.m_platformJsonObject);
        updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
    }
}

void MainWindow::onDeleteProductItem(int row)
{
    if (!UiUtil::showTipV2(QString::fromWCharArray(L"确定删除？")))
    {
        return;
    }

    QString productName;
    QString platformName;
    if (!getProductByRow(row, productName, platformName))
    {
        return;
    }

    ProductManager::getInstance()->deleteProduct(productName, platformName);
    updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
}

void MainWindow::onBrowseGoods(int row)
{
    QString productName;
    QString platformName;
    if (!getProductByRow(row, productName, platformName))
    {
        return;
    }

    int productId = ProductManager::getInstance()->getProductId(productName);
    int platformId = ProductManager::getInstance()->getPlatformIdByName(platformName);
    if (productId == 0 || platformId == 0)
    {
        qCritical("invalid product name or platform name");
        return;
    }

    GoodsWindow* goodsWindow = new GoodsWindow();
    goodsWindow->m_productId = productId;
    goodsWindow->m_platformId = platformId;
    goodsWindow->setWindowTitle(platformName + " " + productName);
    connect(goodsWindow, &GoodsWindow::windowClosed, this, [this, goodsWindow]() {
        show();
        goodsWindow->deleteLater();
    }, Qt::QueuedConnection);

    goodsWindow->initCtrls();
    goodsWindow->show();

    hide();
}

void MainWindow::onExportGoods(int row)
{
    QString productName;
    QString platformName;
    if (!getProductByRow(row, productName, platformName))
    {
        return;
    }

    int productId = ProductManager::getInstance()->getProductId(productName);
    int platformId = ProductManager::getInstance()->getPlatformIdByName(platformName);
    if (productId == 0 || platformId == 0)
    {
        qCritical("invalid product name or platform name");
        return;
    }

    QJsonObject searchCondition;
    searchCondition["product_id"] = productId;
    searchCondition["platform"] = platformId;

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

    ExportGoodsController* controller = new ExportGoodsController();
    controller->m_parentWindow = this;
    controller->m_productName = productName;
    controller->m_platformName = platformName;
    controller->m_savePath = folderPath;
    controller->m_searchConditionJsonObject = searchCondition;
    connect(controller, &ExportGoodsController::runFinish, this, [controller]() {
        controller->deleteLater();
    }, Qt::QueuedConnection);
    controller->run();
}

void MainWindow::onImportShopButton()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,                          // 父窗口指针
        QString::fromWCharArray(L"选择店铺 Excel 文件"),                // 对话框标题
        QDir::homePath(),                 // 默认路径（如用户主目录）
        QString::fromWCharArray(L"Excel 文件 (*.xlsx)")       // 文件过滤器
    );

    if (filePath.isEmpty()) {
        return;
    }

    ImportShopController* controller = new ImportShopController();
    controller->m_parentWindow = this;
    controller->m_excelFilePath = filePath;
    connect(controller, &ImportShopController::runFinish, this, [controller]() {
        controller->deleteLater();
    }, Qt::QueuedConnection);
    controller->run();
}

void MainWindow::onLoginButton(QString platformName)
{
    if (m_collectorController.isLoginRun())
    {
        UiUtil::showTip(QString::fromWCharArray(L"登录程序已运行"));
        return;
    }

    if (!m_collectorController.login(platformName))
    {        
        UiUtil::showTip(QString::fromWCharArray(L"启动失败"));
    }
}

void MainWindow::onStartCollectorButton()
{
    if (m_collectorController.isCollectorRun())
    {
        UiUtil::showTip(QString::fromWCharArray(L"采集器已运行"));
        return;
    }

    if (!m_collectorController.startCollector())
    {
        UiUtil::showTip(QString::fromWCharArray(L"启动采集器失败"));
    }
}

void MainWindow::onUpdateProductCollectFinishTime()
{
    // 重新加载产品设置
    ProductManager::getInstance()->load();

    // 逐行更新采集完成时间
    for (int row=0; row<m_productViewModel.rowCount(); row++)
    {
        QString productName;
        QString platformName;
        if (!getProductByRow(row, productName, platformName))
        {
            continue;
        }

        QJsonObject platformJsonObject = ProductManager::getInstance()->getProduct(productName, platformName);
        if (platformJsonObject.contains("finish_collect_time"))
        {
            int utcTs = platformJsonObject["finish_collect_time"].toInt();
            QString utcString = QDateTime::fromSecsSinceEpoch(utcTs).toString("yyyy-MM-dd hh:mm");
            QStandardItem* item = new QStandardItem(utcString);
            item->setTextAlignment(Qt::AlignCenter);
            m_productViewModel.setItem(row, 4, item);
        }
    }
}
