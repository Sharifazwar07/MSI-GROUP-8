import serial
import threading
import queue
import tkinter as tk
import matplotlib.pyplot as plt

# Adjust COM port if needed
PORT = 'COM9'
ser = serial.Serial(PORT, 115200, timeout=1)

temperatures = []
times = []
data_queue = queue.Queue()
running = True

def read_temperature():
    while running:
        try:
            data = ser.readline().decode('utf-8', errors='ignore').strip()
            if data:
                temp = float(data)
                t = (len(temperatures) + 1) * 2
                temperatures.append(temp)
                times.append(t)
                data_queue.put((t, temp))
        except ValueError:
            pass
        except Exception:
            break

def send_command(cmd):
    if running and ser.is_open:
        try:
            ser.write((cmd + "\n").encode('utf-8'))
            status_label.config(
                text=f"Fan Status: {'ON' if cmd == 'FAN ON' else 'OFF'}",
                fg="green" if cmd == "FAN ON" else "red"
            )
            print(f">> Command sent: {cmd}")
        except Exception as e:
            print(f"Failed to send command: {e}")

def on_close():
    global running
    running = False
    try:
        if ser.is_open:
            ser.close()
    except Exception:
        pass
    root.destroy()

def update_gui():
    while not data_queue.empty():
        t, temp = data_queue.get()
        temp_label.config(text=f"{temp:.1f} °C")
        time_label.config(text=f"Elapsed Time: {t} s")
        print(f"Time: {t}s | Temperature: {temp} °C")
    if running:
        root.after(200, update_gui)

# Start background Bluetooth reader
thread = threading.Thread(target=read_temperature, daemon=True)
thread.start()

# Build simple GUI window
root = tk.Tk()
root.title("ESP32 Bluetooth Temperature Monitor")
root.geometry("360x260")
root.resizable(False, False)

tk.Label(root, text="Live DHT22 Temperature", font=("Arial", 12)).pack(pady=(15, 0))
temp_label = tk.Label(root, text="--.- °C", font=("Arial", 32, "bold"), fg="#1f77b4")
temp_label.pack(pady=5)

time_label = tk.Label(root, text="Elapsed Time: 0 s", font=("Arial", 10), fg="gray")
time_label.pack()

status_label = tk.Label(root, text="Fan Status: OFF", font=("Arial", 11, "bold"), fg="red")
status_label.pack(pady=(8, 12))

btn_frame = tk.Frame(root)
btn_frame.pack(pady=5)

tk.Button(
    btn_frame, text="FAN ON", width=12, height=2, bg="#28a745", fg="white",
    font=("Arial", 10, "bold"), command=lambda: send_command("FAN ON")
).pack(side=tk.LEFT, padx=8)

tk.Button(
    btn_frame, text="FAN OFF", width=12, height=2, bg="#dc3545", fg="white",
    font=("Arial", 10, "bold"), command=lambda: send_command("FAN OFF")
).pack(side=tk.LEFT, padx=8)

tk.Button(
    root, text="Stop & Plot Graph", width=27, height=1,
    font=("Arial", 10), command=on_close
).pack(pady=(12, 10))

root.protocol("WM_DELETE_WINDOW", on_close)
root.after(200, update_gui)
root.mainloop()

# Wait briefly for reader thread to finish, then plot graph
thread.join(timeout=1.5)
if temperatures:
    plt.plot(times, temperatures, marker='o')
    plt.title('Temperature Monitoring (ESP32 + DHT22)')
    plt.xlabel('Time (s)')
    plt.ylabel('Temperature (°C)')
    plt.grid(True)
    plt.show()
else:
    print("No temperature data recorded.")