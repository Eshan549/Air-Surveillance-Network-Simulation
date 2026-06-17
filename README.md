# Air Surveillance Network Simulation

A **real-time desktop simulation** of an air surveillance and interception network, built in C++ with a native Win32 UI. Models radar detection, threat classification, dual Dijkstra routing, and autonomous interception decisions — all rendered live on a custom dashboard.


## Screenshot
<img width="800" alt="Screenshot 2026-04-23 105740" src="https://github.com/user-attachments/assets/831fd27b-b07c-46f9-aef8-c0555dd5a4c0" />

## Features

- Real-time simulation of **drones, fighter jets, cruise missiles, and ballistic missiles**
- Radar-based detection with **delayed probabilistic classification** (confidence builds over time)
- **Dual Dijkstra routing:**
  - Radar → Command & Control communication path
  - Base → intercept zone response path
- Live Win32 dashboard with radar blips, threat table, and event log
- Deterministic simulation seed for reproducible runs
- Pure Win32 — no external UI libraries required

## Tech Stack

- **Language:** C++17
- **UI:** Win32 API (native Windows desktop)
- **Build:** CMake (MinGW and MSVC supported)
- **Design patterns:** Singleton (EventLogger), Strategy-style interceptor selection, runtime polymorphism via `unique_ptr`

## OOP Architecture

| Concept | Implementation |
|---|---|
| Abstraction | `AerialObject` base class with pure virtual `update()` and `type()` |
| Inheritance | `Drone`, `FighterJet`, `CruiseMissile`, `BallisticMissile` derived from `AerialObject` |
| Polymorphism | Heterogeneous `vector<unique_ptr<AerialObject>>` — one loop drives all object types |
| Encapsulation | Object state (speed, altitude, lifecycle) hidden; exposed only through controlled methods |
| Composition | `SurveillanceNetwork` owns radar nodes, bases, and the communication graph |

## Build

**MinGW:**
```bash
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
cmake --build . --config Release
```

**Visual Studio:**
```bash
mkdir build && cd build
cmake -G "Visual Studio 17 2022" ..
cmake --build . --config Release
```

Output: `air_surveillance.exe`

## Dashboard Layout

- **Top bar:** elapsed time, spawned / active / engaged / destroyed track counts
- **Left panel:** radar view with live blips
- **Right panel:** track table — predicted type, confidence %, ETA, threat level, assigned response
- **Bottom panel:** timestamped event log (detections, classifications, engagements)

## Controls

| Key | Action |
|---|---|
| Start / Pause | Freeze the live simulation |
| Reset | Restart with the same deterministic seed |
| Speed | Cycle through 1×, 2×, 4× simulation speed |
