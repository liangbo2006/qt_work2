#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QTabWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QDial>
#include <QLCDNumber>
#include <QTableWidget>
#include <QDateTimeEdit>

// 修改包含路径
#include "thirdparty/QCustomPlot/qcustomplot.h"

// 包含完整的 DatabaseManager 头文件
#include "database.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(DatabaseManager *dbManager, QWidget *parent = nullptr);
    ~MainWindow();

public slots:  // 改为 public slots
    void refreshDataTable();

private slots:
    void onConnected();
    void onDisconnected();
    void onDataReceived();
    void onReconnectClicked();
    void updateRealTimeDisplay(const QJsonObject &data);
    void updateHistoryChart();
    void exportToCSV();
public slots:
    void onProductionDataFromLowerComputer(const QJsonObject &data);
private:
    void setupUI();
    void setupDashboardTab();
    void setupDataTableTab();
    void setupHistoryTab();
    void setupAlarmTab();
    void setupConnectionTab();

    void createGauge(QWidget *parent, const QString &title, double min, double max,
                     const QString &unit, QLCDNumber **lcd = nullptr);

    QTcpSocket *tcpSocket;
    DatabaseManager *dbManager;

    // 仪表盘界面组件
    QWidget *dashboardTab;
    QCustomPlot *realTimePlot;

    // 工业参数显示
    QLCDNumber *tempLCD, *pressureLCD, *flowLCD, *voltageLCD, *currentLCD, *speedLCD;
    QProgressBar *tempBar, *pressureBar, *flowBar;
    QLabel *statusLabel;

    // 历史数据界面组件
    QWidget *historyTab;
    QCustomPlot *historyPlot;
    QDateTimeEdit *startTimeEdit, *endTimeEdit;
    QPushButton *queryBtn;

    // 数据表格界面组件
    QWidget *dataTableTab;
    QTableWidget *dataTable;
    QPushButton *exportBtn, *refreshTableBtn;

    // 报警界面组件
    QWidget *alarmTab;
    QTableWidget *alarmTable;

    // 连接界面组件
    QWidget *connectionTab;
    QLabel *connectionStatus;
    QPushButton *reconnectBtn;
//public slots:
//    void onProductionDataFromLowerComputer(const QJsonObject &data);
private:
    // 仪表盘相关
    QCustomPlot *tempGauge;
    QCustomPlot *pressureGauge;
    QCustomPlot *flowGauge;
    QCustomPlot *voltageGauge;
    QCustomPlot *currentGauge;
    QCustomPlot *speedGauge;

    void setupGauges();
    void updateGauge(QCustomPlot *gauge, double value, double minValue, double maxValue,
                     const QString &title, const QString &unit, const QColor &color);
    QWidget* createGaugeGroup(QCustomPlot *gauge, const QString &title);

    // 数值显示标签
    QLabel *tempValueLabel;
    QLabel *pressureValueLabel;
    QLabel *flowValueLabel;
    QLabel *voltageValueLabel;
    QLabel *currentValueLabel;
    QLabel *speedValueLabel;
};

#endif // MAINWINDOW_H
