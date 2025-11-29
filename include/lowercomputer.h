#ifndef LOWERCOMPUTER_H
#define LOWERCOMPUTER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QJsonObject>

// 前向声明
class DatabaseManager;

class LowerComputer : public QObject
{
    Q_OBJECT

public:
    explicit LowerComputer(QObject *parent = nullptr);
    ~LowerComputer();

    void startServer(quint16 port);
    void stopServer();
    bool isServerRunning() const;

    void setDatabaseManager(DatabaseManager *dbManager) { this->dbManager = dbManager; }

signals:
    void productionDataReceived(const QJsonObject &data);
    void statusChanged(const QString &status);

private slots:
    void onNewConnection();
    void onClientDisconnected();
    void sendProductionData();
    void onDataReceived();

private:
    float generateSensorData(float min, float max, float &lastValue, float variation);
    void saveToDatabase(const QJsonObject &data);
    void processCommand(const QString &command);

    QTcpServer *tcpServer;
    QTcpSocket *clientSocket;
    QTimer *dataTimer;
    DatabaseManager *dbManager;

    // 工业参数
    float lastTemperature;
    float lastPressure;
    float lastFlowRate;
    float lastVoltage;
    float lastCurrent;
    float lastSpeed;
    int lastStatus;

    bool autoSendEnabled;
};

#endif // LOWERCOMPUTER_H
