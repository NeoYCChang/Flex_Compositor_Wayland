#ifndef TOUCHMAPPER_H
#define TOUCHMAPPER_H
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTouchEvent>
#include <QByteArray>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    #include <TouchPointType>
    typedef QEventPoint TouchPointType;
    #define TOUCH_POINTS(ev) (ev->points())
    #define TOUCH_POS(pt) (pt.position())
    #define TOUCH_SCENE_POS(pt) (pt.scenePosition())
    #define TOUCH_GLOBAL_POS(pt) (pt.globalPosition())
#else
    typedef QTouchEvent::TouchPoint TouchPointType;
    #define TOUCH_POINTS(ev) (ev->touchPoints())
    #define TOUCH_POS(pt) (pt.pos())
    #define TOUCH_SCENE_POS(pt) (pt.scenePos())
    #define TOUCH_GLOBAL_POS(pt) (pt.screenPos())
#endif

#define ADD_FIELD(obj, field, ev) obj[#field] = ev.field;

// #define SET_MOTION_TIME(motion, touch) \
// { \
//     qint64 earliestPressTime = std::numeric_limits<qint64>::max(); \
//     qint64 latestTime = 0;\
//     for (const TouchPointType &pt : touch->points()) { \
//         qint64 pressTime = pt.pressTimestamp(); \
//         qint64 eventTime = pt.timestamp(); \
//         if (pressTime < earliestPressTime) { \
//             earliestPressTime = pressTime; \
//         } \
//         if (eventTime > latestTime) { \
//             latestTime = eventTime; \
//         } \
//     } \
//     motion.downTime = earliestPressTime; \
//     motion.eventTime = latestTime; \
// }


// #define ADD_MOTION_COORDS(motion, pts) \
// { \
//         for (const TouchPointType &pt : pts) { \
//             PointerCoord new_coord{  \
// pt.position().x(), pt.position().y(), pt.pressure(),
//             }; \
//             motion.pointerProperties << new_prop; \
//     } \
// }


class TouchMapper
{
public:
    virtual ~TouchMapper() = default;

    virtual void injectMotionEvent()= 0;

    static const quint8 start_byte = 0b01010101;

    struct PointerProperty{
        int id;
        int toolType;
    };

    struct PointerCoord{
        float x;
        float y;
        float pressure;
        float size;
    };

    enum class AndroidMotionEventAction : int {
        Down         = 0,
        Up           = 1,
        Move         = 2,
        Cancel       = 3,
        PointerDown  = 5,
        PointerUp    = 6
    };

    struct MotionEvent {
        quint8 start;
        QString name;
        int decoder_width;
        int decoder_height;
        qint64 downTime;
        qint64 eventTime;
        int action;
        int pointerCount;
        QList<PointerProperty> pointerProperties;
        QList<PointerCoord> pointerCoords;
        int metaState;
        int buttonState;
        float xPrecision;
        float yPrecision;
        int deviceId;
        int edgeFlags;
        int source;
        int flags;
        AndroidMotionEventAction getAction() const {
            return (AndroidMotionEventAction)(action & 0xff);
        }
        int getActionIndex() const {
            return (action >> 8) & 0xff;
        }
    };

    //Since Android only handles a single action per event, while Qt may have multiple,
    //the event must be converted before being passed to the Android system.
    static QList<MotionEvent> obtainFromQTouchEvent(QTouchEvent *ev, QString name, int decoder_width, int decoder_height, QSize viewSize, QRect sourceMapping){
        MotionEvent stationaryMotionEvent;
        stationaryMotionEvent.start = start_byte;
        stationaryMotionEvent.name = name;
        stationaryMotionEvent.decoder_width = decoder_width;
        stationaryMotionEvent.decoder_height = decoder_height;
        setMotionDownTime(stationaryMotionEvent, ev);

        QList<TouchPointType> active_pts;
        QList<TouchPointType> stationary_pts;
        //Points where the score does not change and where it does
        classifyPoints(TOUCH_POINTS(ev), active_pts, stationary_pts);

        addMotionProperties(stationaryMotionEvent, stationary_pts);
        addMotionCoords(stationaryMotionEvent, stationary_pts, viewSize, sourceMapping);

        stationaryMotionEvent.metaState = 0;
        stationaryMotionEvent.buttonState = 0;
        stationaryMotionEvent.xPrecision = 1.0f;
        stationaryMotionEvent.yPrecision = 1.0f;
        stationaryMotionEvent.deviceId = 0;
        stationaryMotionEvent.edgeFlags = 0;
        stationaryMotionEvent.source = 20482; // SOURCE_TOUCHSCREEN in Android
        stationaryMotionEvent.flags = 0;

        return obtain_active_pt(stationaryMotionEvent, TOUCH_POINTS(ev), viewSize, sourceMapping);
    }

    static QList<MotionEvent> obtainFromQTouchEvent(QTouchEvent *ev, QString name, QSize viewSize, QRect sourceMapping){
        MotionEvent stationaryMotionEvent;
        stationaryMotionEvent.start = start_byte;
        stationaryMotionEvent.name = name;
        stationaryMotionEvent.decoder_width = 0;
        stationaryMotionEvent.decoder_height = 0;
        setMotionDownTime(stationaryMotionEvent, ev);

        QList<TouchPointType> active_pts;
        QList<TouchPointType> stationary_pts;
        //Points where the score does not change and where it does
        classifyPoints(TOUCH_POINTS(ev), active_pts, stationary_pts);

        addMotionProperties(stationaryMotionEvent, stationary_pts);
        addMotionCoords(stationaryMotionEvent, stationary_pts, viewSize, sourceMapping);

        stationaryMotionEvent.metaState = 0;
        stationaryMotionEvent.buttonState = 0;
        stationaryMotionEvent.xPrecision = 1.0f;
        stationaryMotionEvent.yPrecision = 1.0f;
        stationaryMotionEvent.deviceId = 0;
        stationaryMotionEvent.edgeFlags = 0;
        stationaryMotionEvent.source = 20482; // SOURCE_TOUCHSCREEN in Android
        stationaryMotionEvent.flags = 0;

        return obtain_active_pt(stationaryMotionEvent, TOUCH_POINTS(ev), viewSize, sourceMapping);
    }

    static QList<MotionEvent> obtainFromQJsonDocument(QJsonDocument *doc, QRect sourceMapping){
        QList<MotionEvent> ev_list;
        MotionEvent ev;

        QJsonObject obj = doc->object();
        ev.start = obj.value("start").toInt();
        ev.name = obj.value("name").toString();
        ev.decoder_width = obj.value("decoder_width").toInt();
        ev.decoder_height = obj.value("decoder_height").toInt();
        ev.downTime = static_cast<qint64>(obj.value("downTime").toDouble());
        ev.eventTime = static_cast<qint64>(obj.value("eventTime").toDouble());
        ev.action = obj.value("action").toInt();
        ev.pointerCount = obj.value("pointerCount").toInt();
        ev.metaState = obj.value("metaState").toInt();
        ev.buttonState = obj.value("buttonState").toInt();
        ev.xPrecision = static_cast<float>(obj.value("xPrecision").toDouble());
        ev.yPrecision = static_cast<float>(obj.value("yPrecision").toDouble());
        ev.deviceId = obj.value("deviceId").toInt();
        ev.edgeFlags = obj.value("edgeFlags").toInt();
        ev.source = obj.value("source").toInt();
        ev.flags = obj.value("flags").toInt();

        // pointerProperties
        QJsonArray propArray = obj.value("pointerProperties").toArray();
        for (const QJsonValue &val : propArray) {
            QJsonObject p = val.toObject();
            PointerProperty prop;
            prop.id = p.value("id").toInt();
            prop.toolType = p.value("toolType").toInt();
            ev.pointerProperties.append(prop);
        }

        // pointerCoords
        QJsonArray coordArray = obj.value("pointerCoords").toArray();
        for (const QJsonValue &val : coordArray) {
            QJsonObject c = val.toObject();
            PointerCoord coord;
            coord.x = static_cast<float>(c.value("x").toDouble()) * (sourceMapping.width() - 1) / (ev.decoder_width - 1) + sourceMapping.x();
            coord.y = static_cast<float>(c.value("y").toDouble()) * (sourceMapping.height() - 1) / (ev.decoder_height - 1) + sourceMapping.y();
            coord.pressure = static_cast<float>(c.value("pressure").toDouble());
            ev.pointerCoords.append(coord);
        }
        ev_list << ev;
        return ev_list;
    }


    static std::unique_ptr<QJsonDocument> encodeToJson(const MotionEvent &ev) {
        QJsonObject obj;
        ADD_FIELD(obj, start, ev);
        ADD_FIELD(obj, name, ev);
        ADD_FIELD(obj, decoder_width, ev);
        ADD_FIELD(obj, decoder_height, ev);
        ADD_FIELD(obj, downTime, ev);
        ADD_FIELD(obj, eventTime, ev);
        ADD_FIELD(obj, action, ev);
        ADD_FIELD(obj, pointerCount, ev);

        addPointerProperties(obj, ev.pointerProperties);
        addPointerCoords(obj, ev.pointerCoords);

        ADD_FIELD(obj, metaState, ev);
        ADD_FIELD(obj, buttonState, ev);
        ADD_FIELD(obj, xPrecision, ev);
        ADD_FIELD(obj, yPrecision, ev);
        ADD_FIELD(obj, deviceId, ev);
        ADD_FIELD(obj, edgeFlags, ev);
        ADD_FIELD(obj, source, ev);
        ADD_FIELD(obj, flags, ev);

        return std::make_unique<QJsonDocument>(obj);
    }

    static std::unique_ptr<QJsonDocument> decodeToJson(const QByteArray &jsonData) {
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(jsonData, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            qDebug() << "Invalid JSON:" << err.errorString();
            return nullptr;
        }
        else{
            return std::make_unique<QJsonDocument>(doc);
        }
    }

    // static std::unique_ptr<QTouchEvent> mappingSourceTouch(QTouchEvent* ev, QSize viewSize, QRect sourceMapping){

    //     QList<TouchPointType> newPoints;
    //     qDebug()<< TOUCH_POINTS(ev).count();
    //     for (const TouchPointType &pt : TOUCH_POINTS(ev)) {
    //         float x = TOUCH_POS(pt).x() * (sourceMapping.width()-1) / (viewSize.width()-1) + sourceMapping.x();
    //         float y = TOUCH_POS(pt).y() * (sourceMapping.height()-1) / (viewSize.height()-1) + sourceMapping.y();
    //         qDebug()<< x<<y;
    //         QPointF position(x, y);
    //         TouchPointType new_pt(pt.id(), pt.state(), TOUCH_SCENE_POS(pt), TOUCH_GLOBAL_POS(pt));
    //         newPoints.append(new_pt);
    //     }
    //     qDebug()<<"mappingSourceTouch";
    //     std::unique_ptr<QTouchEvent> new_ev = std::make_unique<QTouchEvent>(
    //         ev->type(), ev->pointingDevice(), Qt::NoModifier, newPoints);
    //     qDebug()<<"mappingSourceTouch"<<TOUCH_POS(TOUCH_POINTS(new_ev)[0]).x();
    //     return new_ev;
    // }

    // static MotionEvent* decodeFromJson(QString json) {
    //     QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    //     if (!doc.isObject()) {
    //         qWarning() << "Invalid JSON string!";
    //         return nullptr;
    //     }
    //     QJsonObject obj = doc.object();

    //     Device d;
    //     d.name = obj["name"].toString();

    //     QJsonArray arr = obj["fingers"].toArray();
    //     for (const QJsonValue &val : arr) {
    //         d.fingers.append(val.toInt());
    //     }
    // }
private:
    static inline void addPointerProperties(QJsonObject &obj, const QList<TouchMapper::PointerProperty> &list) {
        QJsonArray arr;
        for (const auto &prop : list) {
            QJsonObject obj;
            ADD_FIELD(obj, id, prop);
            ADD_FIELD(obj, toolType, prop);
            arr.append(obj);
        }
        obj["pointerProperties"] = arr;
    }

    static inline void addPointerCoords(QJsonObject &obj, const QList<TouchMapper::PointerCoord> &list) {
        QJsonArray arr;
        for (const auto &coord : list) {
            QJsonObject obj;
            ADD_FIELD(obj, x, coord);
            ADD_FIELD(obj, y, coord);
            ADD_FIELD(obj, pressure, coord);
            ADD_FIELD(obj, size, coord);
            arr.append(obj);
        }
        obj["pointerCoords"] = arr;
    }

    static inline void setMotionDownTime(TouchMapper::MotionEvent &motion, QTouchEvent *touch) {
        qint64 earliestPressTime = std::numeric_limits<qint64>::max();
        for (const TouchPointType &pt : TOUCH_POINTS(touch)) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
            qint64 pressTime = pt.pressTimestamp();
#else
            // Fallback for Qt5: use event timestamp (not perfect)
            qint64 pressTime = touch->timestamp();
#endif
            if (pressTime < earliestPressTime) {
                earliestPressTime = pressTime;
            }
        }
        motion.downTime = earliestPressTime;
    }
    // PointerProperty.tooltype: (MotionEven tooltype 1 is FINGER in Android)
    static inline void addMotionProperties(TouchMapper::MotionEvent &motion, const QList<TouchPointType> &pts) {
        for (const TouchPointType &pt : pts) {
            TouchMapper::PointerProperty new_prop{ pt.id(), 1 };
            motion.pointerProperties << new_prop;
        }
    }

    static inline void addMotionCoords(TouchMapper::MotionEvent &motion, const QList<TouchPointType> &pts, QSize viewSize, QRect sourceMapping) {
        for (const TouchPointType &pt : pts) {
            float x = TOUCH_POS(pt).x() * (sourceMapping.width()-1) / (viewSize.width()-1) + sourceMapping.x();
            float y = TOUCH_POS(pt).y() * (sourceMapping.height()-1) / (viewSize.height()-1) + sourceMapping.y();
            TouchMapper::PointerCoord new_coord{ x, y,
                                                (float)pt.pressure(), (float)pt.ellipseDiameters().width() };
            motion.pointerCoords << new_coord;
        }
    }

    static void classifyPoints(const QList<TouchPointType>& in_pts, QList<TouchPointType>& active_pts, QList<TouchPointType>& stationary_pts){
        QList<TouchPointType> out_pts = sortPoints(in_pts);
        for(const TouchPointType &pt : out_pts){
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            if(pt.state() != TouchPointType::Unknown){
                if(pt.state() == TouchPointType::Stationary){
                    stationary_pts.append(pt);
                }
                else{
                    active_pts.append(pt);
                }
            }
#else
            if(pt.state() == Qt::TouchPointStationary){
                stationary_pts.append(pt);
            }
            else{
                active_pts.append(pt);
            }
#endif
        }
    }

    static const QList<TouchPointType> sortPoints(const QList<TouchPointType>& in_pts){
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QList<TouchPointType> out_pts;
        if(in_pts.size() ==  0){
            return  out_pts;
        }
        else{
            out_pts.append(in_pts[0]);
        }
        for(int i = 1; i < in_pts.size(); i++){
            const TouchPointType pt = in_pts[i];
            if(pt.timestamp() < out_pts[0].timestamp()){
                out_pts.prepend(pt);
            }
            else{
                out_pts.append(pt);
            }
        }
        return out_pts;
#else
        return in_pts;
#endif

    }

    static QList<MotionEvent> obtain_active_pt(MotionEvent &motion, const QList<TouchPointType> &active_pts, QSize viewSize, QRect sourceMapping){
        MotionEvent current_motion = motion;
        QList<MotionEvent> motion_list;
        for (const TouchPointType &pt : active_pts) {
            MotionEvent new_motion = current_motion;
            int actionMasked = (int)convertToAndroidState(pt.state(), new_motion);
            int pointerIndex = new_motion.pointerCoords.length();
            int action = actionMasked | (pointerIndex << 8);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            new_motion.eventTime = pt.timestamp();        
#endif
            new_motion.action = action;
            TouchMapper::PointerProperty new_prop{ pt.id(), 1 };
            float x = TOUCH_POS(pt).x() * (sourceMapping.width()-1) / (viewSize.width()-1) + sourceMapping.x();
            float y = TOUCH_POS(pt).y() * (sourceMapping.height()-1) / (viewSize.height()-1) + sourceMapping.y();
            TouchMapper::PointerCoord new_coord{ x, y,
                                                (float)pt.pressure(), (float)pt.ellipseDiameters().width() };
            new_motion.pointerProperties << new_prop;
            new_motion.pointerCoords << new_coord;
            new_motion.pointerCount = new_motion.pointerCoords.count();
            motion_list << new_motion;

            current_motion = new_motion;
        }
        return motion_list;
    }

    static AndroidMotionEventAction convertToAndroidState(
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QEventPoint::State state,
#else
        Qt::TouchPointState state,
#endif
        MotionEvent &motion)
    {
        switch (state) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        case QEventPoint::Pressed:
            if(motion.pointerCoords.length() == 0){
                return AndroidMotionEventAction::Down;
            } else {
                return AndroidMotionEventAction::PointerDown;
            }
            break;
        case QEventPoint::Updated:
            return AndroidMotionEventAction::Move;
            break;
        case QEventPoint::Released:
            if(motion.pointerCoords.length() == 0){
                return AndroidMotionEventAction::Up;
            } else {
                return AndroidMotionEventAction::PointerUp;
            }
            break;
#else
        case Qt::TouchPointPressed:
            if(motion.pointerCoords.length() == 0){
                return AndroidMotionEventAction::Down;
            } else {
                return AndroidMotionEventAction::PointerDown;
            }
            break;
        case Qt::TouchPointMoved:
            return AndroidMotionEventAction::Move;
            break;
        case Qt::TouchPointReleased:
            if(motion.pointerCoords.length() == 0){
                return AndroidMotionEventAction::Up;
            } else {
                return AndroidMotionEventAction::PointerUp;
            }
            break;
#endif
        default:
            return AndroidMotionEventAction::Cancel;
            break;
        }
    }
};

#endif // TOUCHMAPPER_H


//{"start":85,"name":"dpDisplay0_0->127.0.0.1:37786","decoder_width":1920,"decoder_height":1080,"downTime":121204,"eventTime":121204,"action":0,"pointerCount":1,"pointerProperties":[{"id":0,"toolType":1}],"pointerCoords":[{"x":212.11053,"y":836.7755,"pressure":1.0,"size":0.0}],"metaState":0,"buttonState":0,"xPrecision":1.0,"yPrecision":1.0,"deviceId":0,"edgeFlags":0,"source":20482,"flags":0}
