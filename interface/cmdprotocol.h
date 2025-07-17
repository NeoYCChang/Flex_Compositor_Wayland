#ifndef CMDPROTOCOL_H
#define CMDPROTOCOL_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTcpSocket>

class CmdProtocol
{
public:
    virtual ~CmdProtocol() = default;


    struct HeaderFormat{
        QString Type;
        int Length = -1;
        int CheckSum = -1;
    };

    enum class JsonType : int {
        Request         = 0,
        Response        = 1
    };

    struct JsonRoot{
        JsonType type;
    };

    struct SourceSwitcher{
        int id;
        int channel;
    };

    struct SourceMux{
        int id;
        int sourceChannel;
        int sinkChannel;
    };

    struct ReplyStatus{
        QString status;
        QString message;
    };

    struct jsonRequest: JsonRoot{
        QList<SourceSwitcher> sourceSwitchers;
        QList<SourceMux> sourceMuxs;

        jsonRequest() {
            type = JsonType::Request;
        }
    };

    struct jsonResponse: JsonRoot{
        QList<QString> status;

        jsonResponse() {
            type = JsonType::Response;
        }
    };



public:
    static QMap<QString, QString> splitCmdToMap(const QString& cmd) {
        QString cmdStrLine = cmd.trimmed();
        QStringList strSplit = cmdStrLine.split(':');
        if (strSplit.size() == 2) {
            QString key = strSplit[0].trimmed();
            QString value = strSplit[1].trimmed();
            return QMap<QString, QString>{{key, value}};
        }
        return {};
    }

    static void constructHeader(const QMap<QString, QString>* cmd_map, HeaderFormat* header) {
        if (cmd_map->isEmpty())
            return;

        QString key = cmd_map->firstKey();

        // Check if key exists
        if (commandHeaderMap.contains(key)) {
            // Get member function pointer
            void (*funcPtr)(const QMap<QString, QString>*, HeaderFormat*) = commandHeaderMap.value(key);

            // Call member function pointer on this instance
            (*funcPtr)(cmd_map, header);
        }
    }

    static std::unique_ptr<JsonRoot> constructBody(const QString& body, const HeaderFormat* header) {
        if (commandBodyMap.contains(header->Type)) {
            return commandBodyMap[header->Type](body);
        }
        return std::unique_ptr<JsonRoot>(nullptr);
    }

    static QString calJsonCheckSum(const QString& msg) {
        QByteArray value = msg.toUtf8();
        int sum = 0;

        for (char byte : value) {
            sum += static_cast<unsigned char>(byte);  // Ensures unsigned addition
        }

        // Extract high and low bytes
        unsigned char high = (sum >> 8) & 0xFF;
        unsigned char low = sum & 0xFF;

        // Format as lowercase hex string with leading zeros (just like Kotlin's "%02x")
        QString hexString = QString("%1%2")
                                .arg(high, 2, 16, QChar('0'))
                                .arg(low, 2, 16, QChar('0'));

        return hexString.toLower();  // Optional, ensures lowercase like Kotlin
    }

    static void reply(QTcpSocket* socket, const QString& status)
    {

        jsonResponse response;
        response.status.append(status);

        QJsonObject jsonObj;
        QJsonArray statusArray;
        for (const QString& s : response.status) {
            statusArray.append(s);
        }
        jsonObj["status"] = statusArray;

        QJsonDocument doc(jsonObj);
        QString jsonMessage = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

        QString checksum = calJsonCheckSum(jsonMessage);

        QString header =
            QString("Type:jsonResponse\r\n"
                    "Length:%1\r\n"
                    "Checksum:%2\r\n\r\n").arg(jsonMessage.length()).arg(checksum);

        QString replyMessage = header + jsonMessage;

        socket->write(replyMessage.toUtf8());
        socket->flush();
    }

private:
    // Static functions:
    static void processHeaderType(const QMap<QString, QString>* cmd_map, HeaderFormat* header) {
        QString key = cmd_map->firstKey();
        header->Type = cmd_map->value(key);
    }

    static void processHeaderLength(const QMap<QString, QString>* cmd_map, HeaderFormat* header) {
        QString key = cmd_map->firstKey();
        bool ok = false;
        int length = cmd_map->value(key).toInt(&ok);
        if (ok) header->Length = length;
    }

    static void processHeaderChecksum(const QMap<QString, QString>* cmd_map, HeaderFormat* header) {
        QString key = cmd_map->firstKey();
        bool ok = false;
        int checksum = cmd_map->value(key).toInt(&ok, 16);
        if (ok) header->CheckSum = checksum;
    }

    // Map of regular function pointers (static functions)
    static inline QMap<QString, void (*)(const QMap<QString, QString>*, HeaderFormat*)> commandHeaderMap = {
        {"Type", &processHeaderType},
        {"Length", &processHeaderLength},
        {"Checksum", &processHeaderChecksum},
        };


    static std::unique_ptr<JsonRoot> processBodyJsonRequest(const QString& body) {
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(body.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            return std::unique_ptr<JsonRoot>(nullptr);

        QJsonObject obj = doc.object();
        jsonRequest* req = new jsonRequest();

        QJsonArray array = obj["sourceSwitchers"].toArray();
        for (const QJsonValue &val: array) {
            QJsonObject p = val.toObject();
            SourceSwitcher ss;
            ss.id = p.value("id").toInt();
            ss.channel = p.value("channel").toInt();
            req->sourceSwitchers << ss;
        }

        array = obj["sourceMuxs"].toArray();
        for (const QJsonValue &val: array) {
            QJsonObject p = val.toObject();
            SourceMux mux;
            mux.id = p.value("id").toInt();
            mux.sourceChannel = p.value("sourceChannel").toInt();
            mux.sinkChannel = p.value("sinkChannel").toInt();
            req->sourceMuxs << mux;
        }

        return std::unique_ptr<JsonRoot>(req);
    }

    static std::unique_ptr<JsonRoot> processBodyJsonResponse(const QString& body) {
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(body.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            return std::unique_ptr<JsonRoot>(nullptr);

        QJsonObject obj = doc.object();
        jsonResponse* res = new jsonResponse();

        QJsonArray array = obj["status"].toArray();
        for (const QJsonValue &val: array) {
            res->status.append(val.toString());
        }

        return std::unique_ptr<JsonRoot>(res);
    }

    static inline QMap<QString, std::function<std::unique_ptr<JsonRoot>(const QString&)>> commandBodyMap = {
        {"jsonRequest", &CmdProtocol::processBodyJsonRequest},
        {"jsonResponse", &CmdProtocol::processBodyJsonResponse}
    };
};


#endif // CMDPROTOCOL_H
