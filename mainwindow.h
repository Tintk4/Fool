#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QLineEdit>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThreadPool>
#include <QMutex>
#include <QMap>
#include <QList>


#include "worker.h"
#include "newsworker.h"
#include "Pray.h"
#include "MaxHeapManager.h"


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class ClientHandler : public QRunnable
{
public:
    ClientHandler(qintptr socketDescriptor, QObject *broadcastHub);
    void run() override;

private:
    qintptr socketDescriptor;
    QObject *broadcastHub;
};

class BroadcastHub : public QObject
{
    Q_OBJECT
public:
    explicit BroadcastHub(QObject *parent = nullptr);

    void registerClient(qintptr id, QTcpSocket *socket);
    void unregisterClient(qintptr id);

    void broadcastMessage(const QByteArray &message, const QString &sender = "System");

    // 添加客户端映射
    // QMap<qintptr, QTcpSocket*> Clients; // ID到socket的映射
    QMap<QTcpSocket*, QString> ClientNames; // socket到昵称的映射

    // void sendPrivateMessage(qintptr senderId, qintptr targetId, const QString& message);

    bool isClientOnline(qintptr id) const;
    bool sendPrivateMessage(qintptr targetId, const QString& message);



signals:
    void newMessage(const QString &sender, const QByteArray &message);
    void updateConnectionCount(int count);

    void clientAdded(qintptr id);
    void clientRemoved(qintptr id);

    // void clientConnected(qintptr id, const QString& ip, quint16 port);
    // void clientDisconnected(qintptr id);

private:
    QMap<qintptr, QTcpSocket*> clients;
    QMutex mutex;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    //----------------------------------
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
    //----------------------------------
    void onUpdateUI(double money, int unprayNum,
                    bool moneyIncreased, bool moneyDecreased,
                    bool unprayNumIncreased, bool unprayNumDecreased);
    //----------------------------------
    void onNewsUpdated(const QString &news1, const QString &news2, const QString &news3);
    //----------------------------------
    void onNewConnection();
    void displayMessage(const QString &sender, const QByteArray &message);
    void on_sendButton_clicked();
    void on_clearButton_clicked();
    //----------------------------------
    void onClientAdded(qintptr id);
    void onClientRemoved(qintptr id);

    void on_clear_singleText_clicked();

    void on_send_singleMessage_clicked();

    // void addClientToList(qintptr id, const QString& ip, quint16 port);
    // void removeClientFromList(qintptr id);
    //----------------------------------
    void handleSeaPrayer(const QString& believerName, int weight, const QString& prayerContent,int pray_to_Sea);
    void handleFoolPrayer(const QString& believerName, int weight, const QString& prayerContent,int pray_to_Fool);

    //void setupHeapMaintenance();
    void maintainHeaps();
    //----------------------------------



private:
    Ui::MainWindow *ui;

    QThread *workerThread;
    Worker *worker;

    QThread *newsThread;
    NewsWorker *newsWorker;

    void flashText(QLineEdit *lineEdit);
    //----------------------------------
    QTcpServer *tcpServer;
    QThreadPool *threadPool;
    BroadcastHub *broadcastHub;

    bool eventFilter(QObject *obj, QEvent *event);
    //----------------------------------
    QThread *prayThread;
    Pray *prayerSystem;

    //----------------------------------
    MaxHeapManager seaHeapManager;
    MaxHeapManager foolHeapManager;
    //----------------------------------

};
#endif // MAINWINDOW_H
