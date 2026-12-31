"""
    === Movement Data Plot Test ===

  Receives raw sensor data from the device via UDP/OSC and
plots it to a graph, in real time
"""
from collections import deque
import threading
import time

import matplotlib.animation as animation
import matplotlib.pyplot as plt
from pythonosc.dispatcher import Dispatcher
from pythonosc.osc_server import ThreadingOSCUDPServer


# ===================================
# == Constants
LISTEN_IP = "0.0.0.0"
LISTEN_PORT = 6449
OSC_ADDRESS = "/device"
MAX_POINTS = 1000
SENSOR_PLOT_TITLES = ["Accelerometer", "Gyroscope", "Magnetometer"]
SENSOR_DATA_PLOT_RANGES = [[-2, 2], [-2000, 2000], [-10, 10]]
SENSOR_DIFFS_PLOT_RANGES = [[-2, 2], [-1000, 1000]]
SENSOR_PLOT_UNITS = ["g", "º/s", "mG"]
MAX_16BITS = 65536
MAX_10BITS = 1024
ACC_SCALE_FACTOR = 0.0039
GYRO_SCALE_FACTOR = 14.375
MAG_SCALE_FACTOR = 0.92


# ===================================
# == Variables
#   NOTE: deque -> fixed size double-ended queue that
# automatically drops the oldest values when full
start_time = time.time()
timestamps = deque(maxlen=MAX_POINTS)
data = {
    "acc": [deque(maxlen=MAX_POINTS) for _ in range(3)],
    "gyro": [deque(maxlen=MAX_POINTS) for _ in range(3)],
    "mag": [deque(maxlen=MAX_POINTS) for _ in range(3)],
}
differences = {
    "acc": [deque(maxlen=MAX_POINTS) for _ in range(3)],
    "gyro": [deque(maxlen=MAX_POINTS) for _ in range(3)],
}
previous_values = {
    "acc": [None, None, None],
    "gyro": [None, None, None],
}


# ===================================
# == Functions
def acc_processed_data(msb, lsb, full_res_mode=False):
    # -- Process accelerometer data (bytes -> raw value -> acceleration, in g)
    # [when accelerometer is configured in FULL_RES uses 16-bit values; otherwise, measurements use 10 bits]
    max_raw_value = MAX_16BITS if full_res_mode else MAX_10BITS  # 16-bit or 10-bit range
    value = (msb << 8) | lsb
    value = value if full_res_mode else (value & 0x03FF)
    return (value - max_raw_value if value >= max_raw_value/2 else value) * ACC_SCALE_FACTOR


def gyro_processed_data(msb, lsb):
    # -- Process gyroscope data (bytes -> raw value -> angular velocity, in °/s)
    value = (msb << 8) | lsb
    value = value - MAX_16BITS if value >= MAX_16BITS/2 else value
    return value / GYRO_SCALE_FACTOR


def mag_processed_data(msb, lsb):
    # -- Process magnetometer data (bytes -> raw value -> magnetic field, in mG)
    value = (msb << 8) | lsb
    value = value - MAX_16BITS if value >= MAX_16BITS/2 else value
    return value * MAG_SCALE_FACTOR


def calculate_differences(sensor, readings):
    result = []
    for axis, value in enumerate(readings):
        previous = previous_values[sensor][axis]
        difference = (float("nan") if previous is None else value - previous)
        result.append(difference)
        previous_values[sensor][axis] = value
    return result


def receive_sensor_data(address, *values):
    if len(values) != 18:
        return

    # Accelerometer (LSB, MSB)
    acc = [
        acc_processed_data(values[1], values[0]),
        acc_processed_data(values[3], values[2]),
        acc_processed_data(values[5], values[4]),
    ]

    # Gyroscope (MSB, LSB)
    gyro = [
        gyro_processed_data(values[6], values[7]),
        gyro_processed_data(values[8], values[9]),
        gyro_processed_data(values[10], values[11]),
    ]

    # Magnetometer (MSB, LSB) [XZY -> XYZ]
    mag = [
        mag_processed_data(values[12], values[13]),
        mag_processed_data(values[16], values[17]),
        mag_processed_data(values[14], values[15]),
    ]

    acc_diff = calculate_differences("acc", acc)
    gyro_diff = calculate_differences("gyro", gyro)

    timestamps.append(time.time() - start_time)
    for sensor, readings in zip(data.values(), (acc, gyro, mag)):
        sensor[0].append(readings[0])
        sensor[1].append(readings[1])
        sensor[2].append(readings[2])

    for sensor, readings in zip(differences.values(), (acc_diff, gyro_diff)):
        sensor[0].append(readings[0])
        sensor[1].append(readings[1])
        sensor[2].append(readings[2])


def update_plot(frame):
    x = list(timestamps)
    for sensor, readings in data.items():
        lines[sensor][0].set_data(x, list(readings[0]))
        lines[sensor][1].set_data(x, list(readings[1]))
        lines[sensor][2].set_data(x, list(readings[2]))

    if len(x) > 1:
        axes[-1].set_xlim(x[0], x[-1])

    for ax in axes:
        ax.relim()
        ax.autoscale_view(scalex=False, scaley=True)

    return [line for sensor_lines in lines.values() for line in sensor_lines]


def update_difference_plot(frame):
    x = list(timestamps)
    for sensor, readings in differences.items():
        difference_lines[sensor][0].set_data(x, list(readings[0]))
        difference_lines[sensor][1].set_data(x, list(readings[1]))
        difference_lines[sensor][2].set_data(x, list(readings[2]))

    if len(x) > 1:
        difference_axes[-1].set_xlim(x[0], x[-1])

    for ax in difference_axes:
        ax.relim()
        ax.autoscale_view(scalex=False, scaley=True)

    return [line for sensor_lines in difference_lines.values() for line in sensor_lines]


# ===================================
# == Main Cycle
# -- Setup OSC server
dispatcher = Dispatcher()
dispatcher.map(OSC_ADDRESS, receive_sensor_data)
server = ThreadingOSCUDPServer((LISTEN_IP, LISTEN_PORT), dispatcher)
server_thread = threading.Thread(target=server.serve_forever, daemon=True)
server_thread.start()
print(f"Listening for {OSC_ADDRESS} on UDP port {LISTEN_PORT}...")


# -- Setup data plot
fig, axes = plt.subplots(3, 1, sharex=True, figsize=(12, 8))
fig.suptitle('Sensor read data (processed)')
lines = {}
i = 0
for ax, sensor in zip(axes, data):
    lines[sensor] = [
        ax.plot([], [], label="X")[0],
        ax.plot([], [], label="Y")[0],
        ax.plot([], [], label="Z")[0],
    ]
    ax.set_title(SENSOR_PLOT_TITLES[i])
    ax.set_ylabel(f"Data ({SENSOR_PLOT_UNITS[i]})")
    ax.legend(loc='upper right')
    ax.set_ylim(SENSOR_DATA_PLOT_RANGES[i])
    ax.grid(True)
    i += 1
axes[-1].set_xlabel("Time (s)")
fig.tight_layout()


# -- Setup differences data plot
difference_fig, difference_axes = plt.subplots(2, 1, sharex=True, figsize=(12, 6))
difference_fig.suptitle('Consecutive Sample Difference')
difference_lines = {}
j = 0
for ax, sensor in zip(difference_axes, differences):
    difference_lines[sensor] = [
        ax.plot([], [], label="X")[0],
        ax.plot([], [], label="Y")[0],
        ax.plot([], [], label="Z")[0],
    ]
    ax.set_title(f"{SENSOR_PLOT_TITLES[i]}")
    ax.set_ylabel(f"Difference ({SENSOR_PLOT_UNITS[j]})")
    ax.legend(loc="upper right")
    ax.set_ylim(SENSOR_DIFFS_PLOT_RANGES[j])
    ax.grid(True)
    j += 1
difference_axes[-1].set_xlabel("Time (s)")
difference_fig.tight_layout()


# -- Plot graphs
plot_animation = animation.FuncAnimation(
    fig, update_plot, interval=50, blit=False, cache_frame_data=False
)
difference_animation = animation.FuncAnimation(
    difference_fig, update_difference_plot, interval=50, blit=False, cache_frame_data=False
)
try:
    plt.show()
finally:
    server.shutdown()
    server.server_close()