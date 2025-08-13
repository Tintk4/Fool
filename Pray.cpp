#include "pray.h"
#include <QTimer>
#include <QDebug>
#include <QRandomGenerator>

Pray::Pray(QObject *parent) : QObject(parent)
{
    // 初始化计数器
    Pray_to_Fool = 0;
    Pray_to_Sea = 0;

    // 创建定时器
    prayerTimer = new QTimer(this);
    prayerTimer->setInterval(3000);    //十秒祈祷一次
    connect(prayerTimer, &QTimer::timeout, this, &Pray::processPrayer);
}

Pray::~Pray()
{
    stop();
    delete prayerTimer;
}

void Pray::start()
{
    QMutexLocker locker(&mutex);

    if (!prayerTimer->isActive()) {
        // qDebug() << "信徒的祈祷事件开始";
        prayerTimer->start();
    }
}

void Pray::stop()
{
    QMutexLocker locker(&mutex);

    if (prayerTimer->isActive()) {
        // qDebug() << "祈祷活动停止";
        prayerTimer->stop();
    }
}

void Pray::addPrayToSea(const QString& believerName, int weight, const QString& prayerContent)
{
    QMutexLocker locker(&mutex);

    Pray_to_Sea++;

    emit add_pray_to_Sea(believerName, weight, prayerContent,Pray_to_Sea);
}

void Pray::addPrayToFool(const QString& believerName, int weight, const QString& prayerContent)
{
    QMutexLocker locker(&mutex);

    Pray_to_Fool++;

    emit add_pray_to_Fool(believerName, weight, prayerContent,Pray_to_Fool);
}


// 私有槽函数 - 处理祈祷逻辑
void Pray::processPrayer()
{
    // 随机生成祈祷内容
    static const QStringList believers = {"倒吊人", "正义", "世界", "太阳", "魔术师","审判","月亮","星星","隐者"};
    static const QStringList prayers = {
        "祈求愚者先生的庇佑",
        "愿源堡赐予我智慧",
        "请指引我前行的道路",
        "愿迷雾散去，真相显现",
        "祈求好运降临"
    };

    QString name = believers[QRandomGenerator::global()->bounded(believers.size())];
    int weight = QRandomGenerator::global()->bounded(1, 10); // 权重1-9
    QString prayer = prayers[QRandomGenerator::global()->bounded(prayers.size())];

    // 随机向愚者或海洋祈祷
    if (QRandomGenerator::global()->bounded(2) == 0) {
        addPrayToFool(name, weight, prayer);
    } else {
        addPrayToSea(name, weight, prayer);
    }
}

