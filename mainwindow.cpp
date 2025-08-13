#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QDateTime>
#include <QDebug>
#include <QThread>
#include <QPropertyAnimation>
#include <QMessageBox>
#include <QScrollBar>
#include <QThreadPool>
#include <QRunnable>
#include <QKeyEvent>

#include<iostream>
using namespace std;

//----------------------------------------------------------------------------------------------------

// 客户端的执行逻辑
ClientHandler::ClientHandler(qintptr socketDescriptor, QObject *broadcastHub)
    : socketDescriptor(socketDescriptor), broadcastHub(broadcastHub)
{
    setAutoDelete(true);
}

void ClientHandler::run()
{
    QTcpSocket socket;

    if (!socket.setSocketDescriptor(socketDescriptor)) {
        qDebug() << "客户端加入失败！";

        emit static_cast<BroadcastHub*>(broadcastHub)->newMessage(
            "System",
            QString("Socket error: %1").arg(socket.errorString()).toUtf8()
            );
        return;
    }

    QString clientId = QString::number(socketDescriptor);
    QString clientInfo = QString("{ %1 | %2 }").arg(socket.peerAddress().toString()).arg(socket.peerPort());

    static_cast<BroadcastHub*>(broadcastHub)->registerClient(socketDescriptor, &socket);

    // 服务端的欢迎致辞
    QString welcomeMsg = "欢迎进入塔罗会！";
    socket.write(welcomeMsg.toUtf8());

    // 连接断开信号
    QObject::connect(&socket, &QTcpSocket::disconnected, [this, clientInfo]() {
        static_cast<BroadcastHub*>(broadcastHub)->unregisterClient(socketDescriptor);
    });

    while (socket.state() == QTcpSocket::ConnectedState) {
        if (socket.waitForReadyRead(3000)) {

            QByteArray data = socket.readAll();

            if (!data.isEmpty()) {
                // 去掉换行符
                data = data.trimmed();
                if (!data.isEmpty()) {

                    QString formattedMsg = QString::fromUtf8(data).trimmed();

                    static_cast<BroadcastHub*>(broadcastHub)->broadcastMessage(
                        formattedMsg.toUtf8(),
                        clientInfo
                        );
                }
            }

        }

        // 心跳检测
        static int heartbeatCount = 0;

        if (++heartbeatCount % 20 == 0) {
            if (socket.write("\n") == -1) {
                break;
            }
            if (!socket.waitForBytesWritten(1000)) {
                break;
            }
            heartbeatCount = 0;
        }
    }

    socket.disconnectFromHost();
}

//----------------------------------------------------------------------------------------------------


// 广播与连接数量显示
BroadcastHub::BroadcastHub(QObject *parent) : QObject(parent) {}

void BroadcastHub::registerClient(qintptr id, QTcpSocket *socket)
{
    QMutexLocker locker(&mutex);

    //加入客户端列表并广播
    clients.insert(id, socket);
    emit updateConnectionCount(clients.size());
    emit newMessage("System", QString("Client connected: %1").arg(id).toUtf8());

    //-------------------------------------------------------------------------------

    //加入私聊列表
    emit clientAdded(id);

    // 获取客户端信息
    QString ip = socket->peerAddress().toString();
    quint16 port = socket->peerPort();

    // 发出客户端连接信号
    // emit clientConnected(id, ip, port);
}

void BroadcastHub::unregisterClient(qintptr id)
{
    QMutexLocker locker(&mutex);

    //离开客户端列表并广播
    if (clients.contains(id)) {
        clients.remove(id);
        emit updateConnectionCount(clients.size());
        emit newMessage("System", QString("Client disconnected: %1").arg(id).toUtf8());

        //移除私聊列表并删除注册
        emit clientRemoved(id);
        // emit clientDisconnected(id);
    }
}

//广播消息
void BroadcastHub::broadcastMessage(const QByteArray &message, const QString &sender)
{
    //本地化显示
    emit newMessage(sender, message);

    QMutexLocker locker(&mutex);

    //广播到所有服务端
    for (auto it = clients.begin(); it != clients.end(); ++it) {
        QTcpSocket *client = it.value();
        if (client && client->state() == QTcpSocket::ConnectedState) {


            client->write(message + '\n');
            client->waitForBytesWritten(100); // 确保消息发送
        }
    }
}


/*
void BroadcastHub::sendPrivateMessage(qintptr senderId, qintptr targetId, const QString& message)
{
    QMutexLocker locker(&mutex);

    if (!clients.contains(targetId)) {
        qWarning() << "目标客户端不存在:" << targetId;
        return;
    }

    if (!clients.contains(senderId)) {
        qWarning() << "发送方客户端不存在:" << senderId;
        return;
    }

    // 获取发送方昵称
    QString senderName = ClientNames.value(clients.value(senderId), "Unknown");

    // 格式化私聊消息
    QString formatted = QString("[私聊][%1->您]: %2").arg(senderName, message);

    // 发送给目标客户端
    QTcpSocket *targetSocket = clients.value(targetId);
    if (targetSocket && targetSocket->state() == QTcpSocket::ConnectedState) {
        targetSocket->write(formatted.toUtf8() + '\n');
        targetSocket->waitForBytesWritten(1000);
    }

    // 可选：同时发送回执给发送方
    QString receipt = QString("[系统] 私聊消息已发送给客户端 %1").arg(targetId);
    QTcpSocket *senderSocket = clients.value(senderId);
    if (senderSocket && senderSocket->state() == QTcpSocket::ConnectedState) {
        senderSocket->write(receipt.toUtf8() + '\n');
    }
}
*/

bool BroadcastHub::isClientOnline(qintptr id) const
{
    return clients.contains(id) &&
           clients.value(id)->state() == QTcpSocket::ConnectedState;
}

//私聊消息
bool BroadcastHub::sendPrivateMessage(qintptr targetId, const QString& message)
{
    QMutexLocker locker(&mutex);

    if (!clients.contains(targetId)) {
        qWarning() << "目标客户端不存在:" << targetId;
        return false;
    }

    QTcpSocket *targetSocket = clients.value(targetId);
    if (targetSocket->state() != QTcpSocket::ConnectedState) {
        qWarning() << "目标客户端未连接:" << targetId;
        return false;
    }

    // 发送私聊消息
    qint64 bytesWritten = targetSocket->write(message.toUtf8() + '\n');
    if (bytesWritten == -1) {
        qWarning() << "消息发送失败:" << targetSocket->errorString();
        return false;
    }

    // 等待消息发送完成
    if (!targetSocket->waitForBytesWritten(1000)) {
        qWarning() << "等待发送超时:" << targetSocket->errorString();
        return false;
    }

    return true;
}
//-----------------------------------------------------------------------------------------------
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)

    , tcpServer(new QTcpServer(this))
    , threadPool(new QThreadPool(this))
    , broadcastHub(new BroadcastHub(this))

{
    ui->setupUi(this);

    //----------------------------------------------------------------
    // 赞美愚者
    ui->navlist->setCurrentRow(0);

    ui->Money->setReadOnly(true);
    ui->UnPray->setReadOnly(true);

    ui->Money_num->display(0.0);
    ui->Unpray_num->display(0);
    //----------------------------------------------------------------

    // 创建工作线程和工作对象
    workerThread = new QThread(this);
    worker = new Worker();

    // 将工作对象移动到工作线程
    worker->moveToThread(workerThread);

    // 连接信号槽u
    connect(workerThread, &QThread::started, worker, &Worker::start);
    connect(workerThread, &QThread::finished, worker, &Worker::deleteLater);
    connect(worker, &Worker::updateUI, this, &MainWindow::onUpdateUI);

    // 启动工作线程
    workerThread->start();
    //-------------------------------------------------------------
    prayThread = new QThread(this);
    prayerSystem = new Pray();

    prayerSystem->moveToThread(prayThread);

    connect(prayThread, &QThread::started, prayerSystem, &Pray::start);
    connect(prayThread, &QThread::finished, prayerSystem, &QObject::deleteLater);
    connect(prayerSystem, &Pray::add_pray_to_Sea, this, &MainWindow::handleSeaPrayer);
    connect(prayerSystem, &Pray::add_pray_to_Fool, this, &MainWindow::handleFoolPrayer);

    prayThread->start();
    //-------------------------------------------------------------
    ui->lineEdit_1->setReadOnly(true);
    ui->lineEdit_2->setReadOnly(true);
    ui->lineEdit_3->setReadOnly(true);

    // 创建子线程和工作对象
    newsThread = new QThread(this);
    newsWorker = new NewsWorker();

    newsWorker->moveToThread(newsThread);

    // 连接信号槽
    connect(newsWorker, &NewsWorker::updateNews, this, &MainWindow::onNewsUpdated);
    connect(newsThread, &QThread::started, newsWorker, &NewsWorker::start);
    connect(newsThread, &QThread::finished, newsWorker, &QObject::deleteLater);


    // 启动线程
    newsThread->start();
    //-------------------------------------------------------------
    ui->textEdit->setObjectName("textEdit");
    ui->messageEdit->setObjectName("messageEdit");
    ui->sendButton->setObjectName("sendButton");
    ui->clearButton->setObjectName("clearButton");

    ui->textEdit->setReadOnly(true);
    ui->sendButton->setDefault(true);

    ui->messageEdit->installEventFilter(this);

    // 设置窗口标题
    setWindowTitle("塔罗会");

    // 设置线程池
    threadPool->setMaxThreadCount(10);

    // 连接信号槽
    connect(tcpServer, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);
    connect(broadcastHub, &BroadcastHub::newMessage, this, &MainWindow::displayMessage);
    connect(broadcastHub, &BroadcastHub::updateConnectionCount, [this](int count){
        ui->statusBar->showMessage(QString("Active connections: %1").arg(count));
    });

    // qDebug() << "绑定信号槽成功";

    // 启动服务器
    if (tcpServer->listen(QHostAddress::Any, 8082)) {
        displayMessage("愚者", "本周的塔罗聚会正式开始");
    } else {
        QMessageBox::critical(this, "Error",
                              QString("Failed to start server: %1").arg(tcpServer->errorString()));
        displayMessage("System", QString("Error: %1").arg(tcpServer->errorString()).toUtf8());
    }

    // qDebug() << "服务器启动成功";
    //-------------------------------------------------------------
    ui->singleText->setReadOnly(true);
    ui->send_singleMessage->setDefault(true);

    ui->single_Message->installEventFilter(this);

    // 在连接成功后的广播中加入
    connect(broadcastHub, &BroadcastHub::clientAdded, this, &MainWindow::onClientAdded);
    connect(broadcastHub, &BroadcastHub::clientRemoved, this, &MainWindow::onClientRemoved);

    // 根据连接状态直接加入
    // connect(broadcastHub, &BroadcastHub::clientConnected,this, &MainWindow::addClientToList);

    // connect(broadcastHub, &BroadcastHub::clientDisconnected,this, &MainWindow::removeClientFromList);

    //-------------------------------------------------------------
    QTimer* heapTimer = new QTimer(this);
    connect(heapTimer, &QTimer::timeout, this, &MainWindow::maintainHeaps);
    heapTimer->start(4500); // 每8秒维护一次
}

MainWindow::~MainWindow()
{
    // 停止工作线程
    worker->stop();
    workerThread->quit();
    workerThread->wait();
    delete worker;

    newsWorker->stop();
    newsThread->quit();
    newsThread->wait();
    delete newsWorker;

    prayerSystem->stop();
    prayThread->quit();
    prayThread->wait();

    tcpServer->close();
    threadPool->waitForDone(2000);

    delete ui;
}
//------------------------------------------------------------------
void MainWindow::on_pushButton_clicked()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    qDebug() << timestamp;
    qDebug() << "不属于这个时代的愚者";
    qDebug() << "灰雾之上的神秘主宰";
    qDebug() << "执掌好运的黄黑之王";
    cout << endl;
}

void MainWindow::on_pushButton_2_clicked()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    qDebug() << timestamp;
    qDebug() << "大海与灵界的眷者，罗思德群岛的保护者，海底生物的支配者，海啸与暴风的掌控者，伟大的卡维图瓦";
    cout << endl;
}
//------------------------------------------------------------------
void MainWindow::onUpdateUI(double money, int unprayNum,
                            bool moneyIncreased, bool moneyDecreased,
                            bool unprayNumIncreased, bool unprayNumDecreased)
{
    // 1. 更新数值显示
    ui->Money_num->display(money);
    ui->Unpray_num->display(unprayNum);

    // 2. 处理金钱变化颜色
    if (moneyIncreased) {
        ui->Money_num->setStyleSheet("color: red;");
    }
    else if (moneyDecreased) {
        ui->Money_num->setStyleSheet("color: green;");
    }

    if (unprayNumIncreased) {
        ui->Unpray_num->setStyleSheet("color: red;");
    }
    else if (unprayNumDecreased) {
        ui->Unpray_num->setStyleSheet("color: green;");
    }
}
//------------------------------------------------------------------
void MainWindow::onNewsUpdated(const QString &news1, const QString &news2, const QString &news3)
{
    // 在主线程中安全更新UI
    ui->lineEdit_1->setText(news1);
    ui->lineEdit_2->setText(news2);
    ui->lineEdit_3->setText(news3);

    // 添加简单文字闪烁
    flashText(ui->lineEdit_1);
    flashText(ui->lineEdit_2);
    flashText(ui->lineEdit_3);
}

void MainWindow::flashText(QLineEdit *lineEdit)
{
    // 设置红色文字
    lineEdit->setStyleSheet("color: red;");

    // 3000毫秒后恢复默认颜色
    QTimer::singleShot(3000, this, [lineEdit]() {
        lineEdit->setStyleSheet("color: ;"); // 恢复默认颜色
    });
}
//------------------------------------------------------------------
void MainWindow::onNewConnection()
{
    while (tcpServer->hasPendingConnections()) {
        QTcpSocket *clientConnection = tcpServer->nextPendingConnection();
        qintptr socketDescriptor = clientConnection->socketDescriptor();

        // 创建客户端处理器
        ClientHandler *handler = new ClientHandler(socketDescriptor, broadcastHub);

        // 提交到线程池
        threadPool->start(handler);

        // qDebug() << "成功加入线程池" ;

        // 删除临时socket对象
        // clientConnection->deleteLater();
    }
}

void MainWindow::displayMessage(const QString &sender, const QByteArray &message)
{
    // 添加时间戳
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

    // 加入群聊框
    //QString formattedMessage = QString("%1 %2: %3").arg(timestamp, sender, QString::fromUtf8(message));

    QString formattedMessage = QString("%1 %2").arg(timestamp,QString::fromUtf8(message));

    // 添加到UI
    ui->textEdit->append(formattedMessage);

    // 自动滚动到底部
    QScrollBar *sb = ui->textEdit->verticalScrollBar();
    sb->setValue(sb->maximum());
}

void MainWindow::on_sendButton_clicked()
{
    QString message = ui->messageEdit->text().trimmed();
    if (!message.isEmpty()) {
        // 广播服务器消息
        broadcastHub->broadcastMessage(
            QString("[愚者] %1").arg(message).toUtf8(),
            "愚者"
            );

        // 清空输入框
        ui->messageEdit->clear();
    }
}

void MainWindow::on_clearButton_clicked()
{
    ui->textEdit->clear();
}
//------------------------------------------------------------------

// 将私聊对象加入聊天列表
void MainWindow::onClientAdded(qintptr id)
{
    // 将客户端ID添加到clientListView
    // 注意：由于可能在其他线程中触发，确保线程安全，但通过信号槽机制已经自动排队到主线程
    QListWidgetItem *item = new QListWidgetItem(QString("Client %1").arg(id));
    item->setData(Qt::UserRole, id); // 将id存储在UserRole中，便于后续使用
    ui->clientListView->addItem(item);
}

// 将私聊对象从聊天列表移除
void MainWindow::onClientRemoved(qintptr id)
{
    // 遍历列表，移除对应ID的项(低效率)
    for (int i = 0; i < ui->clientListView->count(); ++i) {
        QListWidgetItem *item = ui->clientListView->item(i);
        if (item->data(Qt::UserRole).toLongLong() == id) {
            delete ui->clientListView->takeItem(i); // 移除并删除该项
            break;
        }
    }
}

// 清除私聊对话框
void MainWindow::on_clear_singleText_clicked()
{
    ui->singleText->clear();
}

/*
void MainWindow::addClientToList(qintptr id, const QString& ip, quint16 port)
{
    // 创建列表项
    QListWidgetItem *item = new QListWidgetItem(
        QString("客户端 %1 - %2:%3").arg(id).arg(ip).arg(port)
        );

    // 将客户端ID存储在UserRole中
    // item->setData(Qt::UserRole, id);

    // 添加到UI
    // ui->clientListView->addItem(item);

    // 更新状态栏
    // ui->statusBar->showMessage(QString("客户端 %1 已连接").arg(id));
}

void MainWindow::removeClientFromList(qintptr id)
{
    // 遍历所有项目查找匹配的ID
    for (int i = 0; i < ui->clientListView->count(); ++i) {
        QListWidgetItem *item = ui->clientListView->item(i);
        if (item && item->data(Qt::UserRole).toLongLong() == id) {
            // 从UI中移除
            delete ui->clientListView->takeItem(i);

            // 更新状态栏
            ui->statusBar->showMessage(QString("客户端 %1 已断开").arg(id));
            break;
        }
    }
}
*/

// 发送私聊信息
void MainWindow::on_send_singleMessage_clicked()
{
    // 获取消息内容
    QString message = ui->single_Message->toPlainText().trimmed();
    if (message.isEmpty()) return;

    // 获取选中的客户端
    QList<QListWidgetItem*> selectedItems = ui->clientListView->selectedItems();
    if (selectedItems.isEmpty()) {
        QMessageBox::warning(this, "错误", "请选择私聊对象");
        return;
    }

    QListWidgetItem *selectedItem = selectedItems.first();
    qintptr targetId = selectedItem->data(Qt::UserRole).toLongLong();

    // 检查目标客户端是否在线
    if (!broadcastHub->isClientOnline(targetId)) {
        QMessageBox::warning(this, "错误", "目标客户端已离线");
        return;
    }

    // 创建私聊消息
    QString formattedMessage = QString("[世界(私聊版)] %1").arg(message);

    // 发送私聊消息
    if (broadcastHub->sendPrivateMessage(targetId, formattedMessage)) {
        // 在本地显示已发送的消息
        QString displayMsg = QString("[我 -> 客户端%1] %2").arg(targetId).arg(message);
        ui->singleText->append(displayMsg);
    } else {
        QMessageBox::warning(this, "错误", "消息发送失败");
    }

    // 清空输入框
    ui->single_Message->clear();
}

//------------------------------------------------------------------
bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

        // 处理Enter键
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {

            // 检查是否按下Shift键（允许Shift+Enter换行）
            if (!(keyEvent->modifiers() & Qt::ShiftModifier)) {

                if (obj == ui->messageEdit) {
                    on_sendButton_clicked();
                    return true; // 事件已处理
                }
                else if (obj == ui->single_Message) {
                    on_send_singleMessage_clicked();
                    return true; // 事件已处理
                }
            }
        }
    }
    return QObject::eventFilter(obj, event);
}
//------------------------------------------------------------------
// 祈祷函数
void MainWindow::handleSeaPrayer(const QString& believerName, int weight, const QString& prayerContent, int pray_to_Sea)
{
    // 创建列表项
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString itemText = QString("%1\t%2\t%3\t%4").arg(timestamp, believerName, QString::number(weight), prayerContent);

    QListWidgetItem *item = new QListWidgetItem(itemText);

    // 设置权重作为额外数据
    item->setData(Qt::UserRole, weight);

    // 设置背景颜色
    QColor color = QColor::fromHsv(180, weight * 25, 200);
    item->setBackground(color);

    // 使用堆管理器添加项
    seaHeapManager.addPrayer(ui->listWidget_Sea, item);

    // 更新计数显示
    ui->lcdNumber_5_1->display(pray_to_Sea);
    ui->lcdNumber_5_1->setStyleSheet("color: red;");
}

void MainWindow::handleFoolPrayer(const QString& believerName, int weight, const QString& prayerContent, int pray_to_Fool)
{
    // 创建列表
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString itemText = QString("%1\t%2\t%3\t%4").arg(timestamp, believerName, QString::number(weight), prayerContent);

    QListWidgetItem *item = new QListWidgetItem(itemText);


    item->setData(Qt::UserRole, weight);

    // 设置背景颜色
    QColor color = QColor::fromHsv(30, weight * 25, 200);
    item->setBackground(color);

    // 使用堆管理
    foolHeapManager.addPrayer(ui->listWidget_Fool, item);

    // 更新计数
    ui->lcdNumber_5_2->display(pray_to_Fool);
    ui->lcdNumber_5_2->setStyleSheet("color: red;");
}

// 堆维持（不严格）
void MainWindow::maintainHeaps()
{
    seaHeapManager.heapify(ui->listWidget_Sea);
    foolHeapManager.heapify(ui->listWidget_Fool);
    // qDebug() << "祈祷堆结构已维护";
}
