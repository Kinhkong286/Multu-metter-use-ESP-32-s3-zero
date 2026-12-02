# -*- coding: utf-8 -*-
import sys, zipfile
from xml.sax.saxutils import escape as X
from PIL import Image
import schem, docs_data as DD

OUT = sys.argv[1] if len(sys.argv) > 1 else "out/VOM_Tai_Lieu_Ky_Thuat.docx"
body = []
media = []  # (name, path)

def run(t, b=False, sz=None, color=None, i=False):
    pr = ""
    if b: pr += "<w:b/>"
    if i: pr += "<w:i/>"
    if color: pr += '<w:color w:val="%s"/>' % color
    if sz: pr += '<w:sz w:val="%d"/><w:szCs w:val="%d"/>' % (sz, sz)
    return '<w:r><w:rPr><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri" w:cs="Calibri"/>%s</w:rPr><w:t xml:space="preserve">%s</w:t></w:r>' % (pr, X(t))

def para(t="", style=None, b=False, sz=None, align=None, color=None, i=False, keep=False):
    pp = ""
    if style: pp += '<w:pStyle w:val="%s"/>' % style
    if keep: pp += "<w:keepNext/>"
    if align: pp += '<w:jc w:val="%s"/>' % align
    body.append("<w:p><w:pPr>%s</w:pPr>%s</w:p>" % (pp, run(t, b, sz, color, i) if t else ""))

def h1(t): para(t, "Heading1", keep=True)
def h2(t): para(t, "Heading2", keep=True)
def bullet(t):
    body.append('<w:p><w:pPr><w:pStyle w:val="ListBullet"/></w:pPr>%s</w:p>' % run(t))

def table(head, rows, widths):
    tw = sum(widths)
    g = "".join('<w:gridCol w:w="%d"/>' % w for w in widths)
    def cell(t, w, hd=False):
        shade = '<w:shd w:val="clear" w:color="auto" w:fill="DCE6F2"/>' if hd else ""
        return '<w:tc><w:tcPr><w:tcW w:w="%d" w:type="dxa"/>%s</w:tcPr><w:p><w:pPr><w:spacing w:before="20" w:after="20"/></w:pPr>%s</w:p></w:tc>' % (w, shade, run(str(t), b=hd, sz=18))
    x = '<w:tbl><w:tblPr><w:tblW w:w="%d" w:type="dxa"/><w:tblBorders>' % tw
    for s in ("top", "left", "bottom", "right", "insideH", "insideV"):
        x += '<w:%s w:val="single" w:sz="4" w:space="0" w:color="999999"/>' % s
    x += '</w:tblBorders><w:tblLayout w:type="fixed"/></w:tblPr><w:tblGrid>%s</w:tblGrid>' % g
    x += '<w:tr><w:trPr><w:tblHeader/><w:cantSplit/></w:trPr>%s</w:tr>' % "".join(cell(h, w, True) for h, w in zip(head, widths))
    for r in rows:
        x += '<w:tr><w:trPr><w:cantSplit/></w:trPr>%s</w:tr>' % "".join(cell(c, w) for c, w in zip(r, widths))
    x += "</w:tbl>"
    body.append(x)
    para("")

def image(path, width_cm, caption=None):
    im = Image.open(path); w, h = im.size
    cx = int(width_cm * 360000); cy = int(cx * h / w)
    n = len(media) + 1; name = "image%d.png" % n; media.append((name, path))
    d = ('<w:p><w:pPr><w:jc w:val="center"/><w:keepNext/></w:pPr><w:r><w:drawing><wp:inline distT="0" distB="0" distL="0" distR="0">'
         '<wp:extent cx="%d" cy="%d"/><wp:docPr id="%d" name="%s"/><wp:cNvGraphicFramePr/>'
         '<a:graphic xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main"><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/picture">'
         '<pic:pic xmlns:pic="http://schemas.openxmlformats.org/drawingml/2006/picture"><pic:nvPicPr><pic:cNvPr id="%d" name="%s"/><pic:cNvPicPr/></pic:nvPicPr>'
         '<pic:blipFill><a:blip r:embed="rId%d"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill>'
         '<pic:spPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="%d" cy="%d"/></a:xfrm><a:prstGeom prst="rect"><a:avLst/></a:prstGeom></pic:spPr></pic:pic>'
         '</a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>') % (cx, cy, n, name, n, name, 100 + n, cx, cy)
    body.append(d)
    if caption: para(caption, align="center", i=True, sz=18, color="555555")

# ------------------------------------------------------------ noi dung
blocks = schem.build_all()
para("VOM ESP32-S3 + Mini Oscilloscope", "Title")
para("Tài liệu kỹ thuật phần cứng - %s" % DD.VERSION, sz=26, color="555555")
para("Theo firmware VOM_ESP32S3_v5_7.ino (v6.1). Sơ đồ và PCB được sinh từ cùng một netlist nên khớp nhau.", i=True)

h1("1. Tổng quan")
para("Thiết bị gồm: đồng hồ vạn năng (Volt, Ω, C, diode, L, BJT/FET/JFET, nhiệt độ MAX6675) và dao động ký mini hiển thị trên màn hình tròn GC9A01. "
     "Mạch dùng module ESP32-S3-Zero, 3 que đo, 2 relay DPDT (K1, K2), op-amp kép MC33202 và jog 3 hướng.")
bullet("PCB 2 lớp ôm theo module màn hình (tròn Ø38 mm + đuôi rộng 23 mm, dài 45.5 mm), màn hình hàn thẳng vào header 7 lỗ 2.54 mm ở đuôi; linh kiện SMD ở mặt màn hình, ESP32/relay/jog ở mặt sau.")
bullet("Dải đo Volt/Scope: chia áp 940k/26.7k (K ≈ 36.2), dịch mốc về Vref 1.65 V, đệm bằng U1A rồi vào ADC GP1.")
bullet("Đo L: U1B là mạch dao động, đếm tần số bằng PCNT trên GP9, tụ chuẩn C3 = 100 nF.")
bullet("Màn hình GC9A01 hàn thẳng vào header 7 lỗ ở đuôi PCB; module MAX6675 và các chân dưới đáy module ESP nối bằng dây vào pad ghi nhãn.")

h1("2. Sơ đồ nguyên lý")
para("Sơ đồ chia thành 6 khối, dùng nhãn net (cùng tên net là cùng một nút). Bản HTML tương tác có thể bấm vào net để tô sáng.")
notes = {
    "volt": "Cầu chia 470k+470k+4.7k trên 22k về Vref; hai diode D4/D5 kẹp ngõ vào U1A; K1 ở trạng thái ngắt đưa Que 1 vào cầu chia.",
    "lc": "U1B dao động với R19/R20, C3/C4; K2 nối cuộn L giữa LC_L1 và Vref; ngõ ra LC_OUT vào GP9 để đếm xung.",
    "matrix": "Ba que đo qua R10/R8/R9 (10k) vào ADC GP3/4/5; mỗi que có dải 330Ω, 470k và (Que 1/2) 22k nối vào GPIO tương ứng.",
    "drive": "Q1/Q2/Q3 (S8050) kích relay K1, K2 và còi, có diode D1-D3 xả ngược cuộn.",
    "misc": "Đo pin Li-ion (100k/100k, lọc C2), Vref 1.65 V (R23/R24, C5), lọc nguồn C1.",
    "esp": "Nối chân module ESP32-S3-Zero, jog SW1 và các pad hàn dây rời.",
    "wires": "Header LCD1 7 lỗ cho màn hình GC9A01 và 14 pad hàn dây có nhãn số chân ESP (16 17 18 38 39 45 K / 3V3 GND 14 15 40 41 42). SCK và SO của MAX6675 hàn chung vào pad 38 và pad 39.",
}
for bid, title, cv in blocks:
    h2(title)
    image("out/sch/%s.png" % bid, 17.0)
    if bid in notes: para(notes[bid])

h1("3. Chân GPIO theo code")
table(["GPIO", "Tên trong code", "Chức năng", "Kết nối"], [(a, b, c, e) for a, b, c, d, e in DD.GPIO], [1100, 2000, 3900, 2400])
para("Màn hình không dùng chân BLK (PIN_TFT_BL = -1). GP43 (TX) dùng làm Jog xuống nên UART0 TX bị giải phóng bằng gpio_reset_pin trong code.", sz=18)

h1("4. Trạng thái relay theo chế độ")
table(["Chế độ", "K1 (GP10)", "K2 (GP16)", "Que đo"], DD.RELAY_MODES, [1900, 1100, 1100, 5300])
para("Khi chuyển chế độ, code ngắt cả hai relay trước, chờ rồi mới bật theo chế độ mới.", sz=18)

h1("5. Dây rời cần hàn")
table(["Pad", "Chữ lụa", "Net", "Nối tới"], DD.WIRES, [900, 900, 1100, 6500])
para("Pad lỗ Ø1.2 (lỗ 0.7) xếp 2 hàng × 7 ngay trên header màn hình; chữ lụa ghi số chân ESP. Hàn dây 30 AWG vào chân module, luồn qua lỗ Ø1.5 (ghi DAY, ngay dưới đầu module) lên mặt trước PCB rồi hàn vào pad tương ứng.", sz=18)
h2("Màn hình GC9A01 (7 chân)")
table(["Chân module", "Nối tới"], DD.TFT_PINS, [3000, 6400])
h2("Module MAX6675 (5 chân)")
table(["Chân module", "Nối tới"], DD.MAX_PINS, [3000, 6400])

h1("6. Danh sách linh kiện (BOM)")
rows = [(i, ", ".join(r["refs"]), r["value"], r["foot"], r["qty"], r["side"]) for i, r in enumerate(DD.bom_final(), 1)]
table(["#", "Ký hiệu", "Giá trị", "Kiểu chân", "SL", "Vị trí"], rows, [450, 3000, 1500, 2000, 500, 1950])
para("Cọc que đo P1-P3, cọc pin J1-J2, cọc còi J3-J4 và pad dây W1-W14 chỉ là pad đồng. Tụ 100 nF điện áp ≥ 16 V, tụ 10 µF loại X5R ≥ 6.3 V.", sz=18)

h1("7. PCB")
image("out/r_top.png", 7.5, "Mặt sau (F.Cu): ESP32, relay, jog, cọc que đo")
image("out/r_bot.png", 7.5, "Mặt màn hình (B.Cu): linh kiện SMD")
table(["Hạng mục", "Giá trị"], DD.PCB_SPECS, [3000, 6400])

h1("8. Đặt gia công")
bullet("Gửi thư mục hardware/gerber (đã nén thành VOM_ESP32S3_Round_gerber.zip). Chọn 2 lớp, 1.6 mm, hình dạng theo file Edge.Cuts (tròn Ø38 mm + đuôi rộng 23 mm, dài 45.5 mm), có 1 lỗ không mạ Ø1.5 mm.")
bullet("Lắp ráp SMD (mặt màn hình): dùng BOM_JLCPCB.csv và CPL_JLCPCB.csv; cột mã LCSC cần điền theo kho của nhà gia công, và kiểm tra xoay chiều linh kiện trong bản xem trước của nhà gia công.")
bullet("Linh kiện xuyên lỗ và bề mặt sau (relay K1/K2, ổ cắm ESP32, jog, pad que đo) hàn tay.")
bullet("Các linh kiện ở mặt màn hình cần khoảng hở (đệm chân) so với module màn hình.")
bullet("Chưa kiểm chứng trên mạch thật: nên in thử một bản và đối chiếu vị trí pad module, relay, jog trước khi đặt số lượng lớn.")

# ------------------------------------------------------------ dong goi
NS = ('xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main" '
      'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" '
      'xmlns:wp="http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing"')
doc = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:document %s><w:body>%s'
       '<w:sectPr><w:pgSz w:w="11906" w:h="16838"/><w:pgMar w:top="1000" w:right="1200" w:bottom="1000" w:left="1200" w:header="500" w:footer="500" w:gutter="0"/></w:sectPr>'
       '</w:body></w:document>') % (NS, "".join(body))

styles = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:styles xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
 '<w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri" w:cs="Calibri" w:eastAsia="Calibri"/><w:sz w:val="21"/><w:szCs w:val="21"/><w:lang w:val="vi-VN"/></w:rPr></w:rPrDefault>'
 '<w:pPrDefault><w:pPr><w:spacing w:after="100" w:line="264" w:lineRule="auto"/></w:pPr></w:pPrDefault></w:docDefaults>'
 '<w:style w:type="paragraph" w:default="1" w:styleId="Normal"><w:name w:val="Normal"/></w:style>'
 '<w:style w:type="paragraph" w:styleId="Title"><w:name w:val="Title"/><w:basedOn w:val="Normal"/><w:pPr><w:spacing w:after="60"/></w:pPr><w:rPr><w:b/><w:sz w:val="44"/><w:szCs w:val="44"/><w:color w:val="1F3864"/></w:rPr></w:style>'
 '<w:style w:type="paragraph" w:styleId="Heading1"><w:name w:val="heading 1"/><w:basedOn w:val="Normal"/><w:next w:val="Normal"/><w:pPr><w:keepNext/><w:spacing w:before="320" w:after="120"/><w:outlineLvl w:val="0"/></w:pPr><w:rPr><w:b/><w:sz w:val="32"/><w:szCs w:val="32"/><w:color w:val="1F3864"/></w:rPr></w:style>'
 '<w:style w:type="paragraph" w:styleId="Heading2"><w:name w:val="heading 2"/><w:basedOn w:val="Normal"/><w:next w:val="Normal"/><w:pPr><w:keepNext/><w:spacing w:before="200" w:after="80"/><w:outlineLvl w:val="1"/></w:pPr><w:rPr><w:b/><w:sz w:val="25"/><w:szCs w:val="25"/><w:color w:val="2F5496"/></w:rPr></w:style>'
 '<w:style w:type="paragraph" w:styleId="ListBullet"><w:name w:val="List Bullet"/><w:basedOn w:val="Normal"/><w:pPr><w:numPr><w:ilvl w:val="0"/><w:numId w:val="1"/></w:numPr><w:spacing w:after="60"/></w:pPr></w:style>'
 '</w:styles>')
numbering = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:numbering xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
 '<w:abstractNum w:abstractNumId="0"><w:multiLevelType w:val="hybridMultilevel"/><w:lvl w:ilvl="0"><w:start w:val="1"/><w:numFmt w:val="bullet"/><w:lvlText w:val="•"/><w:lvlJc w:val="left"/>'
 '<w:pPr><w:ind w:left="500" w:hanging="260"/></w:pPr></w:lvl></w:abstractNum><w:num w:numId="1"><w:abstractNumId w:val="0"/></w:num></w:numbering>')
ct = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
 '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Default Extension="png" ContentType="image/png"/>'
 '<Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>'
 '<Override PartName="/word/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml"/>'
 '<Override PartName="/word/numbering.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.numbering+xml"/></Types>')
rels = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
 '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/></Relationships>')
drels = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
 '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/>'
 '<Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/numbering" Target="numbering.xml"/>')
for i, (n, p) in enumerate(media, 1):
    drels += '<Relationship Id="rId%d" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/image" Target="media/%s"/>' % (100 + i, n)
drels += "</Relationships>"

with zipfile.ZipFile(OUT, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("[Content_Types].xml", ct); z.writestr("_rels/.rels", rels)
    z.writestr("word/document.xml", doc); z.writestr("word/styles.xml", styles)
    z.writestr("word/numbering.xml", numbering); z.writestr("word/_rels/document.xml.rels", drels)
    for n, p in media: z.write(p, "word/media/" + n)
print("wrote", OUT, len(media), "images")

