# -*- coding: utf-8 -*-
"""Sinh so do nguyen ly tu chinh netlist (layout.py) - kiem tra khop tung linh kien."""
import json
import design as D, layout as L, core
from draw import *

# ------------------------------------------------------------------ du lieu chung
def collect():
    D.PARTS.clear()
    L.fixed(D.P)
    parts = list(D.PARTS)
    for ref, val, kind, nets in L.SMD:
        parts.append(dict(ref=ref, value=val, kind=kind, side="B", x=0, y=0, rot=0, nets=nets, desc=""))
    return parts
PARTS = collect()
NL = {p["ref"]: p for p in PARTS}

def nets_of(ref):
    return NL[ref]["nets"]

def chk2(ref, a, b, ordered=None):
    n = nets_of(ref)
    got = (n["1"], n["2"])
    ok = (got == (a, b) or got == (b, a)) if ordered is None else got == ordered
    assert ok, "Sai ket noi %s: netlist=%s ve=%s" % (ref, got, (a, b))

def R(c, ref, x, y, a, b, v=False):
    chk2(ref, a, b)
    return res(c, x, y, ref, NL[ref]["value"], v, (a, b))
def C_(c, ref, x, y, a, b, v=False):
    chk2(ref, a, b)
    return cap(c, x, y, ref, NL[ref]["value"], v, (a, b))
def DI(c, ref, x, y, anode, cathode, v=False, up=False, left=False):
    n = nets_of(ref)
    assert (n["2"], n["1"]) == (anode, cathode), "Sai diode %s: %s" % (ref, n)
    return diode(c, x, y, ref, NL[ref]["value"], v, (anode, cathode), up, left)

def vline(c, x, y1, y2, net): c.line([(x, y1), (x, y2)], "wire", net)
def hline(c, x1, x2, y, net): c.line([(x1, y), (x2, y)], "wire", net)

BLOCKS = []   # (id, tieu de, mo ta, canvas)

# ------------------------------------------------------------------ 1. Volt / Scope
def block_volt():
    c = Canvas(980, 400, "Ngo vao Volt va Scope")
    c.text(12, 14, "K1 KHÔNG cấp điện (NC): Que 1 (P1) vào cầu chia 940k/26.7k, Que 2 (P2) xuống GND (chế độ Volt và Scope)", 12, "start", "dim")
    # tiep diem K1 (chan 4,3,5 va 9,10,8)
    com1, nc1, no1 = contact(c, 70, 120, "4", "3", "5")
    flag(c, 70, 120, "P1", "left", "P1")
    flag(c, no1[0], no1[1], "T1", "right", "T1 -> ma trận đo", 10)
    com2, nc2, no2 = contact(c, 70, 270, "9", "10", "8")
    flag(c, 70, 270, "P2", "left", "P2")
    flag(c, nc2[0], nc2[1], "GND", "right", "GND", 14)
    flag(c, no2[0], no2[1], "T2", "right", "T2 -> ma trận đo", 10)
    c.text(105, 82, "K1", 12, "start", "text", True); c.text(105, 232, "K1", 12, "start", "text", True)
    # chuoi chia ap
    c.line([(nc1[0], nc1[1]), (190, nc1[1]), (190, 106)], "wire", "VIN_ATT")
    a, b = R(c, "R1", 190, 106, "VIN_ATT", "VTM")
    hline(c, b[0], 270, 106, "VTM")
    a, b = R(c, "R2", 270, 106, "VTM", "VIN")
    hline(c, b[0], 360, 106, "VIN"); c.dot(360, 106, "VIN")
    c.text(366, 124, "VIN", 11, "start", "net", True, "VIN")
    hline(c, 360, 440, 106, "VIN")
    a, b = R(c, "R3", 440, 106, "VIN", "VBM")
    hline(c, b[0], 520, 106, "VBM")
    a, b = R(c, "R4", 520, 106, "VBM", "VREF")
    hline(c, b[0], 800, 106, "VREF")
    c.text(690, 96, "VREF (1.65 V)", 11, "middle", "net", True, "VREF")
    # kep
    DI(c, "D5", 360, 106, "VIN", "+3V3", True, True, False)
    flag(c, 360, 46, "+3V3", "up", "+3V3", 12)
    DI(c, "D4", 360, 166, "GND", "VIN", True, True, False)
    flag(c, 360, 166, "GND", "down", "GND", 12)
    # VREF
    R(c, "R23", 800, 46, "+3V3", "VREF", True); flag(c, 800, 46, "+3V3", "up", "+3V3", 10)
    R(c, "R24", 800, 106, "VREF", "GND", True); flag(c, 800, 166, "GND", "down", "GND", 10)
    hline(c, 800, 870, 106, "VREF")
    C_(c, "C5", 870, 106, "VREF", "GND", True); flag(c, 870, 166, "GND", "down", "GND", 10)
    c.dot(800, 106, "VREF")
    # U1A
    pin_p, pin_m, out = opamp(c, 560, 270, "U1A", "MC33202")
    hline(c, 530, pin_p[0], pin_p[1], "VIN"); c.text(527, pin_p[1] + 4, "VIN", 11, "end", "net", True, "VIN")
    c.text(566, pin_p[1] - 6, "3", 9, "start", "dim"); c.text(566, pin_m[1] + 12, "2", 9, "start", "dim"); c.text(out[0] + 4, out[1] - 6, "1", 9, "start", "dim")
    c.line([pin_m, (540, pin_m[1]), (540, 330), (730, 330), (730, out[1]), out], "wire", "SCOPE")
    c.dot(730, out[1], "SCOPE")
    hline(c, out[0], 780, out[1], "SCOPE"); c.text(784, out[1] + 4, "SCOPE -> GP1 (ADC)", 11, "start", "net", True, "SCOPE")
    flag(c, 592, 253, "+3V3", "up", "+3V3 (p8)", 14); flag(c, 592, 287, "GND", "down", "GND (p4)", 12)
    C_(c, "C1", 900, 250, "+3V3", "GND", True); flag(c, 900, 250, "+3V3", "up", "+3V3", 10); flag(c, 900, 310, "GND", "down", "GND", 10)
    c.text(12, 392, "Vin = (V_node - Vzero) x 36.2 ; Zin = 940k + 26.7k ≈ 0.97 MΩ ; 0 V -> ~1.65 V, +50 V -> ~3.0 V, -50 V -> ~0.3 V", 11, "start", "dim")
    return c

# ------------------------------------------------------------------ 2. LC
def block_lc_final():
    c = Canvas(900, 470, "Mach do cuon cam L")
    c.text(12, 22, "K1 và K2 cùng đóng (chế độ L): Que 1 (P1) -> LC_L1, Que 2 (P2) -> VREF (K1 phải đóng để Que 2 không bị nối GND)", 12, "start", "dim")
    com1, nc1, no1 = contact(c, 60, 130, "4", "3", "5", True)
    flag(c, 60, 130, "P1", "left", "P1")
    c.text(95, 98, "K2", 12, "start", "text", True)
    c.text(nc1[0] + 4, nc1[1] + 4, "NC bỏ trống", 9, "start", "dim")
    flag(c, no1[0], no1[1], "LC_L1", "right", "LC_L1", 10)
    com2, nc2, no2 = contact(c, 60, 280, "9", "10", "8", True)
    flag(c, 60, 280, "P2", "left", "P2")
    c.text(nc2[0] + 4, nc2[1] + 4, "NC bỏ trống", 9, "start", "dim")
    flag(c, no2[0], no2[1], "VREF", "right", "VREF", 10)
    # op-amp U1B
    pin_p, pin_m, out = opamp(c, 480, 230, "U1B", "MC33202")        # IN+ (480,214) IN- (480,246) OUT (544,230)
    c.text(486, pin_p[1] - 6, "5", 9, "start", "dim"); c.text(486, pin_m[1] + 12, "6", 9, "start", "dim"); c.text(out[0] + 4, out[1] - 6, "7", 9, "start", "dim")
    # LC_L1: bus ngang y=90 tu x=250 den x=680 ; nhanh xuong IN+
    c.line([pin_p, (430, pin_p[1]), (430, 90)], "wire", "LC_L1")
    hline(c, 250, 680, 90, "LC_L1"); c.dot(430, 90, "LC_L1")
    c.text(250, 82, "LC_L1", 11, "start", "net", True, "LC_L1")
    # C3 : LC_L1 -> VREF (doc, duoi bus tai x=300)
    C_(c, "C3", 300, 90, "LC_L1", "VREF", True); flag(c, 300, 150, "VREF", "down", "VREF", 12)
    # R19: LC_L1 (680,90) xuong LC_OUT
    R(c, "R19", 680, 90, "LC_L1", "LC_OUT", True)
    # LC_OUT: OUT -> (680,230) -> GP9
    c.line([out, (680, 230)], "wire", "LC_OUT"); c.dot(680, 230, "LC_OUT")
    c.line([(680, 150), (680, 230)], "wire", "LC_OUT")
    hline(c, 680, 760, 230, "LC_OUT"); c.text(764, 234, "LC_OUT -> GP9 (PCNT)", 11, "start", "net", True, "LC_OUT")
    # R20: LC_OUT -> LC_FB
    c.line([(680, 230), (680, 270)], "wire", "LC_OUT")
    R(c, "R20", 680, 270, "LC_OUT", "LC_FB", True)
    c.line([(680, 330), (680, 350), (400, 350), (400, pin_m[1]), pin_m], "wire", "LC_FB")
    c.text(540, 344, "LC_FB", 11, "middle", "net", True, "LC_FB")
    c.dot(400, 350, "LC_FB")
    C_(c, "C4", 400, 350, "LC_FB", "GND", True); flag(c, 400, 410, "GND", "down", "GND", 8)
    flag(c, 512, 213, "+3V3", "up", "+3V3 (p8)", 16); flag(c, 512, 247, "GND", "down", "GND (p4)", 14)
    c.text(12, 462, "F = 1/(2π√(L·C)) ; L = 1/(4π²F²C) với C = C3 = 100 nF ; tần số về GP9 (đếm xung PCNT)", 11, "start", "dim")
    return c

# ------------------------------------------------------------------ 3. Ma tran que do
def block_matrix():
    c = Canvas(980, 470, "Ma tran que do")
    c.text(12, 22, "K1 cấp điện (chế độ R / C-Diode / BJT): Que 1 -> T1, Que 2 -> T2. Que 3 (P3) nối thẳng vào ma trận, không qua relay.", 12, "start", "dim")
    rows = [("T1", 80, [("R11", "GP6", "330Ω"), ("R21", "GP38", "22k"), ("R14", "GP12", "470k"), ("R8", "GP3", "10k ADC")]),
            ("T2", 215, [("R12", "GP7", "330Ω"), ("R22", "GP39", "22k"), ("R15", "GP13", "470k"), ("R9", "GP4", "10k ADC")]),
            ("P3", 350, [("R13", "GP11", "330Ω"), ("R16", "GP44", "470k"), ("R10", "GP5", "10k ADC")])]
    names = {"T1": "T1 = Que 1 sau K1 (chân 5)", "T2": "T2 = Que 2 sau K1 (chân 8)", "P3": "P3 = Que 3 / đế BJT chân 3"}
    for net, y, lst in rows:
        hline(c, 120, 120 + 150 * len(lst) + 30, y, net)
        c.dot(120, y, net)
        c.text(116, y - 8, net, 13, "end", "net", True, net)
        c.text(120, y - 12, names[net], 11, "start", "dim")
        for i, (ref, gp, kind) in enumerate(lst):
            x = 170 + 150 * i
            n = nets_of(ref)
            other = n["1"] if n["2"] == net else n["2"]
            assert net in (n["1"], n["2"]) and other == gp, (ref, n, net, gp)
            c.dot(x, y, net)
            R(c, ref, x, y, net, gp, True)
            flag(c, x, y + 60, gp, "down", gp, 14)
            c.text(x + 11, y + 54, kind, 10, "start", "dim") if False else None
    c.text(12, 458, "Dải 330Ω: R nhỏ, tụ lớn, diode · Dải 22k: R trung bình · Dải 470k: R lớn, tụ nhỏ · 10k: bảo vệ ngõ ADC", 11, "start", "dim")
    return c

# ------------------------------------------------------------------ 4. Relay & coi
def drv(c, x0, gp, rb, tr, rl, dref, coil_ref, drv_net, load_label=None):
    flag(c, x0, 200, gp, "left", gp, 16)
    R(c, rb, x0, 200, gp, "B" + tr[-1])
    hline(c, x0 + 60, x0 + 90, 200, "B" + tr[-1])
    b, cc, e = npn(c, x0 + 90, 200, tr, "S8050")
    assert nets_of(tr) == {"1": "B" + tr[-1], "2": "GND", "3": drv_net}, nets_of(tr)
    flag(c, e[0], e[1], "GND", "down", "GND", 10)
    return cc

def block_drive():
    c = Canvas(980, 330, "Relay va coi")
    c.text(12, 22, "Transistor S8050 đóng cắt cuộn hút 5 V; diode 1N4007W xả ngược dập xung cảm ứng.", 12, "start", "dim")
    cols = [(70, "GP10", "R5", "Q1", "D1", "K1", "K1_DRV"), (350, "GP16", "R6", "Q2", "D2", "K2", "K2_DRV")]
    for x0, gp, rb, tr, d, k, drvn in cols:
        cc = drv(c, x0, gp, rb, tr, None, d, k, drvn)
        cx = x0 + 130
        relay_coil(c, cx, 60, k, "NA5W-K 5V")
        flag(c, cx, 60, "+5V", "up", "+5V", 12)
        c.line([(cx, 124), (cx, cc[1])], "wire", drvn)
        DI(c, d, cx + 95, 124, drvn, "+5V", True, True)
        c.line([(cx, 124), (cx + 95, 124)], "wire", drvn); c.dot(cx, 124, drvn)
        c.line([(cx, 60), (cx + 95, 60), (cx + 95, 64)], "wire", "+5V")
    x0 = 630
    flag(c, x0, 200, "GP17", "left", "GP17", 16)
    R(c, "R7", x0, 200, "GP17", "B3"); hline(c, x0 + 60, x0 + 90, 200, "B3")
    b, cc, e = npn(c, x0 + 90, 200, "Q3", "S8050")
    assert nets_of("Q3") == {"1": "B3", "2": "GND", "3": "BUZ_COL"}
    flag(c, e[0], e[1], "GND", "down", "GND", 10)
    cx = x0 + 130
    flag(c, cx, 60, "+5V", "up", "+5V (J3)", 12)
    c.line([(cx, 60), (cx, 78)], "wire", "+5V"); c.circle(cx, 94, 16, "sym", False); c.text(cx, 98, "BZ", 11, "middle", "text", True)
    c.text(cx + 22, 92, "J3 (+) / J4 (-)", 9, "start", "dim")
    c.line([(cx, 110), (cx, cc[1])], "wire", "BUZ_COL")
    DI(c, "D3", cx + 95, 124, "BUZ_COL", "+5V", True, True)
    c.line([(cx, 124), (cx + 95, 124)], "wire", "BUZ_COL"); c.dot(cx, 124, "BUZ_COL")
    c.line([(cx, 60), (cx + 95, 60), (cx + 95, 64)], "wire", "+5V")
    c.text(12, 322, "K1: chân 1 = +5V, chân 12 = cực C của Q1 · K2: chân 1 = +5V, chân 12 = cực C của Q2 · GP10/GP16 mức cao = relay hút · GP17 = PWM 2.7 kHz cho còi (2 chân)", 10, "start", "dim")
    return c
# ------------------------------------------------------------------ 5. VBAT + Jog
def block_misc():
    c = Canvas(980, 330, "VBAT va Jog")
    c.text(12, 22, "Đo pin Li-ion 1S", 12, "start", "text", True)
    flag(c, 100, 90, "VBAT", "left", "J1 BAT+", 16)
    a, b = R(c, "R17", 100, 90, "VBAT", "VBAT_ADC")
    hline(c, b[0], 190, 90, "VBAT_ADC"); c.dot(190, 90, "VBAT_ADC")
    R(c, "R18", 190, 90, "VBAT_ADC", "GND", True); flag(c, 190, 150, "GND", "down", "GND", 8)
    hline(c, 190, 260, 90, "VBAT_ADC"); C_(c, "C2", 260, 90, "VBAT_ADC", "GND", True); flag(c, 260, 150, "GND", "down", "GND", 8)
    hline(c, 260, 330, 90, "VBAT_ADC"); c.text(334, 94, "VBAT_ADC -> GP8 (ADC)", 11, "start", "net", True, "VBAT_ADC")
    flag(c, 100, 240, "GND", "left", "J2 BAT-", 16)
    hline(c, 100, 130, 240, "GND")
    c.text(12, 300, "VBAT = 2 × V(GP8) ; J1/J2 chỉ để đo điện áp pin, không cấp nguồn cho mạch", 11, "start", "dim")
    # jog
    c.text(560, 22, "SW1 - Jog 3 hướng + nhấn (tác động mức thấp, GP kéo lên nội bộ)", 12, "start", "text", True)
    for i, (net, lab) in enumerate([("JOG_UP", "UP  -> GP2"), ("JOG_X", "NHẤN -> D6.3"), ("JOG_DN", "DOWN -> GP43 (TX)")]):
        y = 80 + i * 70
        c.text(640, y + 4, lab, 11, "end", "net", True, net)
        hline(c, 645, 730, y, net)
        c.circle(730, y, 3, "sym", True); c.line([(730, y), (762, y - 14)], "sym", None, 2.2); c.circle(766, y, 3, "sym", False)
        hline(c, 766, 830, y, "GND"); c.text(834, y + 4, "GND", 11, "start", "net", True, "GND")
    for n, s in enumerate(["D6 BAT54C: chân 1 = K module sạc (pad K),", "chân 2 = GP18 (pad 18), chân 3 = JOG_X.", "Nhấn Jog: GP18 xuống thấp và K xuống GND", "-> module sạc bật nguồn. K hở mạch khoảng 1.6 V."]):
        c.text(560, 258 + n * 18, s, 11, "start", "dim")
    return c

# ------------------------------------------------------------------ 6. ESP32 va module ngoai
ESP_L = [("5V", "L_5V"), ("GND", "L_GND"), ("3V3", "L_3V3"), ("GP1", "L_GP1"), ("GP2", "L_GP2"), ("GP3", "L_GP3"), ("GP4", "L_GP4"), ("GP5", "L_GP5"), ("GP6", "L_GP6")]
ESP_R = [("TX/GP43", "R_TX"), ("RX/GP44", "R_RX"), ("GP13", "R_GP13"), ("GP12", "R_GP12"), ("GP11", "R_GP11"), ("GP10", "R_GP10"), ("GP9", "R_GP9"), ("GP8", "R_GP8"), ("GP7", "R_GP7")]
FUNC = {"+5V": "Nguồn 5 V", "GND": "Mass", "+3V3": "Nguồn 3.3 V", "SCOPE": "Scope/Volt (ADC1)", "JOG_UP": "Jog gạt lên", "GP3": "ADC Que 1", "GP4": "ADC Que 2", "GP5": "ADC Que 3",
        "GP6": "330Ω Que 1", "GP7": "330Ω Que 2", "GP11": "330Ω Que 3", "GP12": "470k Que 1", "GP13": "470k Que 2", "GP44": "470k Que 3", "JOG_DN": "Jog gạt xuống",
        "GP10": "Relay K1", "LC_OUT": "Tần số L (PCNT)", "VBAT_ADC": "Đo pin VBAT"}

def block_esp():
    c = Canvas(980, 470, "ESP32-S3-Zero")
    c.rect(380, 40, 220, 9 * 38 + 40, "sym", True, 8)
    c.text(490, 62, "ESP32-S3-Zero", 14, "middle", "text", True); c.text(490, 78, "(U2, 2 hàng × 9 chân, cách nhau 15.24 mm)", 10, "middle", "dim")
    for i, (nm, key) in enumerate(ESP_L):
        y = 100 + i * 38
        net = NL["U2"]["nets"][key]
        c.text(392, y + 4, nm, 12, "start", "text", True)
        hline(c, 340, 380, y, net)
        c.text(336, y + 4, net, 12, "end", "net", True, net)
        c.text(100, y + 4, FUNC.get(net, ""), 10, "start", "dim")
    for i, (nm, key) in enumerate(ESP_R):
        y = 100 + i * 38
        net = NL["U2"]["nets"][key]
        c.text(588, y + 4, nm, 12, "end", "text", True)
        hline(c, 600, 640, y, net)
        c.text(644, y + 4, net, 12, "start", "net", True, net)
        c.text(780, y + 4, FUNC.get(net, ""), 10, "start", "dim")
    c.text(12, 22, "Các chân còn lại của module (GP14-18, 38-42, 45) không nằm trong 2 hàng 1×9: hàn dây tới 14 pad có nhãn số chân ESP (xem khối 7).", 11, "start", "dim")
    return c

# ------------------------------------------------------------------ 7. Pad han day roi: man hinh, MAX6675, chan khac cua module
def block_wires():
    from layout import WIRE_LIST, LCD_PINS
    nl = NL
    c = Canvas(980, 640, "Pad hàn dây rời")
    def row(x0, y, net, label, dest, bold=True):
        c.text(x0 + 74, y + 4, net, 12, "end", "net", True, net)
        hline(c, x0 + 80, x0 + 148, y, net)
        c.circle(x0 + 154, y, 6, "sym", False, net)
        c.text(x0 + 168, y + 4, label, 12, "start", "text", bold)
        hline(c, x0 + 226, x0 + 256, y, net)
        c.text(x0 + 262, y + 4, dest, 12, "start", "text", False)
    c.text(12, 22, "PCB ôm theo màn hình: header màn hình ở đuôi, 14 pad hàn dây ngay trên header, lỗ Ø1.5 dưới đầu module để luồn dây.", 11, "start", "dim")
    c.text(12, 50, "Header màn hình LCD1 (7 lỗ 2.54 mm, hàn thẳng vào màn hình)", 12, "start", "text", True)
    for k, (nm, net) in enumerate(LCD_PINS):
        assert nl["LCD1"]["nets"][str(k + 1)] == net
        row(12, 78 + k * 26, net, "LCD1.%d" % (k + 1), nm + ("  (ô vuông)" if k == 0 else ""))
    c.text(500, 50, "Module MAX6675 (5 chân)", 12, "start", "text", True)
    mx = [("+3V3", "pad 3V3", "MAX6675 VCC"), ("GND", "pad GND", "MAX6675 GND"), ("GP45", "pad 45", "MAX6675 CS"),
          ("GP38", "pad 38", "MAX6675 SCK (chung dây GP38)"), ("GP39", "pad 39", "MAX6675 SO (chung dây GP39)")]
    for k, (net, lab, dest) in enumerate(mx):
        row(500, 78 + k * 26, net, lab, dest, False)
    c.text(12, 290, "Pad hàn dây của module ESP32-S3-Zero (chữ lụa = số chân ESP)", 12, "start", "text", True)
    dest = {"16": "GP16 -> Q2 (R6) kích relay K2", "17": "GP17 -> Q3 (R7) kích còi", "18": "GP18 -> D6.2 và phím Jog",
            "38": "GP38 -> R21 22k Que 1", "39": "GP39 -> R22 22k Que 2", "45": "GP45 (CS MAX6675)", "K": "chân K module sạc -> D6.1",
            "3V3": "nguồn 3.3 V (cấp MAX6675)", "GND": "mass (MAX6675)", "14": "GP14 -> màn hình SCL", "15": "GP15 -> màn hình SDA",
            "40": "GP40 -> màn hình DC", "41": "GP41 -> màn hình CS", "42": "GP42 -> màn hình RST"}
    for i, (net, lab) in enumerate(WIRE_LIST):
        assert nl["W%d" % (i + 1)]["nets"]["1"] == net
        col, rr = i // 7, i % 7
        row(12 + col * 488, 318 + rr * 26, net, "pad %s" % lab, dest[lab], False)
    c.text(12, 530, "Pad 14, 15, 16 hàn ở mặt trên module; pad 17, 18, 38-42, 45 hàn ở mặt đáy module. Luồn dây qua lỗ Ø1.5 (ghi DAY) rồi hàn vào pad.", 11, "start", "dim")
    c.text(12, 550, "J5 (pad Ø1.5): hàn dây 5V từ mạch boost. J1 (B+), J2 (B-): hàn dây pin. P1-P3: cọc que đo. J3, J4 (S+, S-): còi.", 11, "start", "dim")
    return c
SCHEMATIC = [
    ("volt", "1. Ngõ vào Volt / Scope ±50 V và mốc Vref", block_volt),
    ("lc", "2. Mạch dao động đo điện cảm (U1B + K2)", block_lc_final),
    ("matrix", "3. Ma trận que đo: R, C, Diode, BJT/FET", block_matrix),
    ("drive", "4. Relay K1, K2 và còi", block_drive),
    ("misc", "5. Đo pin VBAT và phím Jog", block_misc),
    ("esp", "6. ESP32-S3-Zero: nối chân theo code", block_esp),
    ("wires", "7. Pad hàn dây rời: màn hình, MAX6675 và các chân còn lại của module", block_wires),
]

def build_all():
    out = []
    for bid, title, fn in SCHEMATIC:
        out.append((bid, title, fn()))
    return out

if __name__ == "__main__":
    import sys, os
    os.makedirs("out/sch", exist_ok=True)
    for bid, title, cv in build_all():
        cv.png("out/sch/%s.png" % bid, 1.6)
        open("out/sch/%s.svg" % bid, "w", encoding="utf-8").write(cv.svg())
        print("ok", bid)


