import matplotlib.pyplot as plt
import numpy as np


# === For Tests A, B and C
def plot_tests_abc(filename, device_name, clock_speed, wifi_flag, xlim, ylim):
    try:
        # -- Read file data
        data = np.loadtxt(filename, delimiter=None)
        mean = np.mean(data)

        # -- Build plot
        y = np.arange(len(data))
        plt.figure(figsize=(10, 5))
        plt.plot(y, data)

        # -- Title / Labels / General styling / Show
        plt.xlim(xlim)
        plt.ylim(ylim)
        plt.title(f"Time to read {device_name} data (I2C clock: {clock_speed}; Continuous mode; w/{'' if wifi_flag == 'wifi' else 'o'} WiFi) [Mean value= ~{mean}µs]", fontsize=12, pad=15)
        plt.xlabel("Test", fontsize=12)
        plt.ylabel("Measured time (µs)", fontsize=12)
        plt.grid(True, linestyle=":", alpha=0.6)
        plt.tight_layout()
        plt.savefig(f"{filename[:-3]}png", dpi=300, bbox_inches="tight")
        plt.show()

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found")
    except Exception as e:
        print(f"Error found while processing data: {e}")


# === For Test D
def plot_test_d(filename, clock_speed, wifi_flag, xlim, ylim):
    try:
        # -- Read file data
        data = np.loadtxt(filename, delimiter=None)
        mean = np.mean(data)

        # -- Build plot
        y = np.arange(len(data))
        plt.figure(figsize=(10, 5))
        plt.plot(y, data)

        # -- Title / Labels / General styling / Show
        plt.xlim(xlim)
        plt.ylim(ylim)
        plt.title(f"Time time between each read cycle data (I2C clock: {clock_speed}; Continuous mode; w/{'' if wifi_flag == 'wifi' else 'o'} WiFi) [Mean value= ~{mean}µs]", fontsize=12, pad=15)
        plt.xlabel("Test", fontsize=12)
        plt.ylabel("Measured time (µs)", fontsize=12)
        plt.grid(True, linestyle=":", alpha=0.6)
        plt.tight_layout()
        plt.savefig(f"{filename[:-3]}png", dpi=300, bbox_inches="tight")
        plt.show()

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found")
    except Exception as e:
        print(f"Error found while processing data: {e}")


# === For Test E
def plot_test_e(filename, clock_speed, xlim, ylim):
    try:
        # -- Read file data
        raw_data = np.loadtxt(filename, delimiter=None)

        devices = ["acc", "gyro", "mag", "all"]
        device_name = ["Accelerometer", "Gyroscope", "Magnetometer"]
        for idx, d in enumerate(devices):
            # -- Get plot data (per device / mean for all devices)
            data = raw_data[:, idx] if idx < len(devices)-1 else np.sum(raw_data, axis=1)
            mean = np.mean(data)

            # -- Build plot
            y = np.arange(len(data))
            plt.figure(figsize=(12, 5))
            plt.plot(y, data)

            # -- Title / Labels / General styling / Show
            plot_title = f"Time between each {device_name[idx]} read" if idx < len(devices) - 1 else "Sensor read total time, per cycle"
            plt.xlim(xlim)
            plt.ylim(ylim[0 if idx < len(devices)-1 else 1])
            plt.title(f"{plot_title} (I2C clock: {clock_speed}; Continuous mode; w/ WiFi)  [Mean value= ~{mean:.2f}µs]", fontsize=12, pad=15)
            plt.xlabel("Test", fontsize=12)
            plt.ylabel("Measured time (µs)", fontsize=12)
            plt.grid(True, linestyle=":", alpha=0.6)
            plt.tight_layout()
            plt.savefig(f"{'' if idx < len(devices)-1 else 'z_'}{filename[:-4]}_{devices[idx]}.png", dpi=300, bbox_inches="tight")
            # plt.show()

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found")
    except Exception as e:
        print(f"Error found while processing data: {e}")


# === For Test F
def plot_test_f(filename, device_name, clock_speed, xlim, ylim):
    try:
        # -- Read file data
        data = np.loadtxt(filename, delimiter=None)
        mean = np.mean(data)

        # -- Build plot
        y = np.arange(len(data))
        plt.figure(figsize=(12, 5))
        plt.plot(y, data)

        # -- Title / Labels / General styling / Show
        plt.xlim(xlim)
        plt.ylim(ylim)
        plt.title(f"Time to read {device_name} data, OPTIMIZED code (I2C clock: {clock_speed}; Continuous mode; w/ WiFi) [Mean value= ~{mean}µs]", fontsize=12, pad=15)
        plt.xlabel("Test", fontsize=12)
        plt.ylabel("Measured time (µs)", fontsize=12)
        plt.grid(True, linestyle=":", alpha=0.6)
        plt.tight_layout()
        plt.savefig(f"{filename[:-3]}png", dpi=300, bbox_inches="tight")
        # plt.show()

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found")
    except Exception as e:
        print(f"Error found while processing data: {e}")

def plot_test_f_compare(filename_a, filename_f, device_name, clock_speed, test_names_label, xlim, ylim):
    try:
        # -- Read file data
        data = np.loadtxt(filename_a, delimiter=None)
        data_opti = np.loadtxt(filename_f, delimiter=None)

        # -- Build plot
        plt.figure(figsize=(12, 5))
        for idx, d in enumerate([data, data_opti]):
            d_mean = np.mean(d)
            y = np.arange(len(d))
            plt.plot(y, d, label=f"Test {test_names_label[idx]} = ~{d_mean}µs")

        # -- Title / Labels / General styling / Show
        plt.xlim(xlim)
        plt.ylim(ylim)
        plt.title(f"Time to read {device_name} data, compared Test {test_names_label[0]} and Test {test_names_label[1]} (I2C clock: {clock_speed}; Continuous mode; w/ WiFi)", fontsize=12, pad=15)
        plt.xlabel("Test", fontsize=12)
        plt.ylabel("Measured time (µs)", fontsize=12)
        plt.grid(True, linestyle=":", alpha=0.6)
        plt.legend(loc="upper right", ncol=1, title="Mean (µs)")
        plt.tight_layout()
        plt.savefig(f"{filename_f[:-4]}_compare.png", dpi=300, bbox_inches="tight")
        # plt.show()

    except FileNotFoundError as not_found_error:
        print(f"Error reading files: {not_found_error}")
    except Exception as e:
        print(f"Error found while processing data: {e}")

def plot_test_f_detailed(filename_a, filename_f, device_name, clock_speed, test_names_label, detailed_legend_label, xlim, ylim):
    try:
        # -- Read file data
        data = np.loadtxt(filename_a, delimiter=None).T
        data_opti = np.loadtxt(filename_f, delimiter=None).T

        # -- Build plot
        plt.figure(figsize=(13, 11))
        for idx, d in enumerate([data, data_opti]):
            plt.subplot(2, 1, idx+1)
            for legend_idx, g in enumerate(d):
                g_mean = np.mean(g)
                y = np.arange(len(g))
                plt.plot(y, g, label=f"{detailed_legend_label[legend_idx]} = ~{g_mean}µs")

            # -- Title / Labels / General styling / Show
            plt.xlim(xlim)
            plt.ylim(ylim)
            plt.xlabel("Test", fontsize=12)
            plt.ylabel("Measured time (µs)", fontsize=12)
            plt.grid(True, linestyle=":", alpha=0.6)
            plt.legend(loc="upper right", ncol=1, title="Mean (µs)")
            if idx == 0:
                plt.title(f"Time to read {device_name} data, compared Test {test_names_label[0]} [top] and Test {test_names_label[1]} [bottom], DETAILED (I2C clock: {clock_speed}; Continuous mode; w/ WiFi)", fontsize=12, pad=15)
        plt.tight_layout()
        plt.savefig(f"{filename_f[:-4]}_compare.png", dpi=300, bbox_inches="tight")
        # plt.show()

    except FileNotFoundError as not_found_error:
        print(f"Error reading files: {not_found_error}")
    except Exception as e:
        print(f"Error found while processing data: {e}")



# === For Test G
def plot_test_g(filename, clock_speed, xlim, ylim):
    try:
        # -- Read file data
        raw_data = np.loadtxt(filename, delimiter=None)

        devices = ["acc", "gyro", "mag", "all"]
        device_name = ["Accelerometer", "Gyroscope", "Magnetometer"]
        for idx, d in enumerate(devices):
            # -- Get plot data (per device / mean for all devices)
            data = raw_data[:, idx] if idx < len(devices)-1 else np.sum(raw_data, axis=1)
            mean = np.mean(data)

            # -- Build plot
            y = np.arange(len(data))
            plt.figure(figsize=(12, 5))
            plt.plot(y, data)

            # -- Title / Labels / General styling / Show
            plot_title = f"Time between each {device_name[idx]} read" if idx < len(devices) - 1 else "Sensor read total time, per cycle"
            plt.xlim(xlim)
            plt.ylim(ylim[0 if idx < len(devices)-1 else 1])
            plt.title(f"{plot_title}, OPTIMIZED code (I2C clock: {clock_speed}; Continuous mode; w/ WiFi)  [Mean value= ~{mean:.2f}µs]", fontsize=12, pad=15)
            plt.xlabel("Test", fontsize=12)
            plt.ylabel("Measured time (µs)", fontsize=12)
            plt.grid(True, linestyle=":", alpha=0.6)
            plt.tight_layout()
            plt.savefig(f"{'' if idx < len(devices)-1 else 'z_'}{filename[:-4]}_{devices[idx]}.png", dpi=300, bbox_inches="tight")
            # plt.show()

    except FileNotFoundError:
        print(f"Error: File '{filename}' not found")
    except Exception as e:
        print(f"Error found while processing data: {e}")


# FIXME implement this tests
# === For Test H


# === PLOT RESULTS ===
# -- Tests A, B and C
# devices = ["acc", "gyro", "mag"]
# device_name = ["Accelerometer", "Gyroscope", "Magnetometer"]
# clock_speeds = ["Standard", "Fast"]
# results_ylim = { "Standard": 1000, "Fast": 400 }
# wifi_flag = ["nowifi", "wifi"]
# for d, device in enumerate(devices):
#     for cs in clock_speeds:
#         for w in wifi_flag:
#             filename = f"{device}_readTime_clock{cs}_cnt_{w}.txt"
#             plot_tests_abc(filename, device_name[d], cs, w, (0, 100), (0, results_ylim[cs]))


# -- Test D
# wifi_flag = ["nowifi", "wifi"]
# for w in wifi_flag:
#     filename = f"cntPerform_cycle_{w}.txt"
#     plot_test_d(filename, "Fast", w, (0, 100), (800, 1030))


# -- Test E
# filename = f"cntPerform_timeBetweenReads.txt"
# plot_test_e(filename, "Fast", (0, 100), [(0, 400), (0, 1000)])


# -- Test F
devices = ["acc", "gyro", "mag"]
device_name = ["Accelerometer", "Gyroscope", "Magnetometer"]
test_pair_list = [("A", "F1"), ("B", "F2"), ("C", "F3")]
detailed_legend_label = ["Data request", "Data retrieve", "Total time"]
for d, device in enumerate(devices):
    # filename_f = f"{device}_readTime_cnt_optim.txt"
    # plot_test_f(filename_f, device_name[d], "Fast", (0, 100), (0, 400))
    # ----
    # filename_a = f"{device}_readTime_clockFast_cnt_wifi.txt"
    # plot_test_f_compare(filename_a, filename_f, device_name[d], "Fast", test_pair_list[d], (0, 100), (0, 400))
    # ----
    filename_a = f"{device}_readTime_cnt_detailed.txt"
    filename_f = f"{device}_readTime_cnt_optim_detailed.txt"
    plot_test_f_detailed(filename_a, filename_f, device_name[d], "Fast", test_pair_list[d], detailed_legend_label, (0, 100), (0, 400))


# -- Test G
# filename = f"cntPerform_timeBetweenReads_optim.txt"
# plot_test_g(filename, "Fast", (0, 100), [(0, 400), (0, 1000)])


# -- Test H
# ...

