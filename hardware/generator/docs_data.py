# -*- coding: utf-8 -*-
"""Du lieu dung chung cho HTML va Word: BOM, netlist, bang chan, che do relay (theo code .ino v6.1)."""
import schem
from schem import PARTS, NL
import design as D

VERSION = "v6.1"

FUNC = {
 "R1": "Cầu chia áp ngõ vào (470k, nửa trên)", "R2": "Cầu chia áp ngõ vào (470k, nửa trên)",
 "R3": "Chia áp nửa dưới 4.7k", "R4": "22k nối về Vref (dịch mốc 0 V lên 1.65 V)",
 "R5": "Hạn dòng base TR1 (relay K1)", "R6": "Hạn dòng base TR2 (relay K2)", "R7": "Hạn dòng base TR3 (còi)",
 "R8": "Bảo vệ ngõ ADC Que 1 (GP3)", "R9": "Bảo vệ ngõ ADC Que 2 (GP4)", "R10": "Bảo vệ ngõ ADC Que 3 (GP5)",
 "R11": "Dải 330Ω Que 1 (GP6)", "R12": "Dải 330Ω Que 2 (GP7)", "R13": "Dải 330Ω Que 3 (GP11)",
 "R14": "Dải 470k Que 1 (GP12)", "R15": "Dải 470k Que 2 (GP13)", "R16": "Dải 470k Que 3 (GP44)",
 "R17": "Cầu chia đo pin (trên)", "R18": "Cầu chia đo pin (dưới)",
 "R19": "Hồi tiếp dương mạch dao động LC", "R20": "Hồi tiếp âm mạch dao động LC",
 "R21": "Dải 22k Que 1 (GP38)", "R22": "Dải 22k Que 2 (GP39)",
 "R23": "Tạo Vref 1.65 V (từ +3V3)", "R24": "Tạo Vref 1.65 V (xuống GND)",
 "C1": "Lọc nguồn 3V3 cho U1", "C2": "Lọc ngõ đo pin GP8", "C3": "Tụ chuẩn đo L (100 nF)", "C4": "Tụ hồi tiếp âm mạch dao động LC",
 "C5": "Lọc Vref 1.65 V (10 µF, X5R ≥ 6.3 V)",
 "D1": "Diode xả ngược cuộn K1", "D2": "Diode xả ngược cuộn K2", "D3": "Diode xả ngược còi",
 "D4": "Kẹp âm ngõ vào op-amp", "D5": "Kẹp dương ngõ vào op-amp",
 "D6": "Diode kép Schottky: nhấn Jog vừa báo GP18 vừa kéo chân K của module sạc xuống GND (đánh thức khi module tự ngủ)",
 "TR1": "Transistor kích relay K1 (GP10)", "TR2": "Transistor kích relay K2 (GP16)", "TR3": "Transistor kích còi (GP17)",
 "U1": "Op-amp kép rail-to-rail: U1A đệm Scope, U1B dao động LC",
 "U2": "ESP32-S3-Zero (cắm 2 hàng 1×9, cách nhau 15.24 mm)",
 "K1": "Relay DPDT: Volt/Scope <-> ma trận que đo", "K2": "Relay DPDT: nối cuộn L vào mạch dao động",
 "SW1": "Jog 3 hướng + nhấn",
}
FOOT = {"R0603": "0603", "C0603": "0603", "SOD123": "SOD-123", "SOT23": "SOT-23", "SOIC8": "SOIC-8 (3.9 mm)", "RELAY": "THT, lưới 2.54 mm",
        "JOG": "SMD 5 pad", "ESP": "2 × ổ cắm 1×9, 2.54 mm", "WIRE": "pad lỗ Ø1.2 / lỗ 0.7", "PAD_TH": "pad lỗ Ø1.2 / Ø2.2"}

def bom_rows():
    """Nhom linh kien that su (khong tinh pad day)."""
    groups = {}
    for p in PARTS:
        if p["kind"] in ("WIRE", "PAD_TH"):
            continue
        key = (p["value"], p["kind"])
        groups.setdefault(key, []).append(p["ref"])
    def num(r):
        import re
        m = re.match(r"([A-Za-z]+)(\d+)", r)
        return (m.group(1), int(m.group(2))) if m else (r, 0)
    rows = []
    for (val, kind), refs in groups.items():
        refs.sort(key=num)
        side = {"B": "Mặt màn hình", "F": "Mặt sau"}[[p for p in PARTS if p["ref"] == refs[0]][0]["side"]]
        rows.append(dict(refs=refs, value=val, kind=kind, foot=FOOT[kind], qty=len(refs), side=side,
                         func="; ".join(sorted({FUNC.get(r, "") for r in refs}))[:200] if len(refs) <= 3 else FUNC.get(refs[0], "")))
    order = {"U2": 0, "U1": 1, "K": 2, "SW": 3, "TR": 4, "D": 5, "R": 6, "C": 7}
    import re
    def k(r):
        pre = re.match(r"[A-Za-z]+", r["refs"][0]).group(0)
        return (order.get(pre, 9), num(r["refs"][0]))
    rows.sort(key=k)
    return rows

# nhom chuc nang ngan gon cho cac dong gop nhieu ref
GROUP_FUNC = {
    ("R0603", "470k"): "R1, R2: chia áp ngõ vào · R14, R15, R16: dải 470k Que 1/2/3",
    ("R0603", "4.7k"): "R3: chia áp nửa dưới",
    ("R0603", "22k"): "R4: về Vref · R21, R22: dải 22k Que 1/2",
    ("R0603", "1k"): "R5, R6, R7: hạn dòng base · R23, R24: tạo Vref",
    ("R0603", "10k"): "R8, R9, R10: bảo vệ ADC Que 1/2/3 · R19: hồi tiếp dương LC",
    ("R0603", "330R"): "R11, R12, R13: dải 330Ω Que 1/2/3",
    ("R0603", "100k"): "R17, R18: đo pin · R20: hồi tiếp âm LC",
    ("C0603", "100n"): "C1: lọc 3V3 · C2: lọc đo pin · C3: tụ chuẩn đo L · C4: hồi tiếp âm LC",
    ("C0603", "10u"): "C5: lọc Vref (X5R ≥ 6.3 V)",
    ("SOD123", "1N4007W"): "D1, D2: xả ngược relay · D3: xả ngược còi",
    ("SOD123", "1N4148W"): "D4, D5: kẹp bảo vệ ngõ vào op-amp",
    ("SOT23", "S8050"): "TR1, TR2: kích relay · TR3: kích còi",
    ("SOT23", "BAT54C"): "D6: đánh thức module sạc qua chân K",
}

def bom_final():
    rows = bom_rows()
    for r in rows:
        r["func"] = GROUP_FUNC.get((r["kind"], r["value"]), FUNC.get(r["refs"][0], ""))
    return rows

PINNAME = {"L_5V": "5V", "L_GND": "GND", "L_3V3": "3V3", "L_GP1": "GP1", "L_GP2": "GP2", "L_GP3": "GP3", "L_GP4": "GP4", "L_GP5": "GP5", "L_GP6": "GP6",
           "R_TX": "TX(GP43)", "R_RX": "RX(GP44)", "R_GP13": "GP13", "R_GP12": "GP12", "R_GP11": "GP11", "R_GP10": "GP10", "R_GP9": "GP9", "R_GP8": "GP8", "R_GP7": "GP7"}

def netlist():
    nets = {}
    for p in PARTS:
        for pin, n in p["nets"].items():
            if not n: continue
            if p["ref"] == "U2": pin = PINNAME[pin]
            nets.setdefault(n, []).append("%s.%s" % (p["ref"], pin))
    return nets

NET_DESC = {
 "+5V": "Nguồn 5 V từ chân 5V của module (cuộn relay, còi)", "+3V3": "Nguồn 3.3 V của module", "GND": "Mass chung",
 "VBAT": "Cực dương pin Li-ion (chỉ để đo)", "VBAT_ADC": "Giữa cầu chia 100k/100k -> GP8", "VIN_ATT": "Que 1 sau K1 (NC) vào cầu chia 940k",
 "VTM": "Điểm giữa R1-R2", "VIN": "Điểm chia áp 36.2:1 vào op-amp U1A và 2 diode kẹp", "VBM": "Điểm giữa R3-R4",
 "VREF": "Mốc ảo 1.65 V (Scope hai cực tính, dao động LC)", "SCOPE": "Ngõ ra U1A -> GP1 (ADC)",
 "LC_L1": "Que 1 khi đo L, ngõ vào (+) U1B", "LC_FB": "Ngõ vào (-) U1B", "LC_OUT": "Ngõ ra U1B -> GP9 (đếm xung PCNT)",
 "P1": "Cọc Que 1 (đỏ)", "P2": "Cọc Que 2 (đen)", "P3": "Cọc Que 3 / chân 3 đế BJT",
 "T1": "Que 1 sau relay K1 (ma trận đo)", "T2": "Que 2 sau relay K1 (ma trận đo)",
 "K1_DRV": "Cực C TR1 / chân 12 cuộn K1", "K2_DRV": "Cực C TR2 / chân 12 cuộn K2", "BUZ_COL": "Cực C TR3 / cực âm còi",
 "B1": "Base TR1", "B2": "Base TR2", "B3": "Base TR3",
 "JOG_UP": "Jog gạt lên -> GP2", "JOG_DN": "Jog gạt xuống -> GP43 (TX)", "GP18": "GP18 module (hàn dây tới W10) -> anode D6.2", "JOG_X": "Cathode chung D6 <-> chân nhấn Jog (đầu kia nối GND)", "K_WAKE": "Chân K của module sạc 5V-2A (hàn dây tới W13), anode D6.1; hở mạch khoảng 1.6 V",
 "GP16": "GP16 -> kích K2 (hàn dây tới W8)", "GP17": "GP17 -> còi (hàn dây tới W9)", "GP38": "Trở 22k Que 1 + SCK MAX6675 (cả hai dây hàn vào W11)", "GP39": "Trở 22k Que 2 + SO MAX6675 (cả hai dây hàn vào W12)",
 "GP14": "Màn hình SCL (hàn dây tới W3)", "GP15": "Màn hình SDA (hàn dây tới W4)", "GP42": "Màn hình RES (hàn dây tới W5)", "GP40": "Màn hình DC (hàn dây tới W6)", "GP41": "Màn hình CS (hàn dây tới W7)", "GP45": "MAX6675 CS (hàn dây tới W16)",
}

# bang chan theo code
GPIO = [
 ("GP1", "PIN_SCOPE_IN", "ADC1_CH0: tín hiệu Volt/Scope từ U1A", "SCOPE", "ổ cắm"),
 ("GP2", "PIN_JOG_UP", "Jog gạt lên (INPUT_PULLUP)", "JOG_UP", "ổ cắm"),
 ("GP3", "PIN_QUE1_ADC", "ADC1_CH2: đọc áp Que 1 (qua 10k)", "GP3", "ổ cắm"),
 ("GP4", "PIN_QUE2_ADC", "ADC1_CH3: đọc áp Que 2 (qua 10k)", "GP4", "ổ cắm"),
 ("GP5", "PIN_QUE3_ADC", "ADC1_CH4: đọc áp Que 3 (qua 10k)", "GP5", "ổ cắm"),
 ("GP6", "PIN_RLOW_QUE1", "330Ω Que 1", "GP6", "ổ cắm"),
 ("GP7", "PIN_RLOW_QUE2", "330Ω Que 2", "GP7", "ổ cắm"),
 ("GP8", "PIN_VBAT_ADC", "ADC1_CH7: đo pin (cầu chia 100k/100k)", "VBAT_ADC", "ổ cắm"),
 ("GP9", "PIN_PCNT_LC", "Đếm xung từ U1B (đo L)", "LC_OUT", "ổ cắm"),
 ("GP10", "PIN_RELAY_RLCD", "Kích TR1 -> relay K1", "GP10", "ổ cắm"),
 ("GP11", "PIN_RLOW_QUE3", "330Ω Que 3", "GP11", "ổ cắm"),
 ("GP12", "PIN_R470K_QUE1", "470k Que 1", "GP12", "ổ cắm"),
 ("GP13", "PIN_R470K_QUE2", "470k Que 2", "GP13", "ổ cắm"),
 ("GP14", "PIN_TFT_SCL", "GC9A01 SCL (SPI SCK)", "GP14", "W3 (3) -> SCL màn hình"),
 ("GP15", "PIN_TFT_SDA", "GC9A01 SDA (SPI MOSI)", "GP15", "W4 (4) -> SDA màn hình"),
 ("GP16", "PIN_RELAY_LC", "Kích TR2 -> relay K2", "GP16", "W8 (8)"),
 ("GP17", "PIN_BUZZER", "PWM 2.7 kHz kích TR3 -> còi", "GP17", "W9 (9)"),
 ("GP18", "PIN_JOG_CENTER", "Jog nhấn (INPUT_PULLUP), qua D6; đồng thời kéo chân K module sạc", "GP18", "W10 (A)"),
 ("GP38", "PIN_RMID_QUE1 / PIN_MAX_SCK", "22k Que 1; dùng chung làm SCK MAX6675", "GP38", "W11 (B): 2 dây, GP38 module + SCK MAX6675"),
 ("GP39", "PIN_RMID_QUE2 / PIN_MAX_SO", "22k Que 2; dùng chung làm SO MAX6675", "GP39", "W12 (C): 2 dây, GP39 module + SO MAX6675"),
 ("GP40", "PIN_TFT_DC", "GC9A01 DC", "GP40", "W6 (6) -> DC màn hình"),
 ("GP41", "PIN_TFT_CS", "GC9A01 CS", "GP41", "W7 (7) -> CS màn hình"),
 ("GP42", "PIN_TFT_RST", "GC9A01 RST", "GP42", "W5 (5) -> RES màn hình"),
 ("GP43 (TX)", "PIN_JOG_DOWN", "Jog gạt xuống (gpio_reset_pin bỏ UART0 TX)", "JOG_DN", "ổ cắm"),
 ("GP44 (RX)", "PIN_R470K_QUE3", "470k Que 3", "GP44", "ổ cắm"),
 ("GP45", "PIN_MAX_CS", "MAX6675 CS", "GP45", "W16 (G) -> CS MAX6675"),
]

from layout import WIRE_LIST, silk_char
_WDEST = {"LCD VCC": "Màn hình VCC", "LCD GND": "Màn hình GND", "LCD SCL": "Màn hình SCL (GP14)", "LCD SDA": "Màn hình SDA (GP15)",
          "LCD RES": "Màn hình RES (GP42)", "LCD DC": "Màn hình DC (GP40)", "LCD CS": "Màn hình CS (GP41)",
          "GP16 K2": "GP16 module -> kích relay K2", "GP17 COI": "GP17 module -> còi", "GP18 JOG": "GP18 module -> Jog nhấn",
          "GP38 22k Q1": "GP38 module -> trở 22k Que 1", "GP39 22k Q2": "GP39 module -> trở 22k Que 2",
          "K SAC": "Chân K của module sạc 5V-2A -> D6 (đánh thức khi module tự ngủ)",
          "MAX VCC": "MAX6675 VCC", "MAX GND": "MAX6675 GND", "MAX CS": "MAX6675 CS (GP45)"}
# vi tri chan tren module ESP32-S3-Zero: 14,15,16 la pad canh duoi (mat tren); cac chan con lai la pad mat day
_WSRC = {"GP14": "cạnh dưới (mặt trên)", "GP15": "cạnh dưới (mặt trên)", "GP16": "cạnh dưới (mặt trên)"}
WIRES = []
for _i, (_net, _lab) in enumerate(WIRE_LIST):
    _n = _i + 1
    WIRES.append(("W%d" % _n, silk_char(_n), _net, _WDEST[_lab]))
_pad = {lab: "W%d (%s)" % (i + 1, silk_char(i + 1)) for i, (net, lab) in enumerate(WIRE_LIST)}
TFT_PINS = [("VCC", _pad["LCD VCC"]), ("GND", _pad["LCD GND"]), ("SCL", _pad["LCD SCL"]), ("SDA", _pad["LCD SDA"]), ("RES", _pad["LCD RES"]), ("DC", _pad["LCD DC"]), ("CS", _pad["LCD CS"])]
MAX_PINS = [("VCC", _pad["MAX VCC"]), ("GND", _pad["MAX GND"]), ("SCK", _pad["GP38 22k Q1"] + ": hàn chung với dây GP38 (PIN_MAX_SCK = 38)"),
            ("CS", _pad["MAX CS"]), ("SO", _pad["GP39 22k Q2"] + ": hàn chung với dây GP39 (PIN_MAX_SO = 39)")]
RELAY_MODES = [
 ("Volt", "tắt", "tắt", "Que 1 -> cầu chia 940k/26.7k; Que 2 -> GND"),
 ("R (điện trở)", "bật", "tắt", "Que 1/2 -> T1/T2 (ma trận 330Ω / 22k / 470k)"),
 ("C + Diode", "bật", "tắt", "Dùng chung cấu hình relay với chế độ R"),
 ("L (điện cảm)", "bật", "bật", "K1 bật trước, 10 ms sau K2 bật; Que 1 -> LC_L1, Que 2 -> VREF"),
 ("BJT / FET / JFET", "bật", "tắt", "Que 1/2 qua K1, Que 3 nối thẳng ma trận"),
 ("Scope", "tắt", "tắt", "Giống chế độ Volt"),
 ("Nhiệt độ (MAX6675)", "tắt", "tắt", "Không dùng relay"),
]

PCB_SPECS = [
 ("Hình dạng / kích thước", "Tròn Ø38.0 mm (nằm trọn trong viền module màn hình)"),
 ("Số lớp / độ dày", "2 lớp đồng, FR-4, 1.6 mm"),
 ("Mặt sau (F.Cu)", "ESP32-S3-Zero, relay K1/K2, jog SW1, cọc que đo, pin, còi, pad hàn dây"),
 ("Mặt màn hình (B.Cu)", "Toàn bộ linh kiện dán SMD: điện trở/tụ 0603, diode SOD-123, S8050 và BAT54C SOT-23, MC33202 SOIC-8"),
 ("Độ rộng đường / khe hở", "0.20 mm / 0.15 mm"),
 ("Pad hàn dây rời", "16 pad lỗ (pad Ø1.2, lỗ 0.7) xếp cung ở mép dưới, chữ lụa 1…9, A…G"),
 ("Via", "Ø0.6 mm, lỗ 0.3 mm"),
 ("Khoảng cách đồng - mép mạch", "≥ 0.30 mm"),
 ("Lỗ khoan nhỏ nhất", "0.30 mm (via)"),
 ("Kiểm tra", "KiCad 10 DRC: 0 lỗi, 0 chân chưa nối"),
]


