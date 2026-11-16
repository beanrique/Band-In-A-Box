#ifndef CHANNELCONTROLLER_H
#define CHANNELCONTROLLER_H

#include <QObject>
#include <array>

class ChannelController : public QObject
{
    Q_OBJECT

public:
    explicit ChannelController(QObject *parent = nullptr);

    Q_INVOKABLE double volume(int channel) const;
    Q_INVOKABLE bool muted(int channel) const;

    Q_INVOKABLE void setVolume(int channel, double db);
    Q_INVOKABLE void setMuted(int channel, bool mute);

private:
    std::array<double, 4> m_volumes{
        -12.0, -12.0, -12.0, -12.0
    };

    std::array<bool, 4> m_muted{
        false, false, false, false
    };
};

#endif
