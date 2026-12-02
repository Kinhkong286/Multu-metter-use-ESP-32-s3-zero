# -*- coding: utf-8 -*-
import uuid, math, json, os
import design as D, core

def U():
    return str(uuid.uuid4())

def f(v):
    s = ("%.4f" % v).rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s

HEADER = '''(kicad_pcb
	(version 20260206)
	(generator "pcbnew")
	(generator_version "10.0")
	(general
		(thickness 1.6)
		(legacy_teardrops no)
	)
	(paper "A4")
	(layers
		(0 "F.Cu" signal)
		(2 "B.Cu" signal)
		(9 "F.Adhes" user "F.Adhesive")
		(11 "B.Adhes" user "B.Adhesive")
		(13 "F.Paste" user)
		(15 "B.Paste" user)
		(5 "F.SilkS" user "F.Silkscreen")
		(7 "B.SilkS" user "B.Silkscreen")
		(1 "F.Mask" user)
		(3 "B.Mask" user)
		(17 "Dwgs.User" user "User.Drawings")
		(19 "Cmts.User" user "User.Comments")
		(25 "Edge.Cuts" user)
		(27 "Margin" user)
		(31 "F.CrtYd" user "F.Courtyard")
		(29 "B.CrtYd" user "B.Courtyard")
		(35 "F.Fab" user)
		(33 "B.Fab" user)
	)
	(setup
		(pad_to_mask_clearance 0.05)
		(allow_soldermask_bridges_in_footprints no)
		(tenting
			(front yes)
			(back yes)
		)
		(covering
			(front no)
			(back no)
		)
		(plugging
			(front no)
			(back no)
		)
		(capping no)
		(filling no)
		(pcbplotparams
			(layerselection 0x00000000_00000000_55555555_5755f5ff)
			(plot_on_all_layers_selection 0x00000000_00000000_00000000_00000000)
			(disableapertmacros no)
			(usegerberextensions no)
			(usegerberattributes yes)
			(usegerberadvancedattributes yes)
			(creategerberjobfile yes)
			(dashed_line_dash_ratio 12)
			(dashed_line_gap_ratio 3)
			(svgprecision 4)
			(plotframeref no)
			(mode 1)
			(useauxorigin no)
			(pdf_front_fp_property_popups yes)
			(pdf_back_fp_property_popups yes)
			(pdf_metadata yes)
			(pdf_single_document no)
			(dxfpolygonmode yes)
			(dxfimperialunits yes)
			(dxfusepcbnewfont yes)
			(psnegative no)
			(psa4output no)
			(plot_black_and_white yes)
			(sketchpadsonfab no)
			(plotpadnumbers no)
			(hidednponfab no)
			(sketchdnponfab yes)
			(crossoutdnponfab yes)
			(subtractmaskfromsilk no)
			(outputformat 1)
			(mirror no)
			(drillshape 0)
			(scaleselection 1)
			(outputdirectory "gerber/")
		)
	)
'''

def local_pad(part, pd):
    """Toa do cuc bo (khong xoay) cua pad: lay tu dinh nghia footprint, doi guong neu o mat B."""
    for d in D.FP[part["kind"]]["pads"]:
        if d["num"] == pd["num"]:
            x = -d["x"] if part["side"] == "B" else d["x"]
            return x, d["y"], d["w"], d["h"]
    raise KeyError(pd["num"])

def pad_str(pd, part):
    lx, ly, w, h = local_pad(part, pd)
    ang = int(part["rot"]) % 360
    at = "(at %s %s%s)" % (f(lx), f(ly), (" %d" % ang) if ang else "")
    net = ('\n\t\t\t(net "%s")' % pd["net"]) if pd["net"] else ""
    if pd.get("npth"):
        return ('\t\t(pad "" np_thru_hole circle\n\t\t\t%s\n\t\t\t(size %s %s)\n\t\t\t(drill %s)\n\t\t\t(layers "*.Cu" "*.Mask")\n\t\t\t(uuid "%s")\n\t\t)'
                % (at, f(w), f(h), f(pd["drill"]), U()))
    if pd["drill"]:
        shape = "circle" if pd["shape"] == "circle" else ("rect" if pd["shape"] == "rect" else "roundrect")
        return ('\t\t(pad "%s" thru_hole %s\n\t\t\t%s\n\t\t\t(size %s %s)\n\t\t\t(drill %s)\n\t\t\t(layers "*.Cu" "*.Mask")\n\t\t\t(remove_unused_layers no)%s\n\t\t\t(uuid "%s")\n\t\t)'
                % (pd["num"], shape, at, f(w), f(h), f(pd["drill"]), net, U()))
    L = part["side"]
    layers = '"%s.Cu" "%s.Mask" "%s.Paste"' % (L, L, L)
    if pd["shape"] == "rect":
        return ('\t\t(pad "%s" smd rect\n\t\t\t%s\n\t\t\t(size %s %s)\n\t\t\t(layers %s)%s\n\t\t\t(uuid "%s")\n\t\t)'
                % (pd["num"], at, f(w), f(h), layers, net, U()))
    return ('\t\t(pad "%s" smd roundrect\n\t\t\t%s\n\t\t\t(size %s %s)\n\t\t\t(layers %s)\n\t\t\t(roundrect_rratio 0.25)%s\n\t\t\t(uuid "%s")\n\t\t)'
            % (pd["num"], at, f(w), f(h), layers, net, U()))

def line(layer, x1, y1, x2, y2, w, part=None):
    return ('\t\t(fp_line\n\t\t\t(start %s %s)\n\t\t\t(end %s %s)\n\t\t\t(stroke\n\t\t\t\t(width %s)\n\t\t\t\t(type solid)\n\t\t\t)\n\t\t\t(layer "%s")\n\t\t\t(uuid "%s")\n\t\t)'
            % (f(x1), f(y1), f(x2), f(y2), f(w), layer, U()))

def footprint(part, pads, silk=None):
    side = part["side"]
    cu = side + ".Cu"
    fab = side + ".Fab"
    mir = "\n\t\t\t\t(justify mirror)" if side == "B" else ""
    ang = int(part["rot"]) % 360
    s = '\t(footprint "VOM:%s"\n\t\t(layer "%s")\n\t\t(uuid "%s")\n\t\t(at %s %s%s)\n' % (D.FP[part["kind"]]["desc"].replace(" ", "_"), cu, U(), f(D.CX + part["x"]), f(D.CY + part["y"]), (" %d" % ang) if ang else "")
    s += '\t\t(descr "%s")\n' % part.get("desc", "")
    s += '\t\t(property "Reference" "%s"\n\t\t\t(at 0 0 %d)\n\t\t\t(layer "%s")\n\t\t\t(uuid "%s")\n\t\t\t(effects\n\t\t\t\t(font\n\t\t\t\t\t(size 0.6 0.6)\n\t\t\t\t\t(thickness 0.1)\n\t\t\t\t)%s\n\t\t\t)\n\t\t)\n' % (part["ref"], ang, fab, U(), mir)
    s += '\t\t(property "Value" "%s"\n\t\t\t(at 0 1 %d)\n\t\t\t(layer "%s")\n\t\t\t(hide yes)\n\t\t\t(uuid "%s")\n\t\t\t(effects\n\t\t\t\t(font\n\t\t\t\t\t(size 0.6 0.6)\n\t\t\t\t\t(thickness 0.1)\n\t\t\t\t)%s\n\t\t\t)\n\t\t)\n' % (part["value"], ang, fab, U(), mir)
    s += '\t\t(attr %s)\n' % ("smd" if D.PART_ATTR[part["kind"]] == "smd" else "through_hole")
    lp = [local_pad(part, p) for p in pads]
    xs0 = min(x - w / 2 for x, y, w, h in lp) - 0.12
    xs1 = max(x + w / 2 for x, y, w, h in lp) + 0.12
    ys0 = min(y - h / 2 for x, y, w, h in lp) - 0.12
    ys1 = max(y + h / 2 for x, y, w, h in lp) + 0.12
    cy = side + ".CrtYd"
    if part["kind"] not in ("WIRE", "HOLE15", "PAD15"):   # pad day roi nam sat nhau: khong ve courtyard
        s += ('\t\t(fp_rect\n\t\t\t(start %s %s)\n\t\t\t(end %s %s)\n\t\t\t(stroke\n\t\t\t\t(width 0.05)\n\t\t\t\t(type solid)\n\t\t\t)\n\t\t\t(fill no)\n\t\t\t(layer "%s")\n\t\t\t(uuid "%s")\n\t\t)\n'
              % (f(xs0), f(ys0), f(xs1), f(ys1), cy, U()))
    if silk:
        for (a, b, c, d_) in silk:
            p1 = D.rot(a - part["x"], b - part["y"], -ang)
            p2 = D.rot(c - part["x"], d_ - part["y"], -ang)
            s += line(side + ".SilkS", p1[0], p1[1], p2[0], p2[1], 0.15) + "\n"
    for pd in pads:
        s += pad_str(pd, part) + "\n"
    s += "\t)\n"
    return s
def rect_lines(cx, cy, w, h):
    x0, x1, y0, y1 = cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2
    return [(x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)]

def gr_text(txt, x, y, size=0.9, layer="F.SilkS", ang=0, mirror=False, th=0.15):
    mir = "\n\t\t\t(justify mirror)" if mirror else ""
    return ('\t(gr_text "%s"\n\t\t(at %s %s %s)\n\t\t(layer "%s")\n\t\t(uuid "%s")\n\t\t(effects\n\t\t\t(font\n\t\t\t\t(size %s %s)\n\t\t\t\t(thickness %s)\n\t\t\t)%s\n\t\t)\n\t)\n'
            % (txt, f(D.CX + x), f(D.CY + y), f(ang), layer, U(), f(size), f(size), f(th), mir))

def write(path, parts, tracks, vias, labels=True):
    pads_all = core.build_pads(parts)
    out = HEADER
    stroke = '(stroke\n\t\t\t(width 0.1)\n\t\t\t(type default)\n\t\t)'
    for sg in D.outline_segments():
        if sg[0] == "line":
            (x1, y1), (x2, y2) = sg[1], sg[2]
            out += ('\t(gr_line\n\t\t(start %s %s)\n\t\t(end %s %s)\n\t\t%s\n\t\t(layer "Edge.Cuts")\n\t\t(uuid "%s")\n\t)\n'
                    % (f(D.CX + x1), f(D.CY + y1), f(D.CX + x2), f(D.CY + y2), stroke, U()))
        else:
            (x1, y1), (xm, ym), (x2, y2) = sg[1], sg[2], sg[3]
            out += ('\t(gr_arc\n\t\t(start %s %s)\n\t\t(mid %s %s)\n\t\t(end %s %s)\n\t\t%s\n\t\t(layer "Edge.Cuts")\n\t\t(uuid "%s")\n\t)\n'
                    % (f(D.CX + x1), f(D.CY + y1), f(D.CX + xm), f(D.CY + ym), f(D.CX + x2), f(D.CY + y2), stroke, U()))
    for p in parts:
        ps = [q for q in pads_all if q["ref"] == p["ref"]]
        silk = []
        if p["kind"] == "ESP":
            silk = rect_lines(p["x"], -4.85, 17.5, 23.5)
        out += footprint(p, ps, silk)
    for t in tracks:
        out += ('\t(segment\n\t\t(start %s %s)\n\t\t(end %s %s)\n\t\t(width %s)\n\t\t(layer "%s.Cu")\n\t\t(net "%s")\n\t\t(uuid "%s")\n\t)\n'
                % (f(D.CX + t["x1"]), f(D.CY + t["y1"]), f(D.CX + t["x2"]), f(D.CY + t["y2"]), f(t["w"]), t["layer"], t["net"], U()))
    for v in vias:
        out += ('\t(via\n\t\t(at %s %s)\n\t\t(size 0.6)\n\t\t(drill 0.3)\n\t\t(layers "F.Cu" "B.Cu")\n\t\t(net "%s")\n\t\t(uuid "%s")\n\t)\n'
                % (f(D.CX + v["x"]), f(D.CY + v["y"]), v["net"], U()))
    if labels:
        for t in SILK_TEXT:
            txt, x, y, ang = t[:4]
            size = t[4] if len(t) > 4 else 0.9
            layer = t[5] if len(t) > 5 else "F.SilkS"
            out += gr_text(txt, x, y, size, layer, ang, mirror=(layer == "B.SilkS"), th=0.15 if size < 1.0 else 0.18)
    out += ")\n"
    open(path, "w", encoding="utf-8").write(out)

SILK_TEXT = []





