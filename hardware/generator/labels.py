# -*- coding: utf-8 -*-
"""Nhan silk: kich thuoc chu, hop bao quanh chu, tim cho trong de dat nhan."""
import math

TXT = 0.8          # chieu cao chu (mm)
TH = 0.15          # nét chu (mm)
ADV = 0.85         # be rong moi ky tu / chieu cao chu (xap xi font KiCad)

def text_wh(txt, size=TXT):
    return (len(txt) * size * ADV + 0.2, size + 0.2)

def label_box_below(ref, tb, gap=0.15):
    """Hop nhan dat ngay duoi hop pad tb=(x0,y0,x1,y1) cua linh kien (chu luon nam ngang)."""
    w, h = text_wh(ref)
    cx = (tb[0] + tb[2]) / 2
    y0 = tb[3] + gap
    return (cx - w / 2, y0, cx + w / 2, y0 + h)

def box_center(b):
    return ((b[0] + b[2]) / 2, (b[1] + b[3]) / 2)

def overlap(a, b, m=0.0):
    return not (a[2] + m <= b[0] or b[2] + m <= a[0] or a[3] + m <= b[1] or b[3] + m <= a[1])

def pad_box_of(p, m=0.0):
    return (p["x"] - p["w"] / 2 - m, p["y"] - p["h"] / 2 - m, p["x"] + p["w"] / 2 + m, p["y"] + p["h"] / 2 + m)

class Placer:
    """Tim vi tri nhan khong de len pad / lo / nhan khac / via, trong vien PCB."""
    def __init__(self, obstacles, sd_fn):
        self.obs = list(obstacles)       # cac hop (x0,y0,x1,y1)
        self.sd = sd_fn
        self.placed = []

    def ok(self, b):
        for (cx, cy) in ((b[0], b[1]), (b[2], b[1]), (b[0], b[3]), (b[2], b[3])):
            if float(self.sd(cx, cy)) < 0.45:
                return False
        for o in self.obs:
            if overlap(b, o, 0.05): return False
        for o in self.placed:
            if overlap(b, o, 0.1): return False
        return True

    def place(self, txt, anchor_box, prefer=("below", "above", "right", "left"), size=TXT, maxd=4.0):
        """anchor_box: hop cua vat can dat nhan canh no. Tra ve (cx, cy) tam chu hoac None."""
        w, h = text_wh(txt, size)
        ax, ay = box_center(anchor_box)
        hw, hh = (anchor_box[2] - anchor_box[0]) / 2, (anchor_box[3] - anchor_box[1]) / 2
        step = 0.15
        d = 0.15
        while d <= maxd:
            cands = []
            for side in prefer:
                if side == "below":
                    for dx in (0, -0.6, 0.6, -1.2, 1.2, -2.0, 2.0):
                        cands.append((ax + dx, ay + hh + d + h / 2))
                elif side == "above":
                    for dx in (0, -0.6, 0.6, -1.2, 1.2, -2.0, 2.0):
                        cands.append((ax + dx, ay - hh - d - h / 2))
                elif side == "right":
                    for dy in (0, -0.6, 0.6, -1.2, 1.2):
                        cands.append((ax + hw + d + w / 2, ay + dy))
                elif side == "left":
                    for dy in (0, -0.6, 0.6, -1.2, 1.2):
                        cands.append((ax - hw - d - w / 2, ay + dy))
            for (cx, cy) in cands:
                b = (cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2)
                if self.ok(b):
                    self.placed.append(b)
                    return (cx, cy)
            d += step
        return None
