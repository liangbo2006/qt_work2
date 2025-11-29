#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDateTime>
#include <QVariant>

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool initDatabase();
    bool saveProductionData(float temperature, float pressure, float flowRate,
                            float voltage, float current, float speed, int status);
    QVector<QVector<QVariant>> getHistoryData(const QDateTime &start, const QDateTime &end);
    QVector<QVector<QVariant>> getAlarmData();

private:
    QSqlDatabase db;
public:
    bool isConnected() const { return db.isOpen(); }
    bool connect();
};

#endif // DATABASE_H
