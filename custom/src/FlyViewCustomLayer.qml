import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

import QtLocation
import QtPositioning
import QtQuick.Window
import QtQml.Models

import QGroundControl
import QGroundControl.Controls
import QGroundControl.FlyView
import QGroundControl.FlightMap
import Custom.Health

// To implement a custom overlay copy this code to your own control in your custom code source. Then override the
// FlyViewCustomLayer.qml resource with your own qml. See the custom example and documentation for details.
Item {
    id: _root

    property var parentToolInsets               // These insets tell you what screen real estate is available for positioning the controls in your overlay
    property var totalToolInsets:   _toolInsets // These are the insets for your custom overlay additions
    property var mapControl

    // since this file is a placeholder for the custom layer in a standard build, we will just pass through the parent insets
    QGCToolInsets {
        id:                     _toolInsets
        leftEdgeTopInset:       parentToolInsets.leftEdgeTopInset
        leftEdgeCenterInset:    parentToolInsets.leftEdgeCenterInset
        leftEdgeBottomInset:    parentToolInsets.leftEdgeBottomInset
        rightEdgeTopInset:      parentToolInsets.rightEdgeTopInset
        rightEdgeCenterInset:   parentToolInsets.rightEdgeCenterInset
        rightEdgeBottomInset:   parentToolInsets.rightEdgeBottomInset
        topEdgeLeftInset:       parentToolInsets.topEdgeLeftInset
        topEdgeCenterInset:     parentToolInsets.topEdgeCenterInset
        topEdgeRightInset:      parentToolInsets.topEdgeRightInset
        bottomEdgeLeftInset:    parentToolInsets.bottomEdgeLeftInset
        bottomEdgeCenterInset:  parentToolInsets.bottomEdgeCenterInset
        bottomEdgeRightInset:   parentToolInsets.bottomEdgeRightInset
    }

    FlightHealthMonitor {
        id: health
        onHealthWorsened: (message) => {
            bannerText.text = message
            banner.visible = true
            bannerTimer.restart()
        }
    }

    function levelColor(level) {
        switch (level) {
        case FlightHealthMonitor.Ok:       return "green"
        case FlightHealthMonitor.Warning:  return "darkorange"
        case FlightHealthMonitor.Critical: return "red"
        default:                           return "gray"
        }
    }

    function linkLabel(level) {
        switch (level) {
        case FlightHealthMonitor.Ok:       return "Link OK"
        case FlightHealthMonitor.Warning:  return "Link Warn"
        case FlightHealthMonitor.Critical: return "Link Lost"
        default:                           return "Link --"
        }
    }

    Row {
        id: strip
        anchors.top: parent.top
        anchors.topMargin: parentToolInsets.topEdgeCenterInset + 8
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 6

        Rectangle {
            width: 130
            height: 32
            radius: 4
            color: health.linkLevel === FlightHealthMonitor.Critical ? "gray" : _root.levelColor(health.batteryLevel)
            QGCLabel {
                anchors.centerIn: parent
                color: "white"
                text: "Battery " + (health.batteryPercent < 0 ? "--" : health.batteryPercent + "%")
            }
        }

        Rectangle {
            width: 130
            height: 32
            radius: 4
            color: health.linkLevel === FlightHealthMonitor.Critical ? "gray" : _root.levelColor(health.gpsLevel)
            QGCLabel {
                anchors.centerIn: parent
                color: "white"
                text: "GPS " + (health.gpsLevel === FlightHealthMonitor.Unknown ? "--" : health.satCount + " sats")
            }
        }

        Rectangle {
            width: 130
            height: 32
            radius: 4
            color: _root.levelColor(health.linkLevel)
            QGCLabel {
                anchors.centerIn: parent
                color: "white"
                text: _root.linkLabel(health.linkLevel)
            }
        }
    }

    Rectangle {
        id: banner
        visible: false
        anchors.top: strip.bottom
        anchors.topMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter
        width: bannerText.width + 24
        height: 36
        radius: 4
        color: "red"
        QGCLabel {
            id: bannerText
            anchors.centerIn: parent
            color: "white"
        }
        Timer {
            id: bannerTimer
            interval: 4000
            onTriggered: banner.visible = false
        }
    }
}
