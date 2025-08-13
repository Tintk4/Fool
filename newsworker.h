// newsworker.h
#ifndef NEWSWORKER_H
#define NEWSWORKER_H

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QMutex>

class NewsWorker : public QObject
{
    Q_OBJECT
public:
    explicit NewsWorker(QObject *parent = nullptr);

    void start();
    void stop();
    void setNewsInterval(int seconds);
    void addNews(const QString &news);
    void clearNews();

signals:
    void updateNews(const QString &news1, const QString &news2, const QString &news3);

private slots:
    void processNews();

private:
    QStringList newsList;
    int currentIndex = 0;
    QTimer *timer;
    QMutex mutex;
};

#endif // NEWSWORKER_H
