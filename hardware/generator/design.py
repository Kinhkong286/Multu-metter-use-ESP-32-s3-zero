# -*- coding: utf-8 -*-
"""Dinh nghia mach VOM ESP32-S3 (theo code .ino v6.1): linh kien, ket noi, vi tri.
Toa do: mm, goc o tam bo mach, truc y huong xuong (kieu KiCad), nhin tu MAT SAU (F.Cu).
Mat F.Cu = mat sau (ESP32, relay, jog, chan day).  Mat B.Cu = mat huong man hinh (linh kien dan SMD)."""
import math

R_BOARD = 19.0            # ban kinh phan tron (Ø38 mm) cua man hinh GC9A01
CX, CY = 100.0, 100.0     # tam bo mach trong file KiCad
# vien PCB om theo man hinh: hinh tron Ø38 + duoi (tail) rong 23 mm keo xuong den y = TAIL_Y (tong dai 45.5 mm)
TAIL_HALF, TAIL_Y, TAIL_TOP, TAIL_R = 11.5, 26.5, 10.0, 1.5
TAIL_JUNC = math.sqrt(R_BOARD ** 2 - TAIL_HALF ** 2)   # giao diem duong tron va canh duoi (y ~ 15.12)

def sd_board(x, y):
    """Khoang cach co dau toi vien PCB (duong = ben trong). Dung numpy hoac so thuong; bao thu quanh cho lom."""
    import numpy as np
    sc = R_BOARD - np.hypot(x, y)
    qx = np.abs(x) - (TAIL_HALF - TAIL_R)
    cy = (TAIL_TOP + TAIL_Y) / 2; hh = (TAIL_Y - TAIL_TOP) / 2 - TAIL_R
    qy = np.abs(y - cy) - hh
    outside = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - TAIL_R
    return np.maximum(sc, -outside)

# vien PCB: danh sach doan (line/arc) de ghi vao Edge.Cuts. Toa do tuong doi tam.
def outline_segments():
    r, hx, yb = TAIL_R, TAIL_HALF, TAIL_Y
    j = TAIL_JUNC
    c45 = math.sqrt(0.5)
    segs = []
    segs.append(("arc", (-hx, j), (0.0, -R_BOARD), (hx, j)))                 # cung tron phia tren
    segs.append(("line", (hx, j), (hx, yb - r)))
    segs.append(("arc", (hx, yb - r), (hx - r + r * c45, yb - r + r * c45), (hx - r, yb)))
    segs.append(("line", (hx - r, yb), (-hx + r, yb)))
    segs.append(("arc", (-hx + r, yb), (-hx + r - r * c45, yb - r + r * c45), (-hx, yb - r)))
    segs.append(("line", (-hx, yb - r), (-hx, j)))
    return segs

# ------------------------------------------------------------------ footprint
def rot(x, y, a):
    r = math.radians(a)
    return (x * math.cos(r) + y * math.sin(r), -x * math.sin(r) + y * math.cos(r))

def pad(num, x, y, w, h, shape="roundrect", drill=None, npth=False):
    return dict(num=num, x=x, y=y, w=w, h=h, shape=shape, drill=drill, npth=npth)

FP = {}
FP["R0603"] = dict(pads=[pad("1", -0.825, 0, 0.8, 0.95), pad("2", 0.825, 0, 0.8, 0.95)], court=(1.6, 0.8), desc="R_0603_1608Metric")
FP["C0603"] = dict(pads=[pad("1", -0.775, 0, 0.9, 0.95), pad("2", 0.775, 0, 0.9, 0.95)], court=(1.6, 0.8), desc="C_0603_1608Metric")
FP["SOD123"] = dict(pads=[pad("1", -1.65, 0, 0.9, 1.2), pad("2", 1.65, 0, 0.9, 1.2)], court=(2.7, 0.9), desc="D_SOD-123")
FP["SOT23"] = dict(pads=[pad("1", -0.9375, -0.95, 1.475, 0.6), pad("2", -0.9375, 0.95, 1.475, 0.6), pad("3", 0.9375, 0, 1.475, 0.6)],
                   court=(1.9, 1.7), desc="SOT-23")
FP["SOIC8"] = dict(pads=[pad("1", -2.475, -1.905, 1.95, 0.6), pad("2", -2.475, -0.635, 1.95, 0.6), pad("3", -2.475, 0.635, 1.95, 0.6),
                         pad("4", -2.475, 1.905, 1.95, 0.6), pad("5", 2.475, 1.905, 1.95, 0.6), pad("6", 2.475, 0.635, 1.95, 0.6),
                         pad("7", 2.475, -0.635, 1.95, 0.6), pad("8", 2.475, -1.905, 1.95, 0.6)],
                   court=(3.4, 2.7), desc="SOIC-8_3.9x4.9mm_P1.27mm")

# relay NA5W-K (chan theo file PCB cu: luoi 2.54, hang cach 5.08)
_relay = {"1": (-5.08, -2.54), "3": (0, -2.54), "4": (2.54, -2.54), "5": (5.08, -2.54),
          "8": (5.08, 2.54), "9": (2.54, 2.54), "10": (0, 2.54), "12": (-5.08, 2.54)}
FP["RELAY"] = dict(pads=[pad(k, v[0], v[1], 1.6, 1.6, "circle", 0.85) for k, v in _relay.items()], court=(7.75, 3.9), desc="Relay_DPDT_NA5W-K")

# jog 3 huong (chan theo file PCB cu)
FP["JOG"] = dict(pads=[pad("UP", -2.5, 0, 1.2, 1.6, "rect"), pad("CENTER", 0, 0, 1.2, 1.6, "rect"), pad("DOWN", 2.5, 0, 1.2, 1.6, "rect"),
                       pad("GND_L", -5.4, 3.6, 1.6, 2.0, "rect"), pad("GND_R", 5.4, 3.6, 1.6, 2.0, "rect")], court=(6.4, 5.0), desc="SW_JOG_3WAY")

def socket_pads():
    ps = []
    names_l = ["5V", "GND", "3V3", "GP1", "GP2", "GP3", "GP4", "GP5", "GP6"]
    names_r = ["TX", "RX", "GP13", "GP12", "GP11", "GP10", "GP9", "GP8", "GP7"]
    for i in range(9):
        y = -15.0 + 2.54 * i
        ps.append(pad("L_" + names_l[i], -7.62, y, 1.7, 1.7, "circle", 1.0))
        ps.append(pad("R_" + names_r[i], 7.62, y, 1.7, 1.7, "circle", 1.0))
    return ps
FP["ESP"] = dict(pads=socket_pads(), court=(9.0, 11.75), desc="ESP32-S3-Zero 2x1x9 P2.54 (hang cach 15.24)")

def wirepad(name):
    return pad(name, 0, 0, 1.2, 1.2, "circle", 0.7)
FP["WIRE"] = dict(pads=[wirepad("1")], court=(0.3, 0.3), desc="Wire pad TH 1.2/0.7")
FP["PAD_TH"] = dict(pads=[pad("1", 0, 0, 2.2, 2.2, "circle", 1.2)], court=(1.2, 1.2), desc="Wire pad TH 2.2/1.2")
FP["PAD15"] = dict(pads=[pad("1", 0, 0, 1.5, 1.5, "circle", 0.8)], court=(0.3, 0.3), desc="Wire pad TH 1.5/0.8")
# header man hinh GC9A01 7 chan (2.54 mm), chan 1 = VCC o x = -7.62 (nhin tu mat sau F), chan 7 = RST o x = +7.62
FP["HDR7"] = dict(pads=[pad(str(i + 1), -7.62 + 2.54 * i, 0, 1.8, 1.8, "rect" if i == 0 else "circle", 1.0) for i in range(7)],
                  court=(17.0, 2.0), desc="PinHeader_1x07_P2.54mm_Display")
# lo xo day 1.5 mm (khong ma dong)
FP["HOLE15"] = dict(pads=[pad("0", 0, 0, 1.5, 1.5, "circle", 1.5, True)], court=(1.5, 1.5), desc="MountingHole_1.5mm")

PART_ATTR = {"R0603": "smd", "C0603": "smd", "SOD123": "smd", "SOT23": "smd", "SOIC8": "smd", "RELAY": "tht", "JOG": "smd",
             "ESP": "tht", "WIRE": "tht", "PAD_TH": "tht", "PAD15": "tht", "HDR7": "tht", "HOLE15": "tht"}

# ------------------------------------------------------------------ linh kien
# (ref, value, kind, side, x, y, rot, {pad: net})
PARTS = []
def P(ref, value, kind, side, x, y, rot, nets, desc=""):
    PARTS.append(dict(ref=ref, value=value, kind=kind, side=side, x=x, y=y, rot=rot, nets=nets, desc=desc))

def load_layout():
    from layout import place
    place(P)
    return PARTS

