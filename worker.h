// worker.h
#ifndef WORKER_H
#define WORKER_H

#include <QObject>
#include <QTimer>
#include <QMutex>
#include <random>

#include "dbmanagement.h"


class Worker : public QObject
{
    Q_OBJECT
public:
    explicit Worker(QObject *parent = nullptr);
    ~Worker();

    void start();
    void stop();

signals:
    void updateUI(double money, int unprayNum,
                  bool moneyIncreased, bool moneyDecreased,
                  bool unprayNumIncreased, bool unprayNumDecreased);

private slots:
    void onTimeout();

private:
    QTimer *timer;
    mutable QMutex mutex;
    double money = 0;   // 金镑
    int unprayNum = 0;  // 祈求事件

    // 创建随机数引擎（使用硬件熵源初始化）
    std::random_device rd;
    std::mt19937 gen{rd()};

    std::uniform_int_distribution<int> distrib_pray;
    std::uniform_real_distribution<double> distrib_money;


};

#endif // WORKER_H
