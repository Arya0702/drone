"""Display GY86 telemetry from the Nucleo ST-LINK virtual COM port."""

from collections import deque
import math
import time
import tkinter as tk
from tkinter import ttk

try:
    import serial
    from serial.tools import list_ports
except ModuleNotFoundError as exc:
    raise SystemExit("请先安装 pyserial：python -m pip install pyserial") from exc

BAUD = 115200
WINDOW_S = 20.0
TIMEOUT_S = 1.5
PLOTS = (
    ("加速度", "g", ("X", "Y", "Z"), 1.0),
    ("角速度", "°/s", ("X", "Y", "Z"), 5.0),
    ("磁场", "µT", ("X", "Y", "Z"), 5.0),
    ("气压", "Pa", ("气压",), 20.0),
)
COLORS = ("#a12e23", "#21703f", "#2a58a5")
ERRORS = {
    b"CLOCK": "系统时钟未达到 84 MHz",
    b"INIT": "GY86 初始化失败，检查接线后复位",
    b"I2C": "I²C 读取失败",
    b"SAMPLE": "ADC 读数无效或磁场超量程",
}


def parse_packet(line):
    """Return a sample tuple, an error message or None for unrelated input."""
    fields = line.rstrip(b"\r\n").split(b",")
    if fields[0] != b"GY86":
        return None
    if len(fields) == 3 and fields[1] == b"ERR":
        return ERRORS.get(fields[2], "板端报告采样错误")
    if len(fields) != 13:
        return None
    try:
        sample = tuple(float(field) for field in fields[1:])
    except ValueError:
        return None
    return sample if all(math.isfinite(value) for value in sample) else None


class Viewer:
    def __init__(self, root):
        self.root = root
        self.port = None
        self.buffer = b""
        self.samples = deque(maxlen=500)
        self.last_packet = 0.0
        self.port_name = tk.StringVar()
        self.status = tk.StringVar(value="请选择 ST-LINK 虚拟串口")
        self.temperature = tk.StringVar(value="两路温度：—")
        self.plots = []

        root.title("GY86 传感器数据")
        root.geometry("900x570")
        root.minsize(650, 430)
        root.columnconfigure(0, weight=1)
        root.rowconfigure(1, weight=1)

        controls = ttk.Frame(root, padding=(12, 10))
        controls.grid(sticky="ew")
        ttk.Label(controls, text="串口").pack(side="left")
        self.ports = ttk.Combobox(controls, textvariable=self.port_name, state="readonly", width=12)
        self.ports.pack(side="left", padx=6)
        ttk.Button(controls, text="刷新", command=self.refresh).pack(side="left")
        self.connect = ttk.Button(controls, text="连接", command=self.toggle)
        self.connect.pack(side="left", padx=8)
        ttk.Label(controls, text="最后 20 秒").pack(side="right")

        grid = ttk.Frame(root, padding=(8, 0))
        grid.grid(row=1, sticky="nsew")
        for index in range(2):
            grid.columnconfigure(index, weight=1, uniform="plot")
            grid.rowconfigure(index, weight=1, uniform="plot")
        for index, (name, unit, axes, minimum_span) in enumerate(PLOTS):
            pane = ttk.LabelFrame(grid, text=f"{name}（{unit}）", padding=5)
            pane.grid(row=index // 2, column=index % 2, sticky="nsew", padx=4, pady=4)
            canvas = tk.Canvas(pane, background="white", highlightthickness=0)
            canvas.pack(fill="both", expand=True)
            label = ttk.Label(pane, text="—")
            label.pack(anchor="w")
            self.plots.append((canvas, label))
        footer = ttk.Frame(root, padding=(12, 8))
        footer.grid(row=2, sticky="ew")
        ttk.Label(footer, textvariable=self.status).pack(side="left")
        ttk.Label(footer, textvariable=self.temperature).pack(side="right")

        self.refresh()
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.after(80, self.poll)

    def refresh(self):
        ports = list(list_ports.comports())
        names = [port.device for port in ports]
        self.ports["values"] = names
        if self.port_name.get() not in names:
            stlink = [p.device for p in ports if "stlink" in p.description.lower()
                      or "st-link" in p.description.lower()]
            self.port_name.set(stlink[0] if len(stlink) == 1 else (names[0] if len(names) == 1 else ""))

    def toggle(self):
        if self.port is not None:
            self.disconnect("串口已断开")
            return
        if not self.port_name.get():
            self.status.set("请先选择串口")
            return
        try:
            self.port = serial.Serial(self.port_name.get(), BAUD, timeout=0)
        except (serial.SerialException, OSError) as exc:
            self.status.set(f"串口打开失败：{exc}")
            return
        self.buffer = b""
        self.samples.clear()
        self.last_packet = time.monotonic()
        self.ports.configure(state="disabled")
        self.connect.configure(text="断开")
        self.status.set("等待 GY86 数据")

    def disconnect(self, message):
        if self.port is not None:
            try:
                self.port.close()
            except OSError:
                pass
            self.port = None
        self.samples.clear()
        self.status.set(message)
        self.ports.configure(state="readonly")
        self.connect.configure(text="连接")

    def poll(self):
        now = time.monotonic()
        if self.port is not None:
            try:
                chunk = self.port.read(min(self.port.in_waiting, 4096))
            except (serial.SerialException, OSError):
                self.disconnect("串口连接中断")
            else:
                if chunk:
                    lines = (self.buffer + chunk).split(b"\n")
                    self.buffer = lines.pop()
                    if len(self.buffer) > 256:
                        self.buffer = b""
                    for line in lines:
                        packet = parse_packet(line)
                        if packet is None:
                            continue
                        self.last_packet = now
                        if isinstance(packet, str):
                            self.samples.clear()
                            self.status.set(packet)
                        else:
                            self.samples.append((now, packet))
                            self.status.set("正在接收 GY86 数据")
                if now - self.last_packet >= TIMEOUT_S:
                    self.samples.clear()
                    self.status.set("暂未收到 GY86 数据，检查串口和固件")
        while self.samples and now - self.samples[0][0] > WINDOW_S:
            self.samples.popleft()
        self.draw(now)
        self.root.after(80, self.poll)

    def draw(self, now):
        sample = self.samples[-1][1] if self.samples else None
        for index, ((canvas, label), (_, _, axes, minimum_span)) in enumerate(zip(self.plots, PLOTS)):
            canvas.delete("all")
            if sample is None:
                label.configure(text="—")
                continue
            columns = range(index * 3, index * 3 + len(axes))
            label.configure(text="    ".join(
                f"{axis} {sample[column]:.2f}" for axis, column in zip(axes, columns)
            ))
            values = [values[column] for _, values in self.samples for column in columns]
            low, high = min(values), max(values)
            padding = max(high - low, minimum_span) * 0.1
            center = (low + high) / 2
            span = max(high - low + 2 * padding, minimum_span)
            low, high = center - span / 2, center + span / 2
            left, top = 57, 11
            right = max(left + 1, canvas.winfo_width() - 9)
            bottom = max(top + 1, canvas.winfo_height() - 19)
            for fraction in (0, 0.5, 1):
                y = top + fraction * (bottom - top)
                canvas.create_line(left, y, right, y, fill="#dddddd")
                canvas.create_text(left - 4, y, text=f"{high - fraction * span:.1f}", anchor="e")
            canvas.create_text(left, bottom + 9, text=f"−{WINDOW_S:g} s", anchor="w")
            canvas.create_text(right, bottom + 9, text="现在", anchor="e")
            for column, color in zip(columns, COLORS):
                points = []
                for seen, values in self.samples:
                    x = right - (now - seen) * (right - left) / WINDOW_S
                    y = top + (high - values[column]) * (bottom - top) / span
                    points.extend((x, y))
                if len(points) > 2:
                    canvas.create_line(*points, fill=color, width=2)
                else:
                    x, y = points
                    canvas.create_oval(x - 2, y - 2, x + 2, y + 2, fill=color, outline="")
            for axis_index, (axis, color) in enumerate(zip(axes, COLORS)):
                canvas.create_text(right - 12 - 22 * axis_index, top + 10, text=axis, fill=color)
        self.temperature.set(
            f"MPU {sample[10]:.2f} °C    MS5611 {sample[11]:.2f} °C" if sample else "两路温度：—"
        )

    def close(self):
        self.disconnect("串口已断开")
        self.root.destroy()


if __name__ == "__main__":
    window = tk.Tk()
    Viewer(window)
    window.mainloop()

