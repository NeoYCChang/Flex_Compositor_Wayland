#ifndef VIEWMUX_H
#define VIEWMUX_H

#include <QObject>
#include "viewswitch.h"

class ViewMux : public QObject
{
    Q_OBJECT
public:
    explicit ViewMux(QString name, int id, QList<ViewSwitch*> switchList, QList<int> channels, QObject *parent = nullptr);
    ~ViewMux();

signals:

public:
    bool switchMux(int sourceChannel, int sinkChannel);

private:
    QString e_name = "";
    int  e_id = 0;
    QList<ViewSwitch*> m_switches;
    QList<int> m_channels;

private:
    int getChannelIndex(int channel);

};

#endif // VIEWMUX_H
