#ifndef CMDCONTROLLER_H
#define CMDCONTROLLER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>
#include "interface/cmdprotocol.h"
#include <QTimer>
#include <QSharedPointer>

class CmdController : public QObject
{
    Q_OBJECT
public:
    explicit CmdController(QObject *parent = nullptr);
    ~CmdController();
    void setCallback(std::function<void(CmdProtocol::JsonRoot*)> cb);


private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();


private:
    enum class CmdDataState : int {
        Header        = 0,
        Body        = 1
    };
    struct CmdData{
        CmdProtocol::HeaderFormat Header;
        CmdDataState state;
        QByteArray bodyBuffer;
        std::unique_ptr<QTimer> bodyReadTimer = nullptr;
    };
    QTcpServer *m_tcpServer;
    QHash<QTcpSocket*, CmdData*> m_clientSockets;
    QThread *m_thread = nullptr;
    std::function<void(CmdProtocol::JsonRoot*)> m_callback;



private:
    void onBodyReadTimeOut(CmdData* cmdData);
    void resetCmdData(CmdData* cmdData);
    void readHeader(QTcpSocket* socket, const QByteArray &buffer, CmdData* cmdData);
    std::unique_ptr<CmdProtocol::JsonRoot> readBody(QTcpSocket* socket, const QByteArray& buffer, CmdData* cmdData);

};

#endif // CMDCONTROLLER_H
