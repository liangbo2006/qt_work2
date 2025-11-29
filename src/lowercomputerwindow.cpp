#include "lowercomputerwindow.h"
#include "lowercomputer.h"
#include <QApplication>
#include <QStyle>
#include <QDateTime>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include "qcustomplot.h"

// 虚拟键盘类
class VirtualKeyboard : public QWidget
{
    Q_OBJECT
public:
    explicit VirtualKeyboard(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        setFixedSize(400, 200);
        setupKeyboard();
    }

    void setTargetWidget(QLineEdit *target) { targetWidget = target; }

private slots:
    void onKeyClicked(const QString &text)
    {
        if (targetWidget) {
            if (text == "⌫") {
                targetWidget->backspace();
            } else if (text == "空格") {
                targetWidget->insert(" ");
            } else if (text == "回车") {
                targetWidget->insert("\n");
            } else {
                targetWidget->insert(text);
            }
        }
    }

    void onCloseClicked()
    {
        hide();
    }

private:
    void setupKeyboard()
    {
        QGridLayout *layout = new QGridLayout(this);

        // 数字行
        QStringList keys1 = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
        // 字母行1
        QStringList keys2 = {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"};
        // 字母行2
        QStringList keys3 = {"A", "S", "D", "F", "G", "H", "J", "K", "L", "⌫"};
        // 字母行3
        QStringList keys4 = {"Z", "X", "C", "V", "B", "N", "M", "空格", "回车", "关闭"};

        // 第一行
        for (int i = 0; i < keys1.size(); ++i) {
            QPushButton *btn = new QPushButton(keys1[i]);
            btn->setFixedSize(35, 35);
            connect(btn, &QPushButton::clicked, this, [this, text = keys1[i]]() { onKeyClicked(text); });
            layout->addWidget(btn, 0, i);
        }

        // 第二行
        for (int i = 0; i < keys2.size(); ++i) {
            QPushButton *btn = new QPushButton(keys2[i]);
            btn->setFixedSize(35, 35);
            connect(btn, &QPushButton::clicked, this, [this, text = keys2[i]]() { onKeyClicked(text); });
            layout->addWidget(btn, 1, i);
        }

        // 第三行
        for (int i = 0; i < keys3.size(); ++i) {
            QPushButton *btn = new QPushButton(keys3[i]);
            btn->setFixedSize(35, 35);
            connect(btn, &QPushButton::clicked, this, [this, text = keys3[i]]() { onKeyClicked(text); });
            layout->addWidget(btn, 2, i);
        }

        // 第四行
        for (int i = 0; i < keys4.size(); ++i) {
            QPushButton *btn = new QPushButton(keys4[i]);
            if (keys4[i] == "空格") btn->setFixedSize(70, 35);
            else if (keys4[i] == "回车" || keys4[i] == "关闭") btn->setFixedSize(50, 35);
            else btn->setFixedSize(35, 35);
            connect(btn, &QPushButton::clicked, this, [this, text = keys4[i]]() {
                if (text == "关闭") onCloseClicked();
                else onKeyClicked(text);
            });
            layout->addWidget(btn, 3, i);
        }
    }

    QLineEdit *targetWidget = nullptr;
};

LowerComputerWindow::LowerComputerWindow(QWidget *parent)
    : QWidget(parent), lowerComputer(nullptr), clientSocket(nullptr)
{
    setWindowTitle("工业下位机监控系统");
    setMinimumSize(1000, 700);

    setupUI();
    setupVirtualKeyboard();

    statusTimer = new QTimer(this);
    connect(statusTimer, &QTimer::timeout, this, &LowerComputerWindow::updateStatusDisplay);
    statusTimer->start(1000);

    // 创建下位机对象
    lowerComputer = new LowerComputer(this);

    // 连接状态变化信号
    connect(lowerComputer, &LowerComputer::statusChanged, this, [this](const QString &status) {
        statusLabel->setText("状态: " + status);
    });

    // 连接下位机的数据信号到本窗口的更新函数
    connect(lowerComputer, &LowerComputer::productionDataReceived,
            this, &LowerComputerWindow::onProductionDataReceived);

    // 自动启动服务器
    QTimer::singleShot(1000, this, &LowerComputerWindow::onStartServerClicked);
}
LowerComputerWindow::~LowerComputerWindow()
{
    if (lowerComputer) {
        delete lowerComputer;
    }
}

void LowerComputerWindow::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 创建标签页
    tabWidget = new QTabWidget(this);

    // 控制面板标签页
    QWidget *controlTab = createControlPanel();

    // 数据显示标签页（改为柱状图仪表盘）
    QWidget *displayTab = createDataDisplayPanel();

    // 命令发送标签页
    QWidget *commandTab = createCommandPanel();

    tabWidget->addTab(controlTab, "🛠️ 控制面板");
    tabWidget->addTab(displayTab, "📊 实时数据");
    tabWidget->addTab(commandTab, "💬 命令发送");

    mainLayout->addWidget(tabWidget);

    // 日志显示
    QGroupBox *logGroup = new QGroupBox("系统日志");
    QVBoxLayout *logLayout = new QVBoxLayout(logGroup);
    logEdit = new QTextEdit();
    logEdit->setMaximumHeight(150);
    logEdit->setReadOnly(true);
    logLayout->addWidget(logEdit);

    mainLayout->addWidget(logGroup);

    // 状态栏
    statusLabel = new QLabel("状态: 未启动");
    statusLabel->setStyleSheet("background-color: #f0f0f0; padding: 5px; border: 1px solid #ccc;");
    mainLayout->addWidget(statusLabel);
}

void LowerComputerWindow::setupVirtualKeyboard()
{
    virtualKeyboard = new VirtualKeyboard(this);
}

QWidget* LowerComputerWindow::createControlPanel()
{
    QWidget *panel = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(panel);

    QGroupBox *serverGroup = new QGroupBox("服务器控制");
    QGridLayout *serverLayout = new QGridLayout(serverGroup);

    serverLayout->addWidget(new QLabel("端口号:"), 0, 0);
    portSpinBox = new QSpinBox();
    portSpinBox->setRange(1000, 65535);
    portSpinBox->setValue(8888);
    serverLayout->addWidget(portSpinBox, 0, 1);

    startBtn = new QPushButton("启动服务器");
    stopBtn = new QPushButton("停止服务器");
    stopBtn->setEnabled(false);

    serverLayout->addWidget(startBtn, 1, 0);
    serverLayout->addWidget(stopBtn, 1, 1);

    autoSendCheck = new QCheckBox("自动发送数据");
    autoSendCheck->setChecked(true);
    serverLayout->addWidget(autoSendCheck, 2, 0, 1, 2);

    layout->addWidget(serverGroup);
    layout->addStretch();

    connect(startBtn, &QPushButton::clicked, this, &LowerComputerWindow::onStartServerClicked);
    connect(stopBtn, &QPushButton::clicked, this, &LowerComputerWindow::onStopServerClicked);

    return panel;
}

QWidget* LowerComputerWindow::createDataDisplayPanel()
{
    QWidget *panel = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(panel);

    // 创建柱状图仪表盘
    tempGauge = new QCustomPlot();
    pressureGauge = new QCustomPlot();
    flowGauge = new QCustomPlot();
    voltageGauge = new QCustomPlot();
    currentGauge = new QCustomPlot();
    speedGauge = new QCustomPlot();

    // 设置仪表盘
    setupGauges();

    // 仪表盘网格布局
    QGridLayout *gridLayout = new QGridLayout();
    gridLayout->addWidget(createGaugeGroup(tempGauge, "温度"), 0, 0);
    gridLayout->addWidget(createGaugeGroup(pressureGauge, "压力"), 0, 1);
    gridLayout->addWidget(createGaugeGroup(flowGauge, "流量"), 0, 2);
    gridLayout->addWidget(createGaugeGroup(voltageGauge, "电压"), 1, 0);
    gridLayout->addWidget(createGaugeGroup(currentGauge, "电流"), 1, 1);
    gridLayout->addWidget(createGaugeGroup(speedGauge, "转速"), 1, 2);

    mainLayout->addLayout(gridLayout);

    // 设备状态显示
    statusDisplayLabel = new QLabel("等待数据...");
    statusDisplayLabel->setAlignment(Qt::AlignCenter);
    statusDisplayLabel->setStyleSheet("font-size: 18px; font-weight: bold; padding: 20px; background-color: #e0e0e0; border: 2px solid #ccc;");
    mainLayout->addWidget(statusDisplayLabel);

    return panel;
}

QWidget* LowerComputerWindow::createCommandPanel()
{
    QWidget *panel = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(panel);

    QGroupBox *commandGroup = new QGroupBox("命令发送");
    QVBoxLayout *commandLayout = new QVBoxLayout(commandGroup);

    commandEdit = new QLineEdit();
    commandEdit->setPlaceholderText("输入控制命令...");
    commandLayout->addWidget(commandEdit);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *sendBtn = new QPushButton("发送命令");
    QPushButton *keyboardBtn = new QPushButton("虚拟键盘");

    btnLayout->addWidget(sendBtn);
    btnLayout->addWidget(keyboardBtn);
    btnLayout->addStretch();

    commandLayout->addLayout(btnLayout);

    // 命令历史
    QGroupBox *historyGroup = new QGroupBox("命令历史");
    QVBoxLayout *historyLayout = new QVBoxLayout(historyGroup);

    QTableWidget *historyTable = new QTableWidget();
    historyTable->setColumnCount(3);
    historyTable->setHorizontalHeaderLabels({"时间", "命令", "响应"});
    historyTable->horizontalHeader()->setStretchLastSection(true);
    historyLayout->addWidget(historyTable);

    layout->addWidget(commandGroup);
    layout->addWidget(historyGroup);

    connect(sendBtn, &QPushButton::clicked, this, &LowerComputerWindow::onSendCommandClicked);
    connect(keyboardBtn, &QPushButton::clicked, this, &LowerComputerWindow::showVirtualKeyboard);

    return panel;
}

// 柱状图仪表盘相关函数实现
void LowerComputerWindow::setupGauges()
{
    // 初始化所有仪表盘为默认值
    updateGauge(tempGauge, 0, 0, 120, "温度", "°C", QColor(255, 100, 100));
    updateGauge(pressureGauge, 0, 0, 2.0, "压力", "MPa", QColor(100, 150, 255));
    updateGauge(flowGauge, 0, 0, 50, "流量", "m³/h", QColor(100, 200, 100));
    updateGauge(voltageGauge, 0, 0, 500, "电压", "V", QColor(255, 200, 100));
    updateGauge(currentGauge, 0, 0, 100, "电流", "A", QColor(200, 100, 255));
    updateGauge(speedGauge, 0, 0, 2000, "转速", "RPM", QColor(100, 200, 255));
}

void LowerComputerWindow::updateGauge(QCustomPlot *gauge, double value, double minValue, double maxValue,
                                      const QString &title, const QString &unit, const QColor &color)
{
    if (!gauge) return;

    gauge->clearPlottables();
    gauge->clearItems();

    // 设置图表大小
    gauge->setMinimumSize(180, 200);
    gauge->setMaximumSize(220, 250);

    // 创建柱状图
    QCPBars *bars = new QCPBars(gauge->xAxis, gauge->yAxis);

    // 设置数据
    QVector<double> xData, yData;
    xData << 1;
    yData << value;
    bars->setData(xData, yData);

    // 设置柱状图样式
    bars->setWidth(0.6);
    bars->setPen(QPen(color.darker(), 2));
    bars->setBrush(QBrush(color));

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

QWidget* LowerComputerWindow::createGaugeGroup(QCustomPlot *gauge, const QString &title)
{
    QGroupBox *group = new QGroupBox(title);
    QVBoxLayout *layout = new QVBoxLayout(group);
    layout->addWidget(gauge);
    layout->setAlignment(Qt::AlignCenter);
    layout->setContentsMargins(5, 5, 5, 5);
    return group;
}

void LowerComputerWindow::updateDataDisplay(const QJsonObject &data)
{
    float temperature = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flowRate = data["flow_rate"].toDouble();
    float voltage = data["voltage"].toDouble();
    float current = data["current"].toDouble();
    float speed = data["speed"].toDouble();
    int status = data["status"].toInt();
    QString statusText = data["status_text"].toString();

    // 更新柱状图仪表盘
    updateGauge(tempGauge, temperature, 0, 120, "温度", "°C",
                temperature > 90 ? QColor(255, 50, 50) : temperature > 85 ? QColor(255, 150, 50) : QColor(100, 200, 100));

    updateGauge(pressureGauge, pressure, 0, 2.0, "压力", "MPa",
                pressure > 1.0 ? QColor(255, 50, 50) : pressure > 0.8 ? QColor(255, 150, 50) : QColor(100, 150, 255));

    updateGauge(flowGauge, flowRate, 0, 50, "流量", "m³/h", QColor(100, 200, 100));

    updateGauge(voltageGauge, voltage, 0, 500, "电压", "V",
                (voltage < 370 || voltage > 390) ? QColor(255, 50, 50) : QColor(255, 200, 100));

    updateGauge(currentGauge, current, 0, 100, "电流", "A",
                current > 48 ? QColor(255, 50, 50) : current > 45 ? QColor(255, 150, 50) : QColor(200, 100, 255));

    updateGauge(speedGauge, speed, 0, 2000, "转速", "RPM", QColor(100, 200, 255));

    // 更新状态显示
    if (statusDisplayLabel) {
        QString statusColor;
        switch(status) {
        case 0: statusColor = "gray"; break;   // 停机
        case 1: statusColor = "green"; break;  // 运行
        case 2: statusColor = "red"; break;    // 报警
        case 3: statusColor = "orange"; break; // 维护
        default: statusColor = "blue";
        }

        statusDisplayLabel->setText(QString("<div style='text-align: center;'>"
                                            "<div style='font-size: 16px; color: %1; font-weight: bold;'>%2</div>"
                                            "<div style='font-size: 12px; color: #666;'>设备状态</div>"
                                            "</div>")
                                        .arg(statusColor)
                                        .arg(statusText));
    }
}

// 其他函数保持不变
void LowerComputerWindow::onStartServerClicked()
{
    if (!lowerComputer) {
        lowerComputer = new LowerComputer(this);
    }

    quint16 port = static_cast<quint16>(portSpinBox->value());
    lowerComputer->startServer(port);

    startBtn->setEnabled(false);
    stopBtn->setEnabled(true);
    statusLabel->setText(QString("状态: 服务器运行在端口 %1").arg(port));

    logEdit->append(QString("[%1] 服务器启动，端口: %2")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(port));
}

void LowerComputerWindow::onStopServerClicked()
{
    if (lowerComputer) {
        startBtn->setEnabled(true);
        stopBtn->setEnabled(false);
        statusLabel->setText("状态: 服务器已停止");

        logEdit->append(QString("[%1] 服务器停止")
                            .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
    }
}

void LowerComputerWindow::onSendCommandClicked()
{
    QString command = commandEdit->text().trimmed();
    if (command.isEmpty()) return;

    logEdit->append(QString("[%1] 发送命令: %2")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(command));

    commandEdit->clear();
}

void LowerComputerWindow::showVirtualKeyboard()
{
    virtualKeyboard->setTargetWidget(commandEdit);
    virtualKeyboard->move(mapToGlobal(QPoint(100, 100)));
    virtualKeyboard->show();
    virtualKeyboard->raise();
}

void LowerComputerWindow::updateStatusDisplay()
{
    // 状态显示更新
}

void LowerComputerWindow::onClientConnected()
{
    logEdit->append(QString("[%1] 客户端连接")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

void LowerComputerWindow::onClientDisconnected()
{
    logEdit->append(QString("[%1] 客户端断开")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

void LowerComputerWindow::onDataReceived()
{
    // 处理接收到的数据
}

void LowerComputerWindow::onProductionDataReceived(const QJsonObject &data)
{
    updateDataDisplay(data);

    // 在日志中显示接收到的数据
    QString timestamp = data["timestamp"].toString();
    float temperature = data["temperature"].toDouble();
    float pressure = data["pressure"].toDouble();
    float flowRate = data["flow_rate"].toDouble();
    float V=data["voltage"].toDouble();
    float  current=data["current"].toDouble();
    float speed=data["speed"].toDouble();
    logEdit->append(QString("[%1] 发送数据: 温度 %2°C 压力 %3MPa 流量 %4m³/h")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(temperature, 0, 'f', 1)
                        .arg(pressure, 0, 'f', 2)
                        .arg(flowRate, 0, 'f', 1)
                        .arg(V,0,'f',1)
                        .arg(current,0,'f',1)
                        .arg(speed,0,'f',1)
                    );

    // 限制日志行数
    if (logEdit->document()->lineCount() > 100) {
        QTextCursor cursor(logEdit->document());
        cursor.movePosition(QTextCursor::Start);
        cursor.movePosition(QTextCursor::Down, QTextCursor::KeepAnchor, 10);
        cursor.removeSelectedText();
    }
}
void LowerComputerWindow::setDatabaseManager(DatabaseManager *dbManager)
{
    if (lowerComputer) {
        lowerComputer->setDatabaseManager(dbManager);
    }
}
#include "lowercomputerwindow.moc"
