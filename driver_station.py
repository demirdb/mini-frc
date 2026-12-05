import socket
import threading
import time
import tkinter as tk
from tkinter import ttk

try:
    import pygame
    PYGAME_AVAILABLE = True
except ImportError:
    PYGAME_AVAILABLE = False

DEFAULT_IP = "192.168.4.1"   # Test Modu. Saha ağında takım IP'sini yazın (ör. 192.168.1.101)
UDP_PORT = 4210
SEND_PERIOD = 0.02           # 50 Hz paket gönderimi

# Gamepad eksen numaraları (kontrolcüye göre değişebilir; pygame 2 + Xbox için 2 ve 3)
AXIS_LX, AXIS_LY = 0, 1
AXIS_RX, AXIS_RY = 2, 3


class MiniFRCDriverStation:
    def __init__(self, root):
        self.root = root
        self.root.title("MiniFRC Driver Station")
        self.root.geometry("620x540")
        self.root.configure(bg="#111827")
        self.root.resizable(False, False)

        # Modlar: 0=DISABLED, 1=TELEOP, 2=AUTO, 3=E-STOP (LATCH)
        self.enabled = False
        self.estopped = False
        self.robot_estopped = False
        self.selected_mode = tk.IntVar(value=1)
        self.robot_ip = tk.StringVar(value=DEFAULT_IP)

        # Ağ thread'i Tk değişkenlerine dokunmasın diye önbellek
        self.ip_cache = DEFAULT_IP
        self.mode_cache = 1

        self.lx = self.ly = self.rx = self.ry = 0.0
        self.btn_mask = 0
        self.keys_pressed = set()

        self.last_rx_time = 0.0
        self.encoders = [0, 0, 0, 0]
        self.running = True

        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.settimeout(0.005)

        self.joystick = None
        if PYGAME_AVAILABLE:
            pygame.init()
            pygame.joystick.init()
            if pygame.joystick.get_count() > 0:
                self.joystick = pygame.joystick.Joystick(0)
                self.joystick.init()

        self._build_ui()
        self._bind_keys()

        self.net_thread = threading.Thread(target=self._network_loop, daemon=True)
        self.net_thread.start()
        self._update_ui_loop()

    def _build_ui(self):
        style = ttk.Style()
        style.theme_use("clam")
        style.configure("TRadiobutton", background="#1e293b", foreground="#f8fafc", font=("Segoe UI", 10))

        top = tk.Frame(self.root, bg="#1e293b", padx=12, pady=10)
        top.pack(fill="x", padx=12, pady=(12, 6))

        tk.Label(top, text="Robot IP:", bg="#1e293b", fg="#94a3b8", font=("Segoe UI", 10, "bold")).pack(side="left")
        ip_entry = tk.Entry(top, textvariable=self.robot_ip, width=15, bg="#0f172a", fg="#fff", insertbackground="#fff", relief="flat")
        ip_entry.pack(side="left", padx=8)
        ip_entry.bind("<Return>", lambda e: self.root.focus_set())

        self.lbl_conn = tk.Label(top, text="● BAĞLANTI YOK", bg="#7f1d1d", fg="#fecaca", font=("Segoe UI", 9, "bold"), padx=10, pady=3)
        self.lbl_conn.pack(side="right")

        ctrl = tk.Frame(self.root, bg="#1e293b", padx=12, pady=12)
        ctrl.pack(fill="x", padx=12, pady=6)

        mode_frame = tk.Frame(ctrl, bg="#1e293b")
        mode_frame.pack(side="left", padx=(0, 14))
        tk.Label(mode_frame, text="ÇALIŞMA MODU", bg="#1e293b", fg="#94a3b8", font=("Segoe UI", 8, "bold")).pack(anchor="w")
        ttk.Radiobutton(mode_frame, text="TeleOperated (Sürücü)", variable=self.selected_mode, value=1, command=self._on_mode_change, takefocus=0).pack(anchor="w", pady=2)
        ttk.Radiobutton(mode_frame, text="Autonomous (Otonom)", variable=self.selected_mode, value=2, command=self._on_mode_change, takefocus=0).pack(anchor="w", pady=2)

        btn_frame = tk.Frame(ctrl, bg="#1e293b")
        btn_frame.pack(side="right", fill="y")
        self.btn_enable = tk.Button(btn_frame, text="ENABLE", width=10, height=2, bg="#15803d", fg="#fff", font=("Segoe UI", 10, "bold"), relief="flat", takefocus=0, command=self.enable_robot)
        self.btn_enable.pack(side="left", padx=4)
        self.btn_disable = tk.Button(btn_frame, text="DISABLE", width=10, height=2, bg="#d97706", fg="#fff", font=("Segoe UI", 10, "bold"), relief="flat", takefocus=0, command=self.disable_robot)
        self.btn_disable.pack(side="left", padx=4)
        self.btn_estop = tk.Button(btn_frame, text="E-STOP\n(SPACE)", width=10, height=2, bg="#dc2626", fg="#fff", font=("Segoe UI", 10, "bold"), relief="flat", takefocus=0, command=self.trigger_estop)
        self.btn_estop.pack(side="left", padx=4)

        row2 = tk.Frame(self.root, bg="#111827")
        row2.pack(fill="x", padx=12, pady=6)
        self.lbl_state = tk.Label(row2, text="ROBOT DEVRE DIŞI (DISABLED)", bg="#991b1b", fg="#fff", font=("Segoe UI", 11, "bold"), pady=6)
        self.lbl_state.pack(side="left", fill="x", expand=True)
        self.btn_reset = tk.Button(row2, text="E-STOP SIFIRLA", bg="#475569", fg="#fff", font=("Segoe UI", 9, "bold"), relief="flat", padx=8, pady=6, takefocus=0, command=self.reset_estop)
        self.btn_reset.pack(side="right", padx=(6, 0))

        tel = tk.Frame(self.root, bg="#1e293b", padx=12, pady=10)
        tel.pack(fill="x", padx=12, pady=6)
        tk.Label(tel, text="CANLI TELEMETRİ — 4x OPTİK ENKODER (TİK)", bg="#1e293b", fg="#94a3b8", font=("Segoe UI", 8, "bold")).pack(anchor="w", pady=(0, 6))

        enc_grid = tk.Frame(tel, bg="#1e293b")
        enc_grid.pack(fill="x")
        self.enc_labels = []
        for name in ["Sol Ön (E1)", "Sol Arka (E2)", "Sağ Ön (E3)", "Sağ Arka (E4)"]:
            box = tk.Frame(enc_grid, bg="#0f172a", padx=8, pady=6)
            box.pack(side="left", expand=True, fill="x", padx=3)
            tk.Label(box, text=name, bg="#0f172a", fg="#94a3b8", font=("Segoe UI", 8)).pack()
            lbl = tk.Label(box, text="0", bg="#0f172a", fg="#38bdf8", font=("Consolas", 13, "bold"))
            lbl.pack()
            self.enc_labels.append(lbl)

        inp = tk.Frame(self.root, bg="#1e293b", padx=12, pady=10)
        inp.pack(fill="both", expand=True, padx=12, pady=(6, 12))

        joy_txt = f"Gamepad: {self.joystick.get_name()}" if self.joystick else "Gamepad Bulunamadı — Klavye Modu Aktif"
        tk.Label(inp, text=joy_txt, bg="#1e293b", fg="#fde047", font=("Segoe UI", 9, "bold")).pack(anchor="w")
        self.lbl_axes = tk.Label(inp, text="LX: 0.00 | LY: 0.00 | RX: 0.00 | RY: 0.00 | BTN: 0", bg="#0f172a", fg="#a7f3d0", font=("Consolas", 10), pady=6)
        self.lbl_axes.pack(fill="x", pady=6)

        help_txt = ("Klavye: [W/S] İleri-Geri  •  [D/A] Sağa/Sola Dönüş  •  [Q/E] Ön Silindir  •  [R/F] Üst Silindir  •  "
                    "[SPACE] Kalıcı E-STOP.\nE-STOP sonrası: ESP32'yi yeniden başlatın → 'E-STOP SIFIRLA' → ENABLE.")
        tk.Label(inp, text=help_txt, bg="#1e293b", fg="#cbd5e1", font=("Segoe UI", 8), wraplength=560, justify="left").pack(anchor="w")

    def _bind_keys(self):
        self.root.bind("<KeyPress>", self._on_key_down)
        self.root.bind("<KeyRelease>", self._on_key_up)
        self.root.bind("<FocusOut>", lambda e: self.keys_pressed.clear())
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self.root.focus_set()

    def _on_key_down(self, event):
        k = event.keysym.lower()
        if k == "space":
            self.trigger_estop()
            return
        self.keys_pressed.add(k)

    def _on_key_up(self, event):
        self.keys_pressed.discard(event.keysym.lower())

    def _on_mode_change(self):
        self.mode_cache = self.selected_mode.get()
        self.disable_robot()

    def enable_robot(self):
        self.root.focus_set()
        self.keys_pressed.clear()

        if not self.estopped and not self.robot_estopped:
            self.enabled = True

    def disable_robot(self):
        self.enabled = False

    def trigger_estop(self):
        self.enabled = False
        self.estopped = True
        for _ in range(5):
            self._send_packet(3)

    def reset_estop(self):
        self.enabled = False
        self.estopped = False

    def _read_inputs(self):
        lx = ly = rx = ry = 0.0
        mask = 0

        if self.joystick:
            pygame.event.pump()
            lx = round(self.joystick.get_axis(AXIS_LX), 2)
            ly = round(-self.joystick.get_axis(AXIS_LY), 2)
            if self.joystick.get_numaxes() > max(AXIS_RX, AXIS_RY):
                rx = round(self.joystick.get_axis(AXIS_RX), 2)
                ry = round(-self.joystick.get_axis(AXIS_RY), 2)
            lx = 0.0 if abs(lx) < 0.08 else lx
            ly = 0.0 if abs(ly) < 0.08 else ly
            rx = 0.0 if abs(rx) < 0.08 else rx
            ry = 0.0 if abs(ry) < 0.08 else ry
            for b in range(min(8, self.joystick.get_numbuttons())):
                if self.joystick.get_button(b):
                    mask |= (1 << b)

        keys = set(self.keys_pressed)
        if "w" in keys: ly = 1.0
        if "s" in keys: ly = -1.0
        if "d" in keys: rx = 1.0
        if "a" in keys: rx = -1.0
        if "q" in keys: mask |= (1 << 0)
        if "e" in keys: mask |= (1 << 1)
        if "r" in keys: mask |= (1 << 2)
        if "f" in keys: mask |= (1 << 3)

        self.lx, self.ly, self.rx, self.ry, self.btn_mask = lx, ly, rx, ry, mask

    def _current_mode(self):
        if self.estopped:
            return 3
        if self.enabled:
            return self.mode_cache
        return 0

    def _send_packet(self, mode):
        pkt = f"{mode},{self.lx:.2f},{self.ly:.2f},{self.rx:.2f},{self.ry:.2f},{self.btn_mask}\n"
        try:
            self.sock.sendto(pkt.encode("ascii"), (self.ip_cache, UDP_PORT))
        except OSError:
            pass

    def _network_loop(self):
        next_send = time.time()
        while self.running:
            now = time.time()
            if now >= next_send:
                self._send_packet(self._current_mode())
                next_send = now + SEND_PERIOD

            try:
                data, _ = self.sock.recvfrom(256)
                msg = data.decode("ascii", errors="ignore").strip()
                if msg.startswith("TEL,"):
                    parts = msg.split(",")
                    if len(parts) >= 7:
                        self.encoders = [int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])]
                        self.robot_estopped = (parts[6] == "1")
                        self.last_rx_time = time.time()
            except socket.timeout:
                pass
            except OSError:
                time.sleep(0.002)
            except ValueError:
                pass

    def _update_ui_loop(self):
        self.ip_cache = self.robot_ip.get().strip()
        self.mode_cache = self.selected_mode.get()
        self._read_inputs()

        connected = (time.time() - self.last_rx_time) < 1.0
        if connected:
            self.lbl_conn.config(text="● BAĞLI (UDP)", bg="#166534", fg="#dcfce7")
        else:
            self.lbl_conn.config(text="● BAĞLANTI YOK", bg="#7f1d1d", fg="#fecaca")

        if self.estopped:
            self.lbl_state.config(text="E-STOP — ESP32'Yİ YENİDEN BAŞLATIP 'SIFIRLA'YA BASIN", bg="#7f1d1d")
        elif self.robot_estopped:
            self.lbl_state.config(text="ROBOT E-STOP KİLİTLİ — ESP32 YENİDEN BAŞLATILMALI", bg="#7f1d1d")
        elif self.enabled:
            m_name = "TELEOP AKTİF" if self.mode_cache == 1 else "OTONOM AKTİF"
            self.lbl_state.config(text=f"ROBOT AKTİF — {m_name}", bg="#15803d")
        else:
            self.lbl_state.config(text="ROBOT DEVRE DIŞI (DISABLED)", bg="#b45309")

        for i in range(4):
            self.enc_labels[i].config(text=str(self.encoders[i]))

        self.lbl_axes.config(text=f"LX:{self.lx:+.2f} | LY:{self.ly:+.2f} | RX:{self.rx:+.2f} | RY:{self.ry:+.2f} | BTN:{self.btn_mask}")

        if self.running:
            self.root.after(20, self._update_ui_loop)

    def _on_close(self):
        self.enabled = False
        if not self.estopped:
            for _ in range(3):
                self._send_packet(0)
                time.sleep(0.02)
        self.running = False
        self.net_thread.join(timeout=0.3)
        self.sock.close()
        if PYGAME_AVAILABLE:
            pygame.quit()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    app = MiniFRCDriverStation(root)
    root.mainloop()
