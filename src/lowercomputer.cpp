#include "lowercomputer.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <QRandomGenerator>

LowerComputer::LowerComputer(QObject *parent) : QObject(parent), dbManager(nullptr)
{
    tcpServer = new QTcpServer(this);
    dataTimer = new QTimer(this);

    // 初始化工业参数
    lastTemperature = 85.0f;
    lastPressure = 0.8f;
    lastFlowRate = 25.0f;
    lastVoltage = 380.0f;
    lastCurrent = 45.0f;
    lastSpeed = 1480.0f;
    lastStatus = 1; // 正常运行
    autoSendEnabled = true;

    connect(tcpServer, &QTcpServer::newConnection, this, &LowerComputer::onNewConnection);
    connect(dataTimer, &QTimer::timeout, this, &LowerComputer::sendProductionData);
}

LowerComputer::~LowerComputer()
{
    stopServer();
}

void LowerComputer::startServer(quint16 port)
{
    if (tcpServer->isListening()) {
        tcpServer->close();
    }

    if (!tcpServer->listen(QHostAddress::Any, port)) {
        qDebug() << "Industrial Server could not start on port" << port;
        emit statusChanged("服务器启动失败");
    } else {
        qDebug() << "Industrial Server started on port" << port;
        emit statusChanged("服务器运行中");
    }
}

void LowerComputer::stopServer()
{
    if (dataTimer) {
        dataTimer->stop();
    }
    if (tcpServer) {
        tcpServer->close();
    }
    if (clientSocket) {
        clientSocket->close();
    }
    emit statusChanged("服务器已停止");
}

bool LowerComputer::isServerRunning() const
{
    return tcpServer && tcpServer->isListening();
}

void LowerComputer::onNewConnection()
{
    clientSocket = tcpServer->nextPendingConnection();
    connect(clientSocket, &QTcpSocket::disconnected, this, &LowerComputer::onClientDisconnected);
    connect(clientSocket, &QTcpSocket::readyRead, this, &LowerComputer::onDataReceived);

    qDebug() << "Industrial Client connected!";
    emit statusChanged("客户端已连接");

    if (autoSendEnabled) {
        dataTimer->start(2000); // 每2秒发送一次数据
    }
}

void LowerComputer::onClientDisconnected()
{
    qDebug() << "Industrial Client disconnected!";
    dataTimer->stop();
    emit statusChanged("客户端断开");
}

void LowerComputer::onDataReceived()
{
    if (!clientSocket) return;

    QByteArray data = clientSocket->readAll();
    QString command = QString::fromUtf8(data).trimmed();

    qDebug() << "Received command:" << command;
    processCommand(command);
}

void LowerComputer::processCommand(const QString &command)
{
    if (command == "START") {
        dataTimer->start(2000);
        autoSendEnabled = true;
        emit statusChanged("自动发送已启动");
    }
    else if (command == "STOP") {
        dataTimer->stop();
        autoSendEnabled = false;
        emit statusChanged("自动发送已停止");
    }
    else if (command == "SINGLE") {
        sendProductionData(); // 单次发送
    }
    else if (command.startsWith("INTERVAL")) {
        // 设置发送间隔，例如: INTERVAL 5000
        QStringList parts = command.split(" ");
        if (parts.size() == 2) {
            int interval = parts[1].toInt();
            if (interval >= 500) { // 最小间隔500ms
                dataTimer->setInterval(interval);
                emit statusChanged(QString("发送间隔设置为 %1ms").arg(interval));
            }
        }
    }
}

float LowerComputer::generateSensorData(float min, float max, float &lastValue, float variation)
{
    QRandomGenerator *generator = QRandomGenerator::global();
    double randomValue = generator->generateDouble();
    float change = (randomValue * 2 * variation) - variation;

    lastValue += change;

    // 保持在一定范围内
    if (lastValue < min) lastValue = min + 0.5f;
    if (lastValue > max) lastValue = max - 0.5f;

    return lastValue;
}

void LowerComputer::saveToDatabase(const QJsonObject &data)
{
    if (!dbManager) {
        qDebug() << "Database manager not set, cannot save data";
        return;
    }

    float temp = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flow = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();

    // 这里调用数据库保存方法
    // bool success = dbManager->saveProductionData(temp, pressure, flow, voltage, current, speed, status);
    // if (success) {
    //     qDebug() << "Data saved to database successfully";
    // } else {
    //     qDebug() << "Failed to save data to database";
    // }
    qDebug() << "Would save to database - Temp:" << temp << "Pressure:" << pressure;
}

void LowerComputer::sendProductionData()
{
    if (!clientSocket || clientSocket->state() != QAbstractSocket::ConnectedState)
        return;

    // 生成模拟工业数据
    float temperature = generateSensorData(80.0f, 95.0f, lastTemperature, 1.5f);
    float pressure = generateSensorData(0.6f, 1.2f, lastPressure, 0.1f);
    float flowRate = generateSensorData(20.0f, 30.0f, lastFlowRate, 2.0f);
    float voltage = generateSensorData(375.0f, 385.0f, lastVoltage, 2.0f);
    float current = generateSensorData(40.0f, 50.0f, lastCurrent, 1.0f);
    float speed = generateSensorData(1450.0f, 1500.0f, lastSpeed, 10.0f);

    // 模拟设备状态变化
    if (QRandomGenerator::global()->bounded(100) < 5) {
        lastStatus = QRandomGenerator::global()->bounded(4);
    }

    QJsonObject data;
    data["type"] = "production_data";
    data["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    data["temperature"] = temperature;
    data["pressure"] = pressure;
    data["flow_rate"] = flowRate;
    data["voltage"] = voltage;
    data["current"] = current;
    data["speed"] = speed;
    data["status"] = lastStatus;
    data["status_text"] = lastStatus == 0 ? "停机" :
                              lastStatus == 1 ? "运行" :
                              lastStatus == 2 ? "报警" : "维护";

    QJsonDocument doc(data);
    QString jsonString = doc.toJson(QJsonDocument::Compact);

    // 发送给TCP客户端
    clientSocket->write(jsonString.toUtf8());
    clientSocket->flush();

    // 保存到数据库
    saveToDatabase(data);

    // 发射信号
    emit productionDataReceived(data);

    qDebug() << "Sent and saved industrial data:" << jsonString;
}

