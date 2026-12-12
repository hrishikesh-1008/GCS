#include "FlightHealthMonitor.h"

#include "BatteryFactGroupListModel.h"
#include "Fact.h"
#include "MultiVehicleManager.h"
#include "QmlObjectListModel.h"
#include "Vehicle.h"
#include "VehicleGPSFactGroup.h"
#include "VehicleLinkManager.h"

FlightHealthMonitor::FlightHealthMonitor(QObject* parent)
    : QObject(parent)
{
    (void) connect(&_timer, &QTimer::timeout, this, &FlightHealthMonitor::_update);
    _timer.start(500);
}

void FlightHealthMonitor::_resetState(int vehicleId)
{
    _vehicleId = vehicleId;
    _batteryPercent = -1;
    _satCount = 0;
    _batteryLevel = Unknown;
    _gpsLevel = Unknown;
    _linkLevel = Unknown;
    _rtlSent = false;
}

void FlightHealthMonitor::_update()
{
    MultiVehicleManager* multiVehicleManager = MultiVehicleManager::instance();
    Vehicle* vehicle = multiVehicleManager ? multiVehicleManager->activeVehicle() : nullptr;
    if (!vehicle) {
        if (_vehicleId != -1) {
            _resetState(-1);
        }
        emit changed();
        return;
    }

    if (vehicle->id() != _vehicleId) {
        _resetState(vehicle->id());
    }

    VehicleLinkManager* linkManager = vehicle->vehicleLinkManager();
    const bool lost = linkManager ? linkManager->communicationLost() : false;
    _setLevel(_linkLevel, lost ? Critical : Ok, QStringLiteral("Link"));
    if (lost) {
        // Remaining telemetry is stale while link communication is lost.
        emit changed();
        return;
    }

    _batteryPercent = -1;
    QmlObjectListModel* batteries = vehicle->batteries();
    if (batteries && batteries->count() > 0) {
        auto* battery = qobject_cast<BatteryFactGroup*>(batteries->get(0));
        if (battery && battery->percentRemaining()) {
            const double percent = battery->percentRemaining()->rawValue().toDouble();
            if (!qIsNaN(percent)) {
                _batteryPercent = qRound(percent);
            }
        }
    }

    int fix = 0;
    _satCount = 0;
    if (auto* gps = qobject_cast<VehicleGPSFactGroup*>(vehicle->gpsFactGroup())) {
        _satCount = gps->count()->rawValue().toInt();
        fix = gps->lock()->rawValue().toInt();  // 3 or more = 3D fix
    }

    bool rtlTriggered = false;
    // Auto-RTL: send once when battery reaches the limit while flying.
    if (_batteryPercent >= 0) {
        if (_batteryPercent <= kRtlBatteryPercent) {
            if (!_rtlSent && vehicle->flying()) {
                _rtlSent = true;
                rtlTriggered = true;
                vehicle->guidedModeRTL(false);  // false = normal RTL, not SmartRTL
                emit healthWorsened(tr("Battery %1%: returning to launch").arg(_batteryPercent));
            }
        } else if (_batteryPercent > kRtlBatteryPercent + 5) {
            _rtlSent = false;  // re-arm only after a clear recovery
        }
    }

    const Level nextBatteryLevel = _rateBattery(_batteryPercent);
    if (rtlTriggered) {
        _batteryLevel = nextBatteryLevel;
    } else {
        _setLevel(_batteryLevel, nextBatteryLevel, QStringLiteral("Battery"));
    }
    _setLevel(_gpsLevel, _rateGps(fix, _satCount), QStringLiteral("GPS"));
    emit changed();
}

FlightHealthMonitor::Level FlightHealthMonitor::_rateBattery(int percent) const
{
    if (percent < 0) {
        return Unknown;
    }
    if (percent <= 15) {
        return Critical;
    }
    // Require a 3% recovery margin to avoid flickering around the 15% threshold.
    if (_batteryLevel == Critical && percent < 18) {
        return Critical;
    }
    if (percent <= 30) {
        return Warning;
    }
    // Require a 3% recovery margin to avoid flickering around the 30% threshold.
    if (_batteryLevel == Warning && percent < 33) {
        return Warning;
    }
    return Ok;
}

FlightHealthMonitor::Level FlightHealthMonitor::_rateGps(int fix, int sats) const
{
    if (fix < 3 || sats < 6) {
        return Critical;
    }
    // Require 1 extra satellite to recover out of a lower tier to avoid threshold flicker.
    if (_gpsLevel == Critical && sats < 7) {
        return Critical;
    }
    if (sats < 10) {
        return Warning;
    }
    if (_gpsLevel == Warning && sats < 11) {
        return Warning;
    }
    return Ok;
}

void FlightHealthMonitor::_setLevel(Level& current, Level next, const QString& name)
{
    if (current != Unknown && next > current) {
        const QString state = (next == Critical) ? QStringLiteral("Critical") : QStringLiteral("Warning");
        emit healthWorsened(QStringLiteral("%1: %2").arg(name, state));
    }
    current = next;
}
