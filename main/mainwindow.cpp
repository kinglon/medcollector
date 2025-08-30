#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QShortcut>
#include "uiutil.h"
#include <QMenu>
#include <QFileDialog>
#include "productmanager.h"
#include "productdialog.h"
#include "importshopcontroller.h"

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
                utcString = QDateTime::fromSecsSinceEpoch(utcTs).toString("yyyy-MM-dd mm:ss");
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
            menu.addAction(QString::fromWCharArray(L"编辑"));
            menu.addAction(QString::fromWCharArray(L"删除"));
            QAction * action = menu.exec(cursor().pos());
            if (action && action->text() == QString::fromWCharArray(L"编辑"))
            {
                onEditProductTableView(index.row());
            }
            else if (action && action->text() == QString::fromWCharArray(L"删除"))
            {
                onDeleteProductTableView(index.row());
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

void MainWindow::onEditProductTableView(int row)
{
    QString productName;
    QStandardItem* item = m_productViewModel.item(row, 0);
    if (item)
    {
        productName = item->text();
    }

    QString platformName;
    item = m_productViewModel.item(row, 1);
    if (item)
    {
        platformName = item->text();
    }

    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("failed to edit product, product name: %s, platform: %s",
                  productName.toStdString().c_str(),
                  platformName.toStdString().c_str());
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

void MainWindow::onDeleteProductTableView(int row)
{
    if (!UiUtil::showTipV2(QString::fromWCharArray(L"确定删除？")))
    {
        return;
    }

    QString productName;
    QStandardItem* item = m_productViewModel.item(row, 0);
    if (item)
    {
        productName = item->text();
    }

    QString platformName;
    item = m_productViewModel.item(row, 1);
    if (item)
    {
        platformName = item->text();
    }

    if (productName.isEmpty() || platformName.isEmpty())
    {
        qCritical("failed to delete product, product name: %s, platform: %s",
                  productName.toStdString().c_str(),
                  platformName.toStdString().c_str());
        return;
    }

    ProductManager::getInstance()->deleteProduct(productName, platformName);
    updateProductTableView(ProductManager::getInstance()->m_productJsonArray);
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
