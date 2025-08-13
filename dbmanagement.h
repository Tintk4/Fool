#ifndef DBMANAGEMENT_H
#define DBMANAGEMENT_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>
#include <QSqlQuery>

class DBManagement : public QObject
{
    Q_OBJECT
public:
    explicit DBManagement(QObject *parent = nullptr);
    ~DBManagement();

    // 数据库连接方法
    bool connectToDatabase(const QString &host, const QString &dbName,
                           const QString &user, const QString &password);

    // 读取 money 值
    double readMoneyValue();

    // 获取最后错误信息
    QString lastError() const;

    // 检查连接状态
    bool isConnected() const;

private:
    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DBMANAGEMENT_H
