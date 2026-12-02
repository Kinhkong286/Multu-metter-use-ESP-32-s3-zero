# -*- coding: utf-8 -*-
import math
import design as D

def build_pads(parts):
    """Tra ve danh sach pad tuyet doi: dict(ref,num,x,y,w,h,shape,drill,layers,net)."""
    out = []
    for p in parts:
        fp = D.FP[p["kind"]]
        for pd in fp["pads"]:
            lx, ly = pd["x"], pd["y"]
            if p["side"] == "B":
                lx = -lx
            rx, ry = D.rot(lx, ly, p["rot"])
            w, h = pd["w"], pd["h"]
            if int(p["rot"]) % 180 == 90:
                w, h = h, w
            if pd["drill"]:
                layers = ("F", "B")
            else:
                layers = (p["side"],)
            out.append(dict(ref=p["ref"], num=pd["num"], x=p["x"] + rx, y=p["y"] + ry, w=w, h=h, shape=pd["shape"], drill=pd["drill"],
                            layers=layers, net=p["nets"].get(pd["num"], ""), npth=pd.get("npth", False)))
    return out

def pad_box(pd):
    return (pd["x"] - pd["w"] / 2, pd["y"] - pd["h"] / 2, pd["x"] + pd["w"] / 2, pd["y"] + pd["h"] / 2)

def dist_pt_pad(px, py, pd):
    """Khoang cach tu diem den bien pad (am neu trong pad)."""
    if pd["shape"] == "circle":
        return math.hypot(px - pd["x"], py - pd["y"]) - pd["w"] / 2
    dx = abs(px - pd["x"]) - pd["w"] / 2
    dy = abs(py - pd["y"]) - pd["h"] / 2
    if dx > 0 and dy > 0:
        return math.hypot(dx, dy)
    return max(dx, dy)
