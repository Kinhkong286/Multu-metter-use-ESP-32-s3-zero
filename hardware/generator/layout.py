# -*- coding: utf-8 -*-
"""Danh sach linh kien + ket noi theo code .ino v6.1 va vi tri.
Mat sau (F.Cu): ESP32-S3-Zero, relay K1/K2, jog, cac chan day.  Mat man hinh (B.Cu): linh kien dan SMD (tu dat SA)."""
import math, random, json, os
import design as D

NETS_ESP = {
    "L_5V": "+5V", "L_GND": "GND", "L_3V3": "+3V3", "L_GP1": "SCOPE", "L_GP2": "JOG_UP", "L_GP3": "GP3", "L_GP4": "GP4", "L_GP5": "GP5", "L_GP6": "GP6",
    "R_TX": "JOG_DN", "R_RX": "GP44", "R_GP13": "GP13", "R_GP12": "GP12", "R_GP11": "GP11", "R_GP10": "GP10", "R_GP9": "LC_OUT", "R_GP8": "VBAT_ADC", "R_GP7": "GP7",
}

WIRE_R, WIRE_PITCH = 17.8, 2.0
WIRE_LIST = [("+3V3", "LCD VCC"), ("GND", "LCD GND"), ("GP14", "LCD SCL"), ("GP15", "LCD SDA"), ("GP42", "LCD RES"), ("GP40", "LCD DC"), ("GP41", "LCD CS"),
             ("GP16", "GP16 K2"), ("GP17", "GP17 COI"), ("GP18", "GP18 JOG"), ("GP38", "GP38 22k Q1"), ("GP39", "GP39 22k Q2"), ("K_WAKE", "K SAC"),
             ("+3V3", "MAX VCC"), ("GND", "MAX GND"), ("GP45", "MAX CS")]
# MAX6675 SCK -> hàn chung vào W11 (GP38), SO -> hàn chung vào W12 (GP39): không có pad riêng

def silk_char(n):  # W1..W9 -> 1..9 ; W10..W16 -> A..G
    return str(n) if n <= 9 else chr(ord("A") + n - 10)

def fixed(P):
    # ---- mat sau (F.Cu)
    P("U2", "ESP32-S3-Zero", "ESP", "F", 0, 0, 0, NETS_ESP, "Waveshare ESP32-S3-Zero, 2 hang x9 chan, cach nhau 15.24 mm")
    P("K1", "NA5W-K 5V", "RELAY", "F", 0, 10.8, 0,
      {"1": "+5V", "12": "K1_DRV", "4": "P1", "3": "VIN_ATT", "5": "T1", "9": "P2", "10": "GND", "8": "T2"}, "Relay K1 (R/C/Diode - nga vao Volt)")
    P("K2", "NA5W-K 5V", "RELAY", "F", -13.2, 0.5, 90,
      {"1": "+5V", "12": "K2_DRV", "4": "P1", "5": "LC_L1", "9": "P2", "8": "VREF"}, "Relay K2 (do cuon cam L)")
    P("SW1", "JOG 3 huong", "JOG", "F", 11.8, 2.3, 90,
      {"UP": "JOG_UP", "CENTER": "JOG_X", "DOWN": "JOG_DN", "GND_L": "GND", "GND_R": "GND"}, "Jog switch: UP=GP2, DOWN=GP43, nhan=GP18 qua D6 (BAT54C), dong thoi keo K cua module sac")
    # cac chan day (pitch 1.27)
    # 16 pad xuyen lo (lo 0.7, pad 1.2) xep thanh 1 cung sat mep duoi, buoc 2.0 mm: W1-7 man hinh, W8-13 GP16..K, W14-16 MAX6675 (VCC, GND, CS)
    for i, (n, lab) in enumerate(WIRE_LIST):
        th = (i - (len(WIRE_LIST) - 1) / 2) * WIRE_PITCH / WIRE_R
        P("W%d" % (i + 1), lab, "WIRE", "F", WIRE_R * math.sin(th), WIRE_R * math.cos(th), 0, {"1": n}, "Chan han day roi")
    P("P1", "QUE 1 (DO)", "PAD_TH", "F", -10.0, -13.99, 0, {"1": "P1"}, "Chan que do 1")
    P("P2", "QUE 2 (DEN)", "PAD_TH", "F", -12.6, -11.71, 0, {"1": "P2"}, "Chan que do 2")
    P("P3", "QUE 3 (BJT)", "PAD_TH", "F", -14.7, -8.93, 0, {"1": "P3"}, "Chan que do 3 / de BJT")
    P("J1", "BAT +", "PAD_TH", "F", 10.0, -13.99, 0, {"1": "VBAT"}, "Pin Li-ion +")
    P("J2", "BAT -", "PAD_TH", "F", 12.6, -11.71, 0, {"1": "GND"}, "Pin Li-ion -")
    P("J3", "BUZ +", "PAD_TH", "F", 14.7, -8.93, 0, {"1": "+5V"}, "Coi/loa +5V")
    P("J4", "BUZ -", "PAD_TH", "F", 16.1, -6.0, 0, {"1": "BUZ_COL"}, "Coi/loa cuc C")

# linh kien SMD mat man hinh: (ref, value, kind, {pad: net})
SMD = [
    ("R1", "470k", "R0603", {"1": "VIN_ATT", "2": "VTM"}),
    ("R2", "470k", "R0603", {"1": "VTM", "2": "VIN"}),
    ("R3", "4.7k", "R0603", {"1": "VIN", "2": "VBM"}),
    ("R4", "22k", "R0603", {"1": "VBM", "2": "VREF"}),
    ("R5", "1k", "R0603", {"1": "GP10", "2": "B1"}),
    ("R6", "1k", "R0603", {"1": "GP16", "2": "B2"}),
    ("R7", "1k", "R0603", {"1": "GP17", "2": "B3"}),
    ("R8", "10k", "R0603", {"1": "T1", "2": "GP3"}),
    ("R9", "10k", "R0603", {"1": "T2", "2": "GP4"}),
    ("R10", "10k", "R0603", {"1": "P3", "2": "GP5"}),
    ("R11", "330R", "R0603", {"1": "GP6", "2": "T1"}),
    ("R12", "330R", "R0603", {"1": "GP7", "2": "T2"}),
    ("R13", "330R", "R0603", {"1": "GP11", "2": "P3"}),
    ("R14", "470k", "R0603", {"1": "GP12", "2": "T1"}),
    ("R15", "470k", "R0603", {"1": "GP13", "2": "T2"}),
    ("R16", "470k", "R0603", {"1": "GP44", "2": "P3"}),
    ("R17", "100k", "R0603", {"1": "VBAT", "2": "VBAT_ADC"}),
    ("R18", "100k", "R0603", {"1": "VBAT_ADC", "2": "GND"}),
    ("R19", "10k", "R0603", {"1": "LC_OUT", "2": "LC_L1"}),
    ("R20", "100k", "R0603", {"1": "LC_OUT", "2": "LC_FB"}),
    ("R21", "22k", "R0603", {"1": "GP38", "2": "T1"}),
    ("R22", "22k", "R0603", {"1": "GP39", "2": "T2"}),
    ("R23", "1k", "R0603", {"1": "+3V3", "2": "VREF"}),
    ("R24", "1k", "R0603", {"1": "VREF", "2": "GND"}),
    ("C1", "100n", "C0603", {"1": "+3V3", "2": "GND"}),
    ("C2", "100n", "C0603", {"1": "VBAT_ADC", "2": "GND"}),
    ("C3", "100n", "C0603", {"1": "LC_L1", "2": "VREF"}),
    ("C4", "100n", "C0603", {"1": "LC_FB", "2": "GND"}),
    ("C5", "10u", "C0603", {"1": "VREF", "2": "GND"}),
    ("D1", "1N4007W", "SOD123", {"1": "+5V", "2": "K1_DRV"}),
    ("D2", "1N4007W", "SOD123", {"1": "+5V", "2": "K2_DRV"}),
    ("D3", "1N4007W", "SOD123", {"1": "+5V", "2": "BUZ_COL"}),
    ("D4", "1N4148W", "SOD123", {"1": "VIN", "2": "GND"}),
    ("D5", "1N4148W", "SOD123", {"1": "+3V3", "2": "VIN"}),
    ("TR1", "S8050", "SOT23", {"1": "B1", "2": "GND", "3": "K1_DRV"}),
    ("TR2", "S8050", "SOT23", {"1": "B2", "2": "GND", "3": "K2_DRV"}),
    ("TR3", "S8050", "SOT23", {"1": "B3", "2": "GND", "3": "BUZ_COL"}),
    ("D6", "BAT54C", "SOT23", {"1": "K_WAKE", "2": "GP18", "3": "JOG_X"}),
    ("U1", "MC33202", "SOIC8", {"1": "SCOPE", "2": "SCOPE", "3": "VIN", "4": "GND", "5": "LC_L1", "6": "LC_FB", "7": "LC_OUT", "8": "+3V3"}),
]

def place(P):
    fixed(P)
    pos_file = os.path.join(os.path.dirname(__file__), "smd_pos.json")
    pos = json.load(open(pos_file)) if os.path.exists(pos_file) else {}
    for i, (ref, val, kind, nets) in enumerate(SMD):
        x, y, r = pos.get(ref, [0.0, 0.0, 0])
        P(ref, val, kind, "B", x, y, r, nets)

