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
MAX_POINTS = 100
SENSOR_PLOT_TITLES = ["Accelerometer", "Gyroscope", "Magnetometer"]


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


# ===================================
# == Functions
def signed_word(msb, lsb):
    value = (int(msb) << 8) | int(lsb)
    print("Received value (ACC_X)= ", value)
    return value - 65536 if value >= 32768 else value


def receive_sensor_data(address, *values):
    if len(values) != 18:
        return

    # Accelerometer (LSB, MSB)
    acc = [
        signed_word(values[1], values[0]),
        # signed_word(values[3], values[2]),
        # signed_word(values[5], values[4]),
    0, 0]

    # Gyroscope (MSB, LSB)
    gyro = [ 0, 0, 0
        # signed_word(values[6], values[7]),
        # signed_word(values[8], values[9]),
        # signed_word(values[10], values[11]),
    ]

    # Magnetometer (MSB, LSB) [XZY -> XYZ]
    mag = [ 0, 0, 0
        # signed_word(values[12], values[13]),
        # signed_word(values[16], values[17]),
        # signed_word(values[14], values[15]),
    ]

    timestamps.append(time.time() - start_time)
    for sensor, readings in zip(data.values(), (acc, gyro, mag)):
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


# ===================================
# == Main Cycle
# -- Setup OSC server
dispatcher = Dispatcher()
dispatcher.map(OSC_ADDRESS, receive_sensor_data)
server = ThreadingOSCUDPServer((LISTEN_IP, LISTEN_PORT), dispatcher)
server_thread = threading.Thread(target=server.serve_forever, daemon=True)
server_thread.start()
print(f"Listening for {OSC_ADDRESS} on UDP port {LISTEN_PORT}...")


# -- Setup plot
fig, axes = plt.subplots(3, 1, sharex=True, figsize=(12, 8))
lines = {}
i = 0
for ax, sensor in zip(axes, data):
    lines[sensor] = [
        ax.plot([], [], label="X")[0],
        ax.plot([], [], label="Y")[0],
        ax.plot([], [], label="Z")[0],
    ]
    ax.set_title(SENSOR_PLOT_TITLES[i])
    ax.set_ylabel("Raw value")
    ax.legend(loc='upper right')
    ax.grid(True)
    i += 1
axes[-1].set_xlabel("Time (s)")
fig.tight_layout()


# -- Run (graph)
plot_animation = animation.FuncAnimation(
    fig, update_plot, interval=50, blit=False, cache_frame_data=False
)
try:
    plt.show()
finally:
    server.shutdown()
    server.server_close()