# -*- coding: utf-8 -*-
"""Dat linh kien SMD mat man hinh bang simulated annealing (HPWL + chong chong lan)."""
import math, random, json, os, sys
import design as D, layout as L, core

random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 7)
HERE = os.path.dirname(os.path.abspath(__file__))

parts = []
D.PARTS.clear()
L.fixed(D.P)
fixed_parts = list(D.PARTS)
D.PARTS.clear()
fixed_pads = core.build_pads(fixed_parts)
th_boxes = [(pd["x"], pd["y"], pd["w"] / 2 + 0.45) for pd in fixed_pads if pd["drill"]]   # tron cam quanh TH pad
# luu cac pad tren B cua phan fixed (khong co: tat ca fixed SMD o F)

mov = []
for ref, val, kind, nets in L.SMD:
    mov.append(dict(ref=ref, value=val, kind=kind, side="B", x=0.0, y=0.0, rot=0, nets=nets))
byref = {m["ref"]: m for m in mov}

def rand_pos():
    while True:
        x, y = random.uniform(-17, 17), random.uniform(-17, 24)
        if float(D.sd_board(x, y)) > 2.5:
            return x, y

# vi tri ban dau: luoi deu
cells = [(x, y) for y in [v * 3.6 for v in range(-5, 8)] for x in [u * 4.4 for u in range(-4, 5)] if float(D.sd_board(x, y)) > 3.0]
random.shuffle(cells)
for m, c in zip(mov, cells):
    m["x"], m["y"] = c; m["rot"] = random.choice([0, 90])

weights = {"GND": 0.12, "+3V3": 0.25, "+5V": 0.25}
CLR = 0.32

def boxes_of(m):
    ps = core.build_pads([m])
    return [core.pad_box(p) for p in ps], ps

def total_box(bs):
    return (min(b[0] for b in bs), min(b[1] for b in bs), max(b[2] for b in bs), max(b[3] for b in bs))

import labels as LB
cache = {}
labelbox = {}
def update(m):
    bs, ps = boxes_of(m)
    tb = total_box(bs)
    lb = LB.label_box_below(m["ref"], tb)       # cho de san nhan silk ngay duoi linh kien
    labelbox[m["ref"]] = lb
    cache[m["ref"]] = (bs, ps, (min(tb[0], lb[0]), min(tb[1], lb[1]), max(tb[2], lb[2]), max(tb[3], lb[3])))
for m in mov: update(m)

def pair_pen(m, o):
    bs, ps, tb = cache[m["ref"]]
    ob, _, otb = cache[o["ref"]]
    if tb[2] + CLR < otb[0] or otb[2] + CLR < tb[0] or tb[3] + CLR < otb[1] or otb[3] + CLR < tb[1]:
        return 0.0
    ox = min(tb[2], otb[2]) - max(tb[0], otb[0]) + CLR
    oy = min(tb[3], otb[3]) - max(tb[1], otb[1]) + CLR
    return ox * oy if (ox > 0 and oy > 0) else 0.0

def fixed_pen(m):
    bs, ps, tb = cache[m["ref"]]
    pen = 0.0
    for p in ps:
        for (tx, ty, tr) in th_boxes:
            d = core.dist_pt_pad(tx, ty, p)
            if d < tr:
                pen += (tr - d) * 2.0 + 0.2
        d = float(D.sd_board(p["x"], p["y"])) - max(p["w"], p["h"]) / 2
        if d < 0.8:
            pen += (0.8 - d) * 3.0 + 0.3
    pb0 = total_box(bs)                               # courtyard = hop bao tat ca pad: khong cho pad xuyen lo nam trong
    for (tx, ty, tr) in th_boxes:
        qx = min(max(tx, pb0[0]), pb0[2]); qy = min(max(ty, pb0[1]), pb0[3])
        dd = math.hypot(tx - qx, ty - qy)
        if dd < tr - 0.45 + 0.3:
            pen += (tr - 0.15 - dd) * 2.0 + 0.2
    lb = labelbox[m["ref"]]
    for (cx, cy) in ((lb[0], lb[1]), (lb[2], lb[1]), (lb[0], lb[3]), (lb[2], lb[3])):
        d = float(D.sd_board(cx, cy))
        if d < 0.5:
            pen += (0.5 - d) * 3.0 + 0.3
    for (tx, ty, tr) in th_boxes:                     # nhan khong de len pad xuyen lo
        qx = min(max(tx, lb[0]), lb[2]); qy = min(max(ty, lb[1]), lb[3])
        dd = math.hypot(tx - qx, ty - qy)
        if dd < tr - 0.2:
            pen += (tr - 0.2 - dd) * 2.0 + 0.2
    return pen

def overlap_pen(m):
    return fixed_pen(m) + sum(pair_pen(m, o) for o in mov if o is not m)
base = {}
for pd in fixed_pads:
    if pd["net"]: base.setdefault(pd["net"], []).append((pd["x"], pd["y"]))

def hpwl():
    nets = {k: list(v) for k, v in base.items()}
    for m in mov:
        for p in cache[m["ref"]][1]:
            if p["net"]: nets.setdefault(p["net"], []).append((p["x"], p["y"]))
    tot = 0.0
    for n, pins in nets.items():
        if len(pins) < 2: continue
        xs = [q[0] for q in pins]; ys = [q[1] for q in pins]
        tot += weights.get(n, 1.0) * ((max(xs) - min(xs)) + (max(ys) - min(ys)))
    return tot

WO = 6.0
def total_overlap():
    return sum(fixed_pen(m) for m in mov) + sum(pair_pen(mov[i], mov[j]) for i in range(len(mov)) for j in range(i + 1, len(mov)))

cur_h = hpwl(); cur_o = total_overlap()
cur = cur_h + WO * cur_o
T0, T1, N = 3.0, 0.03, int(sys.argv[2]) if len(sys.argv) > 2 else 70000
best = (1e18, None)
for it in range(N):
    T = T0 * (T1 / T0) ** (it / N)
    m = random.choice(mov)
    o = None
    old = (m["x"], m["y"], m["rot"])
    r = random.random()
    pb = overlap_pen(m)
    if r < 0.6:
        s = 0.2 + 3.0 * (1 - it / N)
        m["x"] += random.gauss(0, s); m["y"] += random.gauss(0, s)
    elif r < 0.75:
        m["rot"] = (m["rot"] + random.choice([90, 180, 270])) % 360
    elif r < 0.95:
        o = random.choice(mov)
        if o is m: continue
        pb += overlap_pen(o) - pair_pen(m, o)
        m["x"], m["y"], o["x"], o["y"] = o["x"], o["y"], m["x"], m["y"]
        update(o)
    else:
        m["x"], m["y"] = rand_pos()
    update(m)
    pa = overlap_pen(m) + (overlap_pen(o) - pair_pen(m, o) if o else 0.0)
    nh = hpwl()
    new_o = cur_o + (pa - pb) / (1.0 if o is None else 1.0) * 0.5 * 2 / 2 * 2 / 2
    # delta overlap: cap o m tinh hai lan -> dung (pa-pb)/2 cho cap, chap nhan sai so nho
    new_o = cur_o + (pa - pb)
    new = nh + WO * new_o
    if new <= cur or random.random() < math.exp((cur - new) / T):
        cur, cur_h, cur_o = new, nh, new_o
        if cur < best[0] and new_o < 0.05:
            best = (cur, [(q["x"], q["y"], q["rot"]) for q in mov])
    else:
        if o is not None:
            o["x"], o["y"] = m["x"], m["y"]; update(o)
        m["x"], m["y"], m["rot"] = old
        update(m)
    if it % 10000 == 0: print(it, round(cur, 1), round(cur_h, 1), round(cur_o, 2), flush=True)

if best[1] is None:
    best = (cur, [(q["x"], q["y"], q["rot"]) for q in mov])
for m, b in zip(mov, best[1]):
    m["x"], m["y"], m["rot"] = b; update(m)
print("best", round(best[0], 1), "hpwl", round(hpwl(), 1), "overlap", round(total_overlap(), 3))
pos = {m["ref"]: [round(m["x"], 2), round(m["y"], 2), m["rot"]] for m in mov}
json.dump(pos, open(os.path.join(HERE, "smd_pos.json"), "w"), indent=0)




for m in mov:
    pp = overlap_pen(m)
    if pp > 0.01: print('OVL', m['ref'], round(pp, 2), round(fixed_pen(m), 2), [o['ref'] for o in mov if o is not m and pair_pen(m, o) > 0.01])
