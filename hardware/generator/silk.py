# -*- coding: utf-8 -*-
"""Tao toan bo chu silk: ten linh kien (R1, C1, D1, Q1...), ten chan ESP, ten pad man hinh, ten pad han day..."""
import design as D, core, labels as LB
from layout import LCD_PINS, WIRE_LIST

ESP_L = ["5V", "GND", "3V3", "1", "2", "3", "4", "5", "6"]
ESP_R = ["TX", "RX", "13", "12", "11", "10", "9", "8", "7"]
NUM_L = ["5V", "GND", "3V3", "GP1", "GP2", "GP3", "GP4", "GP5", "GP6"]
NUM_R = ["TX", "RX", "GP13", "GP12", "GP11", "GP10", "GP9", "GP8", "GP7"]

def build_silk(parts, tracks, vias):
    pads = core.build_pads(parts)
    byref = {}
    for p in pads:
        byref.setdefault(p["ref"], []).append(p)
    def bbox(ref):
        bs = [LB.pad_box_of(p) for p in byref[ref]]
        return (min(b[0] for b in bs), min(b[1] for b in bs), max(b[2] for b in bs), max(b[3] for b in bs))
    def padbox(ref, num):
        return LB.pad_box_of([q for q in byref[ref] if q["num"] == num][0])
    out = []
    for side, layer in (("B", "B.SilkS"), ("F", "F.SilkS")):
        obs = []
        for p in pads:
            if side in p["layers"] or p["drill"]:
                obs.append(LB.pad_box_of(p, 0.05))
        for v in vias:
            obs.append((v["x"] - 0.35, v["y"] - 0.35, v["x"] + 0.35, v["y"] + 0.35))
        pl = LB.Placer(obs, D.sd_board)
        def put(txt, anchor, prefer=("below", "above", "right", "left"), size=LB.TXT, maxd=4.0):
            c = pl.place(txt, anchor, prefer, size, maxd)
            if c is None:
                print("KHONG CO CHO CHO NHAN", side, txt)
                return
            out.append((txt, c[0], c[1], 0, size, layer))
        if side == "B":
            for p in parts:
                if p["side"] == "B":
                    put(p["ref"], bbox(p["ref"]))
        else:
            for nm, num in zip(ESP_L, NUM_L):
                put(nm, padbox("U2", "L_" + num), ("right",))
            for nm, num in zip(ESP_R, NUM_R):
                put(nm, padbox("U2", "R_" + num), ("left",))
            for ref, txt in (("K1", "K1"), ("K2", "K2"), ("SW1", "JOG")):
                put(txt, bbox(ref))
            for ref, txt in (("P1", "1"), ("P2", "2"), ("P3", "3"), ("J1", "B+"), ("J2", "B-"), ("J3", "S+"), ("J4", "S-"), ("J5", "5V")):
                put(txt, bbox(ref))
        # ten pad man hinh, ten pad han day, lo xo day: ca hai mat
        for i, (nm, _) in enumerate(LCD_PINS):
            put(nm, padbox("LCD1", str(i + 1)), ("below",))
        for i, (net, lab) in enumerate(WIRE_LIST):
            put(lab, bbox("W%d" % (i + 1)), ("below", "above"))
        put("DAY", bbox("H1"), ("left", "right", "below", "above"))
    return out
