# -*- coding: utf-8 -*-
import math
from PIL import Image, ImageDraw, ImageFont
import design as D, core

S = 36  # px / mm
def render(parts, tracks, vias, side, path, labels=True, ratsnest=None):
    """side 'F' (mat sau) hoac 'B' (mat man hinh, nhin lat guong khi xem tu sau -> ta ve nhu nhin tu mat B)."""
    W = int((2 * D.R_BOARD + 2) * S); Hh = int((D.TAIL_Y + D.R_BOARD + 2) * S)
    im = Image.new("RGB", (W, Hh), (18, 40, 28))
    dr = ImageDraw.Draw(im)
    def T(x, y):
        if side == "B":
            x = -x
        return ((x + D.R_BOARD + 1) * S, (y + D.R_BOARD + 1) * S)
    import numpy as np
    xs = (np.arange(W) / S - D.R_BOARD - 1); ys = (np.arange(Hh) / S - D.R_BOARD - 1)
    if side == "B": xs = -xs
    X, Y = np.meshgrid(xs, ys)
    sdm = D.sd_board(X, Y)
    arr = np.array(im); arr[sdm >= 0] = (24, 60, 40); arr[(sdm >= -0.08) & (sdm < 0.08)] = (230, 220, 120)
    im = Image.fromarray(arr); dr = ImageDraw.Draw(im)
    col = (210, 60, 60) if side == "F" else (60, 110, 230)
    for t in tracks:
        if t["layer"] != side: continue
        a, b = T(t["x1"], t["y1"]), T(t["x2"], t["y2"])
        dr.line([a, b], fill=col, width=max(1, int(t["w"] * S)))
        r = t["w"] * S / 2
        for p in (a, b): dr.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=col)
    pads = core.build_pads(parts)
    try:
        font = ImageFont.truetype("arial.ttf", 13)
    except Exception:
        font = ImageFont.load_default()
    for pd in pads:
        if side not in pd["layers"]: continue
        x, y = T(pd["x"], pd["y"])
        w, h = pd["w"] * S, pd["h"] * S
        fill = (205, 170, 60) if pd["drill"] else col
        if pd["shape"] == "circle":
            dr.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=fill)
        else:
            dr.rectangle([x - w / 2, y - h / 2, x + w / 2, y + h / 2], fill=fill)
        if pd["drill"]:
            r = pd["drill"] * S / 2
            dr.ellipse([x - r, y - r, x + r, y + r], fill=(10, 10, 10))
    for v in vias:
        x, y = T(v["x"], v["y"]); r = 0.3 * S
        dr.ellipse([x - r, y - r, x + r, y + r], fill=(180, 180, 180)); r2 = 0.15 * S
        dr.ellipse([x - r2, y - r2, x + r2, y + r2], fill=(10, 10, 10))
    if labels:
        for p in parts:
            if p["side"] != side: continue
            x, y = T(p["x"], p["y"])
            dr.text((x - 8, y - 6), p["ref"], fill=(255, 255, 255), font=font)
    im.save(path)
