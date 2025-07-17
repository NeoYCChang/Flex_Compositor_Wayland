#include "cmdcontroller.h"

CmdController::CmdController(QObject *parent)
    : QObject{parent}
{
    m_thread = new QThread();
    this->moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, [=]() {
        m_tcpServer = new QTcpServer();
        connect(m_tcpServer, &QTcpServer::newConnection, this, &CmdController::onNewConnection);

        if (!m_tcpServer->listen(QHostAddress::Any, 52000)) {
            qCritical() << "Server could not start!";
        } else {
            qDebug() << "CmdController started on port 52000.";
        }
    });

    m_thread->start();
}

CmdController::~CmdController()
{
    m_tcpServer->close();
    delete m_tcpServer;
    qDeleteAll(m_clientSockets);
    m_clientSockets.clear();
    if(m_thread){
        m_thread->requestInterruption();
        m_thread->quit();         // Asks event loop to exit (if you use one)
        m_thread->wait();         // Blocks until thread exits
    }
}

void CmdController::setCallback(std::function<void (CmdProtocol::JsonRoot*)> cb)
{
    m_callback = std::move(cb);

}

void CmdController::onNewConnection()
{
    QTcpSocket* clientSocket = m_tcpServer->nextPendingConnection();

    qDebug() << "Client connected from:" << clientSocket->peerAddress().toString();

    connect(clientSocket, &QTcpSocket::readyRead, this, &CmdController::onReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &CmdController::onDisconnected);

    CmdData* cmdData = new CmdData();
    cmdData->bodyReadTimer = std::make_unique<QTimer>(nullptr);
    cmdData->bodyReadTimer->setInterval(100);
    cmdData->bodyReadTimer->setSingleShot(true);
    connect(cmdData->bodyReadTimer.get(), &QTimer::timeout, this, [this, cmdData, clientSocket]() {
        onBodyReadTimeOut(cmdData);
        CmdProtocol::reply(clientSocket, "timeout");
    });
    m_clientSockets[clientSocket] = cmdData;
}

void CmdController::onReadyRead()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket)
        return;

    QByteArray data = socket->readAll();
    qDebug()<<data;
    if (m_clientSockets.contains(socket)) {
        CmdData* cmdData = m_clientSockets[socket];
        if(cmdData){
            switch (cmdData->state) {
            case CmdDataState::Header: {
                readHeader(socket, data, cmdData);
                qDebug()<<cmdData->Header.Type<<cmdData->Header.Length<<cmdData->Header.CheckSum<<(int)cmdData->state;
                break;
            }
            case CmdDataState::Body: {
                std::unique_ptr<CmdProtocol::JsonRoot> jsonRoot = readBody(socket, data, cmdData);
                if(jsonRoot){
                    resetCmdData(cmdData);
                    m_callback(jsonRoot.get());
                    CmdProtocol::reply(socket, "ok");
                }
                break;
            }
            default:
                break;
            }
        }
    }
}

void CmdController::onDisconnected()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket)
        return;

    qDebug() << "Client disconnected:" << socket->peerAddress().toString();

    if (m_clientSockets.contains(socket)) {
        delete m_clientSockets[socket];
        m_clientSockets.remove(socket);
    }
    socket->deleteLater();
}

void CmdController::onBodyReadTimeOut(CmdData* cmdData)
{
    resetCmdData(cmdData);
}

void CmdController::resetCmdData(CmdData *cmdData)
{
    cmdData->bodyBuffer.clear();
    cmdData->state = CmdDataState::Header;
    cmdData->Header.Type = "";
    cmdData->Header.Length = -1;
    cmdData->Header.CheckSum = -1;
}

void CmdController::readHeader(QTcpSocket* socket, const QByteArray &buffer, CmdData* cmdData)
{
    const QList<QByteArray> lines = buffer.split('\n');

    for (QByteArray line : lines) {
        line = line.trimmed();
        if(!line.isEmpty()){
            QMap<QString, QString> map = CmdProtocol::splitCmdToMap(QString::fromUtf8(line));
            if(!map.isEmpty()){
                CmdProtocol::constructHeader(&map, &(cmdData->Header));
            }
        }
    }


    int endOfHeaderIndex = buffer.indexOf("\r\n\r\n"); //Header end

    if (endOfHeaderIndex != -1) {
        // Header end received completely, will wait for the next cycle.
        cmdData->bodyBuffer.clear();
        cmdData->state = CmdDataState::Body;
        QByteArray body = buffer.mid(endOfHeaderIndex + 4);  // 4 is "\r\n\r\n" length
        std::unique_ptr<CmdProtocol::JsonRoot> jsonRoot = readBody(socket, body, cmdData);
        if(jsonRoot){
            resetCmdData(cmdData);
            m_callback(jsonRoot.get());
            CmdProtocol::reply(socket, "ok");
        }
        else{
            cmdData->bodyReadTimer->start();
        }
    }
}

std::unique_ptr<CmdProtocol::JsonRoot> CmdController::readBody(QTcpSocket* socket, const QByteArray &buffer, CmdData *cmdData)
{
    cmdData->bodyBuffer.append(buffer);
    if(cmdData->bodyBuffer.length() == cmdData->Header.Length){
        cmdData->bodyReadTimer->stop();
        QString stringBuffer = QString::fromUtf8(cmdData->bodyBuffer);
        if(cmdData->Header.CheckSum != -1){
            QString stringCheckSum = CmdProtocol::calJsonCheckSum(stringBuffer);

            bool ok = false;
            int checksum = stringCheckSum.toInt(&ok, 16);
            if (ok)
            {
                if(checksum == cmdData->Header.CheckSum){
                    return CmdProtocol::constructBody(stringBuffer, &(cmdData->Header));
                }
                else{
                    CmdProtocol::reply(socket, "checksum error");
                }
            }
        }
        else{
            return CmdProtocol::constructBody(stringBuffer, &(cmdData->Header));
        }
    }
    return std::unique_ptr<CmdProtocol::JsonRoot>(nullptr);
}
