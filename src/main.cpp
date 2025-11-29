#include <QApplication>
#include "loginwindow.h"
#include "mainwindow.h"
#include "database.h"
#include "webserver.h"
#include "lowercomputerwindow.h"
#include "lowercomputer.h"
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 设置应用程序信息
    app.setApplicationName("工业监控系统");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("IndustrialMonitor");

    // 创建数据库管理器并初始化
    DatabaseManager *dbManager = new DatabaseManager();
    if (!dbManager->initDatabase()) {
        qDebug() << "Failed to initialize database!";
        QMessageBox::critical(nullptr, "错误", "数据库初始化失败！");
        return -1;
    } else {
        qDebug() << "Database initialized successfully";
    }

    // 创建Web服务器
    WebServer *webServer = new WebServer(dbManager);
    webServer->startServer(8080);

    // 创建登录窗口
    LoginWindow *loginWindow = new LoginWindow();

    // 创建上位机主窗口
    MainWindow *mainWindow = new MainWindow(dbManager);
    mainWindow->setWindowTitle("工业监控系统 - 上位机");

    // 创建下位机窗口并设置数据库管理器
    LowerComputerWindow *lowerWindow = new LowerComputerWindow();
    lowerWindow->setWindowTitle("工业监控系统 - 下位机");
    lowerWindow->setDatabaseManager(dbManager); // 设置数据库管理器

    // 连接下位机的数据信号到上位机
    if (lowerWindow->getLowerComputer()) {
        QObject::connect(lowerWindow->getLowerComputer(), &LowerComputer::productionDataReceived,
                         mainWindow, &MainWindow::onProductionDataFromLowerComputer);
    }

    // 连接登录成功信号
    QObject::connect(loginWindow, &LoginWindow::loginSuccess, [=]() {
        loginWindow->hide();
        mainWindow->show();
        lowerWindow->show();
        mainWindow->refreshDataTable(); // 刷新数据表格
    });

    // 显示登录窗口
    loginWindow->show();

    // 应用程序退出时清理资源
    QObject::connect(&app, &QApplication::aboutToQuit, [=]() {
        delete lowerWindow;
        delete mainWindow;
        delete loginWindow;
        delete webServer;
        delete dbManager;
    });

    return app.exec();
}
