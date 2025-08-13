#include "worker.h"
#include <QDebug>
#include <QPluginLoader>

Worker::Worker(QObject *parent)
    : QObject(parent),rd(),gen(rd()),distrib_money(-0.3,1.0),distrib_pray(-1,3)
{
    timer = new QTimer(this);
    timer->setInterval(3000); // 默认1秒间隔
    connect(timer, &QTimer::timeout, this, &Worker::onTimeout);
}

Worker::~Worker()
{
    stop();
}

void Worker::start()
{
    if (!timer->isActive()) {
        timer->start();
        // qDebug() << "工作者线程定时器已启动";
    }
}

void Worker::stop()
{
    if (timer->isActive()) {
        timer->stop();
        // qDebug() << "工作者线程定时器已停止";
    }
}

void Worker::onTimeout()
{
    QMutexLocker locker(&mutex);

    // qDebug() << "Available drivers:";
    // for(auto driver : QSqlDatabase::drivers()) {
    //     qDebug() << " - " << driver;
    // }

    // // 在 connectToDatabase 函数开头添加
    // qDebug() << "尝试加载MySQL驱动...";
    // QPluginLoader loader;
    // loader.setFileName("qsqlmysql"); // 尝试加载驱动

    // if(loader.load()) {
    //     qDebug() << "驱动加载成功!";
    // } else {
    //     qDebug() << "驱动加载失败:" << loader.errorString();
    //     qDebug() << "错误详情:" << loader.errorString();
    // }

    DBManagement dbManager;
    dbManager.connectToDatabase("localhost", "qt", "root", "your password");


    // 模拟数据更新 - 在实际应用中替换为查询数据库
    // 保存旧值用于比较
    double oldMoney = dbManager.readMoneyValue();
    int oldUnprayNum = unprayNum;

    //double money_change = distrib_money(gen);
    double money_change = 0;
    int pray_change = distrib_pray(gen);

    money = std::max(0.0, oldMoney + money_change);
    unprayNum = std::max(0, unprayNum + pray_change);

    bool moneyIncreased = money >= oldMoney;
    bool moneyDecreased = money < oldMoney;
    bool unprayNumIncreased = unprayNum > oldUnprayNum;
    bool unprayNumDecreased = unprayNum < oldUnprayNum;


    emit updateUI(money, unprayNum,
                  moneyIncreased, moneyDecreased,
                  unprayNumIncreased, unprayNumDecreased);

    //qDebug() << "工作者线程更新数据:" << money << unprayNum;
}

