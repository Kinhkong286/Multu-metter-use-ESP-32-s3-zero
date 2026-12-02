# VOM ESP32-S3 + Mini Oscilloscope

Đồng hồ vạn năng + dao động ký mini dùng ESP32-S3-Zero và màn hình tròn GC9A01.
Firmware: [`VOM_ESP32S3_v5_7.ino`](VOM_ESP32S3_v5_7.ino) (v6.1).

Chức năng: Volt, điện trở, tụ điện, diode, điện cảm, BJT/FET/JFET, nhiệt độ (MAX6675), Scope.

## Phần cứng (`hardware/`)

| Tệp | Nội dung |
|---|---|
| `VOM_ESP32S3_Round.kicad_pcb`, `.kicad_pro` | PCB KiCad 10, tròn Ø38 mm, 2 lớp |
| `VOM_ESP32S3_Round_gerber.zip`, `gerber/` | Gerber + khoan để gửi gia công |
| `BOM_JLCPCB.csv`, `CPL_JLCPCB.csv` | BOM và toạ độ linh kiện SMD (mặt màn hình); cột mã LCSC để trống |
| `VOM_Schematic.html` | Sơ đồ nguyên lý tương tác (bấm net để tô sáng), bảng chân, BOM |
| `VOM_Tai_Lieu_Ky_Thuat.docx` | Tài liệu kỹ thuật |
| `images/` | Ảnh PCB và các khối sơ đồ |
| `generator/` | Script Python sinh PCB, sơ đồ, HTML, Word từ một netlist |

## Lưu ý

- Linh kiện SMD nằm ở mặt màn hình; ESP32, relay, jog hàn ở mặt sau. Relay và ổ cắm hàn tay.
- Màn hình GC9A01, MAX6675, chân K của module sạc và các chân GP16/17/18/38/39 của module nối bằng dây vào 16 pad lỗ W1-W16 ở mép dưới PCB (chữ lụa 1…9, A…G). Bảng nối dây nằm trong `VOM_Schematic.html` và file Word.
- Module ESP32-S3-Zero không đưa GP21, GP46, GP47 ra chân. Vì vậy MAX6675 dùng chung GP38 (SCK) và GP39 (SO) với trở 22k Que 1/2 (SCK, SO hàn chung vào pad W11, W12; CS = GP45), và firmware không còn xung CAL 1 kHz (`PIN_CAL_PWM = -1`).
- Chân K của module sạc 5V-2A (hở mạch khoảng 1.6 V) nối qua diode kép D6 (BAT54C) với nút nhấn Jog: nhấn Jog vừa đọc được ở GP18 vừa kéo K xuống GND để đánh thức nguồn khi module sạc tự ngủ. Chưa kiểm chứng trên mạch thật.
- PCB đã qua KiCad DRC (0 lỗi) nhưng **chưa được kiểm chứng trên mạch thật**. Hãy đối chiếu kích thước relay, jog và vị trí chân module ESP32-S3-Zero trước khi đặt số lượng lớn, và kiểm tra chiều xoay linh kiện trong bản xem trước của nhà gia công.
- Các tệp cũ ở thư mục gốc (`VOM_Final_SingleSided.kicad_pcb`, `VOM_Schematic_Interactive.html`, `VOM_PCB_Component_Locator.html`, `Tai_Lieu_Nguyen_Ly_Va_Scope_Mach_VOM_ESP32S3.docx`) đã được thay bằng bộ trong `hardware/`.
