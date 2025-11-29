#include "webserver.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>
#include <QHostAddress>

WebServer::WebServer(DatabaseManager *dbManager, QObject *parent)
    : QObject(parent), dbManager(dbManager)
{
    tcpServer = new QTcpServer(this);
    connect(tcpServer, &QTcpServer::newConnection, this, &WebServer::onNewConnection);
}

void WebServer::startServer(quint16 port)
{
    if (tcpServer->listen(QHostAddress::Any, port)) {
        qDebug() << "Web服务器已启动，端口:" << port;
    } else {
        qDebug() << "Web服务器启动失败!";
    }
}

void WebServer::onNewConnection()
{
    QTcpSocket *client = tcpServer->nextPendingConnection();
    connect(client, &QTcpSocket::readyRead, this, &WebServer::onClientData);
    connect(client, &QTcpSocket::disconnected, this, &WebServer::onClientDisconnected);

    clientBuffers[client] = QByteArray();
}

void WebServer::onClientData()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (!client) return;

    QByteArray data = client->readAll();
    clientBuffers[client] += data;

    if (clientBuffers[client].contains("\r\n\r\n")) {
        handleHttpRequest(client, clientBuffers[client]);
        clientBuffers[client].clear();
    }
}

void WebServer::onClientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        clientBuffers.remove(client);
        client->deleteLater();
    }
}

void WebServer::handleHttpRequest(QTcpSocket *client, const QByteArray &request)
{
    QString requestStr = QString::fromUtf8(request);
    QStringList lines = requestStr.split("\r\n");

    if (lines.isEmpty()) return;

    QString requestLine = lines[0];
    QStringList parts = requestLine.split(" ");
    if (parts.size() < 2) return;

    QString method = parts[0];
    QString path = parts[1];

    qDebug() << "HTTP请求:" << method << path;

    if (path == "/" || path == "/index.html") {
        sendHttpResponse(client, generateDashboardHtml());
    } else if (path == "/mobile") {
        sendHttpResponse(client, generateMobileHtml());
    } else if (path == "/api/data") {
        QDateTime end = QDateTime::currentDateTime();
        QDateTime start = end.addDays(-1);

        auto historyData = dbManager->getHistoryData(start, end);
        QJsonArray dataArray;

        for (const auto &row : historyData) {
            QJsonObject item;
            item["time"] = row[0].toString();
            item["temperature"] = row[1].toDouble();
            item["pressure"] = row[2].toDouble();
            item["flow"] = row[3].toDouble();
            item["voltage"] = row[4].toDouble();
            dataArray.append(item);
        }

        QJsonObject response;
        response["status"] = "success";
        response["data"] = dataArray;

        sendJsonResponse(client, response);
    } else {
        sendHttpResponse(client, "<h1>404 Not Found</h1>", "text/html");
    }
}

void WebServer::sendHttpResponse(QTcpSocket *client, const QByteArray &content, const QString &contentType)
{
    QByteArray response = "HTTP/1.1 200 OK\r\n";
    response += "Content-Type: " + contentType.toUtf8() + "; charset=utf-8\r\n";
    response += "Content-Length: " + QByteArray::number(content.size()) + "\r\n";
    response += "Connection: close\r\n";
    response += "Access-Control-Allow-Origin: *\r\n";
    response += "\r\n";
    response += content;

    client->write(response);
    client->disconnectFromHost();
}

void WebServer::sendJsonResponse(QTcpSocket *client, const QJsonObject &json)
{
    QJsonDocument doc(json);
    sendHttpResponse(client, doc.toJson(), "application/json");
}

QByteArray WebServer::generateDashboardHtml()
{
    return R"(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>工业生产监控系统</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        body { font-family: Arial, sans-serif; margin: 0; padding: 20px; background: #1a1a1a; color: white; }
        .container { max-width: 1200px; margin: 0 auto; }
        .header { text-align: center; color: #00CED1; margin-bottom: 30px; }
        .dashboard { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 20px; margin-bottom: 30px; }
        .gauge-card { background: #2d2d2d; padding: 20px; border-radius: 10px; border-left: 4px solid #00CED1; }
        .gauge-value { font-size: 28px; font-weight: bold; text-align: center; margin: 10px 0; color: #00FF00; }
        .gauge-label { text-align: center; color: #CCCCCC; }
        .status-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; }
        .status-card { background: #2d2d2d; padding: 20px; border-radius: 10px; }
        .alarm { border-left: 4px solid #FF4444; }
        .normal { border-left: 4px solid #00FF00; }
        .warning { border-left: 4px solid #FFAA00; }
        .chart-container { background: #2d2d2d; padding: 20px; border-radius: 10px; margin-bottom: 20px; }
        .mobile-link { text-align: center; margin: 20px 0; }
        .mobile-link a { background: #00CED1; color: black; padding: 10px 20px; text-decoration: none; border-radius: 5px; font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🏭 工业生产监控系统</h1>
            <p>实时生产数据监控平台</p>
        </div>

        <div class="mobile-link">
            <a href="/mobile">📱 手机监控界面</a>
        </div>

        <div class="dashboard" id="dashboard">
            <!-- 仪表盘数据将通过JavaScript动态更新 -->
        </div>

        <div class="status-grid" id="statusGrid">
            <!-- 状态信息 -->
        </div>

        <div class="chart-container">
            <canvas id="productionChart"></canvas>
        </div>
    </div>

    <script>
        let productionChart;

        function updateDashboard() {
            fetch('/api/data')
                .then(response => response.json())
                .then(data => {
                    if (data.status === 'success') {
                        updateGauges(data.data);
                        updateStatus(data.data);
                        updateProductionChart(data.data);
                    }
                })
                .catch(error => console.error('Error:', error));
        }

        function updateGauges(data) {
            if (data.length === 0) return;

            const latest = data[data.length - 1];
            const dashboardHtml = `
                <div class="gauge-card">
                    <div class="gauge-label">🌡️ 温度</div>
                    <div class="gauge-value">${latest.temperature}°C</div>
                    <div class="gauge-label">${getGaugeStatus('temp', latest.temperature)}</div>
                </div>
                <div class="gauge-card">
                    <div class="gauge-label">⚡ 压力</div>
                    <div class="gauge-value">${latest.pressure}MPa</div>
                    <div class="gauge-label">${getGaugeStatus('pressure', latest.pressure)}</div>
                </div>
                <div class="gauge-card">
                    <div class="gauge-label">🌊 流量</div>
                    <div class="gauge-value">${latest.flow}m³/h</div>
                    <div class="gauge-label">${getGaugeStatus('flow', latest.flow)}</div>
                </div>
                <div class="gauge-card">
                    <div class="gauge-label">🔌 电压</div>
                    <div class="gauge-value">${latest.voltage}V</div>
                    <div class="gauge-label">${getGaugeStatus('voltage', latest.voltage)}</div>
                </div>
            `;

            document.getElementById('dashboard').innerHTML = dashboardHtml;
        }

        function getGaugeStatus(type, value) {
            const thresholds = {
                temp: { min: 80, max: 95 },
                pressure: { min: 0.6, max: 1.0 },
                flow: { min: 20, max: 30 },
                voltage: { min: 375, max: 385 }
            };

            const t = thresholds[type];
            if (value < t.min) return '<span style="color: #FF4444;">偏低</span>';
            if (value > t.max) return '<span style="color: #FF4444;">偏高</span>';
            return '<span style="color: #00FF00;">正常</span>';
        }

        function updateStatus(data) {
            if (data.length === 0) return;

            const latest = data[data.length - 1];
            let statusClass = 'normal';
            let statusText = '生产正常';

            if (latest.temperature > 95 || latest.pressure > 1.0) {
                statusClass = 'alarm';
                statusText = '设备报警';
            } else if (latest.temperature > 92 || latest.pressure > 0.9) {
                statusClass = 'warning';
                statusText = '参数预警';
            }

            const statusHtml = `
                <div class="status-card ${statusClass}">
                    <h3>设备状态</h3>
                    <div style="font-size: 24px; margin: 10px 0;">${statusText}</div>
                    <div>温度: ${latest.temperature}°C</div>
                    <div>压力: ${latest.pressure}MPa</div>
                    <div>流量: ${latest.flow}m³/h</div>
                    <div>更新时间: ${new Date().toLocaleTimeString()}</div>
                </div>
                <div class="status-card">
                    <h3>生产信息</h3>
                    <div>电流: ${latest.current}A</div>
                    <div>转速: ${latest.speed}RPM</div>
                    <div>运行时长: ${Math.floor(Math.random() * 24)}小时</div>
                    <div>今日产量: ${Math.floor(Math.random() * 1000)}件</div>
                </div>
            `;

            document.getElementById('statusGrid').innerHTML = statusHtml;
        }

        function updateProductionChart(data) {
            const ctx = document.getElementById('productionChart').getContext('2d');
            const times = data.map(d => d.time.split(' ')[1]);
            const temperatures = data.map(d => d.temperature);
            const pressures = data.map(d => d.pressure * 100);

            if (productionChart) {
                productionChart.destroy();
            }

            productionChart = new Chart(ctx, {
                type: 'line',
                data: {
                    labels: times,
                    datasets: [
                        {
                            label: '温度 (°C)',
                            data: temperatures,
                            borderColor: 'rgb(255, 99, 132)',
                            backgroundColor: 'rgba(255, 99, 132, 0.1)',
                            yAxisID: 'y',
                            tension: 0.4
                        },
                        {
                            label: '压力 (x100)',
                            data: pressures,
                            borderColor: 'rgb(54, 162, 235)',
                            backgroundColor: 'rgba(54, 162, 235, 0.1)',
                            yAxisID: 'y1',
                            tension: 0.4
                        }
                    ]
                },
                options: {
                    responsive: true,
                    interaction: { mode: 'index', intersect: false },
                    scales: {
                        y: {
                            type: 'linear',
                            display: true,
                            position: 'left',
                            title: { display: true, text: '温度 (°C)' },
                            grid: { color: 'rgba(255,255,255,0.1)' }
                        },
                        y1: {
                            type: 'linear',
                            display: true,
                            position: 'right',
                            title: { display: true, text: '压力 (x100)' },
                            grid: { drawOnChartArea: false }
                        },
                        x: {
                            grid: { color: 'rgba(255,255,255,0.1)' }
                        }
                    },
                    plugins: {
                        legend: {
                            labels: { color: 'white' }
                        }
                    }
                }
            });
        }

        updateDashboard();
        setInterval(updateDashboard, 3000);
    </script>
</body>
</html>
    )";
}

QByteArray WebServer::generateMobileHtml()
{
    return R"(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>工业监控 - 手机版</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; padding: 20px; }
        .container { max-width: 400px; margin: 0 auto; }
        .header { text-align: center; color: white; margin-bottom: 30px; padding: 20px; }
        .card { background: white; border-radius: 15px; padding: 20px; margin-bottom: 15px; box-shadow: 0 10px 30px rgba(0,0,0,0.2); }
        .sensor-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; }
        .sensor-item { text-align: center; padding: 15px; }
        .sensor-icon { font-size: 24px; margin-bottom: 10px; }
        .sensor-value { font-size: 20px; font-weight: bold; margin: 5px 0; }
        .sensor-unit { font-size: 12px; color: #666; }
        .status { font-size: 12px; padding: 3px 8px; border-radius: 10px; display: inline-block; }
        .status-normal { background: #d4edda; color: #155724; }
        .status-warning { background: #fff3cd; color: #856404; }
        .status-danger { background: #f8d7da; color: #721c24; }
        .back-link { text-align: center; margin-top: 20px; }
        .back-link a { color: white; text-decoration: none; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🏭 工业监控</h1>
            <p>手机实时监控界面</p>
        </div>

        <div class="card">
            <div class="sensor-grid" id="sensorGrid">
                <!-- 传感器数据将通过JavaScript动态更新 -->
            </div>
        </div>

        <div class="card">
            <h3 style="margin-bottom: 15px;">实时状态</h3>
            <div id="statusInfo">
                <!-- 状态信息 -->
            </div>
        </div>

        <div class="back-link">
            <a href="/">← 返回电脑版</a>
        </div>
    </div>

    <script>
        function updateMobileData() {
            fetch('/api/data')
                .then(response => response.json())
                .then(data => {
                    if (data.status === 'success' && data.data.length > 0) {
                        const latest = data.data[data.data.length - 1];
                        updateSensorGrid(latest);
                        updateStatusInfo(latest);
                    }
                })
                .catch(error => console.error('Error:', error));
        }

        function updateSensorGrid(data) {
            const sensors = [
                { icon: '🌡️', name: '温度', value: data.temperature, unit: '°C', type: 'temp' },
                { icon: '⚡', name: '压力', value: data.pressure, unit: 'MPa', type: 'pressure' },
                { icon: '🌊', name: '流量', value: data.flow, unit: 'm³/h', type: 'flow' },
                { icon: '🔌', name: '电压', value: data.voltage, unit: 'V', type: 'voltage' }
            ];

            let html = '';
            sensors.forEach(sensor => {
                const status = getStatus(sensor.type, sensor.value);
                html += `
                    <div class="sensor-item">
                        <div class="sensor-icon">${sensor.icon}</div>
                        <div class="sensor-name">${sensor.name}</div>
                        <div class="sensor-value">${sensor.value}</div>
                        <div class="sensor-unit">${sensor.unit}</div>
                        <div class="status status-${status.class}">${status.text}</div>
                    </div>
                `;
            });

            document.getElementById('sensorGrid').innerHTML = html;
        }

        function updateStatusInfo(data) {
            let warnings = [];

            if (data.temperature < 80 || data.temperature > 95) {
                warnings.push('温度异常');
            }
            if (data.pressure < 0.6 || data.pressure > 1.0) {
                warnings.push('压力异常');
            }
            if (data.flow < 20 || data.flow > 30) {
                warnings.push('流量异常');
            }
            if (data.voltage < 375 || data.voltage > 385) {
                warnings.push('电压异常');
            }

            let statusHtml;
            if (warnings.length === 0) {
                statusHtml = '<div style="color: green; text-align: center;">✅ 所有参数正常</div>';
            } else {
                statusHtml = '<div style="color: red; text-align: center;">⚠️ 警告: ' + warnings.join('，') + '</div>';
            }

            statusHtml += `<div style="text-align: center; margin-top: 10px; font-size: 12px; color: #666;">更新时间: ${new Date().toLocaleTimeString()}</div>`;

            document.getElementById('statusInfo').innerHTML = statusHtml;
        }

        function getStatus(type, value) {
            const thresholds = {
                temp: { min: 80, max: 95 },
                pressure: { min: 0.6, max: 1.0 },
                flow: { min: 20, max: 30 },
                voltage: { min: 375, max: 385 }
            };

            const t = thresholds[type];
            if (value < t.min) return { class: 'danger', text: '偏低' };
            if (value > t.max) return { class: 'danger', text: '偏高' };
            return { class: 'normal', text: '正常' };
        }

        updateMobileData();
        setInterval(updateMobileData, 3000);
    </script>
</body>
</html>
    )";
}
