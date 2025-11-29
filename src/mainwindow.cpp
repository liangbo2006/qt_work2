#include "mainwindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QHeaderView>
#include <QFileDialog>
#include <QStatusBar>
#include <QToolBar>
#include "lowercomputerwindow.h"
// MainWindow 构造函数

MainWindow::MainWindow(DatabaseManager *dbManager, QWidget *parent)
    : QMainWindow(parent), dbManager(dbManager)
{
    setupUI();

    tcpSocket = new QTcpSocket(this);

    connect(tcpSocket, &QTcpSocket::connected, this, &MainWindow::onConnected);
    connect(tcpSocket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
    connect(tcpSocket, &QTcpSocket::readyRead, this, &MainWindow::onDataReceived);

    // 连接下位机
    tcpSocket->connectToHost("127.0.0.1", 8888);

    // 状态栏
    statusBar()->showMessage("系统就绪");
}
void MainWindow::onProductionDataFromLowerComputer(const QJsonObject &data)
{
    // 更新实时显示
    updateRealTimeDisplay(data);

    // 保存到数据库
    float temp = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flow = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();

    if (dbManager) {
        dbManager->saveProductionData(temp, pressure, flow, voltage, current, speed, status);
    }

    // 在状态栏显示接收来源
    statusBar()->showMessage("从下位机接收数据: " +
                             QString::number(temp, 'f', 1) + "°C - " +
                             QDateTime::currentDateTime().toString("hh:mm:ss"));
}
MainWindow::~MainWindow()
{
    // 清理资源
    if (tcpSocket) {
        tcpSocket->disconnectFromHost();
        tcpSocket->deleteLater();
    }
}

void MainWindow::setupUI()
{
    // 只创建一个工具栏
    QToolBar *toolBar = addToolBar("主工具栏");

    // 添加标签页切换动作
    toolBar->addAction("仪表盘", this, [this](){
        static_cast<QTabWidget*>(centralWidget())->setCurrentIndex(0);
    });
    toolBar->addAction("实时数据", this, [this](){
        static_cast<QTabWidget*>(centralWidget())->setCurrentIndex(1);
    });
    toolBar->addAction("历史趋势", this, [this](){
        static_cast<QTabWidget*>(centralWidget())->setCurrentIndex(2);
    });
    toolBar->addAction("报警记录", this, [this](){
        static_cast<QTabWidget*>(centralWidget())->setCurrentIndex(3);
    });

    // 添加下位机界面按钮
    /*toolBar->addAction("下位机界面", this, [this](){
        static LowerComputerWindow *lowerWin = nullptr;
        if (!lowerWin) {
            lowerWin = new LowerComputerWindow(this);
            lowerWin->setWindowFlags(lowerWin->windowFlags() | Qt::Window);
        }
        lowerWin->show();
        lowerWin->raise();
        lowerWin->activateWindow();
    });*/

    // 创建标签页
    QTabWidget *tabWidget = new QTabWidget(this);
    setupDashboardTab();
    setupDataTableTab();
    setupHistoryTab();
    setupAlarmTab();
    setupConnectionTab();

    tabWidget->addTab(dashboardTab, "🏭 生产仪表盘");
    tabWidget->addTab(dataTableTab, "📊 实时数据");
    tabWidget->addTab(historyTab, "📈 历史趋势");
    tabWidget->addTab(alarmTab, "⚠️ 报警记录");
    tabWidget->addTab(connectionTab, "🔗 系统连接");

    setCentralWidget(tabWidget);
}

void MainWindow::setupDashboardTab()
{
    dashboardTab = new QWidget();
    QHBoxLayout *mainLayout = new QHBoxLayout(dashboardTab);

    // 左侧仪表盘区域
    QWidget *gaugeWidget = new QWidget();
    QVBoxLayout *gaugeLayout = new QVBoxLayout(gaugeWidget);

    // 创建仪表盘布局
    QGridLayout *gridLayout = new QGridLayout();

    // 创建仪表盘
    tempGauge = new QCustomPlot();
    pressureGauge = new QCustomPlot();
    flowGauge = new QCustomPlot();
    voltageGauge = new QCustomPlot();
    currentGauge = new QCustomPlot();
    speedGauge = new QCustomPlot();

    // 设置仪表盘
    setupGauges();

    // 添加到网格布局
    gridLayout->addWidget(createGaugeGroup(tempGauge, "温度"), 0, 0);
    gridLayout->addWidget(createGaugeGroup(pressureGauge, "压力"), 0, 1);
    gridLayout->addWidget(createGaugeGroup(flowGauge, "流量"), 0, 2);
    gridLayout->addWidget(createGaugeGroup(voltageGauge, "电压"), 1, 0);
    gridLayout->addWidget(createGaugeGroup(currentGauge, "电流"), 1, 1);
    gridLayout->addWidget(createGaugeGroup(speedGauge, "转速"), 1, 2);

    gaugeLayout->addLayout(gridLayout);

    // 右侧状态面板
    QWidget *statusPanel = new QWidget();
    statusPanel->setMaximumWidth(400);
    QVBoxLayout *statusLayout = new QVBoxLayout(statusPanel);

    // 设备状态
    QGroupBox *statusGroup = new QGroupBox("设备状态");
    QVBoxLayout *statusGroupLayout = new QVBoxLayout(statusGroup);

    statusLabel = new QLabel("等待数据...");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("font-size: 24px; font-weight: bold; padding: 20px;");
    statusGroupLayout->addWidget(statusLabel);

    // 参数进度条（保留原来的进度条）
    QGroupBox *paramGroup = new QGroupBox("参数监控");
    QGridLayout *paramLayout = new QGridLayout(paramGroup);

    tempBar = new QProgressBar();
    tempBar->setRange(0, 120);
    tempBar->setFormat("温度: %v °C");

    pressureBar = new QProgressBar();
    pressureBar->setRange(0, 200);
    pressureBar->setFormat("压力: %v MPa");

    flowBar = new QProgressBar();
    flowBar->setRange(0, 50);
    flowBar->setFormat("流量: %v m³/h");

    paramLayout->addWidget(new QLabel("温度监控:"), 0, 0);
    paramLayout->addWidget(tempBar, 0, 1);
    paramLayout->addWidget(new QLabel("压力监控:"), 1, 0);
    paramLayout->addWidget(pressureBar, 1, 1);
    paramLayout->addWidget(new QLabel("流量监控:"), 2, 0);
    paramLayout->addWidget(flowBar, 2, 1);

    statusLayout->addWidget(statusGroup);
    statusLayout->addWidget(paramGroup);
    statusLayout->addStretch();

    mainLayout->addWidget(gaugeWidget);
    mainLayout->addWidget(statusPanel);
}
void MainWindow::setupDataTableTab()
{
    dataTableTab = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(dataTableTab);

    // 工具栏
    QHBoxLayout *toolLayout = new QHBoxLayout();
    refreshTableBtn = new QPushButton("刷新数据");
    exportBtn = new QPushButton("导出报表");

    toolLayout->addWidget(refreshTableBtn);
    toolLayout->addWidget(exportBtn);
    toolLayout->addStretch();

    // 数据表格
    dataTable = new QTableWidget();
    dataTable->setColumnCount(9);
    dataTable->setHorizontalHeaderLabels({
        "时间", "温度(°C)", "压力(MPa)", "流量(m³/h)",
        "电压(V)", "电流(A)", "转速(RPM)", "状态", "备注"
    });

    // 设置表格样式
    dataTable->setStyleSheet(
        "QTableWidget { gridline-color: #D0D0D0; font-size: 10px; }"
        "QHeaderView::section { background-color: #2F4F4F; color: white; padding: 5px; font-weight: bold; }"
        "QTableWidget::item { padding: 3px; }"
        );

    dataTable->horizontalHeader()->setStretchLastSection(true);
    dataTable->setAlternatingRowColors(true);
    dataTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    mainLayout->addLayout(toolLayout);
    mainLayout->addWidget(dataTable);

    connect(refreshTableBtn, &QPushButton::clicked, this, &MainWindow::refreshDataTable);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::exportToCSV);
}

void MainWindow::setupHistoryTab()
{
    historyTab = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(historyTab);

    // 时间选择控件
    QHBoxLayout *timeLayout = new QHBoxLayout();
    startTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime().addDays(-1));
    endTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime());
    queryBtn = new QPushButton("查询趋势");

    timeLayout->addWidget(new QLabel("开始时间:"));
    timeLayout->addWidget(startTimeEdit);
    timeLayout->addWidget(new QLabel("结束时间:"));
    timeLayout->addWidget(endTimeEdit);
    timeLayout->addWidget(queryBtn);
    timeLayout->addStretch();

    // 历史图表
    historyPlot = new QCustomPlot();
    historyPlot->xAxis->setLabel("时间");
    historyPlot->yAxis->setLabel("数值");
    historyPlot->legend->setVisible(true);

    mainLayout->addLayout(timeLayout);
    mainLayout->addWidget(historyPlot);

    connect(queryBtn, &QPushButton::clicked, this, &MainWindow::updateHistoryChart);
}

void MainWindow::setupAlarmTab()
{
    alarmTab = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(alarmTab);

    alarmTable = new QTableWidget();
    alarmTable->setColumnCount(5);
    alarmTable->setHorizontalHeaderLabels({
        "时间", "参数", "当前值", "阈值", "报警信息"
    });

    alarmTable->setStyleSheet(
        "QTableWidget { gridline-color: #D0D0D0; }"
        "QHeaderView::section { background-color: #8B0000; color: white; padding: 5px; }"
        "QTableWidget::item { padding: 5px; }"
        );

    alarmTable->horizontalHeader()->setStretchLastSection(true);

    mainLayout->addWidget(alarmTable);
}

void MainWindow::setupConnectionTab()
{
    connectionTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(connectionTab);

    connectionStatus = new QLabel("连接状态: 未连接");
    reconnectBtn = new QPushButton("重新连接");

    layout->addWidget(connectionStatus);
    layout->addWidget(reconnectBtn);
    layout->addStretch();

    connect(reconnectBtn, &QPushButton::clicked, this, &MainWindow::onReconnectClicked);
}

void MainWindow::onConnected()
{
    connectionStatus->setText("连接状态: 已连接到PLC");
    connectionStatus->setStyleSheet("color: green; font-weight: bold;");
    statusBar()->showMessage("已连接到工业PLC");
}

void MainWindow::onDisconnected()
{
    connectionStatus->setText("连接状态: 连接断开");
    connectionStatus->setStyleSheet("color: red; font-weight: bold;");
    statusBar()->showMessage("PLC连接断开");
}

void MainWindow::onReconnectClicked()
{
    tcpSocket->abort();
    tcpSocket->connectToHost("127.0.0.1", 8888);
    statusBar()->showMessage("正在重新连接PLC...");
}

void MainWindow::onDataReceived()
{
    QByteArray data = tcpSocket->readAll();
    QString jsonString = QString::fromUtf8(data);

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8(), &error);

    if (error.error == QJsonParseError::NoError && doc.isObject()) {
        QJsonObject jsonObj = doc.object();
        QString type = jsonObj["type"].toString();

        if (type == "production_data") {
            updateRealTimeDisplay(jsonObj);

            // 保存到数据库
            float temp = jsonObj["temperature"].toDouble();
            float pressure = jsonObj["pressure"].toDouble();
            float flow = jsonObj["flow_rate"].toDouble();
            float voltage = jsonObj["voltage"].toDouble();
            float current = jsonObj["current"].toDouble();
            float speed = jsonObj["speed"].toDouble();
            int status = jsonObj["status"].toInt();

            if (dbManager) {
                dbManager->saveProductionData(temp, pressure, flow, voltage, current, speed, status);
            }
        }
    }
}

/*void MainWindow::updateRealTimeDisplay(const QJsonObject &data)
{
    float temp = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flow = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();
    QString statusText = data["status_text"].toString();

    // 更新LCD显示
    if (tempLCD) tempLCD->display(QString::number(temp, 'f', 1));
    if (pressureLCD) pressureLCD->display(QString::number(pressure, 'f', 2));
    if (flowLCD) flowLCD->display(QString::number(flow, 'f', 1));
    if (voltageLCD) voltageLCD->display(QString::number(voltage, 'f', 1));
    if (currentLCD) currentLCD->display(QString::number(current, 'f', 1));
    if (speedLCD) speedLCD->display(QString::number(speed, 'f', 0));

    // 更新进度条
    if (tempBar) tempBar->setValue(temp);
    if (pressureBar) pressureBar->setValue(pressure * 100);
    if (flowBar) flowBar->setValue(flow);

    // 更新状态
    QString statusColor;
    switch(status) {
    case 0: statusColor = "gray"; break;   // 停机
    case 1: statusColor = "green"; break;  // 运行
    case 2: statusColor = "red"; break;    // 报警
    case 3: statusColor = "orange"; break; // 维护
    default: statusColor = "blue";
    }

    if (statusLabel) {
        statusLabel->setText(statusText);
        statusLabel->setStyleSheet(QString("font-size: 24px; font-weight: bold; padding: 20px; color: %1;").arg(statusColor));
    }

    // 更新状态栏
    statusBar()->showMessage(QString("最新数据: 温度 %1°C | 压力 %2MPa | 状态: %3")
                                 .arg(temp, 0, 'f', 1)
                                 .arg(pressure, 0, 'f', 2)
                                 .arg(statusText));
}
*/
void MainWindow::refreshDataTable()
{
    if (!dbManager) return;

    // 获取最近数据
    QDateTime end = QDateTime::currentDateTime();
    QDateTime start = end.addDays(-1);

    auto historyData = dbManager->getHistoryData(start, end);

    dataTable->setRowCount(historyData.size());

    for (int i = 0; i < historyData.size(); ++i) {
        const auto &rowData = historyData[i];

        // 时间
        QDateTime timestamp = QDateTime::fromString(rowData[0].toString(), "yyyy-MM-dd hh:mm:ss");
        dataTable->setItem(i, 0, new QTableWidgetItem(timestamp.toString("MM-dd hh:mm")));

        // 温度
        double temp = rowData[1].toDouble();
        QTableWidgetItem *tempItem = new QTableWidgetItem(QString::number(temp, 'f', 1));
        if (temp > 95) tempItem->setBackground(QBrush(QColor(255, 200, 200)));
        else if (temp < 80) tempItem->setBackground(QBrush(QColor(200, 200, 255)));
        dataTable->setItem(i, 1, tempItem);

        // 压力
        double pressure = rowData[2].toDouble();
        QTableWidgetItem *pressureItem = new QTableWidgetItem(QString::number(pressure, 'f', 2));
        if (pressure > 1.0) pressureItem->setBackground(QBrush(QColor(255, 200, 200)));
        dataTable->setItem(i, 2, pressureItem);

        // 流量
        double flow = rowData[3].toDouble();
        dataTable->setItem(i, 3, new QTableWidgetItem(QString::number(flow, 'f', 1)));

        // 电压
        double voltage = rowData[4].toDouble();
        dataTable->setItem(i, 4, new QTableWidgetItem(QString::number(voltage, 'f', 1)));

        // 电流
        double current = rowData[5].toDouble();
        dataTable->setItem(i, 5, new QTableWidgetItem(QString::number(current, 'f', 1)));

        // 转速
        double speed = rowData[6].toDouble();
        dataTable->setItem(i, 6, new QTableWidgetItem(QString::number(speed, 'f', 0)));

        // 状态
        int status = rowData[7].toInt();
        QString statusText = status == 0 ? "停机" : status == 1 ? "运行" : status == 2 ? "报警" : "维护";
        QTableWidgetItem *statusItem = new QTableWidgetItem(statusText);

        QColor statusColor;
        switch(status) {
        case 0: statusColor = QColor(200, 200, 200); break;
        case 1: statusColor = QColor(144, 238, 144); break;
        case 2: statusColor = QColor(255, 182, 193); break;
        case 3: statusColor = QColor(255, 215, 0); break;
        }
        statusItem->setBackground(QBrush(statusColor));
        dataTable->setItem(i, 7, statusItem);

        // 备注
        QString remark = "";
        if (temp > 95) remark += "高温 ";
        if (pressure > 1.0) remark += "高压 ";
        if (remark.isEmpty()) remark = "正常";
        dataTable->setItem(i, 8, new QTableWidgetItem(remark));
    }

    dataTable->resizeColumnsToContents();
}

void MainWindow::updateHistoryChart()
{
    if (!dbManager) return;

    QDateTime start = startTimeEdit->dateTime();
    QDateTime end = endTimeEdit->dateTime();

    auto historyData = dbManager->getHistoryData(start, end);

    if (historyData.isEmpty()) {
        // 如果没有数据，显示测试数据
        QVector<double> x(101), y(101);
        for (int i = 0; i < 101; ++i) {
            x[i] = i;
            y[i] = 80 + qSin(i / 10.0) * 5; // 模拟温度波动
        }

        historyPlot->clearGraphs();
        QCPGraph *graph = historyPlot->addGraph();
        graph->setData(x, y);
        graph->setPen(QPen(Qt::blue, 2));
        graph->setName("温度趋势");

        historyPlot->xAxis->setLabel("时间点");
        historyPlot->yAxis->setLabel("温度 (°C)");
        historyPlot->legend->setVisible(true);

        historyPlot->rescaleAxes();
        historyPlot->replot();
        return;
    }

    historyPlot->clearGraphs();

    // 创建多条曲线
    QVector<QCPGraph*> graphs;
    for (int i = 0; i < 6; ++i) { // 温度、压力、流量
        graphs.append(historyPlot->addGraph());
    }

    QStringList titles = {"温度", "压力", "流量","电压","电流","转速"};
    QList<QColor> colors = {Qt::red, Qt::blue, Qt::green,Qt::black,Qt::yellow,Qt::darkBlue};

    QVector<QVector<double>> xData(6), yData(6);

    for (int i = 0; i < historyData.size(); ++i) {
        double timeValue = i; // 使用索引作为X轴

        // 温度
        xData[0].append(timeValue);
        yData[0].append(historyData[i][1].toDouble());

        // 压力
        xData[1].append(timeValue);
        yData[1].append(historyData[i][2].toDouble());

        // 流量
        xData[2].append(timeValue);
        yData[2].append(historyData[i][3].toDouble());
        xData[3].append(timeValue);
        yData[3].append(historyData[i][4].toDouble());
        xData[4].append(timeValue);
        yData[4].append(historyData[i][5].toDouble());
        xData[5].append(timeValue);
        yData[5].append(historyData[i][6].toDouble());
    }

    for (int i = 0; i < 6; ++i) {
        graphs[i]->setData(xData[i], yData[i]);
        graphs[i]->setName(titles[i]);
        graphs[i]->setPen(QPen(colors[i], 2));
    }

    historyPlot->xAxis->setLabel("数据点");
    historyPlot->yAxis->setLabel("数值");
    historyPlot->legend->setVisible(true);
    historyPlot->rescaleAxes();
    historyPlot->replot();
}

void MainWindow::exportToCSV()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出生产数据", "生产数据报表.csv", "CSV文件 (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法创建文件！");
        return;
    }

    QTextStream stream(&file);
    stream << "时间,温度(°C),压力(MPa),流量(m³/h),电压(V),电流(A),转速(RPM),状态,备注\n";

    int rowCount = dataTable->rowCount();
    for (int i = 0; i < rowCount; ++i) {
        QStringList rowData;
        for (int j = 0; j < dataTable->columnCount(); ++j) {
            QTableWidgetItem *item = dataTable->item(i, j);
            rowData << (item ? item->text() : "");
        }
        stream << rowData.join(",") << "\n";
    }

    file.close();
    QMessageBox::information(this, "导出成功", "生产数据已导出到: " + fileName);
}
/*void MainWindow::onProductionDataFromLowerComputer(const QJsonObject &data)
{
    // 更新实时显示
    updateRealTimeDisplay(data);

    // 保存到数据库
    float temp = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flow = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();

    if (dbManager) {
        dbManager->saveProductionData(temp, pressure, flow, voltage, current, speed, status);
    }

    // 在状态栏显示接收来源
    statusBar()->showMessage("从下位机接收数据: " +
                             QString::number(temp, 'f', 1) + "°C - " +
                             QDateTime::currentDateTime().toString("hh:mm:ss"));
}
*/
void MainWindow::setupGauges()
{
    // 温度仪表盘 (0-120°C)
    updateGauge(tempGauge, 0, 0, 120, "温度", "°C", QColor(255, 100, 100));

    // 压力仪表盘 (0-2.0 MPa)
    updateGauge(pressureGauge, 0, 0, 2.0, "压力", "MPa", QColor(100, 150, 255));

    // 流量仪表盘 (0-50 m³/h)
    updateGauge(flowGauge, 0, 0, 50, "流量", "m³/h", QColor(100, 200, 100));

    // 电压仪表盘 (0-500 V)
    updateGauge(voltageGauge, 0, 0, 500, "电压", "V", QColor(255, 200, 100));

    // 电流仪表盘 (0-100 A)
    updateGauge(currentGauge, 0, 0, 100, "电流", "A", QColor(200, 100, 255));

    // 转速仪表盘 (0-2000 RPM)
    updateGauge(speedGauge, 0, 0, 2000, "转速", "RPM", QColor(100, 200, 255));
}

void MainWindow::updateGauge(QCustomPlot *gauge, double value, double minValue, double maxValue,
                             const QString &title, const QString &unit, const QColor &color)
{
    gauge->clearPlottables();
    gauge->clearItems();

    // 设置图表大小
    gauge->setMinimumSize(180, 180);
    gauge->setMaximumSize(220, 220);

    // 创建进度条样式的仪表盘
    QCPBars *bars = new QCPBars(gauge->xAxis, gauge->yAxis);

    // 设置数据
    QVector<double> xData, yData;
    xData << 1;
    yData << value;
    bars->setData(xData, yData);

    // 设置样式
    bars->setWidth(0.6);
    bars->setPen(QPen(color.darker(), 2));
    bars->setBrush(color);

    // 设置坐标轴范围
    gauge->xAxis->setRange(0, 2);
    gauge->yAxis->setRange(minValue, maxValue);

    // 隐藏坐标轴
    gauge->xAxis->setVisible(false);
    gauge->yAxis->setVisible(false);

    // 添加背景网格
    gauge->xAxis->grid()->setVisible(false);
    gauge->yAxis->grid()->setVisible(false);

    // 添加标题
    QCPItemText *titleText = new QCPItemText(gauge);
    titleText->setPositionAlignment(Qt::AlignTop|Qt::AlignHCenter);
    titleText->position->setType(QCPItemPosition::ptAxisRectRatio);
    titleText->position->setCoords(0.5, 0.05);
    titleText->setText(title);
    titleText->setFont(QFont("Arial", 10, QFont::Bold));

    // 添加数值显示
    QCPItemText *valueText = new QCPItemText(gauge);
    valueText->setPositionAlignment(Qt::AlignBottom|Qt::AlignHCenter);
    valueText->position->setType(QCPItemPosition::ptAxisRectRatio);
    valueText->position->setCoords(0.5, 0.85);
    valueText->setText(QString("%1\n%2").arg(value, 0, 'f', 1).arg(unit));
    valueText->setFont(QFont("Arial", 12, QFont::Bold));
    valueText->setColor(color);

    // 添加刻度线
    for (double tick = minValue; tick <= maxValue; tick += (maxValue-minValue)/5) {
        QCPItemLine *tickLine = new QCPItemLine(gauge);
        tickLine->start->setType(QCPItemPosition::ptAxisRectRatio);
        tickLine->start->setCoords(0.95, (tick-minValue)/(maxValue-minValue));
        tickLine->end->setType(QCPItemPosition::ptAxisRectRatio);
        tickLine->end->setCoords(1.0, (tick-minValue)/(maxValue-minValue));
        tickLine->setPen(QPen(Qt::black, 1));

        QCPItemText *tickText = new QCPItemText(gauge);
        tickText->setPositionAlignment(Qt::AlignRight|Qt::AlignVCenter);
        tickText->position->setType(QCPItemPosition::ptAxisRectRatio);
        tickText->position->setCoords(0.92, (tick-minValue)/(maxValue-minValue));
        tickText->setText(QString::number(tick));
        tickText->setFont(QFont("Arial", 7));
    }

    // 添加当前值指示线
    QCPItemLine *valueLine = new QCPItemLine(gauge);
    valueLine->start->setType(QCPItemPosition::ptAxisRectRatio);
    valueLine->start->setCoords(0, (value-minValue)/(maxValue-minValue));
    valueLine->end->setType(QCPItemPosition::ptAxisRectRatio);
    valueLine->end->setCoords(1, (value-minValue)/(maxValue-minValue));
    valueLine->setPen(QPen(Qt::red, 2, Qt::DashLine));

    gauge->replot();
}

QWidget* MainWindow::createGaugeGroup(QCustomPlot *gauge, const QString &title)
{
    QGroupBox *group = new QGroupBox(title);
    QVBoxLayout *layout = new QVBoxLayout(group);
    layout->addWidget(gauge);
    layout->setAlignment(Qt::AlignCenter);
    layout->setContentsMargins(5, 5, 5, 5);
    return group;
}

void MainWindow::updateRealTimeDisplay(const QJsonObject &data)
{
    float temp = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flow = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();
    QString statusText = data["status_text"].toString();

    // 更新仪表盘
    updateGauge(tempGauge, temp, 0, 120, "温度", "°C",
                temp > 90 ? QColor(255, 50, 50) : temp > 80 ? QColor(255, 150, 50) : QColor(100, 200, 100));

    updateGauge(pressureGauge, pressure, 0, 2.0, "压力", "MPa",
                pressure > 1.0 ? QColor(255, 50, 50) : pressure > 0.8 ? QColor(255, 150, 50) : QColor(100, 150, 255));

    updateGauge(flowGauge, flow, 0, 50, "流量", "m³/h", QColor(100, 200, 100));

    updateGauge(voltageGauge, voltage, 0, 500, "电压", "V",
                (voltage < 370 || voltage > 390) ? QColor(255, 50, 50) : QColor(255, 200, 100));

    updateGauge(currentGauge, current, 0, 100, "电流", "A",
                current > 48 ? QColor(255, 50, 50) : current > 45 ? QColor(255, 150, 50) : QColor(200, 100, 255));

    updateGauge(speedGauge, speed, 0, 2000, "转速", "RPM", QColor(100, 200, 255));

    // 更新数值标签
    if (tempValueLabel) tempValueLabel->setText(QString("温度: %1 °C").arg(temp, 0, 'f', 1));
    if (pressureValueLabel) pressureValueLabel->setText(QString("压力: %1 MPa").arg(pressure, 0, 'f', 2));
    if (flowValueLabel) flowValueLabel->setText(QString("流量: %1 m³/h").arg(flow, 0, 'f', 1));
    if (voltageValueLabel) voltageValueLabel->setText(QString("电压: %1 V").arg(voltage, 0, 'f', 1));
    if (currentValueLabel) currentValueLabel->setText(QString("电流: %1 A").arg(current, 0, 'f', 1));
    if (speedValueLabel) speedValueLabel->setText(QString("转速: %1 RPM").arg(speed, 0, 'f', 0));

    // 更新状态
    QString statusColor;
    switch(status) {
    case 0: statusColor = "gray"; break;   // 停机
    case 1: statusColor = "green"; break;  // 运行
    case 2: statusColor = "red"; break;    // 报警
    case 3: statusColor = "orange"; break; // 维护
    default: statusColor = "blue";
    }

    if (statusLabel) {
        statusLabel->setText(statusText);
        statusLabel->setStyleSheet(QString("font-size: 24px; font-weight: bold; padding: 20px; color: %1;").arg(statusColor));
    }

    // 更新状态栏
    statusBar()->showMessage(QString("最新数据: 温度 %1°C | 压力 %2MPa | 状态: %3")
                                 .arg(temp, 0, 'f', 1)
                                 .arg(pressure, 0, 'f', 2)
                                 .arg(statusText));
}
