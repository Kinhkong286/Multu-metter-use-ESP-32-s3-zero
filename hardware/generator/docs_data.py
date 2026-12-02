# -*- coding: utf-8 -*-
"""Du lieu dung chung cho HTML va Word: BOM, netlist, bang chan, che do relay (theo code .ino v6.1)."""
import schem
from schem import PARTS, NL
import design as D

VERSION = "v6.1"

FUNC = {
 "R1": "Cầu chia áp ngõ vào (470k, nửa trên)", "R2": "Cầu chia áp ngõ vào (470k, nửa trên)",
 "R3": "Chia áp nửa dưới 4.7k", "R4": "22k nối về Vref (dịch mốc 0 V lên 1.65 V)",
 "R5": "Hạn dòng base Q1 (relay K1)", "R6": "Hạn dòng base Q2 (relay K2)", "R7": "Hạn dòng base Q3 (còi)",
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
 "Q1": "Transistor kích relay K1 (GP10)", "Q2": "Transistor kích relay K2 (GP16)", "Q3": "Transistor kích còi (GP17)",
 "U1": "Op-amp kép rail-to-rail: U1A đệm Scope, U1B dao động LC",
 "U2": "ESP32-S3-Zero (cắm 2 hàng 1×9, cách nhau 15.24 mm)",
 "K1": "Relay DPDT: Volt/Scope <-> ma trận que đo", "K2": "Relay DPDT: nối cuộn L vào mạch dao động",
 "SW1": "Jog 3 hướng + nhấn",
}
FOOT = {"R0603": "0603", "C0603": "0603", "SOD123": "SOD-123", "SOT23": "SOT-23", "SOIC8": "SOIC-8 (3.9 mm)", "RELAY": "THT, lưới 2.54 mm",
        "JOG": "SMD 5 pad", "ESP": "2 × ổ cắm 1×9, 2.54 mm", "WIRE": "pad lỗ Ø1.2 / lỗ 0.7", "PAD_TH": "pad lỗ Ø2.2 / lỗ 1.2", "PAD15": "pad lỗ Ø1.5 / lỗ 0.8", "HDR7": "hàng 7 lỗ 2.54 mm", "HOLE15": "lỗ Ø1.5 không mạ"}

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
    order = {"U2": 0, "U1": 1, "K": 2, "SW": 3, "Q": 4, "D": 5, "R": 6, "C": 7}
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
    ("SOT23", "S8050"): "Q1, Q2: kích relay · Q3: kích còi",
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
 "K1_DRV": "Cực C Q1 / chân 12 cuộn K1", "K2_DRV": "Cực C Q2 / chân 12 cuộn K2", "BUZ_COL": "Cực C Q3 / cực âm còi",
 "B1": "Base Q1", "B2": "Base Q2", "B3": "Base Q3",
 "JOG_UP": "Jog gạt lên -> GP2", "JOG_DN": "Jog gạt xuống -> GP43 (TX)", "GP18": "GP18 module (hàn dây vào pad 18) -> anode D6.2", "JOG_X": "Cathode chung D6 <-> chân nhấn Jog (đầu kia nối GND)", "K_WAKE": "Chân K của module sạc 5V-2A (hàn dây vào pad K), anode D6.1; hở mạch khoảng 1.6 V",
 "GP16": "GP16 -> kích K2 (hàn dây vào pad 16)", "GP17": "GP17 -> còi (hàn dây vào pad 17)", "GP38": "Trở 22k Que 1 + SCK MAX6675 (cả hai dây hàn vào pad 38)", "GP39": "Trở 22k Que 2 + SO MAX6675 (cả hai dây hàn vào pad 39)",
 "GP14": "Màn hình SCL (header LCD1 chân SCL + pad 14)", "GP15": "Màn hình SDA (header LCD1 chân SDA + pad 15)", "GP42": "Màn hình RST (header LCD1 chân RST + pad 42)", "GP40": "Màn hình DC (header LCD1 chân DC + pad 40)", "GP41": "Màn hình CS (header LCD1 chân CS + pad 41)", "GP45": "MAX6675 CS (hàn dây vào pad 45)",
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
 ("GP10", "PIN_RELAY_RLCD", "Kích Q1 -> relay K1", "GP10", "ổ cắm"),
 ("GP11", "PIN_RLOW_QUE3", "330Ω Que 3", "GP11", "ổ cắm"),
 ("GP12", "PIN_R470K_QUE1", "470k Que 1", "GP12", "ổ cắm"),
 ("GP13", "PIN_R470K_QUE2", "470k Que 2", "GP13", "ổ cắm"),
 ("GP14", "PIN_TFT_SCL", "GC9A01 SCL (SPI SCK)", "GP14", "pad 14 (mặt trên module) -> header LCD1 SCL"),
 ("GP15", "PIN_TFT_SDA", "GC9A01 SDA (SPI MOSI)", "GP15", "pad 15 (mặt trên module) -> header LCD1 SDA"),
 ("GP16", "PIN_RELAY_LC", "Kích Q2 -> relay K2", "GP16", "pad 16 (mặt trên module)"),
 ("GP17", "PIN_BUZZER", "PWM 2.7 kHz kích Q3 -> còi", "GP17", "pad 17 (mặt đáy module)"),
 ("GP18", "PIN_JOG_CENTER", "Jog nhấn (INPUT_PULLUP), qua D6; đồng thời kéo chân K module sạc", "GP18", "pad 18 (mặt đáy module)"),
 ("GP38", "PIN_RMID_QUE1 / PIN_MAX_SCK", "22k Que 1; dùng chung làm SCK MAX6675", "GP38", "pad 38: 2 dây (GP38 module + SCK MAX6675)"),
 ("GP39", "PIN_RMID_QUE2 / PIN_MAX_SO", "22k Que 2; dùng chung làm SO MAX6675", "GP39", "pad 39: 2 dây (GP39 module + SO MAX6675)"),
 ("GP40", "PIN_TFT_DC", "GC9A01 DC", "GP40", "pad 40 (mặt đáy module) -> header LCD1 DC"),
 ("GP41", "PIN_TFT_CS", "GC9A01 CS", "GP41", "pad 41 (mặt đáy module) -> header LCD1 CS"),
 ("GP42", "PIN_TFT_RST", "GC9A01 RST", "GP42", "pad 42 (mặt đáy module) -> header LCD1 RST"),
 ("GP43 (TX)", "PIN_JOG_DOWN", "Jog gạt xuống (gpio_reset_pin bỏ UART0 TX)", "JOG_DN", "ổ cắm"),
 ("GP44 (RX)", "PIN_R470K_QUE3", "470k Que 3", "GP44", "ổ cắm"),
 ("GP45", "PIN_MAX_CS", "MAX6675 CS", "GP45", "pad 45 (mặt đáy module) -> CS MAX6675"),
]

from layout import WIRE_LIST, silk_char
# pad han day: nhan lua = so chan ESP (14, 15, 16: mat tren module; 17, 18, 38-42, 45: mat day module)
_WDEST = {"16": "GP16 module (mặt trên) -> kích relay K2 (Q2)", "17": "GP17 module (mặt đáy) -> còi (Q3)", "18": "GP18 module (mặt đáy) -> Jog nhấn qua D6",
          "38": "GP38 module (mặt đáy) -> trở 22k Que 1; thêm dây SCK của MAX6675", "39": "GP39 module (mặt đáy) -> trở 22k Que 2; thêm dây SO của MAX6675",
          "45": "GP45 module (mặt đáy); cũng là CS của MAX6675", "K": "Chân K của module sạc 5V-2A -> D6 (đánh thức khi module tự ngủ)",
          "3V3": "Nguồn 3.3 V: cấp cho MAX6675 VCC (header màn hình VCC đã nối sẵn)", "GND": "Mass: MAX6675 GND (header màn hình GND đã nối sẵn)",
          "14": "GP14 module (mặt trên) -> màn hình SCL", "15": "GP15 module (mặt trên) -> màn hình SDA", "40": "GP40 module (mặt đáy) -> màn hình DC",
          "41": "GP41 module (mặt đáy) -> màn hình CS", "42": "GP42 module (mặt đáy) -> màn hình RST"}
WIRES = []
for _i, (_net, _lab) in enumerate(WIRE_LIST):
    WIRES.append(("W%d" % (_i + 1), _lab, _net, _WDEST[_lab]))
_pad = {lab: "pad %s" % lab for net, lab in WIRE_LIST}
# header man hinh LCD1: thu tu chan theo module GC9A01 (chan 1 = o vuong)
from layout import LCD_PINS
TFT_PINS = [(nm + (" (ô vuông)" if i == 0 else ""), "LCD1 chân %d <- %s" % (i + 1, net)) for i, (nm, net) in enumerate(LCD_PINS)]
MAX_PINS = [("VCC", "pad 3V3"), ("GND", "pad GND"), ("SCK", "pad 38 (hàn chung với dây GP38; PIN_MAX_SCK = 38)"),
            ("CS", "pad 45 (PIN_MAX_CS = 45)"), ("SO", "pad 39 (hàn chung với dây GP39; PIN_MAX_SO = 39)")]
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
 ("Hình dạng / kích thước", "Ôm theo module màn hình GC9A01: tròn Ø38 mm + đuôi rộng 23 mm, tổng dài 45.5 mm"),
 ("Số lớp / độ dày", "2 lớp đồng, FR-4, 1.6 mm"),
 ("Mặt sau (F.Cu)", "ESP32-S3-Zero, relay K1/K2, jog SW1, cọc que đo, pin, còi, 5V từ mạch boost, pad hàn dây (xuyên lỗ, hàn được cả hai mặt)"),
 ("Mặt màn hình (B.Cu)", "Toàn bộ linh kiện dán SMD: điện trở/tụ 0603, diode SOD-123, S8050 và BAT54C SOT-23, MC33202 SOIC-8"),
 ("Độ rộng đường / khe hở", "0.20 mm / 0.15 mm"),
 ("Header màn hình", "1 hàng 7 lỗ 2.54 mm (pad Ø1.8, lỗ 1.0) ở đuôi PCB: VCC (ô vuông), GND, SCL, SDA, DC, CS, RST"),
 ("Pad hàn dây rời", "14 pad lỗ (pad Ø1.2, lỗ 0.7), 2 hàng × 7 ngay trên header màn hình; chữ lụa ghi số chân ESP: 16 17 18 38 39 45 K / 3V3 GND 14 15 40 41 42"),
 ("Lỗ xỏ dây", "1 lỗ Ø1.5 mm không mạ, ngay dưới đầu module ESP, để luồn dây từ chân module (mặt sau PCB) lên pad mặt trước"),
 ("Pad 5V boost", "J5 pad Ø1.5 (lỗ 0.8) hàn dây 5V từ mạch boost; B+ / B- (J1, J2) hàn dây pin"),
 ("Via", "Ø0.6 mm, lỗ 0.3 mm"),
 ("Khoảng cách đồng - mép mạch", "≥ 0.30 mm"),
 ("Lỗ khoan nhỏ nhất", "0.30 mm (via)"),
 ("Kiểm tra", "KiCad 10 DRC: 0 lỗi, 0 chân chưa nối"),
]


