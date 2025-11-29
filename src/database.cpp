#include "database.h"
#include <QSqlError>
#include <QDebug>
#include <QSqlRecord>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent)
{
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("industrial_monitor.db");
}

DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::initDatabase()
{
    if (!db.open()) {
        qDebug() << "Database open error:" << db.lastError().text();
        return false;
    }

    QSqlQuery query;

    // 创建生产数据表
    QString createTable =
        "CREATE TABLE IF NOT EXISTS production_data ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "temperature REAL,"
        "pressure REAL,"
        "flow_rate REAL,"
        "voltage REAL,"
        "current REAL,"
        "speed REAL,"
        "status INTEGER)";

    if (!query.exec(createTable)) {
        qDebug() << "Create table error:" << query.lastError().text();
        return false;
    }

    // 创建报警记录表
    QString createAlarmTable =
        "CREATE TABLE IF NOT EXISTS alarm_log ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "parameter TEXT,"
        "value REAL,"
        "threshold REAL,"
        "message TEXT)";

    if (!query.exec(createAlarmTable)) {
        qDebug() << "Create alarm table error:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::saveProductionData(float temperature, float pressure, float flowRate,
                                         float voltage, float current, float speed, int status)
{
    QSqlQuery query;
    query.prepare("INSERT INTO production_data (temperature, pressure, flow_rate, voltage, current, speed, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(temperature);
    query.addBindValue(pressure);
    query.addBindValue(flowRate);
    query.addBindValue(voltage);
    query.addBindValue(current);
    query.addBindValue(speed);
    query.addBindValue(status);

    return query.exec();
}

QVector<QVector<QVariant>> DatabaseManager::getHistoryData(const QDateTime &start, const QDateTime &end)
{
    QVector<QVector<QVariant>> data;
    QSqlQuery query;

    query.prepare("SELECT timestamp, temperature, pressure, flow_rate, voltage, current, speed, status "
                  "FROM production_data WHERE timestamp BETWEEN ? AND ? ORDER BY timestamp");
    query.addBindValue(start.toString("yyyy-MM-dd hh:mm:ss"));
    query.addBindValue(end.toString("yyyy-MM-dd hh:mm:ss"));

    if (query.exec()) {
        while (query.next()) {
            QVector<QVariant> row;
            for (int i = 0; i < 8; ++i) {
                row.append(query.value(i));
            }
            data.append(row);
        }
    } else {
        qDebug() << "Query error:" << query.lastError().text();
    }

    return data;
}

QVector<QVector<QVariant>> DatabaseManager::getAlarmData()
{
    QVector<QVector<QVariant>> data;
    QSqlQuery query;

    query.prepare("SELECT timestamp, parameter, value, threshold, message "
                  "FROM alarm_log ORDER BY timestamp DESC LIMIT 100");

    if (query.exec()) {
        while (query.next()) {
            QVector<QVariant> row;
            for (int i = 0; i < 5; ++i) {
                row.append(query.value(i));
            }
            data.append(row);
        }
    }

    return data;
}
