#pragma once

#include <QtCore/QObject>
#include <QtCore/QTimer>

/// Monitors active vehicle battery, GPS, and link health for the FlyView strip.
class FlightHealthMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int batteryPercent MEMBER _batteryPercent NOTIFY changed)
    Q_PROPERTY(int satCount MEMBER _satCount NOTIFY changed)
    Q_PROPERTY(Level batteryLevel MEMBER _batteryLevel NOTIFY changed)
    Q_PROPERTY(Level gpsLevel MEMBER _gpsLevel NOTIFY changed)
    Q_PROPERTY(Level linkLevel MEMBER _linkLevel NOTIFY changed)

public:
    enum Level { Unknown, Ok, Warning, Critical };
    Q_ENUM(Level)

    explicit FlightHealthMonitor(QObject* parent = nullptr);

signals:
    void changed();
    void healthWorsened(const QString& message);

private:
    void _update();
    void _resetState(int vehicleId);
    Level _rateBattery(int percent) const;
    Level _rateGps(int fix, int sats) const;
    void _setLevel(Level& current, Level next, const QString& name);

    QTimer _timer;
    int _vehicleId = -1;
    int _batteryPercent = -1;
    int _satCount = 0;
    Level _batteryLevel = Unknown;
    Level _gpsLevel = Unknown;
    Level _linkLevel = Unknown;
    bool _rtlSent = false;   // RTL already requested for this vehicle
    static constexpr int kRtlBatteryPercent = 13;
};
