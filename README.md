# Trabalho Final de Mestrado (MEIM - ISEL)
### *TFM111 - Intelligent Generative Music Composition from Wearable Physiological and Motion Sensors Using Embedded AI*

This repository contains the experiments and prototype code developed for a system that generates expressive music in real time using wearable physiological and motion sensors. The system processes the collected sensor data to recognize dance movements and translates them into musical parameters that influence the generated music.

The hardware prototype is based on an ESP32-C3 microcontroller and a GY-85 9-DOF IMU, which integrates an accelerometer, gyroscope and magnetometer. Sensor readings are transmitted wirelessly over Wi-Fi using UDP/OSC. On the host, applications written in ChucK explore sound generation and movement-controlled instruments, while Python tools support data reception and visualization.

The long-term goal is a multi-dancer system in which each dancer influences a corresponding virtual instrument, with the instruments contributing to a shared, continuously evolving composition.

## Objectives

- Develop a compact wearable device for acquiring dancers' movement data
- Establish reliable, low-latency wireless transmission of sensor measurements
- Develop a neural-network-based module to recognize predefined dance movements
- Create a ChucK-based music generation application with virtual instruments controlled by movement data
- Integrate the acquisition, recognition and music generation modules into a real-time system
- Evaluate movement recognition, musical coherence and overall system performance

## Repository structure

```text
.
├── report/
│   └── references/                       # Bibliographic references used in the report
└── tests/
    ├── P000-esp32-analog-read/           # Initial ESP32-C3 analog input test
    ├── P001-chuck-double-voice/          # ChucK test of simultaneous musical voices
    ├── P002-arduino-chuck/               # Microcontroller-to-ChucK input test
    ├── P003-esp32-server-chuck/          # ESP32-C3 -> Python server -> ChucK communication test
    ├── P004-esp32-chuck-direconn/        # Direct ESP32-C3 -> ChucK UDP/OSC communication test
    ├── P005-wireless-intruments/         # Wireless sensor and instrument prototypes
    │   ├── pedal/
    │   ├── slider/
    │   └── utils/                        # GY-85 and Wi-Fi/UDP/OSC libraries
    ├── P006-esp32-gy85-read-9dof/        # GY-85 9-DOF sensor acquisition tests
    ├── P007-system-profile/              # Sensor, communication and power profiling
    │   ├── gy85-profile/
    │   ├── profile/
    │   ├── system-baseline/
    │   └── results/                      # Profiling data and plots (v1 and v2)
    └── P008-movement-plot/               # Live plotting of movement sensor data
        ├── device/
        └── results/                      # Captures and movement plots
```

### Experiments list

| Folder | Description |
|---|---|
| `P000-esp32-analog-read` | Basic ESP32-C3 analog input test |
| `P001-chuck-double-voice` | Explores simultaneous voices in ChucK |
| `P002-arduino-chuck` | Tests sending microcontroller input to ChucK |
| `P003-esp32-server-chuck` | Tests wireless sensor input relayed through a Python server to ChucK |
| `P004-esp32-chuck-direconn` | Tests direct UDP/OSC communication between the ESP32-C3 and ChucK |
| `P005-wireless-intruments` | Combines the wireless device, GY-85 acquisition and ChucK instrument prototypes |
| `P006-esp32-gy85-read-9dof` | Tests reading the accelerometer, gyroscope and magnetometer on the GY-85 |
| `P007-system-profile` | Contains performance and baseline power-consumption tests, including their results, divided into V1 and V2 |
| `P008-movement-plot` | Receives sensor data over UDP/OSC and plots it in real time; includes example movement captures |

### `P007` Tests segmentation

The profiling experiments in `P007` are divided into two parts, *V1* and *V2*. *V1* covers the initial tests performed on the first hardware prototype, while *V2* includes more detailed tests conducted to assess the impact of the optimizations implemented in the system.

## Technologies

- **Hardware:** ESP32-C3 Super Mini and GY-85 IMU (ADXL345 accelerometer, ITG-3200 gyroscope and HMC5883L magnetometer)
- **Embedded development:** Arduino framework / C++
- **Communication:** Wi-Fi, UDP and Open Sound Control (OSC)
- **Music programming:** ChucK
- **Data tools:** Python

## Notes

The `P000`-`P008` directories are separate experiments developed as the project progressed; they are not one unified application with a single build procedure. Check the README or source files inside each experiment for its specific hardware setup and execution details.

The project is still a work in progress, with further development planned towards completing the movement recognition and music generation components and integrating them into a fully operational system.
