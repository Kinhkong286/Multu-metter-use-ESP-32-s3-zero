# VOM ESP32-S3 + Mini Oscilloscope

Đồng hồ vạn năng + dao động ký mini dùng ESP32-S3-Zero và màn hình tròn GC9A01.
Firmware: [`VOM_ESP32S3_v5_7.ino`](VOM_ESP32S3_v5_7.ino) (v6.5).

Chức năng: Volt, điện trở, tụ điện, diode, điện cảm, BJT/FET/JFET, nhiệt độ (MAX6675), Scope.

## ⚠️ Tình trạng kiểm chứng

- **Firmware** được test trên **mạch tự làm (tự ủi mạch, hàn dây jump ở mặt trên)**.
- **PCB trong `hardware/` do Claude (AI) tạo ra và CHƯA được test trên PCB in thật.** Chỉ mới qua KiCad DRC. Kích thước linh kiện, vị trí chân, chiều xoay linh kiện, sơ đồ nối dây và mọi phần phần cứng khác chưa được kiểm chứng. Hãy tự kiểm tra kỹ (xem trước gerber, đối chiếu linh kiện) trước khi đặt in.

## Giao diện (v6.5)

- 8 bộ giao diện chọn trong Setting: Đen cổ điển, Xanh đêm, Xám than, Sáng ngoài nắng, Xanh lục đêm, Hổ phách, Tím than, Trắng xanh biển. Có thể đổi bằng lệnh serial `THEME:0` đến `THEME:7`.
- Cỡ chữ số đo, tiêu đề, chú thích, thông số phụ chỉnh từng nấc 3 đến 50 (9, 12, 18, 24 là cỡ sắc nhất; cỡ trên 24 được phóng).
- Chỉnh màu số đo, đơn vị, chú thích, thông số phụ, nền và chữ tiêu đề; một lần chỉnh áp dụng cho mọi chế độ.
- Scope: khung sóng lớn, AUTO V/div mịn, dịch sóng POS, chữ nhỏ trong khung.

## Ảnh minh họa (mạch tự ủi, hàn dây jump mặt trên)

Ảnh chụp từ mạch thật tự làm, không phải PCB in. Ảnh nằm trong `hardware/images/photos/`.

| Ảnh | Nội dung |
|---|---|
| ![](hardware/images/photos/anh_01.jpg) | Chọn bộ giao diện "Sáng ngoài nắng" (Daylight) trong Setting |
| ![](hardware/images/photos/anh_02.jpg) | Chọn bộ giao diện "Trắng xanh biển" (White blue) |
| ![](hardware/images/photos/anh_03.jpg) | Đo điện trở, 1.02 kΩ (tiếng Việt) |
| ![](hardware/images/photos/anh_04.jpg) | Đo điện trở, 1.02 kΩ (tiếng Anh) |
| ![](hardware/images/photos/anh_05.jpg) | Thông mạch (Continuity) |
| ![](hardware/images/photos/anh_06.jpg) | Chế độ tụ/diode: báo SHORT khi chập |
| ![](hardware/images/photos/anh_07.jpg) | Đo điện cảm, 999.5 uH |
| ![](hardware/images/photos/anh_08.jpg) | Nhận dạng N-MOSFET, hiển thị chân G, D, S |
| ![](hardware/images/photos/anh_09.jpg) | Nhận dạng NPN, hFE 296 |
| ![](hardware/images/photos/anh_10.jpg) | N-MOSFET (ký hiệu và thông số Vth) |
| ![](hardware/images/photos/anh_11.jpg) | Mặt sau mạch: cọc que đo, relay, module sạc, còi |
| ![](hardware/images/photos/anh_12.jpg) | Mạch tự ủi nhìn từ mặt trên, nối dây jump, rời khỏi màn hình GC9A01 |
| ![](hardware/images/photos/anh_13.jpg) | Mặt kia của mạch tự ủi, hàn dây jump và hàng chân |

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
- PCB ôm theo module màn hình GC9A01: tròn Ø38 mm + đuôi rộng 23 mm (dài 45.5 mm). Màn hình hàn thẳng vào header 7 lỗ 2.54 mm ở đuôi (VCC ô vuông, GND, SCL, SDA, DC, CS, RST).
- 14 pad lỗ nằm ngay trên header, chữ lụa ghi số chân ESP: 16 17 18 38 39 45 K / 3V3 GND 14 15 40 41 42. Hàn dây vào chân module ESP (14, 15, 16 ở mặt trên; 17, 18, 38-42, 45 ở mặt đáy), luồn qua lỗ Ø1.5 mm (ghi DAY, dưới đầu module) lên mặt trước rồi hàn vào pad. MAX6675 và chân K của module sạc cũng nối vào các pad này. J5 (Ø1.5): 5V từ mạch boost. Bảng nối dây nằm trong `VOM_Schematic.html` và file Word.
- Mặt màn hình có chữ tên linh kiện (R1…, C1…, D1…, Q1…, U1), mặt sau có tên chân ESP, relay, cọc que đo, pin, còi.
- Module ESP32-S3-Zero không đưa GP21, GP46, GP47 ra chân. Vì vậy MAX6675 dùng chung GP38 (SCK) và GP39 (SO) với trở 22k Que 1/2 (SCK, SO hàn chung vào pad W11, W12; CS = GP45), và firmware không còn xung CAL 1 kHz (`PIN_CAL_PWM = -1`).
- Chân K của module sạc 5V-2A (hở mạch khoảng 1.6 V) nối qua diode kép D6 (BAT54C) với nút nhấn Jog: nhấn Jog vừa đọc được ở GP18 vừa kéo K xuống GND để đánh thức nguồn khi module sạc tự ngủ. Chưa kiểm chứng trên mạch thật.
- PCB đã qua KiCad DRC (0 lỗi) nhưng **do Claude tạo và chưa được test trên PCB in thật** (chỉ test firmware trên mạch tự ủi hàn jump mặt trên). Hãy đối chiếu kích thước relay, jog và vị trí chân module ESP32-S3-Zero trước khi đặt số lượng lớn, và kiểm tra chiều xoay linh kiện trong bản xem trước của nhà gia công.
- Các tệp cũ ở thư mục gốc (`VOM_Final_SingleSided.kicad_pcb`, `VOM_Schematic_Interactive.html`, `VOM_PCB_Component_Locator.html`, `Tai_Lieu_Nguyen_Ly_Va_Scope_Mach_VOM_ESP32S3.docx`) đã được thay bằng bộ trong `hardware/`.
