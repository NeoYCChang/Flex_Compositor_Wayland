#include "viewmux.h"

ViewMux::ViewMux(QString name, int id, QList<ViewSwitch*> switchList, QList<int> channels, QObject *parent)
    : e_name(name), e_id(id), m_switches(switchList), m_channels(channels), QObject{parent}
{

}

ViewMux::~ViewMux()
{

}

bool ViewMux::switchMux(int sourceChannel, int sinkChannel)
{
    int nowChannel = getChannelIndex(sinkChannel);
    if(nowChannel != -1){
        if(nowChannel < m_switches.length()){
            m_switches[nowChannel]->switchToChannel(sourceChannel);
            return true;
        }
    }
    return false;
}

int ViewMux::getChannelIndex(int channel)
{
    int nowChannel = -1;
    for (int i = 0; i < m_switches.length(); i++) {
        if (m_channels[i] == channel) {
            nowChannel = i;
            break;
        }
    }
    return nowChannel;
}
