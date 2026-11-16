#include "channelcontroller.h"
#include <QDebug>
#include <cmath>

ChannelController::ChannelController(QObject *parent)
    : QObject(parent)
{
}

// Retrieve volume
double ChannelController::volume(int channel) const
{
    if (channel < 0 || channel >= 4)
        return -12.0;

    return m_volumes[channel];
}

// Retrieve mute state
bool ChannelController::muted(int channel) const
{
    if (channel < 0 || channel >= 4)
        return false;

    return m_muted[channel];
}

// Update volume
void ChannelController::setVolume(int channel, double db)
{
    if (channel < 0 || channel >= 4)
        return;

    if (!std::isfinite(db) || db < -60.0 || db > 6.0)
        return;

    m_volumes[channel] = db;

    qDebug() << "Channel" << channel + 1
             << "Volume:" << db << "dB";
}

// Update mute state
void ChannelController::setMuted(int channel, bool mute)
{
    if (channel < 0 || channel >= 4)
        return;

    m_muted[channel] = mute;

    qDebug() << "Channel" << channel + 1
             << "Mute:" << mute;
}
