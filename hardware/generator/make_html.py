# -*- coding: utf-8 -*-
import sys, json, base64, io, html
from PIL import Image
import schem, docs_data as DD

E = html.escape
OUT = sys.argv[1] if len(sys.argv) > 1 else "out/VOM_Schematic.html"

def img_b64(path, q=84):
    im = Image.open(path).convert("RGB")
    buf = io.BytesIO(); im.save(buf, "JPEG", quality=q, optimize=True)
    return "data:image/jpeg;base64," + base64.b64encode(buf.getvalue()).decode()

blocks = schem.build_all()
nets = DD.netlist()
bom = DD.bom_final()

def table(head, rows, cls=""):
    h = "".join("<th>%s</th>" % E(x) for x in head)
    b = "".join("<tr>%s</tr>" % "".join("<td>%s</td>" % c for c in r) for r in rows)
    return '<div class="tw"><table class="%s"><thead><tr>%s</tr></thead><tbody>%s</tbody></table></div>' % (cls, h, b)

sch_html = ""
for bid, title, cv in blocks:
    sch_html += '<section class="card"><h2>%s</h2><div class="svgw">%s</div></section>\n' % (E(title), cv.svg())

# tab ket noi: ESP + day roi
gp_rows = [(E(a), "<code>%s</code>" % E(b), E(c), ("<a href='#' class='nl' data-net='%s'>%s</a>" % (E(d), E(d))) if d != "-" else "-", E(e)) for a, b, c, d, e in DD.GPIO]
wire_rows = [(E(a), E(s), E(b), E(c)) for a, s, b, c in DD.WIRES]
tft_rows = [(E(a), E(b)) for a, b in DD.TFT_PINS]
max_rows = [(E(a), E(b)) for a, b in DD.MAX_PINS]
relay_rows = [(E(a), E(b), E(c), E(d)) for a, b, c, d in DD.RELAY_MODES]
bom_rows = []
for i, r in enumerate(bom, 1):
    bom_rows.append((str(i), E(", ".join(r["refs"])), E(r["value"]), E(r["foot"]), str(r["qty"]), E(r["side"]), E(r["func"])))
net_rows = []
for n in sorted(nets, key=lambda s: (s not in ("+5V", "+3V3", "GND"), s)):
    net_rows.append(("<a href='#' class='nl' data-net='%s'>%s</a>" % (E(n), E(n)), E(DD.NET_DESC.get(n, "")), E(", ".join(nets[n]))))
pcb_rows = [(E(a), E(b)) for a, b in DD.PCB_SPECS]

top = img_b64("out/r_top.png"); bot = img_b64("out/r_bot.png")
NETJSON = json.dumps({n: {"desc": DD.NET_DESC.get(n, ""), "pins": v} for n, v in nets.items()}, ensure_ascii=False)

PAGE = """<!doctype html>
<html lang="vi">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>VOM ESP32-S3 - Sơ đồ nguyên lý __VER__</title>
<style>
:root{--bg:#f6f7f9;--card:#fff;--text:#1d2330;--dim:#697386;--line:#d9dde5;--accent:#1f6feb;--wire:#1e5aaa;--sym:#2b2b2b;--box:#f5f5ea;--net:#a0420f;--hl:#e5231b;--th:#eef1f6}
@media (prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#14171c;--card:#1d2128;--text:#e6e9ef;--dim:#9aa4b5;--line:#2f3541;--accent:#5aa2ff;--wire:#6aa8ff;--sym:#d4d8df;--box:#2a2f38;--net:#ffb067;--hl:#ff5a50;--th:#262c36}}
:root[data-theme=dark]{--bg:#14171c;--card:#1d2128;--text:#e6e9ef;--dim:#9aa4b5;--line:#2f3541;--accent:#5aa2ff;--wire:#6aa8ff;--sym:#d4d8df;--box:#2a2f38;--net:#ffb067;--hl:#ff5a50;--th:#262c36}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.5 -apple-system,"Segoe UI",Roboto,Arial,sans-serif}
header{padding:20px 16px 8px;max-width:1180px;margin:0 auto}
h1{font-size:22px;margin:0 0 4px} .sub{color:var(--dim);margin:0}
nav{position:sticky;top:0;z-index:5;background:var(--bg);border-bottom:1px solid var(--line)}
nav .in{max-width:1180px;margin:0 auto;padding:8px 16px;display:flex;gap:6px;flex-wrap:wrap;align-items:center}
nav button{border:1px solid var(--line);background:var(--card);color:var(--text);padding:7px 12px;border-radius:8px;font:inherit;cursor:pointer}
nav button[aria-selected=true]{background:var(--accent);border-color:var(--accent);color:#fff}
nav .sp{flex:1}
main{max-width:1180px;margin:0 auto;padding:12px 16px 40px}
.tab{display:none}.tab.on{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px 14px 10px;margin:0 0 14px}
.card h2,.card h3{margin:0 0 8px;font-size:16px}
.svgw{overflow-x:auto}
svg.sch{width:100%;min-width:760px;height:auto;display:block}
svg polyline{fill:none;stroke-linecap:round;stroke-linejoin:round}
svg text{stroke:none;font-family:-apple-system,"Segoe UI",Roboto,Arial,sans-serif}
.wire{stroke:var(--wire)}.sym{stroke:var(--sym)}
.nofill{fill:none}.fillbox{fill:var(--box)}.fillsolid{fill:var(--wire)}
polygon.sym,rect.sym,circle.sym{stroke-width:1.6}
text.text{fill:var(--text)}text.dim{fill:var(--dim)}text.net{fill:var(--net)}text.b{font-weight:700}
.nd{cursor:pointer}.netlbl{cursor:pointer}
.dimmed{opacity:.28}
.hl{stroke:var(--hl)!important}text.hl{fill:var(--hl)!important;stroke:none!important}circle.hl{fill:var(--hl)}
#info{position:sticky;top:50px;z-index:4;margin:0 0 12px;padding:8px 12px;border:1px solid var(--line);background:var(--card);border-radius:10px;min-height:42px;font-size:14px}
#info b{color:var(--hl)}
.tw{overflow-x:auto}
table{border-collapse:collapse;width:100%;font-size:14px}
th,td{border:1px solid var(--line);padding:6px 9px;text-align:left;vertical-align:top}
th{background:var(--th)}
td code{font-size:13px}
a.nl{color:var(--net);font-weight:600;text-decoration:none}
.two{display:grid;grid-template-columns:1fr 1fr;gap:14px}
@media (max-width:760px){.two{grid-template-columns:1fr}}
.imgs{display:grid;grid-template-columns:1fr 1fr;gap:14px}
@media (max-width:760px){.imgs{grid-template-columns:1fr}}
.imgs figure{margin:0}.imgs img{width:100%;height:auto;border-radius:10px;border:1px solid var(--line)}
figcaption{color:var(--dim);font-size:13px;text-align:center;margin-top:4px}
input[type=search]{border:1px solid var(--line);background:var(--card);color:var(--text);border-radius:8px;padding:7px 10px;font:inherit;min-width:140px}
.note{color:var(--dim);font-size:13px}
</style>
</head>
<body>
<header>
<h1>VOM ESP32-S3 + Mini Oscilloscope - Sơ đồ nguyên lý __VER__</h1>
<p class="sub">Theo firmware <code>VOM_ESP32S3_v5_7.ino</code> (v6.1). Sơ đồ được sinh trực tiếp từ netlist của PCB nên luôn khớp với bản mạch. Bấm vào tên net để tô sáng toàn mạch.</p>
</header>
<nav><div class="in" role="tablist">
<button role="tab" aria-selected="true" data-tab="t1">Sơ đồ</button>
<button role="tab" aria-selected="false" data-tab="t2">Chân &amp; dây rời</button>
<button role="tab" aria-selected="false" data-tab="t3">Netlist</button>
<button role="tab" aria-selected="false" data-tab="t4">BOM</button>
<button role="tab" aria-selected="false" data-tab="t5">PCB</button>
<span class="sp"></span>
<input type="search" id="q" placeholder="Tìm net (vd: GP3, VREF)" list="netlist-dl">
<datalist id="netlist-dl">__DL__</datalist>
<button id="clr" type="button">Bỏ tô sáng</button>
<button id="theme" type="button" aria-label="Đổi giao diện sáng/tối">Sáng/Tối</button>
</div></nav>
<main>
<div id="info">Chọn một net (chữ màu cam) để xem các chân nối với nhau.</div>

<div class="tab on" id="t1">__SCH__</div>

<div class="tab" id="t2">
<section class="card"><h2>Chân GPIO theo code</h2>
__GPIO__
<p class="note">Chữ lụa trên mỗi pad là số chân ESP. Pad là pad lỗ: luồn dây qua lỗ Ø1.5 (ghi DAY, dưới đầu module) lên mặt trước rồi hàn. GP14, GP15, GP16 là pad cạnh dưới của module (mặt trên); GP17, 18, 38-42, 45 là pad mặt đáy module. Module ESP32-S3-Zero không đưa GP21, GP46, GP47 ra chân, nên MAX6675 dùng chung GP38 (SCK) và GP39 (SO) với trở 22k, và code không còn xung CAL 1 kHz. Pad K nối chân K của module sạc qua D6 (BAT54C) để nhấn Jog đánh thức nguồn. GP2 = Jog gạt lên, GP43 (TX) = Jog gạt xuống, GP18 = nhấn: đúng theo <code>PIN_JOG_UP</code>, <code>PIN_JOG_DOWN</code>, <code>PIN_JOG_CENTER</code> trong code. Màn hình không dùng chân BLK (<code>PIN_TFT_BL = -1</code>).</p></section>
<section class="card"><h2>14 pad hàn dây rời trên PCB (lỗ Ø0.7, pad Ø1.2, 2 hàng × 7 ngay trên header màn hình)</h2>
__WIRES__</section>
<div class="two">
<section class="card"><h3>Màn hình GC9A01 (7 chân)</h3>__TFT__</section>
<section class="card"><h3>Module MAX6675 (5 chân)</h3>__MAX__</section>
</div>
<section class="card"><h2>Trạng thái relay theo chế độ đo</h2>
__RELAY__
<p class="note">Theo hàm chuyển relay trong code: K1 và K2 luôn ngắt cả hai trước, chờ 15 ms rồi mới bật theo chế độ (ngắt trước khi đóng).</p></section>
</div>

<div class="tab" id="t3"><section class="card"><h2>Danh sách net</h2>__NETS__</section></div>
<div class="tab" id="t4"><section class="card"><h2>Danh sách linh kiện (BOM)</h2>__BOM__
<p class="note">Cọc que đo P1-P3, cọc pin J1-J2, cọc còi J3-J4 và pad hàn dây W1-W14 chỉ là pad đồng, không cần linh kiện. Điện trở/tụ cỡ 0603, tụ 100 nF điện áp ≥ 16 V, tụ 10 µF X5R ≥ 6.3 V. Mã LCSC để trống: chọn theo kho của nhà gia công.</p></section></div>

<div class="tab" id="t5">
<section class="card"><h2>PCB ôm theo màn hình (tròn Ø38 + đuôi 23 mm), 2 lớp</h2>
<div class="imgs"><figure><img alt="Mặt sau PCB" src="__TOP__"><figcaption>Mặt sau (F.Cu): ESP32, relay, jog, cọc que đo</figcaption></figure>
<figure><img alt="Mặt màn hình PCB" src="__BOT__"><figcaption>Mặt màn hình (B.Cu): linh kiện SMD, nhìn từ dưới</figcaption></figure></div></section>
<section class="card"><h2>Thông số thiết kế</h2>__PCB__
<p class="note">Tệp đặt hàng: thư mục <code>hardware/gerber</code> (Gerber + khoan), <code>hardware/BOM_JLCPCB.csv</code>, <code>hardware/CPL_JLCPCB.csv</code>. Linh kiện xuyên lỗ (relay, ổ cắm ESP32, pad) hàn tay.</p></section>
</div>
</main>
<script>
const NETS=__NETJSON__;
const info=document.getElementById('info');
let cur=null;
function esc(s){return s.replace(/[&<>]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[c]))}
function setNet(n){
  document.querySelectorAll('.hl').forEach(e=>e.classList.remove('hl'));
  document.querySelectorAll('.dimmed').forEach(e=>e.classList.remove('dimmed'));
  cur=n; if(!n||!NETS[n]){info.textContent='Chọn một net (chữ màu cam) để xem các chân nối với nhau.';return}
  document.querySelectorAll('[data-net]').forEach(e=>{ if(e.dataset.net===n && !e.classList.contains('nl')) e.classList.add('hl'); });
  const d=NETS[n];
  info.innerHTML='Net <b>'+esc(n)+'</b>'+(d.desc?' - '+esc(d.desc):'')+'<br>'+esc(d.pins.join('  ·  '));
}
document.addEventListener('click',e=>{
  const t=e.target.closest('[data-net]'); if(!t) return;
  e.preventDefault(); setNet(cur===t.dataset.net?null:t.dataset.net);
});
document.getElementById('clr').onclick=()=>setNet(null);
document.getElementById('q').addEventListener('change',e=>{const v=e.target.value.trim(); const k=Object.keys(NETS).find(x=>x.toLowerCase()===v.toLowerCase()); setNet(k||null)});
document.querySelectorAll('nav [data-tab]').forEach(b=>b.onclick=()=>{
  document.querySelectorAll('nav [data-tab]').forEach(x=>x.setAttribute('aria-selected',x===b));
  document.querySelectorAll('.tab').forEach(x=>x.classList.toggle('on',x.id===b.dataset.tab));
});
const root=document.documentElement;
try{const s=localStorage.getItem('vomtheme'); if(s) root.dataset.theme=s;}catch(_){}
document.getElementById('theme').onclick=()=>{
  const dark=(root.dataset.theme==='dark')||(!root.dataset.theme&&matchMedia('(prefers-color-scheme:dark)').matches);
  root.dataset.theme=dark?'light':'dark'; try{localStorage.setItem('vomtheme',root.dataset.theme)}catch(_){}
};
</script>
</body></html>"""

dl = "".join('<option value="%s">' % E(n) for n in sorted(nets))
out = (PAGE.replace("__VER__", DD.VERSION).replace("__SCH__", sch_html).replace("__DL__", dl)
       .replace("__GPIO__", table(["GPIO", "Tên trong code", "Chức năng", "Net", "Kết nối"], gp_rows))
       .replace("__WIRES__", table(["Pad", "Chữ lụa", "Net", "Dây nối tới"], wire_rows))
       .replace("__TFT__", table(["Chân module", "Nối tới"], tft_rows))
       .replace("__MAX__", table(["Chân module", "Nối tới"], max_rows))
       .replace("__RELAY__", table(["Chế độ", "K1 (GP10)", "K2 (GP16)", "Que đo"], relay_rows))
       .replace("__NETS__", table(["Net", "Ý nghĩa", "Các chân"], net_rows))
       .replace("__BOM__", table(["#", "Ký hiệu", "Giá trị", "Kiểu chân", "SL", "Vị trí", "Chức năng"], bom_rows))
       .replace("__PCB__", table(["Hạng mục", "Giá trị"], pcb_rows))
       .replace("__TOP__", top).replace("__BOT__", bot).replace("__NETJSON__", NETJSON))
open(OUT, "w", encoding="utf-8").write(out)
print("wrote", OUT, len(out) // 1024, "KB")

