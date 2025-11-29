#ifndef LOWERCOMPUTERWINDOW_H
#define LOWERCOMPUTERWINDOW_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QCheckBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QTimer>
#include <QTcpSocket>
#include <QJsonObject>
#include "qcustomplot.h"

// 前向声明
class LowerComputer;
class DatabaseManager;
class VirtualKeyboard;

class LowerComputerWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LowerComputerWindow(QWidget *parent = nullptr);
    ~LowerComputerWindow();

    LowerComputer* getLowerComputer() const { return lowerComputer; }
    void setDatabaseManager(DatabaseManager *dbManager);  // 添加参数

private slots:
    void onStartServerClicked();
    void onStopServerClicked();
    void onSendCommandClicked();
    void onClientConnected();
    void onClientDisconnected();
    void onDataReceived();
    void updateStatusDisplay();
    void showVirtualKeyboard();
    void onProductionDataReceived(const QJsonObject &data);

private:
    void setupUI();
    QWidget* createControlPanel();
    QWidget* createDataDisplayPanel();
    QWidget* createCommandPanel();
    void setupVirtualKeyboard();
    void updateDataDisplay(const QJsonObject &data);

    // 柱状图仪表盘相关函数
    void setupGauges();
    void updateGauge(QCustomPlot *gauge, double value, double minValue, double maxValue,
                     const QString &title, const QString &unit, const QColor &color);
    QWidget* createGaugeGroup(QCustomPlot *gauge, const QString &title);

    // 控件
    QTabWidget *tabWidget;
    QTextEdit *logEdit;
    QLabel *statusLabel;
    QPushButton *startBtn;
    QPushButton *stopBtn;

    // 柱状图仪表盘
    QCustomPlot *tempGauge;
    QCustomPlot *pressureGauge;
    QCustomPlot *flowGauge;
    QCustomPlot *voltageGauge;
    QCustomPlot *currentGauge;
    QCustomPlot *speedGauge;

    // 状态显示
    QLabel *statusDisplayLabel;

    // 控制输入
    QLineEdit *commandEdit;
    QSpinBox *portSpinBox;
    QCheckBox *autoSendCheck;

    // 网络
    LowerComputer *lowerComputer;
    QTcpSocket *clientSocket;
    QTimer *statusTimer;

    // 软键盘
    VirtualKeyboard *virtualKeyboard;
};

#endif // LOWERCOMPUTERWINDOW_H
