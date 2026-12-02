# -*- coding: utf-8 -*-
"""Router luoi 2 lop (A*), duong 8 huong, via. Quy tac: track 0.2, clearance 0.15, via 0.6/0.3."""
import math, heapq, json, sys, time, random
import numpy as np
import design as D, core

G = 0.1
TRACK = 0.2
CLR = 0.15
VIA_D, VIA_DR = 0.6, 0.3
EDGE = 0.3           # dong - mep mach
MARG = 0.05
OFF = D.R_BOARD + 1.0
N = int(round(2 * OFF / G)) + 1

D_T_PAD = CLR + TRACK / 2 + MARG
D_T_SEG = CLR + TRACK + MARG
D_T_VIA = CLR + TRACK / 2 + VIA_D / 2 + MARG
D_V_PAD = CLR + VIA_D / 2 + MARG
D_V_SEG = CLR + TRACK / 2 + VIA_D / 2 + MARG
D_V_VIA = CLR + VIA_D + MARG
LAY = {"F": 0, "B": 1}

def cell(x, y):
    return int(round((x + OFF) / G)), int(round((y + OFF) / G))
def xy(i, j):
    return i * G - OFF, j * G - OFF

def window(x0, y0, x1, y1):
    i0, j0 = cell(x0, y0); i1, j1 = cell(x1, y1)
    return max(i0, 0), max(j0, 0), min(i1, N - 1), min(j1, N - 1)

def rast_pad(pd, d):
    i0, j0, i1, j1 = window(pd["x"] - pd["w"] / 2 - d - G, pd["y"] - pd["h"] / 2 - d - G, pd["x"] + pd["w"] / 2 + d + G, pd["y"] + pd["h"] / 2 + d + G)
    ii, jj = np.meshgrid(np.arange(i0, i1 + 1), np.arange(j0, j1 + 1), indexing="ij")
    px, py = ii * G - OFF, jj * G - OFF
    if pd["shape"] == "circle":
        dist = np.hypot(px - pd["x"], py - pd["y"]) - pd["w"] / 2
    else:
        dx = np.abs(px - pd["x"]) - pd["w"] / 2; dy = np.abs(py - pd["y"]) - pd["h"] / 2
        dist = np.where((dx > 0) & (dy > 0), np.hypot(dx, dy), np.maximum(dx, dy))
    m = dist < d
    return ii[m], jj[m]

def rast_seg(x1, y1, x2, y2, d):
    i0, j0, i1, j1 = window(min(x1, x2) - d - G, min(y1, y2) - d - G, max(x1, x2) + d + G, max(y1, y2) + d + G)
    ii, jj = np.meshgrid(np.arange(i0, i1 + 1), np.arange(j0, j1 + 1), indexing="ij")
    px, py = ii * G - OFF, jj * G - OFF
    vx, vy = x2 - x1, y2 - y1
    L2 = vx * vx + vy * vy
    t = np.zeros_like(px) if L2 == 0 else np.clip(((px - x1) * vx + (py - y1) * vy) / L2, 0, 1)
    dist = np.hypot(px - (x1 + t * vx), py - (y1 + t * vy))
    m = dist < d
    return ii[m], jj[m]

# ---- ban do co dinh (mep mach)
_ii, _jj = np.meshgrid(np.arange(N), np.arange(N), indexing="ij")
_r = np.hypot(_ii * G - OFF, _jj * G - OFF)
EDGE_T = _r > D.R_BOARD - EDGE - TRACK / 2 - MARG
EDGE_V = _r > D.R_BOARD - EDGE - VIA_D / 2 - MARG

class Router:
    def __init__(self, parts):
        self.pads = core.build_pads(parts)
        self.nets = {}
        for p in self.pads:
            if p["net"]:
                self.nets.setdefault(p["net"], []).append(p)
        self.reset()

    def reset(self):
        self.ct = np.zeros((2, N, N), dtype=np.int16)      # chan tam track
        self.cv = np.zeros((N, N), dtype=np.int16)         # chan tam via
        self.items = {n: [] for n in self.nets}            # (kind, args) da dat
        self.tracks = {n: [] for n in self.nets}
        self.vias = {n: [] for n in self.nets}
        for p in self.pads:
            if not p["net"]:
                self._add_pad(p, None)
        for n, ps in self.nets.items():
            for p in ps:
                self._add_pad(p, n)
        self.done = set()

    def _pad_cells(self, p, dt, dv):
        res = []
        for l in p["layers"]:
            ii, jj = rast_pad(p, dt)
            res.append((l, ii, jj))
        iv, jv = rast_pad(p, dv)
        return res, (iv, jv)

    def _add_pad(self, p, net):
        lt, v = self._pad_cells(p, D_T_PAD, D_V_PAD)
        for l, ii, jj in lt:
            np.add.at(self.ct[LAY[l]], (ii, jj), 1)
        np.add.at(self.cv, v, 1)
        if net: self.items[net].append(("pad", p))

    def own_arrays(self, net):
        ot = np.zeros((2, N, N), dtype=np.int16); ov = np.zeros((N, N), dtype=np.int16)
        for kind, a in self.items[net]:
            if kind == "pad":
                lt, v = self._pad_cells(a, D_T_PAD, D_V_PAD)
                for l, ii, jj in lt: np.add.at(ot[LAY[l]], (ii, jj), 1)
                np.add.at(ov, v, 1)
            elif kind == "seg":
                l, x1, y1, x2, y2 = a
                ii, jj = rast_seg(x1, y1, x2, y2, D_T_SEG); np.add.at(ot[LAY[l]], (ii, jj), 1)
                iv, jv = rast_seg(x1, y1, x2, y2, D_V_SEG); np.add.at(ov, (iv, jv), 1)
            elif kind == "via":
                x, y = a
                ii, jj = rast_seg(x, y, x, y, D_T_VIA)
                for l in (0, 1): np.add.at(ot[l], (ii, jj), 1)
                iv, jv = rast_seg(x, y, x, y, D_V_VIA); np.add.at(ov, (iv, jv), 1)
        return ot, ov

    def _commit_seg(self, net, l, x1, y1, x2, y2):
        ii, jj = rast_seg(x1, y1, x2, y2, D_T_SEG); np.add.at(self.ct[LAY[l]], (ii, jj), 1)
        iv, jv = rast_seg(x1, y1, x2, y2, D_V_SEG); np.add.at(self.cv, (iv, jv), 1)
        self.items[net].append(("seg", (l, x1, y1, x2, y2)))
        self.tracks[net].append(dict(layer=l, x1=x1, y1=y1, x2=x2, y2=y2, w=TRACK, net=net))

    def _commit_via(self, net, x, y):
        ii, jj = rast_seg(x, y, x, y, D_T_VIA)
        for l in (0, 1): np.add.at(self.ct[l], (ii, jj), 1)
        iv, jv = rast_seg(x, y, x, y, D_V_VIA); np.add.at(self.cv, (iv, jv), 1)
        self.items[net].append(("via", (x, y)))
        self.vias[net].append(dict(x=x, y=y, net=net))

    def pad_cells_set(self, p):
        s = set()
        ii, jj = rast_pad(p, 0.0)
        # cells strictly inside pad
        i0, j0, i1, j1 = window(p["x"] - p["w"] / 2, p["y"] - p["h"] / 2, p["x"] + p["w"] / 2, p["y"] + p["h"] / 2)
        for l in p["layers"]:
            for i in range(i0, i1 + 1):
                for j in range(j0, j1 + 1):
                    x, y = xy(i, j)
                    if core.dist_pt_pad(x, y, p) <= 0.0:
                        s.add((LAY[l], i, j))
        if not s:
            i, j = cell(p["x"], p["y"])
            for l in p["layers"]: s.add((LAY[l], i, j))
        return s

    def route_net(self, net, maxexp=900000):
        pads = self.nets[net]
        if len(pads) < 2: return True
        ot, ov = self.own_arrays(net)
        groups = [self.pad_cells_set(p) for p in pads]
        # bat dau tu pad gan tam nhat
        order = sorted(range(len(pads)), key=lambda k: (pads[k]["x"], pads[k]["y"]))
        tree = set(groups[order[0]])
        remaining = [k for k in range(len(pads)) if k != order[0]]
        while remaining:
            # chon pad gan nhat voi cay (theo khoang cach tam)
            tx = [xy(c[1], c[2]) for c in list(tree)[:: max(1, len(tree) // 40)]]
            best = None
            for k in remaining:
                d = min(abs(pads[k]["x"] - a) + abs(pads[k]["y"] - b) for a, b in tx)
                if best is None or d < best[0]: best = (d, k)
            k = best[1]
            path = self.astar(net, tree, groups[k], ot, ov, maxexp)
            if path is None:
                return False
            self.apply_path(net, path)
            ot, ov = self.own_arrays(net)
            tree |= set(path); tree |= groups[k]
            remaining.remove(k)
        return True

    def astar(self, net, sources, targets, ot, ov, maxexp):
        blk = (self.ct - ot) > 0
        blk[0] |= EDGE_T; blk[1] |= EDGE_T
        vblk = ((self.cv - ov) > 0) | EDGE_V
        # thong hang: o trong sources/targets luon duoc phep
        free = ~blk
        tg = targets
        tgl = list(tg)
        tmin_i = min(c[1] for c in tgl); tmax_i = max(c[1] for c in tgl)
        tmin_j = min(c[2] for c in tgl); tmax_j = max(c[2] for c in tgl)
        def h(i, j):
            dx = max(tmin_i - i, 0, i - tmax_i); dy = max(tmin_j - j, 0, j - tmax_j)
            return (max(dx, dy) + 0.414 * min(dx, dy))
        dist = {}
        pq = []
        for s in sources:
            dist[s] = 0.0
            heapq.heappush(pq, (h(s[1], s[2]), 0.0, s, None))
        prev = {}
        dirs = [(1, 0, 1.0), (-1, 0, 1.0), (0, 1, 1.0), (0, -1, 1.0), (1, 1, 1.414), (1, -1, 1.414), (-1, 1, 1.414), (-1, -1, 1.414)]
        exp = 0
        last_dir = {}
        while pq:
            f, g, node, par = heapq.heappop(pq)
            if g > dist.get(node, 1e18) + 1e-9: continue
            if node in tg:
                path = [node]
                while node in prev:
                    node = prev[node]; path.append(node)
                path.reverse()
                return path
            exp += 1
            if exp > maxexp: return None
            l, i, j = node
            for di, dj, c in dirs:
                ni, nj = i + di, j + dj
                if ni < 0 or nj < 0 or ni >= N or nj >= N: continue
                if blk[l, ni, nj] and (l, ni, nj) not in tg: continue
                if di and dj:
                    if blk[l, i + di, j] or blk[l, i, j + dj]:
                        if not ((l, i + di, j) in tg or (l, i, j + dj) in tg or (l, i + di, j) in sources or (l, i, j + dj) in sources):
                            continue
                nd = g + c
                # phat re huong
                pd = last_dir.get(node)
                if pd is not None and pd != (di, dj): nd += 0.25
                nn = (l, ni, nj)
                if nd < dist.get(nn, 1e18):
                    dist[nn] = nd; prev[nn] = node; last_dir[nn] = (di, dj)
                    heapq.heappush(pq, (nd + h(ni, nj), nd, nn, node))
            # via
            if not vblk[i, j]:
                nl = 1 - l
                nn = (nl, i, j)
                if not blk[nl, i, j] or nn in tg:
                    nd = g + 14.0
                    if nd < dist.get(nn, 1e18):
                        dist[nn] = nd; prev[nn] = node; last_dir[nn] = None
                        heapq.heappush(pq, (nd + h(i, j), nd, nn, node))
        return None

    def apply_path(self, net, path):
        # chuyen path thanh seg + via
        pts = [(n[0], xy(n[1], n[2])) for n in path]
        k = 0
        segs = []
        while k < len(pts) - 1:
            l0, (x0, y0) = pts[k]
            l1, (x1, y1) = pts[k + 1]
            if l0 != l1:
                self._commit_via(net, x0, y0)
            else:
                segs.append((l0, x0, y0, x1, y1))
            k += 1
        # gop doan thang cung huong
        merged = []
        for s in segs:
            if merged:
                m = merged[-1]
                if m[0] == s[0] and abs(m[3] - s[1]) < 1e-9 and abs(m[4] - s[2]) < 1e-9:
                    d1 = (m[3] - m[1], m[4] - m[2]); d2 = (s[3] - s[1], s[4] - s[2])
                    cr = d1[0] * d2[1] - d1[1] * d2[0]
                    dt = d1[0] * d2[0] + d1[1] * d2[1]
                    if abs(cr) < 1e-9 and dt > 0:
                        merged[-1] = (m[0], m[1], m[2], s[3], s[4]); continue
            merged.append(s)
        for l, x1, y1, x2, y2 in merged:
            if abs(x1 - x2) + abs(y1 - y2) > 1e-9:
                self._commit_seg(net, "FB"[LAY[l] if False else 0] if False else ("F" if l == 0 else "B"), x1, y1, x2, y2)

    def route_all(self, order, maxexp=900000):
        failed = []
        for n in order:
            t = time.time()
            ok = self.route_net(n, maxexp)
            print("  %-10s %s  %.1fs" % (n, "ok" if ok else "FAIL", time.time() - t), flush=True)
            if not ok: failed.append(n)
        return failed

    def all_tracks(self):
        return [t for n in self.tracks for t in self.tracks[n]]
    def all_vias(self):
        return [v for n in self.vias for v in self.vias[n]]
