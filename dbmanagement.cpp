#include "dbmanagement.h"

DBManagement::DBManagement(QObject *parent) : QObject(parent)
{
    // 添加 MySQL 驱动
    m_db = QSqlDatabase::addDatabase("QMYSQL", "moneyConnection");
}

DBManagement::~DBManagement()
{
    if (m_db.isOpen()) {
        m_db.close();
        // qDebug() << "数据库连接已关闭";
    }
}

bool DBManagement::connectToDatabase(const QString &host, const QString &dbName,
                                     const QString &user, const QString &password)
{
    // 如果已有连接，先关闭
    if (m_db.isOpen()) {
        m_db.close();
    }

    // 设置连接参数
    m_db.setHostName(host);
    m_db.setPort(3306);
    m_db.setDatabaseName(dbName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    // 尝试连接
    if (!m_db.open()) {
        QSqlError error = m_db.lastError();
        m_lastError = QString("数据库连接失败: %1\n%2").arg(error.databaseText()).arg(error.driverText());
        qCritical() << m_lastError;
        return false;
    }

    //qDebug() << "成功连接到数据库:" << dbName;
    return true;
}

double DBManagement::readMoneyValue()
{
    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
        return -1;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT money FROM money LIMIT 1");

    if (!query.exec()) {
        m_lastError = "查询失败: " + query.lastError().text();
        return -2;
    }

    if (query.next()) {
        return query.value(0).toDouble();
    }

    m_lastError = "未找到金钱数据";
    return -3;
}

QString DBManagement::lastError() const
{
    return m_lastError;
}

bool DBManagement::isConnected() const
{
    return m_db.isOpen();
}
