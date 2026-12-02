# -*- coding: utf-8 -*-
"""Bo ve so do 2D: xuat SVG (HTML) va PNG (Word) tu cung mot danh sach lenh."""
import html
from PIL import Image, ImageDraw, ImageFont

FONT = r"C:\Windows\Fonts\arial.ttf"
FONTB = r"C:\Windows\Fonts\arialbd.ttf"
LIGHT = dict(bg=(255, 255, 255), wire=(30, 90, 170), sym=(40, 40, 40), text=(20, 20, 20), net=(160, 60, 20), dim=(120, 120, 120), fill=(245, 245, 235), pin=(200, 40, 40))

class Canvas:
    def __init__(self, w, h, title=""):
        self.w, self.h, self.title = w, h, title
        self.items = []

    # ---- primitives
    def line(self, pts, kind="wire", net=None, width=2.0, dash=False):
        self.items.append(("line", pts, kind, net, width, dash))
    def rect(self, x, y, w, h, kind="sym", fill=False, rx=0, net=None):
        self.items.append(("rect", x, y, w, h, kind, fill, rx, net))
    def circle(self, x, y, r, kind="sym", fill=False, net=None):
        self.items.append(("circle", x, y, r, kind, fill, net))
    def poly(self, pts, kind="sym", fill=False):
        self.items.append(("poly", pts, kind, fill))
    def text(self, x, y, s, size=12, anchor="start", kind="text", bold=False, net=None, ref=None):
        self.items.append(("text", x, y, s, size, anchor, kind, bold, net, ref))
    def dot(self, x, y, net=None):
        self.circle(x, y, 3.2, "wire", True, net)

    # ---- SVG
    def svg(self):
        o = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" class="sch" role="img" aria-label="%s">' % (self.w, self.h, html.escape(self.title))]
        for it in self.items:
            k = it[0]
            if k == "line":
                _, pts, kind, net, width, dash = it
                p = " ".join("%.1f,%.1f" % q for q in pts)
                o.append('<polyline points="%s" class="%s%s" stroke-width="%s"%s%s/>' % (p, kind, " nd" if net else "", width, ' stroke-dasharray="5 4"' if dash else "", (' data-net="%s"' % html.escape(net)) if net else ""))
            elif k == "rect":
                _, x, y, w, h, kind, fill, rx, net = it
                o.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="%s" class="%s%s"%s/>' % (x, y, w, h, rx, kind, " fillbox" if fill else " nofill", (' data-net="%s"' % html.escape(net)) if net else ""))
            elif k == "circle":
                _, x, y, r, kind, fill, net = it
                o.append('<circle cx="%.1f" cy="%.1f" r="%.1f" class="%s%s"%s/>' % (x, y, r, kind, " fillsolid" if fill else " nofill", (' data-net="%s"' % html.escape(net)) if net else ""))
            elif k == "poly":
                _, pts, kind, fill = it
                p = " ".join("%.1f,%.1f" % q for q in pts)
                o.append('<polygon points="%s" class="%s%s"/>' % (p, kind, " fillbox" if fill else " nofill"))
            elif k == "text":
                _, x, y, s, size, anchor, kind, bold, net, ref = it
                cls = kind + (" netlbl" if net else "") + (" b" if bold else "")
                a = {"start": "start", "middle": "middle", "end": "end"}[anchor]
                o.append('<text x="%.1f" y="%.1f" font-size="%s" text-anchor="%s" class="%s"%s%s>%s</text>' % (x, y, size, a, cls, (' data-net="%s"' % html.escape(net)) if net else "", (' data-ref="%s"' % html.escape(ref)) if ref else "", html.escape(s)))
        o.append("</svg>")
        return "\n".join(o)

    # ---- PNG
    def png(self, path, scale=2.0, pal=LIGHT):
        W, H = int(self.w * scale), int(self.h * scale)
        im = Image.new("RGB", (W, H), pal["bg"])
        d = ImageDraw.Draw(im)
        fonts = {}
        def F(size, bold):
            key = (round(size * scale), bold)
            if key not in fonts:
                fonts[key] = ImageFont.truetype(FONTB if bold else FONT, max(6, int(size * scale)))
            return fonts[key]
        for it in self.items:
            k = it[0]
            if k == "line":
                _, pts, kind, net, width, dash = it
                col = pal.get(kind, pal["wire"])
                P = [(x * scale, y * scale) for x, y in pts]
                d.line(P, fill=col, width=max(1, int(width * scale)), joint="curve")
            elif k == "rect":
                _, x, y, w, h, kind, fill, rx, net = it
                d.rectangle([x * scale, y * scale, (x + w) * scale, (y + h) * scale], outline=pal.get(kind, pal["sym"]), fill=pal["fill"] if fill else None, width=max(1, int(1.6 * scale)))
            elif k == "circle":
                _, x, y, r, kind, fill, net = it
                col = pal.get(kind, pal["sym"])
                d.ellipse([(x - r) * scale, (y - r) * scale, (x + r) * scale, (y + r) * scale], outline=col, fill=col if fill else None, width=max(1, int(1.6 * scale)))
            elif k == "poly":
                _, pts, kind, fill = it
                P = [(x * scale, y * scale) for x, y in pts]
                d.polygon(P, outline=pal.get(kind, pal["sym"]), fill=pal["fill"] if fill else None)
                d.line(P + [P[0]], fill=pal.get(kind, pal["sym"]), width=max(1, int(1.6 * scale)))
            elif k == "text":
                _, x, y, s, size, anchor, kind, bold, net, ref = it
                f = F(size, bold)
                w = d.textlength(s, font=f)
                xx = x * scale - (w if anchor == "end" else (w / 2 if anchor == "middle" else 0))
                col = pal["net"] if net else pal.get(kind, pal["text"])
                d.text((xx, y * scale - size * scale * 0.85), s, fill=col, font=f)
        im.save(path)

# ------------------------------------------------------------------ ky hieu
class Sym:
    def __init__(self, c, x, y, vert=False, flip=False, up=False):
        self.c, self.x, self.y, self.v, self.flip, self.up = c, x, y, vert, flip, up
    def P(self, lx, ly):
        if self.flip: ly = -ly
        if self.v and self.up: return (self.x - ly, self.y - lx)
        return (self.x - ly, self.y + lx) if self.v else (self.x + lx, self.y + ly)

def res(c, x, y, ref, val, v=False, nets=(None, None)):
    s = Sym(c, x, y, v)
    c.line([s.P(0, 0), s.P(14, 0)], "sym", nets[0]); c.line([s.P(46, 0), s.P(60, 0)], "sym", nets[1])
    pts = [s.P(14, -6), s.P(46, -6), s.P(46, 6), s.P(14, 6)]
    c.poly(pts, "sym", True)
    if v:
        c.text(x + 11, y + 28, ref, 11, "start", "text", True, None, ref); c.text(x + 11, y + 41, val, 10, "start", "dim")
        return (x, y), (x, y + 60)
    c.text(x + 30, y - 11, ref, 11, "middle", "text", True, None, ref); c.text(x + 30, y + 21, val, 10, "middle", "dim")
    return (x, y), (x + 60, y)

def cap(c, x, y, ref, val, v=False, nets=(None, None)):
    s = Sym(c, x, y, v)
    c.line([s.P(0, 0), s.P(26, 0)], "sym", nets[0]); c.line([s.P(34, 0), s.P(60, 0)], "sym", nets[1])
    c.line([s.P(26, -11), s.P(26, 11)], "sym", None, 2.4); c.line([s.P(34, -11), s.P(34, 11)], "sym", None, 2.4)
    if v:
        c.text(x + 14, y + 28, ref, 11, "start", "text", True, None, ref); c.text(x + 14, y + 41, val, 10, "start", "dim")
        return (x, y), (x, y + 60)
    c.text(x + 30, y - 16, ref, 11, "middle", "text", True, None, ref); c.text(x + 30, y + 26, val, 10, "middle", "dim")
    return (x, y), (x + 60, y)

def diode(c, x, y, ref, val, v=False, nets=(None, None), up=False, left=False):
    """Anot (pad 2) ben trai/tren (hoac duoi neu up), catot (pad 1) phia con lai."""
    s = Sym(c, x, y, v, False, up)
    c.line([s.P(0, 0), s.P(22, 0)], "sym", nets[0]); c.line([s.P(38, 0), s.P(60, 0)], "sym", nets[1])
    c.poly([s.P(22, -9), s.P(22, 9), s.P(38, 0)], "sym", True)
    c.line([s.P(38, -9), s.P(38, 9)], "sym", None, 2.4)
    if v:
        dy = -1 if up else 1
        tx, an = (x - 14, "end") if left else (x + 14, "start")
        c.text(tx, y + dy * 32 + 4, ref, 11, an, "text", True, None, ref); c.text(tx, y + dy * 32 + 17, val, 10, an, "dim")
        return (x, y), (x, y + dy * 60)
    c.text(x + 30, y - 16, ref, 11, "middle", "text", True, None, ref); c.text(x + 30, y + 26, val, 10, "middle", "dim")
    return (x, y), (x + 60, y)

def npn(c, x, y, ref, val):
    """Chan B (x,y) ben trai; C (x+40,y-34) tren; E (x+40,y+34) duoi."""
    c.line([(x, y), (x + 28, y)], "sym")
    c.line([(x + 28, y - 15), (x + 28, y + 15)], "sym", None, 3)
    c.line([(x + 28, y - 8), (x + 40, y - 18), (x + 40, y - 34)], "sym")
    c.line([(x + 28, y + 8), (x + 40, y + 18), (x + 40, y + 34)], "sym")
    c.poly([(x + 40, y + 18), (x + 33, y + 17), (x + 37, y + 11)], "sym", True)
    c.circle(x + 28 + 8, y, 22, "sym", False)
    c.text(x + 62, y - 4, ref, 11, "start", "text", True, None, ref); c.text(x + 62, y + 10, val, 10, "start", "dim")
    return (x, y), (x + 40, y - 34), (x + 40, y + 34)

def opamp(c, x, y, ref, val, plus_top=True):
    """Tam giac: IN+ (x, y-16 hoac y+16), IN- doi dien, OUT (x+64,y)."""
    c.poly([(x, y - 34), (x, y + 34), (x + 64, y)], "sym", True)
    pp, mp = (y - 16, y + 16) if plus_top else (y + 16, y - 16)
    c.text(x + 5, pp + 4, "+", 13, "start", "text", True); c.text(x + 5, mp + 4, "-", 15, "start", "text", True)
    c.text(x + 18, y + 4, ref, 11, "start", "text", True, None, ref)
    c.text(x + 70, y + 24, val, 10, "start", "dim")
    return (x, pp), (x, mp), (x + 64, y)

def relay_coil(c, x, y, ref, val):
    """Cuon hut: chan tren (x,y) = pin1 (+5V), chan duoi (x,y+64) = pin12."""
    c.line([(x, y), (x, y + 14)], "sym"); c.line([(x, y + 50), (x, y + 64)], "sym")
    c.rect(x - 11, y + 14, 22, 36, "sym", True)
    c.line([(x - 11, y + 14), (x + 11, y + 50)], "sym")
    c.text(x + 18, y + 28, ref, 11, "start", "text", True, None, ref); c.text(x + 18, y + 42, val, 10, "start", "dim")
    return (x, y), (x, y + 64)

def contact(c, x, y, com, nc, no, energized=False):
    """Mot cuc tiep diem SPDT: COM ben trai (x,y); NC (x+70,y-14); NO (x+70,y+14). com/nc/no la ten chan."""
    c.line([(x, y), (x + 20, y)], "sym")
    c.circle(x + 20, y, 2.5, "sym", True)
    c.line([(x + 20, y), (x + 54, y - 12)] if not energized else [(x + 20, y), (x + 54, y + 12)], "sym", None, 2.2)
    c.line([(x + 56, y - 14), (x + 70, y - 14)], "sym"); c.line([(x + 56, y + 14), (x + 70, y + 14)], "sym")
    c.circle(x + 55, y - 14, 2.5, "sym", False); c.circle(x + 55, y + 14, 2.5, "sym", False)
    c.text(x + 16, y - 6, com, 9, "end", "dim"); c.text(x + 62, y - 20, nc, 9, "middle", "dim"); c.text(x + 62, y + 28, no, 9, "middle", "dim")
    return (x, y), (x + 70, y - 14), (x + 70, y + 14)

def flag(c, x, y, net, where="right", label=None, wire=14):
    """Nhan net co the bam. Ve doan day ngan + chu."""
    t = label or net
    if where == "right":
        c.line([(x, y), (x + wire, y)], "wire", net); c.text(x + wire + 3, y + 4, t, 11, "start", "net", True, net)
    elif where == "left":
        c.line([(x - wire, y), (x, y)], "wire", net); c.text(x - wire - 3, y + 4, t, 11, "end", "net", True, net)
    elif where == "up":
        c.line([(x, y - wire), (x, y)], "wire", net); c.text(x, y - wire - 4, t, 11, "middle", "net", True, net)
    elif where == "down":
        c.line([(x, y), (x, y + wire)], "wire", net); c.text(x, y + wire + 13, t, 11, "middle", "net", True, net)

