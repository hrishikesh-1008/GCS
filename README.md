# Flight Health Strip for QGroundControl

A custom build of QGroundControl 5.1 that adds a colour-coded health strip to the Fly View: battery %, GPS satellites and link status. It shows an alert banner when health gets worse and sends RTL when the battery is low.

Tested with ArduPilot SITL (ArduCopter).

## Features

- Battery %, GPS satellites and link status, coloured **green** (OK), **orange** (Warning), **red** (Critical) or **gray** (no data).
- One alert banner each time a level gets worse. No repeats while it stays the same.
- Battery and GPS turn gray when the link is lost, so stale values are never shown as live.
- Auto-RTL at 13% battery (extra, not in the brief).

| Item | OK | Warning | Critical |
|---|---|---|---|
| Battery | above 30% | 16-30% | 15% or less |
| GPS | 3D fix, 10+ sats | 3D fix, 6-9 sats | no 3D fix or under 6 |
| Link | heartbeat OK | - | communication lost |

## Design

```
Vehicle / FactGroups -> FlightHealthMonitor (C++) -> FlyViewCustomLayer.qml
```

- `custom/src/FlightHealthMonitor.h/.cc`: C++ backend, registered as `Custom.Health`. Reads the active vehicle's battery and GPS fact groups and link manager, and exposes values, levels and a `healthWorsened` signal to QML.
- `custom/src/FlyViewCustomLayer.qml`: draws the strip and banner.
- A 500 ms timer polls the active vehicle. This keeps vehicle changes and disconnects in one place.
- Each item keeps its previous level and alerts only when the new level is worse.
- Auto-RTL is sent once per vehicle, only while flying, and re-arms only after the battery recovers above 18%.
- Built as a QGC custom build (`custom/` copied from `custom-example`), so upstream code is untouched. The ArduPilot plugin is re-enabled in `custom/cmake/CustomOverrides.cmake`.

## Prerequisites

- **OS:** Ubuntu 22.04 LTS (`x86_64`)
- **Compiler & Build Tools:** GCC 11.4+ (C++20), CMake >= 3.25, Ninja (`ccache` and `mold` optional)
- **Qt SDK:** Qt **6.11.1** (`gcc_64`) with modules: `qtgraphs`, `qtlocation`, `qtpositioning`, `qtspeech`, `qtmultimedia`, `qtserialport`, `qtimageformats`, `qtshadertools`, `qtconnectivity`, `qtquick3d`, `qtsensors`, `qtscxml`, `qtwebsockets`, `qthttpserver` (via Qt Online Installer or `tools/setup/install_qt.py`)
- **Python & System Packages:** Python 3.10+ (`tools/setup/install_python.py`) and Debian dependencies via `python3 tools/setup/install_dependencies --platform debian` (GStreamer, SDL, Wayland/XCB, `speech-dispatcher`)
- **Simulator (for testing):** ArduPilot SITL (`ArduCopter`, `~/ardupilot`)

## Build

```bash
git clone --recursive -b Stable_V5.1 https://github.com/<user>/qgroundcontrol.git
cd qgroundcontrol
git checkout flight-health-strip
python3 tools/setup/install_dependencies --platform debian
~/Qt/6.11.1/gcc_64/bin/qt-cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

## Run

Terminal 1, SITL (add `-w` on first run to reset parameters):

```bash
cd ~/ardupilot && Tools/autotest/sim_vehicle.py -v ArduCopter --console --map
```

Terminal 2, QGC (binary name comes from `QGC_APP_NAME`; check `ls build/Debug/`):

```bash
cd ~/qgroundcontrol && ./build/Debug/Custom-QGroundControl
```

If QGC does not connect, add `--out=udp:127.0.0.1:14550` to the SITL command.

## Test

In the SITL console, take off first:

```
mode guided
arm throttle
takeoff 10
```

| Test | Break | Restore | Expected |
|---|---|---|---|
| GPS loss | `param set SIM_GPS1_ENABLE 0` | `param set SIM_GPS1_ENABLE 1` | GPS box red, one banner |
| Link loss | `output remove 127.0.0.1:14550` | `output add 127.0.0.1:14550` | Link red, one banner, others gray |
| Low battery | `param set BATT_CAPACITY 500` | restart SITL with `-w` | Orange, then red, then RTL at 13% |

Run `output list` first and use the address it shows if it differs. Make sure ArduPilot's own battery failsafe is not set to RTL (`param show BATT_FS*`), or it can fire before the app's RTL. ArduPilot's GPS failsafe may land the vehicle; that is the autopilot, not the app.

## Limitations

- First battery and first GPS only.
- Thresholds are fixed in code.
- Tested only on ArduPilot SITL, not PX4 or hardware.
- App-side RTL works only while QGC is running and connected.

## Demo

[Flight Health Strip Demo Video (GPS Loss, Link Loss, Low Battery & Auto-RTL)](https://drive.google.com/file/d/1KIgpXhjffYFT8iMdvRgSxHB8dp9YB3rm/view?usp=drivesdk)
