#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QDateTime>
#include <QHostAddress>
#include "database.h"

class WebServer : public QObject
{
    Q_OBJECT
public:
    explicit WebServer(DatabaseManager *dbManager, QObject *parent = nullptr);
    void startServer(quint16 port);

private slots:
    void onNewConnection();
    void onClientData();
    void onClientDisconnected();

private:
    void handleHttpRequest(QTcpSocket *client, const QByteArray &request);
    void sendHttpResponse(QTcpSocket *client, const QByteArray &content, const QString &contentType = "text/html");
    void sendJsonResponse(QTcpSocket *client, const QJsonObject &json);
    QByteArray generateDashboardHtml();
    QByteArray generateMobileHtml();

    QTcpServer *tcpServer;
    DatabaseManager *dbManager;
    QMap<QTcpSocket*, QByteArray> clientBuffers;
};

#endif // WEBSERVER_H
