# -*- coding: utf-8 -*-
import sys, os, pickle, json
import design as D, write_pcb

parts = D.load_layout()
tracks, vias, failed = pickle.load(open("route_result.pkl", "rb"))
out = sys.argv[1] if len(sys.argv) > 1 else "out/VOM_ESP32S3_Round.kicad_pcb"
os.makedirs(os.path.dirname(out), exist_ok=True)
txt = []
import math
from layout import WIRE_R, WIRE_PITCH, WIRE_LIST, silk_char
for i in range(len(WIRE_LIST)):
    th = (i - (len(WIRE_LIST) - 1) / 2) * WIRE_PITCH / WIRE_R
    txt.append((silk_char(i + 1), (WIRE_R - 1.5) * math.sin(th), (WIRE_R - 1.5) * math.cos(th), 0, 0.65))
txt += [("1", -10.0, -11.7, 0, 0.8), ("2", -12.6, -9.5, 0, 0.8), ("3", -14.7, -6.8, 0, 0.8),
        ("B+", 10.0, -11.7, 0, 0.8), ("B-", 12.6, -9.5, 0, 0.8),
        ("S+", 12.2, -6.9, 0, 0.8), ("S-", 14.1, -4.3, 0, 0.8),
        ("K1", 8.4, 8.0, 0, 0.8), ("K2", -13.2, 8.4, 0, 0.8),
        ("VOM-S3", 11.8, 8.6, 0, 0.8), ("v6.1", 11.8, 9.6, 0, 0.8)]
write_pcb.SILK_TEXT = txt
write_pcb.write(out, parts, tracks, vias)
pro = {
    "meta": {"filename": os.path.basename(out).replace(".kicad_pcb", ".kicad_pro"), "version": 3},
    "board": {"design_settings": {"rules": {
        "min_clearance": 0.15, "min_track_width": 0.15, "min_via_diameter": 0.5, "min_via_annular_width": 0.1,
        "min_through_hole_diameter": 0.3, "min_hole_clearance": 0.25, "min_hole_to_hole": 0.25, "min_copper_edge_clearance": 0.3,
        "min_silk_clearance": 0.0, "min_text_height": 0.65, "min_text_thickness": 0.12, "min_microvia_diameter": 0.2, "min_microvia_drill": 0.1,
        "min_resolved_spokes": 2, "min_connection_width": 0.15, "min_groove_width": 0.0, "min_plated_hole_to_hole": 0.25},
        "rule_severities": {"lib_footprint_issues": "ignore", "lib_footprint_mismatch": "ignore"}}},
    "net_settings": {"classes": [{"name": "Default", "clearance": 0.15, "track_width": 0.2, "via_diameter": 0.6, "via_drill": 0.3,
                                  "diff_pair_gap": 0.25, "diff_pair_via_gap": 0.25, "diff_pair_width": 0.2, "microvia_diameter": 0.3,
                                  "microvia_drill": 0.1, "wire_width": 6, "bus_width": 12, "line_style": 0, "pcb_color": "rgba(0, 0, 0, 0.000)",
                                  "schematic_color": "rgba(0, 0, 0, 0.000)", "priority": 2147483647}],
                     "meta": {"version": 4}, "net_colors": None, "netclass_assignments": None, "netclass_patterns": []},
}
json.dump(pro, open(out.replace(".kicad_pcb", ".kicad_pro"), "w"), indent=2)
print("wrote", out, "failed:", failed)







