# -*- coding: utf-8 -*-
import csv, os, shutil, zipfile, glob, re
DEST = r"C:\Users\An\OneDrive\Documents\VOM_ESP32S3_v5_7\hardware"
os.makedirs(DEST, exist_ok=True)
for sub in ("gerber", "images", "generator"):
    os.makedirs(os.path.join(DEST, sub), exist_ok=True)

# ---- BOM / CPL (chi SMD mat man hinh)
rows = [r for r in csv.DictReader(open("out/pos.csv", encoding="utf-8")) if r["Side"] == "bottom"]   # chi SMD mat man hinh (jog han tay)
def num(r): return int(re.search(r"\d+", r).group())
groups = {}
for r in rows:
    groups.setdefault((r["Val"], r["Package"]), []).append(r["Ref"])
with open(os.path.join(DEST, "BOM_JLCPCB.csv"), "w", newline="", encoding="utf-8-sig") as f:
    w = csv.writer(f); w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
    for (val, pkg), refs in sorted(groups.items(), key=lambda kv: (re.match(r"[A-Z]+", kv[1][0]).group(), num(kv[1][0]))):
        refs.sort(key=num); w.writerow([val, ",".join(refs), pkg, ""])
with open(os.path.join(DEST, "CPL_JLCPCB.csv"), "w", newline="", encoding="utf-8-sig") as f:
    w = csv.writer(f); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
    for r in sorted(rows, key=lambda r: (re.match(r"[A-Z]+", r["Ref"]).group(), num(r["Ref"]))):
        w.writerow([r["Ref"], r["PosX"] + "mm", r["PosY"] + "mm", "Bottom" if r["Side"] == "bottom" else "Top", r["Rot"]])

# ---- gerber zip
zp = os.path.join(DEST, "VOM_ESP32S3_Round_gerber.zip")
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(glob.glob("out/gerber/*")):
        if p.endswith("-drl_map.gbr"): continue
        z.write(p, os.path.basename(p))
for p in glob.glob("out/gerber/*"):
    if not p.endswith("-drl_map.gbr"): shutil.copy(p, os.path.join(DEST, "gerber"))

# ---- file khac
for s, d in [("out/VOM_ESP32S3_Round.kicad_pcb", ""), ("out/VOM_ESP32S3_Round.kicad_pro", ""), ("out/VOM_Schematic.html", ""),
             ("out/VOM_Tai_Lieu_Ky_Thuat.docx", ""), ("out/drc.rpt", ""),
             ("out/r_top.png", "images/PCB_mat_sau.png"), ("out/r_bot.png", "images/PCB_mat_man_hinh.png")]:
    shutil.copy(s, os.path.join(DEST, d) if d else DEST) if not d else shutil.copy(s, os.path.join(DEST, d))
for p in glob.glob("out/sch/*.png"):
    shutil.copy(p, os.path.join(DEST, "images", "sodo_" + os.path.basename(p)))
for p in ["design.py", "layout.py", "core.py", "place.py", "route.py", "main_route.py", "render.py", "write_pcb.py", "build.py",
          "draw.py", "schem.py", "docs_data.py", "make_html.py", "make_docx.py", "package.py", "labels.py", "silk.py", "smd_pos.json"]:
    shutil.copy(p, os.path.join(DEST, "generator"))
print("done")
