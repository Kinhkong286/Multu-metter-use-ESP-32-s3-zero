# -*- coding: utf-8 -*-
import sys, json, time, pickle
import design as D, route, render, core

parts = D.load_layout()
R = route.Router(parts)
POWER = ["+3V3", "+5V", "GND"]
def span(n):
    ps = R.nets[n]
    xs = [p["x"] for p in ps]; ys = [p["y"] for p in ps]
    return (max(xs) - min(xs)) + (max(ys) - min(ys))
sig = sorted([n for n in R.nets if n not in POWER and len(R.nets[n]) >= 2], key=lambda n: (span(n)))
order = sig + [n for n in POWER if n in R.nets]
if len(sys.argv) > 1:
    pri = sys.argv[1].split(",")
    order = pri + [n for n in order if n not in pri]
print("nets:", len(order), flush=True)
t0 = time.time()
failed = R.route_all(order)
print("failed:", failed, "time %.1f" % (time.time() - t0))
pickle.dump((R.all_tracks(), R.all_vias(), failed), open("route_result.pkl", "wb"))
render.render(parts, R.all_tracks(), R.all_vias(), "F", "route_F.png")
render.render(parts, R.all_tracks(), R.all_vias(), "B", "route_B.png")
print("tracks", len(R.all_tracks()), "vias", len(R.all_vias()))
