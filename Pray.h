#ifndef PRAY_H
#define PRAY_H

#include <QObject>
#include <QMutex>
#include <QTimer>

class Pray : public QObject
{
    Q_OBJECT
public:
    explicit Pray(QObject *parent = nullptr);
    ~Pray();

    void start();
    void stop();

    void addPrayToSea(const QString& believerName, int weight, const QString& prayerContent);
    void addPrayToFool(const QString& believerName, int weight, const QString& prayerContent);

    int Pray_to_Fool = 0;
    int Pray_to_Sea = 0;


signals:
    void add_pray_to_Sea(const QString& believerName, int weight, const QString& prayerContent,int unpray_num);
    void add_pray_to_Fool(const QString& believerName, int weight, const QString& prayerContent,int unpray_num);

private slots:
    void processPrayer();

private:
    QMutex mutex;
    QTimer *prayerTimer;
};



#endif // PRAY_H
