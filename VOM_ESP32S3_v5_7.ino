/**
 * ============================================================================
 * DỰ ÁN: VOM ĐA NĂNG ESP32-S3-ZERO + MINI SCOPE + ĐO L DÙNG CHUNG 2 QUE ĐO
 * PHẦN CỨNG: Waveshare ESP32-S3-Zero (LDO 3.3V nội) + Boost 5V (qua SS24)
 *            + MC33202 + Relay NA5W-K (5V) + Transistor D865 + MAX6675
 *            + Màn hình tròn 1.28" TFT 240x240 (IC: GC9A01 SPI)
 * PHIÊN BẢN: v5.9 (Sửa nhận nhầm tụ thành trở, calib tụ 3 dải; calib áp 5 điểm; cỡ chữ 3..50)
 *            v5.8 (Menu Setting chữ đồng đều + menu Màu/Cỡ chữ/Font/Nền + hiệu ứng nổi; Scope AUTO V/div, font mới)
 *            v5.7 (Sửa đo R/C/Diode/L/BJT theo PCB đã rework K1+LC_L2, CALIB SCOPE có dạng sóng, giao diện màu theo chế độ)
 *
 * THƯ VIỆN BẮT BUỘC (Arduino Library Manager):
 *   - Adafruit GFX Library
 *   - Adafruit GC9A01A
 *   - (Vẫn hỗ trợ Board: "Waveshare ESP32-S3-Zero", USB CDC On Boot: "Enabled")
 * ============================================================================
 */

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <algorithm>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeMonoBold24pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeSerifBold24pt7b.h>
#include <Fonts/FreeSerifBold18pt7b.h>
#include <Fonts/FreeSerifBold12pt7b.h>
#include <Fonts/FreeSerifBold9pt7b.h>
#include <Fonts/FreeSerif9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeMono12pt7b.h>
#include <Fonts/FreeSerif12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSans24pt7b.h>
#include <Fonts/FreeMono18pt7b.h>
#include <Fonts/FreeMono24pt7b.h>
#include <Fonts/FreeSerif18pt7b.h>
#include <Fonts/FreeSerif24pt7b.h>
#include <Preferences.h>
#include <esp_adc/adc_continuous.h>
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>
#include <driver/pulse_cnt.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <nvs_flash.h>

#if !ARDUINO_USB_CDC_ON_BOOT
  #warning "KHUYEN CAO: Hay bat Tools -> USB CDC On Boot: Enabled trong Arduino IDE!"
#endif

// ============================================================================
// 1. BẢNG CHÂN KẾT NỐI ESP32-S3-ZERO (KHỚP 100% BOARD THỰC TẾ)
// ============================================================================
// --- HÀNG RÀO HEADER TRÁI (5V, GND, 3V3, GP1..GP6) ---
#define PIN_JOG_CENTER        18      // GP18: Nhấn giữa Jog Switch (Active LOW, RTC Wakeup GPIO18)
#define PIN_BTN_MAIN          PIN_JOG_CENTER // Phím bấm chính (nút giữa Jog)
#define PIN_SCOPE_IN          1       // GP1: Tín hiệu Volt/Scope từ MC33202 Chân 1 (ADC1_CH0)
#define PIN_JOG_DOWN          43      // Chân TX (GP43): Gạt Xuống Jog Switch (Active LOW)
#define PIN_QUE1_ADC          3       // GP3: Đọc áp Que 1 (ADC1_CH2)       // GP3: Đọc áp Que Đo 1 (qua 10k)
#define PIN_QUE2_ADC          4       // GP4: Đọc áp Que 2 (ADC1_CH3)       // GP4: Đọc áp Que Đo 2 (qua 10k)
#define PIN_QUE3_ADC          5       // GP5: Đọc áp Que 3 BJT (ADC1_CH4)
#define PIN_RLOW_QUE1         6       // GP6: Trở 330R Que 1       // GP6: Qua trở 330R nối Que Đo 1

// --- HÀNG RÀO HEADER PHẢI (TX, RX, GP13..GP7) ---
#define PIN_RLOW_QUE2         7       // GP7: Trở xả thấp 330R Que 2
#define PIN_VBAT_ADC          8       // GP8: Cầu chia đo Pin VBAT 100k/100k (ADC1_CH7)
#define PIN_PCNT_LC           9       // GP9: Nhận xung vuông đo L từ MC33202 Chân 7
#define PIN_RELAY_RLCD        10      // GP10: Kích Transistor đóng Relay K1 (RLCD: Trở, Tụ, Diode)
#define PIN_RLOW_QUE3         11      // GP11: Trở 330R Chân 3 BJT (ở hàng phải)      // GP11: Qua trở 330R nối Que Đo 3
#define PIN_R470K_QUE1        12      // GP12: Trở kéo cao 470k Que 1
#define PIN_R470K_QUE2        13      // GP13: Trở 470k Que 2 (ở hàng phải)      // GP13: Qua trở 470k nối Que Đo 2
#define PIN_JOG_UP            2       // GP2: Gạt Lên Jog Switch (Active LOW)
#define PIN_R470K_QUE3        44      // Chân RX (GP44): Trở kéo cao 470k Que 3

// --- CÁC CHÂN KẾT NỐI V5.4 ---
#define PIN_TFT_SCL           14      // GP14: GC9A01 SCL (SPI SCK)
#define PIN_TFT_SDA           15      // GP15: GC9A01 SDA (SPI MOSI)
#define PIN_RELAY_LC          16      // GP16: Kích Transistor đóng Relay K2 (Đo Cuộn Cảm L)
#define PIN_BUZZER            17      // GP17: Kích cọc LOA / CÒI (J_SPK)
#define PIN_TFT_BL            -1      // Màn hình 7 chân không dùng chân BLK (GP18 đã chuyển sang PIN_JOG_CENTER)
#define PIN_RMID_QUE1         38      // GP38: Trở 22k Que 1      // GP38: Trở 22k Que 1
#define PIN_RMID_QUE2         39      // GP39: Trở 22k Que 2      // GP39: Trở 22k Que 2
#define PIN_TFT_DC            40      // GP40: GC9A01 DC
#define PIN_TFT_CS            41      // GP41: GC9A01 CS
#define PIN_TFT_RST           42      // GP42: GC9A01 RST

// --- XUNG CHUẨN CAL 1KHZ & CẢM BIẾN NHIỆT ĐỘ MAX6675 CHỜ SẴN ---
// Module ESP32-S3-Zero KHÔNG đưa GP21 (chỉ nối LED WS2812), GP46, GP47 ra chân -> bỏ xung CAL, MAX6675 dùng chung GP38/GP39.
#define PIN_CAL_PWM           -1      // Không còn chân cho xung CAL 1kHz (cal_pwm_set() thành no-op)
#define PIN_MAX_CS            45      // GP45: Chân CS MAX6675
#define PIN_MAX_SCK           38      // GP38: SCK MAX6675 (dùng chung với trở 22k Que 1; MAX bỏ qua xung khi CS=HIGH)
#define PIN_MAX_SO            39      // GP39: SO MAX6675 (dùng chung với trở 22k Que 2; SO ở trạng thái Hi-Z khi CS=HIGH)

// Cấu hình xung còi & xung chuẩn CAL 1kHz
#define BUZZER_LEDC_RES       8
#define BUZZER_FREQ_CONT      2700    // Hz
#define CAL_PWM_FREQ          1000    // Hz (Sóng vuông chuẩn 1.000 kHz 50% duty)
#define CAL_PWM_RES           8

// Tham số phần cứng khớp 100% linh kiện SMD sẵn có
// Tham số cầu chia đo Bipolar +-50V với Vref = 1.65V (Rtop=940k, Rbot=26.7k)
#define DIVIDER_RATIO_VOLT    36.206f  // K = (940k + 26.7k) / 26.7k = 36.206
#define VOLT_VREF_MV          1650.0f  // Điểm mốc ảo 1.65V (Vref) cho tín hiệu xoay chiều AC/bipolar
#define VOLT_MAX_DISPLAY      50.5f    // Ngưỡng báo quá dải "OL"
#define R_LOW_REF             330.0f   // Trở dải thấp: 330 Ohm
#define R_MID_REF             22000.0f // Trở dải trung bình: 22 kOhm
#define R_HIGH_REF            470000.0f// Trở dải cao: 470 kOhm
#define R_PROBE_SERIES_DEF    0.0f   // Tổng 2 trở bảo vệ đầu que: 165R (NO1) + 165R (NO2)
#define C_CAL_LC              100.0e-9f// Tụ chuẩn đo L: 104 (100nF) [CẦN HIỆU CHUẨN]

// --- v5.7: hằng số mới ---
// Hở mạch => V_node = Vref => đọc ~+1.65V. Vùng này được coi là 0V (vào <0.06V, ra >0.10V quanh điểm hở)
#define VOLT_OPEN_ENTER     0.08f   // vào vùng 0V khi lệch điểm hở < 0.08V (2 lần đọc liên tiếp)
#define VOLT_OPEN_EXIT      0.13f   // ra khỏi vùng 0V khi lệch > 0.13V (2 lần đọc liên tiếp)
#define VOLT_ZERO_DEFAULT_MV  (-(VOLT_VREF_MV) / (DIVIDER_RATIO_VOLT)) // ≈ -45.6mV: Vin=0V -> Vadc = Vref*(1-1/K) ≈ 1604mV
#define C_DIGITAL_LN          1.386f    // ln(4): ngưỡng digital GPIO ≈ 0.75*Vdd -> t = 1.386*R*C (tinh chỉnh bằng CAL:C)
#define C_OPEN_THRESH_F       30.0e-12f // Điện dung (sau khi trừ ký sinh) phải > 30pF mới báo là tụ
#define L_FREQ_MIN_HZ         200.0f    // Giới hạn tần số đo L (MC33202 slew ~1V/us)
#define L_FREQ_MAX_HZ         250000.0f
#define SCOPE_CAL_REF_VPP_DEF 3.30f     // Biên độ xung CAL chuẩn (Vdd 3.3V)

// Cấu hình Scope DMA (83.333 kSPS)
#define SCOPE_SAMPLE_RATE     83333
#define SCOPE_DMA_FRAME_BYTES 1024
#define SCOPE_CAPTURE_SAMPLES 10240   // đủ chỗ tìm trigger cho 50Hz ở 20ms/div
#define SCOPE_DISPLAY_WIDTH   196

// ============================================================================
// 2. CẤU TRÚC TRẠNG THÁI & DỮ LIỆU FREERTOS
// ============================================================================
enum SystemState {
  STATE_VOLTMETER = 0,    // 1. Đo áp Bipolar +-50V (Relay K1/K2 TẮT -> NC)
  STATE_RES,              // 2. Đo Điện trở / Thông mạch (Relay K1 BẬT -> NO)
  STATE_INDUCTOR,         // 3. Đo Cuộn cảm L trên que đo (Relay K2 BẬT -> NO)
  STATE_BJT,              // 4. Đo BJT/MOSFET trên đế 3 lỗ riêng (Relay TẮT)
  STATE_OSCILLOSCOPE,     // 5. Scope vẽ sóng Bipolar +-50V + Bật xung CAL 1kHz
  STATE_TEMPERATURE,      // 6. Đo nhiệt độ MAX6675 (Relay TẮT, code chờ sẵn)
  STATE_CAPD              // v6.0: Đo Tụ điện / Diode (Relay K1 BẬT -> NO), đứng sau mode Trở khi chuyển mode
};


enum InputCmdType {
  CMD_NONE = 0,
  CMD_BTN_SHORT,
  CMD_BTN_DOUBLE,
  CMD_BTN_TRIPLE,
  CMD_BTN_LONG,
  CMD_BTN_MENU,
  CMD_BTN_POWER_OFF,
  CMD_JOG_UP,
  CMD_JOG_DOWN
};

// Cấu hình Cài đặt Hệ thống v5.4
enum UiMode {
  UI_MEASURING = 0,
  UI_CALIBRATION,
  UI_CALIB_EDIT,
  UI_SYSTEM_MENU,
  UI_BRIGHTNESS_EDIT,
  UI_AUTOOFF_EDIT,
  UI_BUZZER_EDIT,       // Chỉnh âm lượng còi thông mạch (0 = Tắt loa hoàn toàn)
  UI_THEME_MENU,        // Tùy chỉnh giao diện (Màu sắc từng mode, Cỡ chữ, Kiểu font, Restore Default)
  UI_SCOPE_CAL,         // v5.7: màn hình calib scope có dạng sóng xung chuẩn 1kHz
  UI_MENU_STYLE,        // v5.8: màu nền / màu chữ / cỡ chữ / font / hiệu ứng của phần Setting
  UI_VOLT_CAL,          // v5.9: danh sách 5 điểm calib điện áp
  UI_OTA                // v6.6: cập nhật firmware qua Wi-Fi
};

struct SystemSettings {
  uint8_t brightness_pct;   // Độ sáng màn hình (10 - 100%, mặc định 80%)
  uint16_t auto_off_sec;    // Thời gian tự tắt (0: Không tắt, 30, 60, 120, 180, 300, 600s)
  uint8_t buzzer_vol;       // Âm lượng loa (0 = Mute/Tắt hoàn toàn, 10 - 100%)
  uint8_t lang;             // 0 = Tiếng Việt, 1 = English
  uint8_t bg_theme;         // Giữ tương thích
};

#define UI_MODES_N 7   // 0=VOLT 1=TRO 2=L 3=BJT 4=SCOPE 5=NHIET 6=TU/DIODE
struct ModeColorCfg {
  uint8_t bg_idx;    // 0=Đen OLED, 1=Xuyên thấu, 2=Xanh Đêm, 3=Tím Than, 4=Xanh Rêu, 5=Đỏ Đô, 6=Xám Đậm, 7=Sáng
  uint8_t card_idx;  // 0=Tắt/Trong suốt, 1=Kính mờ, 2=Tối, 3=Xanh, 4=Lục, 5=Tím, 6=Đỏ
  uint8_t val_idx;   // Màu số đo: 0=Mặc định, 1..8 = Trắng, Cyan, Lục, Vàng, Cam, Hồng, Tím, Xanh nhạt
  uint8_t lbl_idx;   // Màu chú thích: 0=Mặc định, 1..6 = Trắng, Xám, Cyan, Vàng, Lục, Hồng
  uint8_t unit_idx;  // Màu đơn vị (như lbl_idx)
  uint8_t sub_idx;   // Màu thông tin phụ / trạng thái (như lbl_idx)
};

struct UiCustomConfig {
  uint8_t font_style;        // 0=SANS, 1=MONO, 2=SERIF
  uint8_t sz_val;            // cỡ số đo (pt, 3..50)
  uint8_t sz_lbl;            // cỡ chữ chú thích (pt, 3..50)
  uint8_t sz_sub;            // cỡ chữ phụ / gợi ý (pt, 3..50)
  uint8_t sz_title;          // cỡ tiêu đề chế độ đo (pt, 3..50)
  uint8_t preset;            // 0=Classic Black 1=Dark Blue 2=Graphite 3=Light 4=Custom
  ModeColorCfg modes[UI_MODES_N];
};
#define FONT_PT_MIN 3
#define FONT_PT_MAX 50
static const uint8_t kValPtOld[4] = { 12, 18, 24, 36 };   // chỉ để chuyển cấu hình cũ
static const uint8_t kLblPtOld[3] = { 9, 9, 12 };

// v5.8: Giao diện riêng của phần Setting và các menu con (lưu NVS "vom_menu")
struct MenuStyle {
  uint8_t ver;      // phiên bản cấu trúc (= 2)
  uint8_t bg;       // 0..6: kiểu nền
  uint8_t text;     // 0=Tự động, 1..7: màu chữ
  uint8_t hl;       // 0=Tự động, 1..6: màu thanh chọn
  uint8_t size;     // cỡ chữ dòng menu (pt, 3..50)
  uint8_t font;     // 0=SANS, 1=MONO, 2=SERIF
  uint8_t bold;     // 0=Thường, 1=Đậm
  uint8_t effect;   // 0=Tắt, 1=Hiệu ứng nổi khi cuộn / mở menu
  uint8_t title;    // cỡ tiêu đề (pt, 3..50)
  uint8_t note;     // cỡ chú thích / giá trị chân trang (pt, 3..50)
};
struct UiScheme { uint16_t bg, card, grid, accent, pill, text, muted, val, unit, lbl, sub; };   // v6.3: bộ màu giao diện
struct TFont { const GFXfont *f; float s; };   // font gốc + hệ số phóng => cỡ chữ bất kỳ
struct UiMenuTheme { uint8_t top[3], bot[3]; uint16_t card, edge, text, sub, hl; };
struct UiMenuColors { uint16_t card, edge, text, sub, hl, sel_text, title, good, bad; };
struct UiListItem { const char *label; char value[20]; uint16_t dot; };
struct UiAnim { int16_t key; int8_t sel; float sel_from, top_from, top_to; uint32_t t_move, t_open; };

#define SYS_MENU_N   13
static volatile uint32_t g_wipe_armed_ms = 0;    // v6.6: mục "Xoá sạch" cần nhấn 2 lần trong 4s
#define MENU_ROWS_N  11
#define MENU_EDIT_N  9
// 0 nền, 1 màu chữ, 2 màu chọn, 3 cỡ chữ, 4 cỡ tiêu đề, 5 cỡ chú thích, 6 font, 7 đậm, 8 hiệu ứng (0 = hàng cỡ chữ)
static const uint8_t kMenuRowN[MENU_EDIT_N] = { 8, 8, 7, 0, 0, 0, 3, 2, 2 };
static MenuStyle g_menu = { 2, 0, 0, 0, 9, 0, 1, 1, 12, 9 };
static int8_t g_ms_idx = 0;
static bool   g_ms_editing = false;
static bool   g_ui_anim_busy = false;   // true: đang chạy hiệu ứng -> Task_Display vẽ liên tục

static UiCustomConfig g_ui_cfg;
static int8_t  g_ui_menu_idx = 0;
static uint8_t g_ui_edit_mode = 0;
static bool    g_ui_editing = false;   // true: đang chỉnh giá trị của dòng được chọn (gạt lên/xuống đổi giá trị)
static uint8_t g_ui_cur_mode_idx = 0;   // mode đang vẽ (để lấy màu đơn vị/phụ đúng)
#define TR(vi, en) ((g_settings.lang == 1) ? (en) : (vi))
static volatile bool g_reset_filters_req = false;

static SystemSettings g_settings = { 80, 0, 80, 0, 0 };
static const uint16_t kAutoOffSteps[7] = { 30, 60, 120, 180, 300, 600, 0 };
static volatile bool g_backlight_dirty = true;
static volatile uint8_t g_autooff_idx = 6; // Mặc định TẮT Auto-Sleep
static volatile bool g_calib_from_scope = false;
static UiMode g_current_ui_mode = UI_MEASURING;
static SystemState g_prev_measure_state = STATE_VOLTMETER;
static int8_t g_sys_menu_idx = 0;
static int8_t g_calib_menu_idx = 0;
static uint32_t g_calib_saved_msg_ms = 0;
static volatile uint8_t g_calib_edit_target = 0; // 0=VBAT, 2=VOLT, 4=R, 5=C(nF), 6=L(uH)
static volatile float g_calib_ref_val = 0.0f;
static volatile float g_calib_meas_val = 0.0f;
static volatile float g_calib_raw_val = 0.0f;
static volatile uint8_t g_calib_step_idx = 1;
static volatile bool g_calib_meas_valid = false;
static volatile uint8_t g_calib_r_range = 0;
static volatile uint8_t g_calib_c_range = 0;   // 0=nhỏ, 1=vừa, 2=lớn
static bool g_serial_log_enabled = true;
static uint32_t g_last_activity_time = 0;
static bool g_screen_is_sleeping = false;

// Cấu trúc Calib 2 Ô: [GIÁ TRỊ SỐ] và [ĐƠN VỊ]
enum CalibFocus {
  CALIB_FOCUS_VALUE = 0,
  CALIB_FOCUS_UNIT
};
static CalibFocus g_calib_focus = CALIB_FOCUS_VALUE;
static uint8_t g_calib_unit_idx = 0; // 0: Ohm, 1: kOhm, 2: MOhm, 3: pF, 4: nF, 5: uF, 6: uH, 7: mH
static float g_calib_step_size = 1.0f;



#define VCAL_N 5
struct VoltCalPoint { float mv; float ref; };   // mV đọc tại ADC <-> điện áp chuẩn (ref = 0: ô trống)
static const float kVcalPreset[VCAL_N] = { 5.0f, 12.0f, 18.0f, 24.0f, 35.0f };
static int8_t g_vcal_idx = 0;
static uint8_t g_vcal_slot = 0;
static volatile float g_calib_meas_mv = 0.0f;

struct CalibrationData {
  float vbat_gain;        // Hệ số hiệu chuẩn điện áp Pin
  float volt_zero_raw;
  float volt_gain;
  float r_rds_on;         // Tinh chỉnh nội trở GPIO (~30 Ohm)
  float r_probe_series;   // Tổng trở hạn dòng nối tiếp 2 que (mặc định 330 Ohm)
  float r_gain_low;       // Hệ số nhân dải 330R
  float r_gain_mid;       // Hệ số nhân dải 22k
  float r_gain_high;      // Hệ số nhân dải 470k
  float c_par_rc;         // Điện dung ký sinh nhánh Que Đo 1-2
  float c_gain_small;     // Hệ số nhân dải tụ nhỏ (100pF - 100nF)
  float c_gain_22k;       // v6.6: Hệ số tụ dải 22k (~300nF - 30uF)
  float c_gain_large;     // Hệ số nhân dải tụ lớn (> 100nF)
  float c_par_lc;         // Điện dung ký sinh mạch dao động L
  float l_stray;          // Độ tự cảm ký sinh
  float l_gain;           // Hệ số nhân bù C_cal mạch L
  float temp_offset;      // Bù sai số cặp nhiệt K
  float scope_zero_mv;    // v5.5: Offset 0V của Scope (mV tại ADC, so với Vref)
  float scope_gain;       // v5.5: Hệ số biên độ Scope (độc lập với volt_gain của VOM)
  float scope_fs_corr;    // v5.5: Hệ số bù tần số lấy mẫu ADC thực / danh định
  float c_gain_mid;       // v5.9: Hệ số tụ dải vừa (~15nF - 1.5uF, nạp 470k)
  VoltCalPoint vpt[VCAL_N]; // v5.9: các điểm calib điện áp
};

struct MeasureResult {
  SystemState state;
  bool is_hold;
  bool is_rel_zero;
  bool has_voltage_hazard;
  bool relay_blocked_hv;
  bool low_battery;
  bool power_confirm;
  bool shutting_down;
  float vbat;
  uint8_t bat_percent;

  float voltage_dc;
  bool volt_over_limit;

  float scope_vpp;
  float scope_freq;
  uint8_t wave_data[SCOPE_DISPLAY_WIDTH];
  uint8_t timebase_idx;
  uint8_t scope_volt_idx; // 0=AUTO, 1..7 = 0.5V..25V/div
  uint8_t scope_vdiv_eff; // thang V/div thực đang vẽ (AUTO tự chọn)
  float scope_vdiv_val;   // v6.2: giá trị V/div thực (V), kể cả AUTO
  int8_t scope_pos;       // v6.2: độ dịch sóng (bước 0.25 ô)
  float scope_mean;       // v6.0: điện áp trung bình của khung sóng (V)
  int16_t scope_zero_y;   // v6.0: vị trí vạch 0V trong khung (0..96, có thể nằm ngoài khung)
  bool scope_hold;        // HOLD mode cho Oscilloscope
  uint8_t scope_adj_mode; // 0=time/div, 1=volt/div, 2=HOLD, 3=CAL
  float scope_vlow;       // Mức thấp (V) của xung vuông (trung bình mặt phẳng, đã calib)
  float scope_vhigh;      // Mức cao (V)
  float scope_duty;       // Duty (%)
  bool  scope_cal_ok;     // Thấy xung vuông ổn định (đủ điều kiện calib)

  float temperature_c;
  bool temp_open_circuit;
  bool is_fahrenheit;

  enum CompType { COMP_NONE, COMP_RESISTOR, COMP_CAPACITOR, COMP_INDUCTOR, COMP_DIODE, COMP_CONTINUITY } comp_type;
  float val_primary;
  char info_detail[24];

  char semi_result[24];
  uint8_t semi_pin_b;  // Chân BASE/GATE là que nào (1,2,3)
  uint8_t semi_pin_c;  // Chân COL/DRAIN là que nào
  uint8_t semi_pin_e;  // Chân EMI/SOURCE là que nào
  bool semi_is_npn;
  bool semi_is_fet;
  bool semi_is_ptype;
  uint8_t semi_kind;       // v6.1: SemiKind
  char semi_info[28];      // v6.1: thông số phụ (Vth, Vp, chân...)
};
enum SemiKind { SEMI_NONE = 0, SEMI_BJT, SEMI_MOS, SEMI_IGBT, SEMI_MOS_UNK, SEMI_JFET, SEMI_SCR, SEMI_TRIAC, SEMI_DIODE, SEMI_RES };
enum TpMode : uint8_t { TP_Z = 0, TP_L, TP_H, TP_PD, TP_PU };   // hở | 330R xuống | 330R lên | 470k xuống | 470k lên
// Số chân in trên đế (que 1 và 2 hiển thị đảo cho đúng thứ tự thực tế)
#define DISP_PIN(p) ((uint8_t)(((p) == 1) ? 2 : (((p) == 2) ? 1 : (p))))

SPIClass tftSPI(FSPI);
Adafruit_GC9A01A tft(&tftSPI, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST);
GFXcanvas16 *tft_canvas = nullptr;
Preferences prefs;

QueueHandle_t q_measure_result = NULL;
QueueHandle_t q_input_cmd = NULL;

TaskHandle_t hTaskInput = NULL;
TaskHandle_t hTaskMeasure = NULL;
TaskHandle_t hTaskDisplay = NULL;

CalibrationData calib;
volatile float g_last_raw_volt = 0.0f;
volatile int   g_last_raw_mv   = 1604;
volatile float g_last_raw_r    = 0.0f;
volatile float g_last_r_total  = 0.0f; // Tổng trở chưa trừ r_probe_series (dùng cho CAL:ZERO / CAL:R)
volatile uint8_t g_last_r_range = 0; // 0=low, 1=mid, 2=high
volatile float g_last_raw_c    = 0.0f;
volatile uint8_t g_last_c_range = 0;             // dải tụ vừa đo: 0=nhỏ, 1=vừa, 2=lớn
volatile float g_last_volt_mv = 1604.0f;
volatile float g_last_raw_l    = 0.0f;
volatile uint32_t g_btn_hold_ms = 0;
volatile bool g_in_power_confirm = false;
volatile float g_last_f_l = 0.0f;                  // Tần số thô mạch dao động L (Hz)
volatile bool g_k1_on = false, g_k2_on = false;    // Trạng thái relay K1/K2 (để DIAG)
volatile bool g_diag_request = false;              // Lệnh Serial DIAG -> Task_Measure thực thi
volatile bool g_dbg_bjt = false;                   // Bật log thô BJT qua Serial (lệnh BJT:DBG)
volatile int  g_dbg_rv[3][4];                      // mV thô từng dải R: v1_f, v2_f, v1_r, v2_r
// --- Scope: mức mặt phẳng xung vuông (mV tại ADC) đã lọc EMA, dùng calib 2 điểm ---
volatile float g_scope_sm_low = 0.0f, g_scope_sm_high = 0.0f, g_scope_sm_f_nom = 0.0f;
volatile bool  g_scope_sm_valid = false;
volatile uint32_t g_scope_last_ms = 0;
// --- Màn hình CALIB SCOPE ---
static float    g_scope_cal_ref_vpp = SCOPE_CAL_REF_VPP_DEF;
static uint8_t  g_scope_cal_field = 0;   // 0 = REF Vpp, 1 = TIMEBASE
static uint8_t  g_scope_cal_tb = 1;      // 500us/div
static bool     g_scope_cal_from_menu = false;
static uint32_t g_scope_cal_err_ms = 0;
static uint32_t g_calib_fail_msg_ms = 0;

adc_continuous_handle_t adc_cont_handle = NULL;
adc_cali_handle_t adc_cali_handle = NULL;
bool is_adc_continuous_running = false;
bool is_relay_on = false;
bool is_cal_pwm_on = false;
bool last_buzzer_state = false;

static uint16_t scope_samples[SCOPE_CAPTURE_SAMPLES];
static uint8_t  scope_dma_buf[SCOPE_DMA_FRAME_BYTES];

// Time/div CHUẨN (4 div x 49px = 196px) bằng bước lấy mẫu phân số (nội suy tuyến tính)
const float    TDIV_US[7]      = { 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f };
const char* TIME_DIV_LABELS[7] = {"200u","500u","1ms","2ms","5ms","10ms","20ms"};
#define MODE_N 7
// Thứ tự chuyển mode: Volt -> Trở -> Tụ/Diode -> L -> BJT -> Scope -> Nhiệt
static const uint8_t kModeOrder[MODE_N] = { STATE_VOLTMETER, STATE_RES, STATE_CAPD, STATE_INDUCTOR, STATE_BJT, STATE_OSCILLOSCOPE, STATE_TEMPERATURE };
static uint8_t mode_pos(uint8_t st) { for (uint8_t i = 0; i < MODE_N; i++) if (kModeOrder[i] == st) return i; return 0; }
static SystemState mode_step(SystemState st, int8_t dir) { return (SystemState)kModeOrder[(mode_pos(st) + MODE_N + dir) % MODE_N]; }

// Số mẫu ADC trên mỗi pixel: spp = time/div * fs_thực / 49px   (fs_thực = 83333 * scope_fs_corr)
float scope_spp(uint8_t idx) {
  return (TDIV_US[idx] * 1.0e-6f) * ((float)SCOPE_SAMPLE_RATE * calib.scope_fs_corr) / ((float)SCOPE_DISPLAY_WIDTH / 4.0f);
}
#define VOLT_DIV_N 14
#define VOLT_DIV_AUTO_MIN 2   // AUTO không phóng quá 0.5V/div (1 bước ADC ~30mV ở đầu que, phóng nữa chỉ thấy nhiễu)
const float VOLT_DIV_VALS[VOLT_DIV_N]   = { 0.0f, 0.2f, 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 8.0f, 10.0f, 15.0f, 20.0f, 25.0f };
const char* VOLT_DIV_LABELS[VOLT_DIV_N] = {"AUTO","0.2V","0.5V","1V","1.5V","2V","3V","4V","5V","8V","10V","15V","20V","25V"};

// v6.2: khung sóng cao 120px = 6 ô x 20px (trước: 96px = 4 ô x 24px). AUTO dùng bảng V/div mịn hơn
// để sóng luôn choán 4..5 ô (tối đa 5/6 khung) thay vì chỉ ~55%.
#define SCOPE_H       120
#define SCOPE_DIV_PX  20.0f
#define SCOPE_FILL_DIV 5.0f
#define AUTO_VDIV_N 21
static const float AUTO_VDIV[AUTO_VDIV_N] = { 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.8f, 1.0f, 1.2f, 1.5f, 2.0f, 2.5f,
                                              3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 10.0f, 12.0f, 15.0f, 20.0f, 25.0f };
static volatile int8_t g_scope_pos = 0;   // dịch sóng lên/xuống, bước 0.25 ô (+ = sóng đi lên), -12..+12
static void fmt_vdiv(char *out, size_t n, float v) {
  if (v < 1.0f)                              snprintf(out, n, "%.0fmV", v * 1000.0f);
  else if (fabsf(v - roundf(v)) < 0.05f)     snprintf(out, n, "%.0fV", v);
  else                                       snprintf(out, n, "%.1fV", v);
}

const uint8_t bitmap_ohm_8x8[] PROGMEM = {
  0b00111100, 0b01000010, 0b01000010, 0b01000010,
  0b00100100, 0b00100100, 0b11100111, 0b00000000
};

// ============================================================================
// 3. TIỆN ÍCH CÒI, XUNG CAL, RELAY, QUE ĐO & NVS
// ============================================================================
void buzzer_continuity_set(bool enable) {
  if (g_settings.buzzer_vol == 0) enable = false; // Tắt loa hoàn toàn (Mute)
  if (enable == last_buzzer_state) return;        // Tránh reset pha LEDC gây rè tiếng
  last_buzzer_state = enable;
  if (enable) {
    uint8_t vol = g_settings.buzzer_vol;
    if (vol > 100) vol = 100;
    uint32_t duty = (uint32_t)map(vol, 10, 100, 15, 128);
    if (vol < 10) duty = 15;
    ledcWrite(PIN_BUZZER, duty);
  } else {
    ledcWrite(PIN_BUZZER, 0);   // duty=0 → tắt còi
  }
}

void cal_pwm_set(bool enable) {
  if (PIN_CAL_PWM < 0) return;   // Module không có chân cho xung CAL
  if (enable == is_cal_pwm_on) return;
  is_cal_pwm_on = enable;
  if (enable) {
    ledcAttach(PIN_CAL_PWM, CAL_PWM_FREQ, CAL_PWM_RES);
    ledcWrite(PIN_CAL_PWM, 128); // 50% duty = 3.3Vpp 1.000kHz
  } else {
    ledcDetach(PIN_CAL_PWM);
    pinMode(PIN_CAL_PWM, OUTPUT);
    digitalWrite(PIN_CAL_PWM, LOW);
  }
}

void que_do_set_all_hiz() {
  pinMode(PIN_QUE1_ADC,   INPUT);
  pinMode(PIN_QUE2_ADC,   INPUT);
  pinMode(PIN_QUE3_ADC,   INPUT);
  pinMode(PIN_RLOW_QUE1,  INPUT);
  pinMode(PIN_RLOW_QUE2,  INPUT);
  pinMode(PIN_RLOW_QUE3,  INPUT);
  pinMode(PIN_RMID_QUE1,  INPUT);
  pinMode(PIN_RMID_QUE2,  INPUT);
  pinMode(PIN_R470K_QUE1, INPUT);
  pinMode(PIN_R470K_QUE2, INPUT);
  pinMode(PIN_R470K_QUE3, INPUT);
}

void set_screen_backlight(uint8_t pct) {
  if (pct > 100) pct = 100;
  if (pct < 10) pct = 10;
  g_settings.brightness_pct = pct;
  g_backlight_dirty = true; // Task_Display (Core 0) sẽ tự gửi lệnh SPI an toàn
}

void settings_save_nvs() {
  Preferences p;
  if (p.begin("vom_sys", false)) {
    p.putUChar("bright", g_settings.brightness_pct);
    p.putUShort("autooff2", g_settings.auto_off_sec);
    p.putUChar("buz_vol", g_settings.buzzer_vol);
    p.putUChar("lang", g_settings.lang);
    p.putUChar("bg_thm", g_settings.bg_theme);
    p.end();
  }
}

void settings_read_nvs() {
  Preferences p;
  if (p.begin("vom_sys", true)) {
    g_settings.brightness_pct = p.getUChar("bright", 80);
    g_settings.auto_off_sec   = p.getUShort("autooff2", 0);
    g_settings.buzzer_vol     = p.getUChar("buz_vol", 80);
    g_settings.lang           = p.getUChar("lang", 0);
    g_settings.bg_theme       = p.getUChar("bg_thm", 0);
    p.end();
  }
  if (g_settings.lang > 1) g_settings.lang = 0;
  if (g_settings.bg_theme > 5) g_settings.bg_theme = 0;
  if (g_settings.brightness_pct < 10 || g_settings.brightness_pct > 100) g_settings.brightness_pct = 80;
  if (g_settings.buzzer_vol > 100) g_settings.buzzer_vol = 80; // Cho phép 0% = Mute
  g_autooff_idx = 6; // Mặc định không tắt nếu không khớp bảng
  for (uint8_t i = 0; i < 7; i++) {
    if (kAutoOffSteps[i] == g_settings.auto_off_sec) { g_autooff_idx = i; break; }
  }
}

// Số lựa chọn và con trỏ giá trị cho từng dòng của menu "Tùy chỉnh giao diện"
// v6.4: MỘT cấu hình chung cho TẤT CẢ các chế độ (không chọn từng mode nữa)
// 0 THEME 1 MAU SO 2 MAU DON VI 3 MAU CHU THICH 4 MAU TT PHU 5 FONT 6 CO SO 7 CO TIEU DE 8 CO CHU THICH 9 CO TT PHU
// 10 MAC DINH 11 THOAT
// (Cỡ chữ / font / màu của menu Setting nằm ở menu "Mau menu" riêng)
#define UI_ROWS_N 14
#define UI_EDIT_N 12
#define TITLE_FG_N 11   // 0=Tự động, 1..10 = bảng màu
#define TITLE_BG_N 12   // 0=Theo mode, 1=Không nền, 2..11 = bảng màu
static const uint8_t kUiRowN[UI_EDIT_N] = { 8, 9, 7, 7, 7, 3, 0, 0, 0, 0, TITLE_BG_N, TITLE_FG_N };   // 0 = hàng cỡ chữ 3..50
static uint8_t g_title_fg[UI_MODES_N] = {0};   // v6.1: màu chữ tiêu đề từng mode (NVS "tfg")
static uint8_t g_title_bg[UI_MODES_N] = {0};   // v6.1: màu nền tiêu đề từng mode (NVS "tbg")
// v6.3: màu tùy chỉnh (theme số 3), đặt qua cổng USB: bg card grid accent pill text muted val unit lbl sub (RGB565)
static uint16_t g_custom_col[11] = { 0x0000, 0x10B1, 0x2A0C, 0x36DE, 0x0BEB, 0xFFFF, 0x7C49, 0xFFFF, 0x36DE, 0xB5F9, 0x7C49 };
uint8_t* ui_row_ptr(uint8_t row, uint8_t em) {
  ModeColorCfg &mc = g_ui_cfg.modes[em % UI_MODES_N];
  switch (row) {
    case 0:  return &g_ui_cfg.preset;
    case 1:  return &mc.val_idx;
    case 2:  return &mc.unit_idx;
    case 3:  return &mc.lbl_idx;
    case 4:  return &mc.sub_idx;
    case 5:  return &g_ui_cfg.font_style;
    case 6:  return &g_ui_cfg.sz_val;
    case 7:  return &g_ui_cfg.sz_title;
    case 8:  return &g_ui_cfg.sz_lbl;
    case 9:  return &g_ui_cfg.sz_sub;
    case 10: return &g_title_bg[em % UI_MODES_N];
    case 11: return &g_title_fg[em % UI_MODES_N];
  }
  return nullptr;
}

// Chép cấu hình màu của chế độ 0 sang mọi chế độ (một thông số chung cho tất cả)
void ui_cfg_unify_modes() {
  for (uint8_t m = 1; m < UI_MODES_N; m++) g_ui_cfg.modes[m] = g_ui_cfg.modes[0];
  for (uint8_t m = 1; m < UI_MODES_N; m++) { g_title_fg[m] = g_title_fg[0]; g_title_bg[m] = g_title_bg[0]; }
}

// v6.3: chọn theme = đưa mọi mode về "theo theme" (màu nằm trong bảng UiScheme), bỏ khung số
void ui_apply_preset(uint8_t p) {
  if (p > 7) return;
  for (uint8_t m = 0; m < UI_MODES_N; m++) {
    g_ui_cfg.modes[m].bg_idx   = 0;
    g_ui_cfg.modes[m].card_idx = 0;
    g_ui_cfg.modes[m].val_idx  = 0;
    g_ui_cfg.modes[m].unit_idx = 0;
    g_ui_cfg.modes[m].lbl_idx  = 0;
    g_ui_cfg.modes[m].sub_idx  = 0;
    g_title_fg[m] = 0;
    g_title_bg[m] = 0;
  }
  // Menu Setting đổi theo cùng bộ màu (Đen / Xanh biển / Xám khói / Đen)
  g_menu.bg = 7; g_menu.hl = 0; g_menu.text = 0; g_menu.bold = 0;   // 7 = menu lấy màu theo theme, chữ thường mảnh
  menu_cfg_save_nvs();
}

void ui_cfg_load_defaults() {
  g_ui_cfg.font_style = 0; // SANS
  g_ui_cfg.sz_val     = 36;
  g_ui_cfg.sz_lbl     = 8;  // <= 8: font 5x7 nhỏ như bản tham khảo
  g_ui_cfg.sz_sub     = 8;
  g_ui_cfg.sz_title   = 9;
  g_ui_cfg.preset     = 0; // Classic Black
  for (uint8_t m = 0; m < UI_MODES_N; m++) {
    g_ui_cfg.modes[m].bg_idx   = 0;
    g_ui_cfg.modes[m].card_idx = 0;
    g_ui_cfg.modes[m].val_idx  = 0;
    g_ui_cfg.modes[m].lbl_idx  = 0;
    g_ui_cfg.modes[m].unit_idx = 0;
    g_ui_cfg.modes[m].sub_idx  = 0;
    g_title_fg[m] = 0;
    g_title_bg[m] = 0;
  }
}

void ui_cfg_save_nvs() {
  Preferences p;
  if (p.begin("vom_ui", false)) {
    p.putBytes("cfg2", &g_ui_cfg, sizeof(UiCustomConfig));
    p.putBytes("tfg", g_title_fg, sizeof(g_title_fg));
    p.putBytes("tbg", g_title_bg, sizeof(g_title_bg));
    p.putBytes("ccol", g_custom_col, sizeof(g_custom_col));
    p.putUChar("v65", 1);
    p.end();
  }
}

void ui_cfg_read_nvs() {
  ui_cfg_load_defaults();
  Preferences p;
  bool v63 = false;
  if (p.begin("vom_ui", true)) {
    v63 = (p.getUChar("v65", 0) == 1);
    if (p.getBytesLength("ccol") == sizeof(g_custom_col)) p.getBytes("ccol", g_custom_col, sizeof(g_custom_col));
    p.end();
  }
  if (!v63) { ui_apply_preset(0); ui_cfg_save_nvs(); return; }   // v6.3: lần đầu lên bản mới => dùng bộ giao diện mặc định mới
  if (p.begin("vom_ui", true)) {
    if (p.getBytesLength("cfg2") == sizeof(UiCustomConfig)) {
      p.getBytes("cfg2", &g_ui_cfg, sizeof(UiCustomConfig));
    } else if (p.getBytesLength("cfg") == sizeof(UiCustomConfig)) {
      // Cấu hình bản cũ lưu CHỈ SỐ cỡ chữ -> đổi sang cỡ pt
      p.getBytes("cfg", &g_ui_cfg, sizeof(UiCustomConfig));
      g_ui_cfg.sz_val   = kValPtOld[g_ui_cfg.sz_val & 3];
      g_ui_cfg.sz_lbl   = kLblPtOld[g_ui_cfg.sz_lbl % 3];
      g_ui_cfg.sz_sub   = kLblPtOld[g_ui_cfg.sz_sub % 3];
      g_ui_cfg.sz_title = 9;
    }
    if (p.getBytesLength("tfg") == sizeof(g_title_fg)) p.getBytes("tfg", g_title_fg, sizeof(g_title_fg));
    if (p.getBytesLength("tbg") == sizeof(g_title_bg)) p.getBytes("tbg", g_title_bg, sizeof(g_title_bg));
    p.end();
  }
  if (g_ui_cfg.font_style > 2) g_ui_cfg.font_style = 0;
  if (g_ui_cfg.sz_val < FONT_PT_MIN || g_ui_cfg.sz_val > FONT_PT_MAX)       g_ui_cfg.sz_val = 36;
  if (g_ui_cfg.sz_lbl < FONT_PT_MIN || g_ui_cfg.sz_lbl > FONT_PT_MAX)       g_ui_cfg.sz_lbl = 8;
  if (g_ui_cfg.sz_sub < FONT_PT_MIN || g_ui_cfg.sz_sub > FONT_PT_MAX)       g_ui_cfg.sz_sub = 8;
  if (g_ui_cfg.sz_title < FONT_PT_MIN || g_ui_cfg.sz_title > FONT_PT_MAX)   g_ui_cfg.sz_title = 9;
  if (g_ui_cfg.preset > 7)     g_ui_cfg.preset = 0;
  for (uint8_t m = 0; m < UI_MODES_N; m++) {
    if (g_ui_cfg.modes[m].bg_idx > 7)   g_ui_cfg.modes[m].bg_idx = 0;
    g_ui_cfg.modes[m].card_idx = 0;   // v6.3: đã bỏ "Khung số"
    if (g_ui_cfg.modes[m].val_idx > 8)  g_ui_cfg.modes[m].val_idx = 0;
    if (g_ui_cfg.modes[m].lbl_idx > 6)  g_ui_cfg.modes[m].lbl_idx = 0;
    if (g_ui_cfg.modes[m].unit_idx > 6) g_ui_cfg.modes[m].unit_idx = 0;
    if (g_ui_cfg.modes[m].sub_idx > 6)  g_ui_cfg.modes[m].sub_idx = 0;
    if (g_title_fg[m] >= TITLE_FG_N)    g_title_fg[m] = 0;
    if (g_title_bg[m] >= TITLE_BG_N)    g_title_bg[m] = 0;
  }
  ui_cfg_unify_modes();   // v6.4: một cấu hình chung cho mọi chế độ
}

void menu_cfg_load_defaults() {
  g_menu = { 2, 7, 0, 0, 9, 0, 0, 1, 12, 9 };
}

void menu_cfg_save_nvs() {
  Preferences p;
  if (p.begin("vom_menu", false)) {
    p.putBytes("style2", &g_menu, sizeof(MenuStyle));
    p.end();
  }
}

void menu_cfg_read_nvs() {
  menu_cfg_load_defaults();
  Preferences p;
  if (p.begin("vom_menu", true)) {
    if (p.getBytesLength("style2") == sizeof(MenuStyle)) {
      p.getBytes("style2", &g_menu, sizeof(MenuStyle));
    } else if (p.getBytesLength("style") == 8) {      // cấu hình v5.8
      uint8_t o[8];
      p.getBytes("style", o, 8);
      g_menu = { 2, o[1], o[2], o[3], (uint8_t)(o[4] ? 12 : 9), o[5], o[6], o[7], 12, 9 };
    }
    p.end();
  }
  if (g_menu.ver != 2) menu_cfg_load_defaults();
  for (uint8_t r = 0; r < MENU_EDIT_N; r++) {
    uint8_t *v = menu_row_ptr(r);
    if (!v) continue;
    if (kMenuRowN[r] == 0) { if (*v < FONT_PT_MIN || *v > FONT_PT_MAX) *v = (r == 4) ? 12 : 9; }
    else if (*v >= kMenuRowN[r]) *v = 0;
  }
}

uint8_t* menu_row_ptr(uint8_t row) {
  switch (row) {
    case 0: return &g_menu.bg;
    case 1: return &g_menu.text;
    case 2: return &g_menu.hl;
    case 3: return &g_menu.size;
    case 4: return &g_menu.title;
    case 5: return &g_menu.note;
    case 6: return &g_menu.font;
    case 7: return &g_menu.bold;
    case 8: return &g_menu.effect;
  }
  return nullptr;
}

// v6.4: chỉ 4 cỡ chữ gốc thật sự khác nhau (9/12/18/24) nên mỗi nấc nhảy sang cỡ kế tiếp (trước: 1pt/nấc, nhiều nấc trông y hệt nhau)
uint8_t font_pt_step(uint8_t v, bool up) {
  if (v < FONT_PT_MIN) v = FONT_PT_MIN;
  if (up) return (v >= FONT_PT_MAX) ? FONT_PT_MIN : v + 1;
  return (v <= FONT_PT_MIN) ? FONT_PT_MAX : v - 1;
}

void screen_wake_up() {
  if (g_screen_is_sleeping) {
    g_screen_is_sleeping = false;
    g_backlight_dirty = true;
    g_last_activity_time = millis();
  }
}

void screen_sleep() {
  if (!g_screen_is_sleeping) {
    g_screen_is_sleeping = true;
  }
}

void relay_set_mode(SystemState target_state) {
  static SystemState current_relay_state = (SystemState)-1;
  // Tránh giật relay: nếu trạng thái không đổi, giữ nguyên tiếp điểm không kích lại
  if (target_state == STATE_CAPD) target_state = STATE_RES;   // cùng cấu hình relay, không kích lại
  if (target_state == current_relay_state) return;

  que_do_set_all_hiz();
  buzzer_continuity_set(false);

  // BREAK-BEFORE-MAKE: Luôn ngắt cả 2 relay trước, delay 15ms để tiếp điểm nhả hoàn toàn
  digitalWrite(PIN_RELAY_RLCD, LOW);
  digitalWrite(PIN_RELAY_LC, LOW);
  g_k1_on = false; g_k2_on = false;
  vTaskDelay(pdMS_TO_TICKS(15));

  uint32_t settle_ms = 20;
  if (target_state == STATE_RES || target_state == STATE_BJT) {
    // RLCD & BJT: Đóng Relay K1 để Que 1 & Que 2 nối vào ma trận QUE_TEST_NODE
    digitalWrite(PIN_RELAY_RLCD, HIGH);
    g_k1_on = true;
    is_relay_on = true;
  } else if (target_state == STATE_INDUCTOR) {
    // Đo L: PHẢI đóng CẢ K1 và K2. K1 tắt thì que 2 bị nối GND (NC2), mạch dao động mất bias Vref -> không dao động.
    digitalWrite(PIN_RELAY_RLCD, HIGH);
    g_k1_on = true;
    vTaskDelay(pdMS_TO_TICKS(10));
    digitalWrite(PIN_RELAY_LC, HIGH);
    g_k2_on = true;
    is_relay_on = false;
    settle_ms = 180; // RC bias/ngưỡng của mạch dao động cần ~10ms/hằng số -> chờ ổn định trước khi đếm tần số
  } else {
    // Volt / Scope: Cả 2 relay đều ngắt (NC1 đưa Que 1 vào cầu chia 940k, NC2 nối Que 2 xuống GND)
    is_relay_on = false;
  }
  current_relay_state = target_state;
  vTaskDelay(pdMS_TO_TICKS(settle_ms));
}

void relay_set_rlcd_mode(bool enable_rlcd) {
  relay_set_mode(enable_rlcd ? STATE_RES : STATE_VOLTMETER);
}

// Delay không chặn nút bấm (chia lát 25ms, tự thoát nếu có lệnh mới)
bool delay_check_cmd(uint32_t total_ms) {
  uint32_t elapsed = 0;
  InputCmdType peek_cmd;
  while (elapsed < total_ms) {
    if (xQueuePeek(q_input_cmd, &peek_cmd, 0) == pdTRUE) return true; // Có lệnh -> thoát ngay
    uint32_t step = (total_ms - elapsed > 25) ? 25 : (total_ms - elapsed);
    vTaskDelay(pdMS_TO_TICKS(step));
    elapsed += step;
  }
  return false;
}

void calib_load_defaults() {
  calib.vbat_gain      = 1.000f;
  calib.volt_zero_raw  = VOLT_ZERO_DEFAULT_MV;
  calib.volt_gain      = 1.000f;
  calib.r_rds_on       = 30.0f;
  calib.r_probe_series = R_PROBE_SERIES_DEF;
  calib.r_gain_low     = 1.000f;
  calib.r_gain_mid     = 1.000f;
  calib.r_gain_high    = 1.000f;
  calib.c_par_rc       = 35.0e-12f;
  calib.c_gain_small   = 1.000f;
  calib.c_gain_large   = 1.000f;
  calib.c_gain_22k     = 1.000f;
  calib.c_par_lc       = 20.0e-12f;
  calib.l_stray        = 0.20e-6f;
  calib.l_gain         = 1.000f;
  calib.temp_offset    = 0.0f;
  calib.scope_zero_mv  = VOLT_ZERO_DEFAULT_MV;
  calib.scope_gain     = 1.000f;
  calib.scope_fs_corr  = 1.000f;
  calib.c_gain_mid     = 1.000f;
  memset(calib.vpt, 0, sizeof(calib.vpt));
}

void calib_read_nvs() {
  prefs.begin("vom_cal4", true);
  calib.vbat_gain      = prefs.getFloat("vb_gain", 1.000f);
  calib.volt_zero_raw  = prefs.getFloat("v_zraw", VOLT_ZERO_DEFAULT_MV);
  calib.volt_gain      = prefs.getFloat("v_gain", 1.000f);
  calib.r_rds_on       = prefs.getFloat("r_rds",  30.0f);
  calib.r_probe_series = prefs.getFloat("r_ser",  R_PROBE_SERIES_DEF);
  calib.r_gain_low     = prefs.getFloat("rg_lo",  1.000f);
  calib.r_gain_mid     = prefs.getFloat("rg_mi",  1.000f);
  calib.r_gain_high    = prefs.getFloat("rg_hi",  1.000f);
  calib.c_par_rc       = prefs.getFloat("c_prc",  35.0e-12f);
  calib.c_gain_small   = prefs.getFloat("cg_sm",  1.000f);
  calib.c_gain_large   = prefs.getFloat("cg_lg2", 1.000f);   // khoá mới: cách đo dải lớn đã đổi
  calib.c_gain_22k     = prefs.getFloat("cg_22",  1.000f);
  calib.c_par_lc       = prefs.getFloat("c_plc",  20.0e-12f);
  calib.l_stray        = prefs.getFloat("l_str",  0.20e-6f);
  calib.l_gain         = prefs.getFloat("l_gain", 1.000f);
  calib.temp_offset    = prefs.getFloat("t_off",  0.0f);
  calib.scope_zero_mv  = prefs.getFloat("s_zero", VOLT_ZERO_DEFAULT_MV);
  calib.scope_gain     = prefs.getFloat("s_gain", 1.000f);
  calib.scope_fs_corr  = prefs.getFloat("s_fs",   1.000f);
  calib.c_gain_mid     = prefs.getFloat("cg_md",  1.000f);
  memset(calib.vpt, 0, sizeof(calib.vpt));
  if (prefs.getBytesLength("v_pts") == sizeof(calib.vpt)) prefs.getBytes("v_pts", calib.vpt, sizeof(calib.vpt));
  prefs.end();
}

void calib_save_nvs() {
  prefs.begin("vom_cal4", false);
  prefs.putFloat("vb_gain", calib.vbat_gain);
  prefs.putFloat("v_zraw", calib.volt_zero_raw);
  prefs.putFloat("v_gain", calib.volt_gain);
  prefs.putFloat("r_rds",  calib.r_rds_on);
  prefs.putFloat("r_ser",  calib.r_probe_series);
  prefs.putFloat("rg_lo",  calib.r_gain_low);
  prefs.putFloat("rg_mi",  calib.r_gain_mid);
  prefs.putFloat("rg_hi",  calib.r_gain_high);
  prefs.putFloat("c_prc",  calib.c_par_rc);
  prefs.putFloat("cg_sm",  calib.c_gain_small);
  prefs.putFloat("cg_lg2", calib.c_gain_large);
  prefs.putFloat("cg_22",  calib.c_gain_22k);
  prefs.putFloat("c_plc",  calib.c_par_lc);
  prefs.putFloat("l_str",  calib.l_stray);
  prefs.putFloat("l_gain", calib.l_gain);
  prefs.putFloat("t_off",  calib.temp_offset);
  prefs.putFloat("s_zero", calib.scope_zero_mv);
  prefs.putFloat("s_gain", calib.scope_gain);
  prefs.putFloat("s_fs",   calib.scope_fs_corr);
  prefs.putFloat("cg_md",  calib.c_gain_mid);
  prefs.putBytes("v_pts",  calib.vpt, sizeof(calib.vpt));
  prefs.end();
}

// ----------------------------------------------------------------------------
// CALIB ĐIỆN ÁP NHIỀU ĐIỂM: nội suy tuyến tính từng đoạn giữa điểm 0V và các điểm đã lưu
// ----------------------------------------------------------------------------
uint8_t volt_cal_count() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < VCAL_N; i++) if (calib.vpt[i].ref != 0.0f) n++;
  return n;
}

// Đổi mV tại ADC -> điện áp que đo
float volt_from_mv(float mv) {
  const float zero = VOLT_VREF_MV + calib.volt_zero_raw;
  float d = mv - zero;
  float side = (d >= 0.0f) ? 1.0f : -1.0f;
  float px[VCAL_N], py[VCAL_N];
  uint8_t n = 0;
  // Ưu tiên điểm cùng dấu; phía không có điểm nào (thường là áp âm) thì lấy đối xứng phía kia
  for (uint8_t pass = 0; pass < 2 && n == 0; pass++) {
    float want = (pass == 0) ? side : -side;
    for (uint8_t i = 0; i < VCAL_N; i++) {
      float x = (calib.vpt[i].mv - zero) * want;
      float y = calib.vpt[i].ref * want;
      if (calib.vpt[i].ref == 0.0f || x < 3.0f || y <= 0.0f) continue;
      uint8_t k = n++;
      while (k > 0 && px[k - 1] > x) { px[k] = px[k - 1]; py[k] = py[k - 1]; k--; }
      px[k] = x; py[k] = y;
    }
  }
  if (n == 0) return (d / 1000.0f) * DIVIDER_RATIO_VOLT * calib.volt_gain;   // chưa có điểm: 1 hệ số như cũ

  float a = fabsf(d);
  float x0 = 0.0f, y0 = 0.0f, x1 = px[0], y1 = py[0];
  for (uint8_t i = 1; i < n && a > x1; i++) {      // ngoài điểm cuối: kéo dài độ dốc đoạn cuối
    x0 = x1; y0 = y1; x1 = px[i]; y1 = py[i];
  }
  if (x1 - x0 < 1.0f) return side * a * (y1 / x1);
  return side * (y0 + (a - x0) * (y1 - y0) / (x1 - x0));
}

// Lưu một điểm; từ chối điểm vô lý (sai dấu, lệch quá xa, trùng / ngược thứ tự điểm khác)
bool volt_cal_set(uint8_t slot, float mv, float ref) {
  if (slot >= VCAL_N || fabsf(ref) < 0.3f || fabsf(ref) > 55.0f) return false;
  const float zero = VOLT_VREF_MV + calib.volt_zero_raw;
  float d = mv - zero;
  if (d * ref <= 0.0f) return false;
  float ratio = ref / ((d / 1000.0f) * DIVIDER_RATIO_VOLT);
  if (ratio < 0.6f || ratio > 1.6f) return false;
  for (uint8_t i = 0; i < VCAL_N; i++) {
    if (i == slot || calib.vpt[i].ref == 0.0f || calib.vpt[i].ref * ref < 0.0f) continue;
    float dx = fabsf(d) - fabsf(calib.vpt[i].mv - zero);
    float dy = fabsf(ref) - fabsf(calib.vpt[i].ref);
    if (fabsf(dx) < 5.0f || dx * dy <= 0.0f) return false;
  }
  calib.vpt[slot].mv = mv;
  calib.vpt[slot].ref = ref;
  return true;
}

// ============================================================================
// 4. ĐỌC ADC NỘI LỌC TRUNG VỊ
// ============================================================================
int read_internal_adc_filtered(uint8_t gpio_pin, uint8_t samples) {
  if (is_adc_continuous_running) return 0;
  if (samples < 1) samples = 1;
  if (samples > 64) samples = 64;

  int buf[64];
  for (int i = 0; i < samples; i++) {
    buf[i] = analogReadMilliVolts(gpio_pin);
  }

  for (int i = 0; i < samples - 1; i++) {
    for (int j = i + 1; j < samples; j++) {
      if (buf[i] > buf[j]) {
        int tmp = buf[i]; buf[i] = buf[j]; buf[j] = tmp;
      }
    }
  }

  if (samples < 8) return buf[samples / 2];

  int start = samples / 4;
  int end   = samples - start;
  int32_t sum = 0;
  for (int i = start; i < end; i++) {
    sum += buf[i];
  }
  return (int)(sum / (end - start));
}

// Đọc burst theo cửa sổ thời gian (bội số 20ms => triệt 50Hz, 100ms triệt cả 50Hz & 60Hz),
// bỏ 15% mẫu thấp + 15% mẫu cao (Outlier Rejection) rồi lấy trung bình phần giữa.
static int16_t g_vburst[1280];
float adc_burst_trimmed_mv(uint32_t window_us) {
  uint16_t n = 0;
  uint32_t t0 = micros();
  while ((micros() - t0) < window_us && n < 1280) {
    g_vburst[n++] = (int16_t)analogReadMilliVolts(PIN_SCOPE_IN);
    delayMicroseconds(110);
  }
  if (n < 16) return (float)analogReadMilliVolts(PIN_SCOPE_IN);
  std::sort(g_vburst, g_vburst + n);
  uint16_t cut = n * 15 / 100;
  int32_t sum = 0;
  for (uint16_t i = cut; i < n - cut; i++) sum += g_vburst[i];
  return (float)sum / (float)(n - 2 * cut);
}

float read_voltmeter_dc(uint16_t samples) {
  // samples quy đổi ra cửa sổ thời gian: 64 => 20ms, 320 => 100ms, 640 => 200ms
  uint32_t window_us = (uint32_t)samples * 312UL;
  if (window_us < 20000UL) window_us = 20000UL;
  if (window_us > 200000UL) window_us = 200000UL;
  float mv_in_f = adc_burst_trimmed_mv(window_us);
  g_last_raw_mv = (int)(mv_in_f + 0.5f); // Lưu mV thực để CAL:ZERO chuẩn xác
  // Đo Bipolar: Điểm mốc 0V tương ứng với (VOLT_VREF_MV + calib.volt_zero_raw)
  g_last_volt_mv = mv_in_f;
  float v_cal = volt_from_mv(mv_in_f);
  g_last_raw_volt = v_cal;
  return v_cal; // Hỗ trợ cả áp âm và áp dương (-50V .. +50V)
}

// ============================================================================
// 5. DRIVER ADC CONTINUOUS (KHỞI TẠO KHI VÀO SCOPE, DEINIT KHI RỜI SCOPE)
// ============================================================================
void init_adc_cali_once() {
  if (adc_cali_handle != NULL) return;
  adc_cali_curve_fitting_config_t cali_cfg = {};
  cali_cfg.unit_id  = ADC_UNIT_1;
  cali_cfg.atten    = ADC_ATTEN_DB_12;
  cali_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
  if (adc_cali_create_scheme_curve_fitting(&cali_cfg, &adc_cali_handle) != ESP_OK) {
    adc_cali_handle = NULL;
  }
}

void start_scope_stream() {
  if (is_adc_continuous_running) return;
  if (adc_cont_handle == NULL) {
    adc_continuous_handle_cfg_t h_cfg = {};
    h_cfg.max_store_buf_size = 4096;
    h_cfg.conv_frame_size    = SCOPE_DMA_FRAME_BYTES;
    if (adc_continuous_new_handle(&h_cfg, &adc_cont_handle) != ESP_OK) {
      adc_cont_handle = NULL;
      return;
    }

    adc_digi_pattern_config_t pattern = {};
    pattern.atten     = ADC_ATTEN_DB_12;
    pattern.channel   = ADC_CHANNEL_0; // GP1
    pattern.unit      = ADC_UNIT_1;
    pattern.bit_width = SOC_ADC_DIGI_MAX_BITWIDTH;

    adc_continuous_config_t dig_cfg = {};
    dig_cfg.sample_freq_hz = SCOPE_SAMPLE_RATE;
    dig_cfg.conv_mode      = ADC_CONV_SINGLE_UNIT_1;
    dig_cfg.format         = ADC_DIGI_OUTPUT_FORMAT_TYPE2;
    dig_cfg.pattern_num    = 1;
    dig_cfg.adc_pattern    = &pattern;

    if (adc_continuous_config(adc_cont_handle, &dig_cfg) != ESP_OK) {
      adc_continuous_deinit(adc_cont_handle);
      adc_cont_handle = NULL;
      return;
    }
  }
  if (adc_continuous_start(adc_cont_handle) == ESP_OK) {
    is_adc_continuous_running = true;
  }
}

void stop_scope_stream() {
  if (is_adc_continuous_running && adc_cont_handle) {
    adc_continuous_stop(adc_cont_handle);
    is_adc_continuous_running = false;
  }
  // Deinit hoàn toàn handle DMA khi rời Scope để không xung đột với analogReadMilliVolts (Mục 12)
  if (adc_cont_handle) {
    adc_continuous_deinit(adc_cont_handle);
    adc_cont_handle = NULL;
  }
}

int raw_to_calibrated_mv(uint16_t raw_val) {
  int mv = 0;
  if (adc_cali_handle && adc_cali_raw_to_voltage(adc_cali_handle, raw_val, &mv) == ESP_OK) {
    return mv;
  }
  return (int)((float)raw_val * 3100.0f / 4095.0f);
}

float measure_freq_pcnt_gpio(uint8_t gpio_num, uint32_t gate_ms) {
  pcnt_unit_config_t unit_cfg = {};
  unit_cfg.low_limit  = -1;
  unit_cfg.high_limit = 30000;
  pcnt_unit_handle_t unit = NULL;
  if (pcnt_new_unit(&unit_cfg, &unit) != ESP_OK) return 0.0f;

  pcnt_chan_config_t chan_cfg = {};
  chan_cfg.edge_gpio_num  = gpio_num;
  chan_cfg.level_gpio_num = -1;
  pcnt_channel_handle_t chan = NULL;
  if (pcnt_new_channel(unit, &chan_cfg, &chan) != ESP_OK) {
    pcnt_del_unit(unit);
    return 0.0f;
  }

  pcnt_channel_set_edge_action(chan, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD);
  pcnt_unit_enable(unit);
  pcnt_unit_clear_count(unit);
  pcnt_unit_start(unit);
  vTaskDelay(pdMS_TO_TICKS(gate_ms));
  pcnt_unit_stop(unit);

  int count = 0;
  pcnt_unit_get_count(unit, &count);
  pcnt_unit_disable(unit);
  pcnt_del_channel(chan);
  pcnt_del_unit(unit);

  return (float)count * (1000.0f / (float)gate_ms);
}

// Đổi mã ADC (có phần lẻ) sang mV bằng nội suy tuyến tính giữa 2 mốc cách 32 mã -> tránh sai số lượng tử khi tín hiệu CAL chỉ ~91mVpp
float raw_to_mv_f(float raw) {
  int base = ((int)raw / 32) * 32;
  if (base > 4040) base = 4040;
  float m0 = (float)raw_to_calibrated_mv(base);
  float m1 = (float)raw_to_calibrated_mv(base + 32);
  return m0 + (raw - (float)base) * (m1 - m0) / 32.0f;
}

void process_oscilloscope_burst(MeasureResult &res, uint8_t &tb_idx, uint8_t volt_idx, bool &auto_set_req) {
  if (!is_adc_continuous_running) return;

  uint32_t dummy_read = 0;
  while (adc_continuous_read(adc_cont_handle, scope_dma_buf, SCOPE_DMA_FRAME_BYTES, &dummy_read, 0) == ESP_OK) {
    if (dummy_read == 0) break;
  }

  int total = 0;
  uint32_t t_wait = millis();
  while (total < SCOPE_CAPTURE_SAMPLES && (millis() - t_wait < 200)) {
    uint32_t bytes_read = 0;
    esp_err_t ret = adc_continuous_read(adc_cont_handle, scope_dma_buf, SCOPE_DMA_FRAME_BYTES, &bytes_read, pdMS_TO_TICKS(20));
    if (ret == ESP_OK && bytes_read > 0) {
      int n = bytes_read / SOC_ADC_DIGI_RESULT_BYTES;
      for (int i = 0; i < n && total < SCOPE_CAPTURE_SAMPLES; i++) {
        adc_digi_output_data_t *p = (adc_digi_output_data_t *)&scope_dma_buf[i * SOC_ADC_DIGI_RESULT_BYTES];
        if (p->type2.unit == 0 && p->type2.channel == ADC_CHANNEL_0) {
          scope_samples[total++] = p->type2.data;
        }
      }
    }
  }

  if (total < 200) return;

  // Tìm min/max loại nhiễu gai đơn mẫu (dùng mức thứ 3 nhỏ nhất và lớn nhất)
  uint16_t min1 = 4095, min2 = 4095, min3 = 4095;
  uint16_t max1 = 0, max2 = 0, max3 = 0;
  for (int i = 0; i < total; i++) {
    uint16_t v = scope_samples[i];
    if (v < min1)      { min3 = min2; min2 = min1; min1 = v; }
    else if (v < min2) { min3 = min2; min2 = v; }
    else if (v < min3) { min3 = v; }

    if (v > max1)      { max3 = max2; max2 = max1; max1 = v; }
    else if (v > max2) { max3 = max2; max2 = v; }
    else if (v > max3) { max3 = v; }
  }

  // Hệ số riêng của Scope (scope_gain, scope_zero_mv) - độc lập với VOM DC
  const float k_volt  = DIVIDER_RATIO_VOLT * calib.scope_gain;
  const float mv_zero = VOLT_VREF_MV + calib.scope_zero_mv;
  int min_mv = raw_to_calibrated_mv(min3);
  int max_mv = raw_to_calibrated_mv(max3);
  res.scope_vpp = ((float)(max_mv - min_mv) / 1000.0f) * k_volt;

  int span = (int)max3 - (int)min3;
  int mid  = ((int)max3 + (int)min3) / 2;
  int hyst = span / 16;
  if (hyst < 25) hyst = 25;

  int trig_hi = mid + hyst;
  int trig_lo = mid - hyst;

  const float spp = scope_spp(tb_idx);                       // mẫu/pixel (phân số)
  int win = (int)((float)SCOPE_DISPLAY_WIDTH * spp) + 2;     // số mẫu cần cho 1 khung hình
  int max_trig_search = total - win;
  if (max_trig_search < 1) max_trig_search = 1;

  int trigger_idx = -1;
  int cross_count = 0;
  int first_cross = -1, last_cross = -1;
  bool armed = (scope_samples[0] < trig_lo);

  for (int i = 1; i < total; i++) {
    if (!armed && scope_samples[i] < trig_lo) {
      armed = true;
    } else if (armed && scope_samples[i] >= trig_hi) {
      armed = false;
      if (trigger_idx == -1 && i < max_trig_search) {
        trigger_idx = i;
      }
      cross_count++;
      if (first_cross == -1) first_cross = i;
      last_cross = i;
    }
  }
  if (trigger_idx == -1) trigger_idx = 0;

  float f_nom = 0.0f; // Tần số theo fs danh định 83333Hz (chưa nhân scope_fs_corr)
  if (cross_count > 1 && last_cross > first_cross) {
    float avg_period = (float)(last_cross - first_cross) / (float)(cross_count - 1);
    f_nom = (float)SCOPE_SAMPLE_RATE / avg_period;
  }
  res.scope_freq = f_nom * calib.scope_fs_corr;

  // --- Mức mặt phẳng trên/dưới (trung bình) + duty: cơ sở calib 2 điểm, ít nhiễu hơn min3/max3 ---
  {
    int hi_th = mid + span / 4;
    int lo_th = mid - span / 4;
    int32_t s_hi = 0, s_lo = 0;
    int n_hi = 0, n_lo = 0, n_above = 0;
    for (int i = 0; i < total; i++) {
      int v = scope_samples[i];
      if (v > mid) n_above++;
      if (v >= hi_th)      { s_hi += v; n_hi++; }
      else if (v <= lo_th) { s_lo += v; n_lo++; }
    }
    res.scope_duty = 100.0f * (float)n_above / (float)total;
    if (span >= 20 && n_hi >= 20 && n_lo >= 20) {
      float vh = raw_to_mv_f((float)s_hi / (float)n_hi);
      float vl = raw_to_mv_f((float)s_lo / (float)n_lo);
      if (!g_scope_sm_valid || fabsf(vh - g_scope_sm_high) > 20.0f || fabsf(vl - g_scope_sm_low) > 20.0f) {
        g_scope_sm_high = vh; g_scope_sm_low = vl; g_scope_sm_valid = true;
      } else {
        g_scope_sm_high = g_scope_sm_high + 0.15f * (vh - g_scope_sm_high);
        g_scope_sm_low  = g_scope_sm_low  + 0.15f * (vl - g_scope_sm_low);
      }
      if (f_nom > 0.0f) {
        if (g_scope_sm_f_nom <= 0.0f || fabsf(f_nom - g_scope_sm_f_nom) > 0.05f * g_scope_sm_f_nom) g_scope_sm_f_nom = f_nom;
        else g_scope_sm_f_nom = g_scope_sm_f_nom + 0.15f * (f_nom - g_scope_sm_f_nom);
      }
    } else {
      g_scope_sm_valid = false;
    }
    g_scope_last_ms = millis();
    res.scope_cal_ok = g_scope_sm_valid;
    if (g_scope_sm_valid) {
      res.scope_vlow  = ((g_scope_sm_low  - mv_zero) / 1000.0f) * k_volt;
      res.scope_vhigh = ((g_scope_sm_high - mv_zero) / 1000.0f) * k_volt;
    } else {
      res.scope_vlow = 0.0f; res.scope_vhigh = 0.0f;
    }
  }

  if (auto_set_req) {
    if (res.scope_freq > 15.0f) {
      float period_samples = ((float)SCOPE_SAMPLE_RATE * calib.scope_fs_corr) / res.scope_freq;
      float desired_spp = (2.5f * period_samples) / (float)SCOPE_DISPLAY_WIDTH;
      uint8_t best_idx = 0;
      float min_err = 99999.0f;
      for (uint8_t d = 0; d < 7; d++) {
        float err = fabsf(logf(scope_spp(d) / desired_spp));
        if (err < min_err) { min_err = err; best_idx = d; }
      }
      tb_idx = best_idx;
    }
    auto_set_req = false;
  }

  const float spp_now = scope_spp(tb_idx);
  res.timebase_idx = tb_idx;
  res.scope_volt_idx = volt_idx;

  // Vẽ sóng: spp >= 1 -> trung bình khối (anti-alias); spp < 1 -> nội suy tuyến tính giữa 2 mẫu
  const bool cal_view = (g_current_ui_mode == UI_SCOPE_CAL); // Màn CALIB: cố định 1V/div, 0V ở y=80
  uint8_t v_eff = (volt_idx < VOLT_DIV_N) ? volt_idx : 0;
  const float v_min = ((float)min_mv - mv_zero) / 1000.0f * k_volt;
  const float v_max = ((float)max_mv - mv_zero) / 1000.0f * k_volt;
  {
    uint32_t acc = 0;
    for (int i = 0; i < total; i++) acc += scope_samples[i];
    res.scope_mean = (raw_to_mv_f((float)acc / (float)total) - mv_zero) / 1000.0f * k_volt;
  }
  static float center_v = 0.0f;      // điện áp nằm ở vạch giữa khung
  static float center_vdiv = 0.0f;
  float v_div;
  if (v_eff == 0) {
    // AUTO: chọn V/div từ bảng mịn sao cho sóng (đỉnh-đỉnh) choán tối đa 5/6 khung; có trễ để không nhảy thang liên tục
    static uint8_t auto_i = 8;
    const float vpp = v_max - v_min;
    uint8_t want = AUTO_VDIV_N - 1;
    for (uint8_t d = 0; d < AUTO_VDIV_N; d++) {
      if (vpp <= SCOPE_FILL_DIV * AUTO_VDIV[d]) { want = d; break; }
    }
    if (want > auto_i) auto_i = want;
    else if (want < auto_i && vpp <= (SCOPE_FILL_DIV - 0.6f) * AUTO_VDIV[auto_i - 1]) auto_i = want;
    v_div = AUTO_VDIV[auto_i];
    // Căn giữa: điểm giữa đỉnh trên - đỉnh dưới luôn nằm ở giữa khung (lệch nhỏ thì bám mượt cho đỡ rung)
    const float mid_v = (v_max + v_min) * 0.5f;
    if (center_vdiv != v_div || fabsf(mid_v - center_v) > 0.25f * v_div) center_v = mid_v;
    else center_v += 0.2f * (mid_v - center_v);
    center_vdiv = v_div;
  } else {
    v_div = VOLT_DIV_VALS[v_eff];
    center_v = 0.0f;   // chỉnh tay: 0V ở giữa khung (dịch bằng POS)
    center_vdiv = 0.0f;
  }
  // Dịch sóng lên/xuống như núm POSITION của máy sóng thật (cal_view không dịch)
  const float pos_px = cal_view ? 0.0f : (float)g_scope_pos * 0.25f * SCOPE_DIV_PX;
  const int   H_MAX  = cal_view ? 96 : SCOPE_H;
  res.scope_vdiv_eff = v_eff;
  res.scope_vdiv_val = v_div;
  res.scope_pos = g_scope_pos;
  res.scope_zero_y = (int16_t)constrain((float)(SCOPE_H / 2) + center_v * SCOPE_DIV_PX / v_div - pos_px, -1000.0f, 1000.0f);

  for (uint8_t x = 0; x < SCOPE_DISPLAY_WIDTH; x++) {
    float pos = (float)trigger_idx + (float)x * spp_now;
    int i0 = (int)pos;
    if (i0 >= total - 1) {
      res.wave_data[x] = cal_view ? 80 : (uint8_t)constrain((int)lroundf((float)(SCOPE_H / 2) - pos_px), 0, SCOPE_H);
      continue;
    }
    float val;
    if (spp_now >= 1.0f) {
      int i1 = (int)(pos + spp_now);
      if (i1 <= i0) i1 = i0 + 1;
      if (i1 > total) i1 = total;
      int32_t acc = 0;
      for (int k = i0; k < i1; k++) acc += scope_samples[k];
      val = (float)acc / (float)(i1 - i0);
    } else {
      float fr = pos - (float)i0;
      val = (float)scope_samples[i0] + fr * ((float)scope_samples[i0 + 1] - (float)scope_samples[i0]);
    }
    float mv = raw_to_mv_f(val);
    float v_sample = ((mv - mv_zero) / 1000.0f) * k_volt;
    int y = cal_view ? (80 - (int)lroundf(v_sample * 24.0f))
                     : ((int)lroundf((float)(SCOPE_H / 2) - pos_px - (v_sample - center_v) * SCOPE_DIV_PX / v_div));
    if (y < 0)  y = 0;
    if (y > H_MAX) y = H_MAX;
    res.wave_data[x] = (uint8_t)y;
  }
}

// ============================================================================
// 6. THUẬT TOÁN ĐO AN TOÀN, XẢ TỤ, R (3 DẢI), DIODE, C (DIGITAL/ADC), L, BJT/FET
// ============================================================================

// Xả hết điện tích trên Que Đo 1 và Que Đo 2 qua trở 330R về GND (xả sâu <= 10mV chống sai lệch đo tụ)
void discharge_que1_que2_safe(uint32_t max_ms) {
  que_do_set_all_hiz();
  pinMode(PIN_RLOW_QUE1, OUTPUT); digitalWrite(PIN_RLOW_QUE1, LOW);
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  uint32_t t0 = millis();
  int mv1_init = read_internal_adc_filtered(PIN_QUE1_ADC, 4);
  int mv2_init = read_internal_adc_filtered(PIN_QUE2_ADC, 4);
  if (mv1_init <= 10 && mv2_init <= 10) {
    que_do_set_all_hiz();
    return;
  }
  while ((millis() - t0) < max_ms) {
    vTaskDelay(pdMS_TO_TICKS(5));
    int mv1 = read_internal_adc_filtered(PIN_QUE1_ADC, 4);
    int mv2 = read_internal_adc_filtered(PIN_QUE2_ADC, 4);
    if (mv1 <= 10 && mv2 <= 10) break;
    // Nếu sau 60ms mà áp không giảm (nhiễu hở mạch) -> thoát sớm chống treo
    if ((millis() - t0) >= 60 && mv1 >= (mv1_init - 10) && mv2 >= (mv2_init - 10)) break;
  }
  que_do_set_all_hiz();
}

// Kiểm tra an toàn áp (có phân biệt điện tích tụ tồn dư vs nguồn áp thật - Sửa lỗi #3)
bool check_voltage_safety() {
  pinMode(PIN_R470K_QUE1, OUTPUT); digitalWrite(PIN_R470K_QUE1, LOW);
  pinMode(PIN_R470K_QUE2, OUTPUT); digitalWrite(PIN_R470K_QUE2, LOW);
  pinMode(PIN_R470K_QUE3, OUTPUT); digitalWrite(PIN_R470K_QUE3, LOW);
  delayMicroseconds(800);   // v6.2: chờ lâu hơn cho nút hở xả hết điện tích ký sinh

  int mv1 = read_internal_adc_filtered(PIN_QUE1_ADC, 8);
  int mv2 = read_internal_adc_filtered(PIN_QUE2_ADC, 8);
  int mv3 = read_internal_adc_filtered(PIN_QUE3_ADC, 8);
  que_do_set_all_hiz();

  if (mv1 <= 500 && mv2 <= 500 && mv3 <= 500) return true;

  // Nếu thấy >500mV trên Que 1 hoặc Que 2 -> thử xả qua 330R trong 120ms xem có phải tụ tồn dư không
  int mv_before = (mv1 > mv2) ? mv1 : mv2;
  if (mv3 <= 500 && mv_before > 500) {
    discharge_que1_que2_safe(120);
    int mv1_after = read_internal_adc_filtered(PIN_QUE1_ADC, 8);
    int mv2_after = read_internal_adc_filtered(PIN_QUE2_ADC, 8);
    if (mv1_after <= 500 && mv2_after <= 500) return true; // Tụ đã xả hết -> An toàn!
    // Nếu vẫn đang giảm rõ rệt (>20%) -> xả thêm 180ms nữa
    if (mv1_after < (mv1 * 8) / 10 || mv2_after < (mv2 * 8) / 10) {
      discharge_que1_que2_safe(180);
      mv1_after = read_internal_adc_filtered(PIN_QUE1_ADC, 8);
      mv2_after = read_internal_adc_filtered(PIN_QUE2_ADC, 8);
      if (mv1_after <= 500 && mv2_after <= 500) return true;
    }
  }
  return false; // Nguồn áp thật bên ngoài -> Báo nguy hiểm!
}

// v6.2: lọc nhiễu cho cảnh báo điện áp. Mỗi lần thấy áp: BỎ QUA phép đo chu kỳ đó (an toàn), nhưng chỉ bật cờ
// cảnh báo sau 3 lần liên tiếp. Que hở cảm ứng nhiễu thoáng qua thì không còn nháy "có điện áp".
static uint8_t g_haz_cnt = 0;
static bool hazard_gate(MeasureResult &res) {
  if (check_voltage_safety()) { g_haz_cnt = 0; res.has_voltage_hazard = false; return true; }
  if (g_haz_cnt < 255) g_haz_cnt++;
  if (g_haz_cnt >= 3) res.has_voltage_hazard = true;
  return false;
}

// Đo điện trở một dải (tách r_fwd, r_rev; phát hiện TỤ đang nạp bằng cách ĐO LẠI sau vài ms)
void measure_res_single_range(uint8_t range_id, float &r_fwd, float &r_rev, bool &is_charging_cap) {
  uint8_t p1, p2;
  float r_sink_base, gain;
  uint32_t settle_us;

  if (range_id == 0) { // Dải thấp 330R
    p1 = PIN_RLOW_QUE1; p2 = PIN_RLOW_QUE2;
    r_sink_base = R_LOW_REF + calib.r_rds_on;
    gain = calib.r_gain_low;
    settle_us = 400;
  } else if (range_id == 1) { // Dải trung bình 22k (GP38, GP39)
    p1 = PIN_RMID_QUE1; p2 = PIN_RMID_QUE2;
    r_sink_base = R_MID_REF + calib.r_rds_on;
    gain = calib.r_gain_mid;
    settle_us = 800;
  } else { // Dải cao 470k
    p1 = PIN_R470K_QUE1; p2 = PIN_R470K_QUE2;
    r_sink_base = R_HIGH_REF;
    gain = calib.r_gain_high;
    settle_us = 2500; // 2.5ms ổn định tụ ký sinh trên trở giá trị cao
  }

  g_dbg_rv[range_id][2] = 0; g_dbg_rv[range_id][3] = 0;

  discharge_que1_que2_safe(60);   // bắt đầu từ trạng thái tụ đã xả => nhận dạng tụ ổn định
  pinMode(p1, OUTPUT); digitalWrite(p1, HIGH);
  pinMode(p2, OUTPUT); digitalWrite(p2, LOW);
  delayMicroseconds(settle_us);

  int v1_f = read_internal_adc_filtered(PIN_QUE1_ADC, 24);
  int v2_f = read_internal_adc_filtered(PIN_QUE2_ADC, 24);
  g_dbg_rv[range_id][0] = v1_f; g_dbg_rv[range_id][1] = v2_f;

  // Phát hiện TỤ: tụ chưa nạp lúc đầu giống ngắn mạch (V1≈V2) nhưng áp V2 trôi dần về 0.
  // Với MỌI trường hợp có dòng chạy (V2 > 30mV) ở dải thấp: đo lại sau 5ms (20ms nếu giống ngắn mạch để bắt tụ ~470uF).
  // Điện trở / ngắn mạch thật thì V1, V2 đứng yên -> không phải tụ.
  is_charging_cap = false;
  // v6.2: ngưỡng V2 > 150mV (hở mạch chỉ còn nhiễu ADC vài chục mV nên không còn nhận nhầm là tụ)
  // v6.6: tụ ~1uF đã nạp gần xong lúc đọc V2 (còn 25..150mV) -> trước đây bị tính thành điện trở
  if (range_id == 0 && v2_f > 25) {
    bool short_like = ((v1_f - v2_f) < 100);
    vTaskDelay(pdMS_TO_TICKS(short_like ? 20 : 5));
    int v1_f2 = read_internal_adc_filtered(PIN_QUE1_ADC, 16);
    int v2_f2 = read_internal_adc_filtered(PIN_QUE2_ADC, 16);
    int thr = short_like ? 30 : 60;
    bool decaying = ((v2_f - v2_f2) > 40) && (v2_f2 < (v2_f * 6) / 10);   // dòng nạp tụ tắt dần
    bool tail = ((v2_f - v2_f2) > 20) && (v2_f2 < (v2_f * 6) / 10);
    if (tail || (v2_f > 150 && (abs(v2_f2 - v2_f) > thr || abs(v1_f2 - v1_f) > thr || decaying))) {
      is_charging_cap = true;
      que_do_set_all_hiz();
      r_fwd = 9999999.0f;
      r_rev = 9999999.0f;
      return;
    }
  }

  // v5.9: Dải 22k / 470k cũng phải kiểm tra tụ: tụ 104 đang nạp ở dải 22k trước đây bị báo thành trở ~20k
  if (range_id > 0 && v2_f > 150) {
    uint32_t gap_ms = (range_id == 1) ? 8 : 15;
    int thr = max(40, v2_f / 10);
    vTaskDelay(pdMS_TO_TICKS(gap_ms));
    int v2_a = read_internal_adc_filtered(PIN_QUE2_ADC, 24);
    if ((v2_f - v2_a) > thr) {
      vTaskDelay(pdMS_TO_TICKS(gap_ms));
      int v2_b = read_internal_adc_filtered(PIN_QUE2_ADC, 24);
      if (v2_b <= v2_a + 10) {   // giảm đơn điệu => tụ (nhiễu 50Hz lên xuống thì không tính)
        is_charging_cap = true;
        que_do_set_all_hiz();
        r_fwd = 9999999.0f;
        r_rev = 9999999.0f;
        return;
      }
    }
  }

  // Đảo cực
  digitalWrite(p1, LOW);
  digitalWrite(p2, HIGH);
  delayMicroseconds(settle_us);

  int v2_r = read_internal_adc_filtered(PIN_QUE2_ADC, 24);
  int v1_r = read_internal_adc_filtered(PIN_QUE1_ADC, 24);
  que_do_set_all_hiz();
  g_dbg_rv[range_id][2] = v1_r; g_dbg_rv[range_id][3] = v2_r;

  r_fwd = (v2_f > 10) ? (((float)(v1_f - v2_f) / (float)v2_f) * r_sink_base * gain) : 9999999.0f;
  r_rev = (v1_r > 10) ? (((float)(v2_r - v1_r) / (float)v1_r) * r_sink_base * gain) : 9999999.0f;

  if (r_fwd < 5000000.0f && r_rev < 5000000.0f) {
    g_last_r_total = (r_fwd + r_rev) / 2.0f;
  }

  // Trừ tổng điện trở nối tiếp 2 đầu que (calib "0R QUE")
  if (r_fwd < 5000000.0f) {
    r_fwd -= calib.r_probe_series;
    if (r_fwd < 0.0f) r_fwd = 0.0f;
  }
  if (r_rev < 5000000.0f) {
    r_rev -= calib.r_probe_series;
    if (r_rev < 0.0f) r_rev = 0.0f;
  }
}

bool measure_diode_que1_que2(float &vf_volts, char *dir_str, uint32_t settle_us = 400) {
  que_do_set_all_hiz();

  pinMode(PIN_RLOW_QUE1, OUTPUT); digitalWrite(PIN_RLOW_QUE1, HIGH);
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  delayMicroseconds(settle_us);
  int v1_a = read_internal_adc_filtered(PIN_QUE1_ADC, 16);
  int v2_a = read_internal_adc_filtered(PIN_QUE2_ADC, 16);

  digitalWrite(PIN_RLOW_QUE1, LOW);
  digitalWrite(PIN_RLOW_QUE2, HIGH);
  delayMicroseconds(settle_us);
  int v2_b = read_internal_adc_filtered(PIN_QUE2_ADC, 16);
  int v1_b = read_internal_adc_filtered(PIN_QUE1_ADC, 16);
  que_do_set_all_hiz();

  // Bù áp sụt trên điện trở bảo vệ que (I * R_probe_series)
  // Đơn vị: v2_a [mV] / R[Ω] = i [mA]; i[mA] * R[Ω] = drop [mV]
  float i_fwd_mA = (float)v2_a / (R_LOW_REF + calib.r_rds_on);
  float drop_a_mv = (float)(v1_a - v2_a) - (i_fwd_mA * calib.r_probe_series);

  float i_rev_mA = (float)v1_b / (R_LOW_REF + calib.r_rds_on);
  float drop_b_mv = (float)(v2_b - v1_b) - (i_rev_mA * calib.r_probe_series);

  if (v2_a > 20 && v1_b < 15 && drop_a_mv >= 120.0f && drop_a_mv <= 2500.0f) {
    vf_volts = drop_a_mv / 1000.0f;
    strcpy(dir_str, "A:2(DO) -> K:1(DEN)");
    return true;
  }
  if (v1_b > 20 && v2_a < 15 && drop_b_mv >= 120.0f && drop_b_mv <= 2500.0f) {
    vf_volts = drop_b_mv / 1000.0f;
    strcpy(dir_str, "A:1(DEN) -> K:2(DO)");
    return true;
  }
  return false;
}

// Đo diode 2 lần (xả tụ trước, lần 2 chờ lâu hơn): tụ đang nạp cho áp thay đổi theo thời gian nên bị loại
bool measure_diode_confirmed(float &vf_volts, char *dir_str) {
  float v1 = 0.0f, v2 = 0.0f;
  char d1[24], d2[24];
  discharge_que1_que2_safe(60);
  if (!measure_diode_que1_que2(v1, d1, 400)) return false;
  discharge_que1_que2_safe(60);
  if (!measure_diode_que1_que2(v2, d2, 4000)) return false;
  if (strcmp(d1, d2) != 0 || fabsf(v2 - v1) > 0.08f) return false;
  vf_volts = v2;
  strcpy(dir_str, d2);
  return true;
}

// v6.6: xả HẾT tụ trước khi đo. false = không xả được (có nguồn áp ngoài, tụ quá lớn) hoặc người dùng bấm nút.
static bool cap_discharge_full(uint32_t max_ms) {
  que_do_set_all_hiz();
  pinMode(PIN_RLOW_QUE1, OUTPUT); digitalWrite(PIN_RLOW_QUE1, LOW);
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  const uint32_t t0 = millis();
  uint32_t ref_t = t0;
  int ref_mv = 100000;
  bool ok = false;
  for (;;) {
    int v = max(read_internal_adc_filtered(PIN_QUE1_ADC, 8), read_internal_adc_filtered(PIN_QUE2_ADC, 8));
    if (v <= 15) { ok = true; break; }
    uint32_t now = millis();
    if (now - ref_t >= 700) {                       // sau 700ms mà áp không giảm >= 5% -> không phải điện tích tụ
      if (v > ref_mv - max(5, ref_mv / 20)) break;
      ref_mv = v; ref_t = now;
    } else if (ref_mv == 100000) ref_mv = v;
    InputCmdType peek;
    if (now - t0 >= max_ms || xQueuePeek(q_input_cmd, &peek, 0) == pdTRUE) break;
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  if (ok) vTaskDelay(pdMS_TO_TICKS(5 + min((uint32_t)1000, (millis() - t0) / 2)));  // xả sâu thêm
  que_do_set_all_hiz();
  return ok;
}

// Chờ Que 1 đạt target_mv. 1 = đạt, 0 = quá giờ, -1 = người dùng bấm nút.
static int cap_wait_mv(int target_mv, int64_t t0, int64_t timeout_us, int64_t &t_hit, int &mv) {
  for (;;) {
    mv = analogReadMilliVolts(PIN_QUE1_ADC);
    t_hit = esp_timer_get_time();
    if (mv >= target_mv) return 1;
    if (t_hit - t0 > timeout_us) return 0;
    InputCmdType peek;
    if (xQueuePeek(q_input_cmd, &peek, 0) == pdTRUE) return -1;
    if (t_hit - t0 > 60000) vTaskDelay(pdMS_TO_TICKS(1));
  }
}

// Đo tụ điện, tự chọn dải: 470k digital (< ~15nF) -> 470k ADC (< ~300nF) -> 22k (< ~30uF) -> 330R (< ~7000uF)
// Trả về: > 0 điện dung (F); 0 = hở; -1 = quá dải; -2 = tụ rò; -3 = không xả được tụ
float measure_capacitance_que1_que2() {
  if (!cap_discharge_full(15000)) {
    InputCmdType peek;
    return (xQueuePeek(q_input_cmd, &peek, 0) == pdTRUE) ? 0.0f : -3.0f;
  }

  // 1. Nạp qua 470kΩ, giữ Que Đo 2 xuống GND qua 330R
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  pinMode(PIN_QUE1_ADC, INPUT);

  int64_t t_start = esp_timer_get_time();
  pinMode(PIN_R470K_QUE1, OUTPUT); digitalWrite(PIN_R470K_QUE1, HIGH);

  // Pha nhanh 10ms: Đọc digital trực tiếp (~0.1us/lần) để đo chuẩn từ 100pF!
  bool hit_digital = false;
  while ((esp_timer_get_time() - t_start) < 10000) {
    if (gpio_get_level((gpio_num_t)PIN_QUE1_ADC) == 1) {
      hit_digital = true;
      break;
    }
  }
  int64_t t_end = esp_timer_get_time();

  if (hit_digital) {
    pinMode(PIN_R470K_QUE1, INPUT);
    float dt1 = (float)(t_end - t_start) / 1000000.0f;
    float c_raw1 = dt1 / (R_HIGH_REF * C_DIGITAL_LN);
    float c_test1 = (c_raw1 * calib.c_gain_small) - calib.c_par_rc;
    if (c_test1 <= C_OPEN_THRESH_F) {
      g_last_raw_c   = c_raw1;      // để "C ky sinh" (hở que) đọc được giá trị
      g_last_c_range = 0;
      discharge_que1_que2_safe(80);
      return 0.0f; // Hở mạch rõ ràng -> thoát ngay không mất thời gian lấy thêm mẫu
    }
    // Lấy thêm 2 mẫu để tính trung vị (median) 3 lần đo, triệt tiêu nhiễu ngắt CPU
    float samples_c[3] = { c_test1, c_test1, c_test1 };
    for (int k = 1; k < 3; k++) {
      discharge_que1_que2_safe(100);
      pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
      pinMode(PIN_QUE1_ADC, INPUT);
      int64_t ts = esp_timer_get_time();
      pinMode(PIN_R470K_QUE1, OUTPUT); digitalWrite(PIN_R470K_QUE1, HIGH);
      bool ok = false;
      while ((esp_timer_get_time() - ts) < 12000) {
        if (gpio_get_level((gpio_num_t)PIN_QUE1_ADC) == 1) { ok = true; break; }
      }
      int64_t te = esp_timer_get_time();
      pinMode(PIN_R470K_QUE1, INPUT);
      if (ok) {
        float dt_k = (float)(te - ts) / 1000000.0f;
        samples_c[k] = ((dt_k / (R_HIGH_REF * C_DIGITAL_LN)) * calib.c_gain_small) - calib.c_par_rc;
      }
    }
    discharge_que1_que2_safe(120);
    // Sắp xếp 3 phần tử lấy trung vị
    if (samples_c[0] > samples_c[1]) { float t = samples_c[0]; samples_c[0] = samples_c[1]; samples_c[1] = t; }
    if (samples_c[1] > samples_c[2]) { float t = samples_c[1]; samples_c[1] = samples_c[2]; samples_c[2] = t; }
    if (samples_c[0] > samples_c[1]) { float t = samples_c[0]; samples_c[0] = samples_c[1]; samples_c[1] = t; }
    float c_med = samples_c[1];
    g_last_raw_c   = (c_med + calib.c_par_rc) / calib.c_gain_small;
    g_last_c_range = 0;
    return (c_med > C_OPEN_THRESH_F) ? c_med : 0.0f;
  }

  // Dải vừa (~15nF .. ~300nF): tiếp tục nạp qua 470k tới 63.2% (2085mV)
  int mv_now = 0;
  int r = cap_wait_mv(2085, t_start, 150000, t_end, mv_now);
  pinMode(PIN_R470K_QUE1, INPUT);
  if (r < 0) { discharge_que1_que2_safe(200); return 0.0f; }
  if (r == 1) {
    discharge_que1_que2_safe(300);
    float c_raw = (float)(t_end - t_start) / 1000000.0f / R_HIGH_REF;
    g_last_raw_c   = c_raw;
    g_last_c_range = 1;
    return c_raw * calib.c_gain_mid;
  }

  // Dải 22k (~300nF .. ~30uF) và dải 330R (> 30uF): đo thời gian GIỮA 2 NGƯỠNG
  // -> không phụ thuộc sụt áp ban đầu trên trở 330R phía Que 2 và ESR của tụ.
  for (uint8_t rng = 0; rng < 2; rng++) {
    const bool big = (rng == 1);
    if (!cap_discharge_full(15000)) {
      InputCmdType peek;
      return (xQueuePeek(q_input_cmd, &peek, 0) == pdTRUE) ? 0.0f : -3.0f;
    }
    const uint8_t pin_drv = big ? PIN_RLOW_QUE1 : PIN_RMID_QUE1;
    const int va = big ? 1900 : 600;
    const int vb = big ? 2700 : 2085;
    const int64_t tmo = big ? 6000000LL : 700000LL;
    const float r_tot = (big ? R_LOW_REF : R_MID_REF) + R_LOW_REF + 2.0f * calib.r_rds_on + calib.r_probe_series;

    pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
    pinMode(PIN_QUE1_ADC, INPUT);
    t_start = esp_timer_get_time();
    pinMode(pin_drv, OUTPUT); digitalWrite(pin_drv, HIGH);

    int64_t ta = 0, tb = 0;
    int mv_prev = 0;                                 // áp tại mốc 2/3 thời gian chờ, để phân biệt rò / quá dải
    r = cap_wait_mv(va, t_start, tmo * 2 / 3, ta, mv_now);
    mv_prev = mv_now;
    if (r == 0) r = cap_wait_mv(va, t_start, tmo, ta, mv_now);
    if (r == 1) {
      r = cap_wait_mv(vb, t_start, tmo * 2 / 3, tb, mv_now);
      mv_prev = mv_now;
      if (r == 0) r = cap_wait_mv(vb, t_start, tmo, tb, mv_now);
    }
    pinMode(pin_drv, INPUT);

    if (r < 0) { discharge_que1_que2_safe(400); return 0.0f; }
    if (r == 1) {
      float dt = (float)(tb - ta) / 1000000.0f;
      cap_discharge_full(8000);
      if (dt < 0.0003f) return 0.0f;                 // không tăng theo hằng số thời gian -> không phải tụ
      float c_raw = dt / (r_tot * logf((3300.0f - va) / (3300.0f - vb)));
      g_last_raw_c   = c_raw;
      g_last_c_range = big ? 2 : 3;
      return c_raw * (big ? calib.c_gain_large : calib.c_gain_22k);
    }
    if (big) {                                       // hết 6s vẫn chưa tới ngưỡng
      cap_discharge_full(8000);
      return ((mv_now - mv_prev) < 15) ? -2.0f : -1.0f;  // áp đứng yên = rò; còn tăng = quá dải
    }
  }
  return 0.0f;
}

// Mạch L không dao động: kiểm tra nhanh DC giữa 2 que để phân biệt NGẮN MẠCH và HỞ.
// K1+K2 đang đóng: GP6 (330R) lên 3.3V, GP7 (330R) xuống GND. Hở -> V1 cao, V2 thấp (chênh lớn); chập -> V1≈V2.
bool inductor_probe_dc_short() {
  que_do_set_all_hiz();
  pinMode(PIN_RLOW_QUE1, OUTPUT); digitalWrite(PIN_RLOW_QUE1, HIGH);
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  delayMicroseconds(800);
  int v1 = read_internal_adc_filtered(PIN_QUE1_ADC, 8);
  int v2 = read_internal_adc_filtered(PIN_QUE2_ADC, 8);
  que_do_set_all_hiz();
  return ((v1 - v2) < 300);
}

// Đo L cần 2 lần đọc liên tiếp ổn định trong giới hạn thực của MC33202 (L_FREQ_MIN_HZ .. L_FREQ_MAX_HZ)
float measure_inductance_oscillator() {
  pinMode(PIN_PCNT_LC, INPUT);
  float f1 = measure_freq_pcnt_gpio(PIN_PCNT_LC, 60);
  g_last_f_l = f1;
  if (f1 < L_FREQ_MIN_HZ || f1 > L_FREQ_MAX_HZ) return 0.0f;
  float f2 = measure_freq_pcnt_gpio(PIN_PCNT_LC, 60);
  g_last_f_l = f2;
  if (f2 < L_FREQ_MIN_HZ || f2 > L_FREQ_MAX_HZ) return 0.0f;

  // Kiểm tra 2 lần đo chênh nhau < 5% để loại nhiễu tạp
  if (fabsf(f1 - f2) > (f1 * 0.05f)) return 0.0f;
  float freq = (f1 + f2) / 2.0f;
  g_last_f_l = freq;

  float l_raw = 1.0f / (4.0f * M_PI * M_PI * freq * freq * (C_CAL_LC + calib.c_par_lc));
  g_last_raw_l = l_raw;
  float l_val = (l_raw * calib.l_gain) - calib.l_stray;
  return (l_val > 0.0f) ? l_val : 0.0f;
}

// ---------------------------------------------------------------------------
// ĐẾ 3 CHÂN: mỗi chân có 330R và 470k, lái HIGH / LOW hoặc thả nổi
// ---------------------------------------------------------------------------
static const uint8_t kTpAdc[3]  = {PIN_QUE1_ADC, PIN_QUE2_ADC, PIN_QUE3_ADC};
static const uint8_t kTpLow[3]  = {PIN_RLOW_QUE1, PIN_RLOW_QUE2, PIN_RLOW_QUE3};
static const uint8_t kTp470[3]  = {PIN_R470K_QUE1, PIN_R470K_QUE2, PIN_R470K_QUE3};

static void tp_set(uint8_t i, TpMode m) {
  if (m == TP_L || m == TP_H) {
    pinMode(kTp470[i], INPUT);
    pinMode(kTpLow[i], OUTPUT); digitalWrite(kTpLow[i], (m == TP_H) ? HIGH : LOW);
  } else if (m == TP_PD || m == TP_PU) {
    pinMode(kTpLow[i], INPUT);
    pinMode(kTp470[i], OUTPUT); digitalWrite(kTp470[i], (m == TP_PU) ? HIGH : LOW);
  } else {
    pinMode(kTpLow[i], INPUT);
    pinMode(kTp470[i], INPUT);
  }
}
static int tp_mv(uint8_t i, uint8_t n = 8) { return read_internal_adc_filtered(kTpAdc[i], n); }
static void tp_wait(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }
// Xả cả 3 chân (gồm điện tích cực G của MOSFET) rồi thả nổi
static void tp_discharge() {
  for (uint8_t i = 0; i < 3; i++) tp_set(i, TP_L);
  tp_wait(6);
  for (uint8_t i = 0; i < 3; i++) tp_set(i, TP_Z);
}
// Có dòng chạy từ chân hi sang chân lo không? (chân thứ 3 thả nổi)
static bool tp_conduct(uint8_t hi, uint8_t lo, int &vhi, int &vlo) {
  tp_discharge();
  tp_set(hi, TP_H); tp_set(lo, TP_L);
  delayMicroseconds(800);
  vhi = tp_mv(hi); vlo = tp_mv(lo);
  tp_set(hi, TP_Z); tp_set(lo, TP_Z);
  return vlo > 40;
}
// Cực G cách điện: kéo qua 470k vẫn lên gần 3.3V và xuống gần 0V (chờ 25ms cho tụ G cỡ nF nạp xong)
static bool tp_gate_isolated(uint8_t g) {
  uint8_t a = (g + 1) % 3, b = (g + 2) % 3;
  tp_discharge();
  tp_set(a, TP_L); tp_set(b, TP_L); tp_set(g, TP_PU);
  tp_wait(25);
  int hi = tp_mv(g);
  if (hi < 2850) { tp_discharge(); return false; }
  tp_set(a, TP_H); tp_set(b, TP_H); tp_set(g, TP_PD);
  tp_wait(25);
  int lo = tp_mv(g);
  tp_discharge();
  return lo < 350;
}
// Chân cách điện có điện dung lớn (> ~400pF) so với 2 chân kia => cực G thật chứ không phải chân trống
static bool tp_gate_capacitive(uint8_t g) {
  uint8_t a = (g + 1) % 3, b = (g + 2) % 3;
  tp_discharge();
  tp_set(a, TP_L); tp_set(b, TP_L); tp_set(g, TP_L);
  tp_wait(3);
  tp_set(g, TP_PU);
  delayMicroseconds(220);
  int v = analogReadMilliVolts(kTpAdc[g]);
  tp_discharge();
  return v < 2400;
}
// Thử đóng / mở kênh MOSFET. Cực D tải 470k nên dòng chỉ vài uA => S sát mass, Vgs đủ 3.3V
// (IRF3205, IRFP460... Vth 2..4V vẫn dẫn được ở dòng này). Trả về: 0 không phải, 1 MOSFET, 2 IGBT
static uint8_t tp_try_fet(uint8_t g, uint8_t d, uint8_t sp, bool p_ch) {
  tp_discharge();
  const TpMode s_mode = p_ch ? TP_H : TP_L, d_mode = p_ch ? TP_PD : TP_PU;
  const TpMode g_off  = p_ch ? TP_H : TP_L, g_on   = p_ch ? TP_L  : TP_H;
  tp_set(sp, s_mode); tp_set(d, d_mode); tp_set(g, g_off);
  tp_wait(12);
  int off1 = tp_mv(d);
  tp_set(g, g_on);
  tp_wait(6);
  int on = tp_mv(d);
  tp_set(g, g_off);
  tp_wait(12);
  int off2 = tp_mv(d);
  tp_discharge();
  if (g_dbg_bjt) Serial.printf("[FET] G%d D%d S%d %c off=%d on=%d off2=%d\n", g + 1, d + 1, sp + 1, p_ch ? 'P' : 'N', off1, on, off2);
  if (!p_ch) {
    if (off1 > 2500 && off2 > 2500) {
      if (on < 200) return 1;
      if (on < 1100) return 2;        // IGBT: dẫn nhưng còn sụt áp kiểu tiếp giáp
      if (on < 2750) return 1;        // MOSFET Vth cao (~3.4V): 3.3V chỉ mở được một phần nhưng áp D đổi rõ rệt
    }
  } else if (off1 < 600 && off2 < 600) {
    if (on > 2700) return 1;
    if (on > 450 && off1 < 150 && off2 < 150) return 1;   // P-MOSFET Vth cao: mở một phần
  }
  return 0;
}
// Thyristor: kích G rồi bỏ kích mà vẫn dẫn = chốt (chỉ chốt được loại dòng giữ < ~4mA)
static bool tp_latch(uint8_t g, uint8_t a, uint8_t k, bool positive) {
  const uint8_t hi = positive ? a : k, lo = positive ? k : a;
  tp_discharge();
  tp_set(hi, TP_H); tp_set(lo, TP_L);
  tp_wait(3);
  if (tp_mv(lo) > 30) { tp_discharge(); return false; }      // chưa kích đã dẫn
  tp_set(g, positive ? TP_H : TP_L);
  tp_wait(3);
  tp_set(g, TP_Z);
  tp_wait(6);
  int vlo = tp_mv(lo), vhi = tp_mv(hi);
  bool latched = (vlo > 150) && (vhi - vlo > 300) && (vhi - vlo < 2400);
  if (latched) {                                             // ngắt dòng rồi cấp lại: phải tắt
    tp_set(hi, TP_Z); tp_wait(4);
    tp_set(hi, TP_H); tp_wait(3);
    latched = (tp_mv(lo) < 40);
  }
  tp_discharge();
  return latched;
}

static void semi_set(MeasureResult &res, uint8_t kind, int b, int c, int e, bool npn, bool fet, bool ptype) {
  res.semi_kind = kind;
  res.semi_pin_b = b + 1; res.semi_pin_c = c + 1; res.semi_pin_e = e + 1;
  res.semi_is_npn = npn; res.semi_is_fet = fet; res.semi_is_ptype = ptype;
}
#define PN(i) DISP_PIN((i) + 1)   // số chân hiển thị của chỉ số 0..2
#define SEMI_ABORT() (uxQueueMessagesWaiting(q_input_cmd) > 0)

// Nhận dạng linh kiện trên đế 3 chân: MOSFET/IGBT -> JFET -> BJT -> SCR/TRIAC -> diode / điện trở
void measure_semiconductor_auto(MeasureResult &res) {
  // 0. Quét 6 chiều dẫn: dùng cho bước diode/R và bỏ qua nhanh khi đế trống
  bool cond[3][3] = {{false}};
  int  drop[3][3] = {{0}}, vlow[3][3] = {{0}};
  bool any = false;
  for (uint8_t i = 0; i < 3; i++) for (uint8_t j = 0; j < 3; j++) {
    if (i == j) continue;
    int vh, vl;
    cond[i][j] = tp_conduct(i, j, vh, vl);
    drop[i][j] = vh - vl; vlow[i][j] = vl;
    any = any || cond[i][j];
  }

  // 1. MOSFET / IGBT (làm TRƯỚC BJT: tụ cực G lớn dễ bị nhầm là cực B)
  bool iso[3] = { false, false, false }, capg[3] = { false, false, false };
  for (uint8_t g = 0; g < 3; g++) {
    if (SEMI_ABORT()) return;
    iso[g] = tp_gate_isolated(g);
    if (iso[g]) capg[g] = tp_gate_capacitive(g);
  }
  if (!any && !capg[0] && !capg[1] && !capg[2]) {
    semi_set(res, SEMI_NONE, 0, 0, 0, false, false, false);
    strcpy(res.semi_result, "NO PART"); res.semi_info[0] = '\0';
    tp_discharge();
    return;
  }
  for (uint8_t g = 0; g < 3; g++) {
    if (!iso[g]) continue;
    for (uint8_t k = 0; k < 2; k++) {
      uint8_t d = (g + 1 + k) % 3, sp = (g + 2 - k) % 3;
      for (uint8_t p = 0; p < 2; p++) {
        if (SEMI_ABORT()) return;
        const bool pch = (p == 1);
        uint8_t hit = tp_try_fet(g, d, sp, pch);
        if (!hit) continue;
        // Vth: mắc kiểu theo cực nguồn (S tải 470k) => Vth ~ |Vg - Vs| ở dòng vài uA
        tp_set(d, pch ? TP_L : TP_H); tp_set(sp, pch ? TP_PU : TP_PD); tp_set(g, pch ? TP_L : TP_H);
        tp_wait(25);
        int vs = tp_mv(sp, 16);
        float vth = pch ? (vs / 1000.0f) : ((3300 - vs) / 1000.0f);
        tp_discharge();
        // Diode thân (ngược chiều kênh)
        const uint8_t an = pch ? d : sp, ka = pch ? sp : d;
        tp_set(an, TP_H); tp_set(ka, TP_L); tp_set(g, pch ? TP_L : TP_H);
        delayMicroseconds(800);
        int vf = tp_mv(an) - tp_mv(ka);
        tp_discharge();
        semi_set(res, (hit == 2) ? SEMI_IGBT : SEMI_MOS, g, d, sp, !pch, true, pch);
        snprintf(res.semi_result, sizeof(res.semi_result), "%s", (hit == 2) ? "IGBT" : (pch ? "P-MOSFET" : "N-MOSFET"));
        if (vf > 150 && vf < 1500) snprintf(res.semi_info, sizeof(res.semi_info), "Vth %.1fV  D %.2fV", vth, vf / 1000.0f);
        else                       snprintf(res.semi_info, sizeof(res.semi_info), "Vth %.1fV", vth);
        return;
      }
    }
  }

  // 2. JFET: kênh dẫn cả 2 chiều khi G thả nổi + G là một tiếp giáp diode tới kênh
  for (uint8_t g = 0; g < 3; g++) {
    if (SEMI_ABORT()) return;
    uint8_t x = (g + 1) % 3, y = (g + 2) % 3;
    if (!cond[x][y] || !cond[y][x]) continue;
    for (uint8_t p = 0; p < 2; p++) {
      const bool pch = (p == 1);
      tp_discharge();
      tp_set(x, pch ? TP_H : TP_L); tp_set(y, pch ? TP_H : TP_L); tp_set(g, pch ? TP_PD : TP_PU);
      tp_wait(4);
      int vfwd = tp_mv(g);                     // tiếp giáp phân cực thuận
      tp_set(x, pch ? TP_L : TP_H); tp_set(y, pch ? TP_L : TP_H); tp_set(g, pch ? TP_PU : TP_PD);
      tp_wait(4);
      int vrev = tp_mv(g);                     // tiếp giáp phân cực ngược => không dòng
      bool junc = pch ? (vfwd > 2000 && vfwd < 3030 && vrev > 2850)
                      : (vfwd > 250 && vfwd < 1100 && vrev < 450);
      if (!junc) continue;
      // Điện áp khóa kênh Vp (tự phân cực: S tải 470k, G nối mức tắt)
      tp_discharge();
      tp_set(x, pch ? TP_L : TP_H); tp_set(y, pch ? TP_PU : TP_PD); tp_set(g, pch ? TP_H : TP_L);
      tp_wait(15);
      int vs = tp_mv(y, 16);
      int vp_mv = pch ? (3300 - vs) : vs;
      tp_discharge();
      float rch = (float)drop[x][y] / (float)vlow[x][y] * (R_LOW_REF + calib.r_rds_on);
      bool pinched = (vp_mv > 60 && vp_mv < 2850);
      if (g_dbg_bjt) Serial.printf("[JFET] G%d %c vf=%d vr=%d vp=%d rch=%.0f\n", g + 1, pch ? 'P' : 'N', vfwd, vrev, vp_mv, rch);
      if (!pinched && (rch < 15.0f || rch > 500.0f)) continue;   // chập, hoặc Darlington (có trở B-E vài kOhm)
      semi_set(res, SEMI_JFET, g, x, y, !pch, true, pch);
      snprintf(res.semi_result, sizeof(res.semi_result), "%s", pch ? "P-JFET" : "N-JFET");
      if (pinched) snprintf(res.semi_info, sizeof(res.semi_info), "Vp %.2fV  %.0f Ohm", vp_mv / 1000.0f, rch);
      else         snprintf(res.semi_info, sizeof(res.semi_info), "Vp >2.8V  %.0f Ohm", rch);
      return;
    }
  }

  // 3a. Darlington công suất có trở B-E bên trong (TIP12x...): B-E dẫn 2 chiều (1 chiều qua 2 tiếp giáp, chiều kia qua trở),
  //     B->C và E->C là diode một chiều (NPN; PNP thì ngược lại). Dòng cực B qua 470k không đủ mở nên không đo được hFE.
  for (uint8_t b = 0; b < 3; b++) for (uint8_t k = 0; k < 2; k++) {
    const uint8_t c = (b + 1 + k) % 3, e = (b + 2 - k) % 3;
    if (!(cond[b][e] && cond[e][b])) continue;
    for (uint8_t p = 0; p < 2; p++) {
      const bool pnp = (p == 1);
      const bool bc = pnp ? (cond[c][b] && !cond[b][c]) : (cond[b][c] && !cond[c][b]);
      const bool ec = pnp ? (cond[c][e] && !cond[e][c]) : (cond[e][c] && !cond[c][e]);
      const int fw = pnp ? drop[e][b] : drop[b][e], rv = pnp ? drop[b][e] : drop[e][b];
      if (!(bc && ec && fw > 700 && fw < 1900 && rv > 1900)) continue;
      semi_set(res, SEMI_BJT, b, c, e, !pnp, false, pnp);
      snprintf(res.semi_result, sizeof(res.semi_result), "%s DARLINGTON", pnp ? "PNP" : "NPN");
      snprintf(res.semi_info, sizeof(res.semi_info), "B%d  C%d  E%d", PN(b), PN(c), PN(e));
      tp_discharge();
      return;
    }
  }

  // 3. BJT (gồm Darlington): quét đủ 6 hoán vị chân
  if (SEMI_ABORT()) return;
  tp_discharge();
  int best_hfe = -1;
  bool best_npn = false;
  const uint8_t *adc_pins = kTpAdc, *rlow_pins = kTpLow, *r470_pins = kTp470;
  const uint8_t perms[6][3] = { {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0} };
  float r_load = R_LOW_REF + calib.r_rds_on;
  uint8_t best_b = 0, best_c = 0, best_e = 0;

  for (int p = 0; p < 6; p++) {
    int b = perms[p][0], c = perms[p][1], e = perms[p][2];

    // --- 1. Thử NPN BJT (hỗ trợ cả Darlington Vbe tới 1850mV, kiểm tra khóa khi B=0 và diode B-C) ---
    que_do_set_all_hiz();
    pinMode(r470_pins[b], OUTPUT); digitalWrite(r470_pins[b], HIGH);
    pinMode(rlow_pins[c], OUTPUT); digitalWrite(rlow_pins[c], HIGH);
    pinMode(rlow_pins[e], OUTPUT); digitalWrite(rlow_pins[e], LOW);
    delayMicroseconds(600);
    int vb = read_internal_adc_filtered(adc_pins[b], 8);
    int vc = read_internal_adc_filtered(adc_pins[c], 8);
    int ve = read_internal_adc_filtered(adc_pins[e], 8);

    if (g_dbg_bjt) Serial.printf("[BJT] B%dC%dE%d NPN vb=%d vc=%d ve=%d\n", b + 1, c + 1, e + 1, vb, vc, ve);
    if ((vc < 3050 || ve > 40) && vc > (ve + 30) && vb > (ve + 350) && vb < (ve + 1850)) {
      // Xác nhận B-E khóa được C-E khi B=LOW và B-C có tiếp giáp diode thuận
      digitalWrite(r470_pins[b], LOW);
      delayMicroseconds(400);
      int vc_off = read_internal_adc_filtered(adc_pins[c], 4);
      pinMode(rlow_pins[e], INPUT);
      pinMode(r470_pins[b], OUTPUT); digitalWrite(r470_pins[b], HIGH);
      pinMode(rlow_pins[c], OUTPUT); digitalWrite(rlow_pins[c], LOW);
      delayMicroseconds(400);
      int vbc_f = read_internal_adc_filtered(adc_pins[b], 4);
      if (vc_off > 2800 && vbc_f < 1900) {
        float ic_ma = (float)ve / r_load;     // đo ở R chân E: chính xác cả khi hFE thấp
        float ib_ma = (float)(3300 - vb) / R_HIGH_REF;
        int hfe = (ib_ma > 0.0005f) ? (int)(ic_ma / ib_ma) - 1 : 0;   // Ie/Ib - 1
        if (hfe > 5 && hfe > best_hfe) {
          best_hfe = hfe;
          best_b = b; best_c = c; best_e = e;
          best_npn = true;
          
        }
      }
    }

    // --- 2. Thử PNP BJT (kiểm tra khóa khi B=HIGH và diode C-B) ---
    que_do_set_all_hiz();
    pinMode(r470_pins[b], OUTPUT); digitalWrite(r470_pins[b], LOW);
    pinMode(rlow_pins[e], OUTPUT); digitalWrite(rlow_pins[e], HIGH);
    pinMode(rlow_pins[c], OUTPUT); digitalWrite(rlow_pins[c], LOW);
    delayMicroseconds(600);
    vb = read_internal_adc_filtered(adc_pins[b], 8);
    ve = read_internal_adc_filtered(adc_pins[e], 8);
    vc = read_internal_adc_filtered(adc_pins[c], 8);
    if (g_dbg_bjt) Serial.printf("[BJT] B%dC%dE%d PNP vb=%d vc=%d ve=%d\n", b + 1, c + 1, e + 1, vb, vc, ve);

    if (vc > 40 && ve > (vc + 30) && ve > (vb + 350) && ve < (vb + 1850)) {
      digitalWrite(r470_pins[b], HIGH);
      delayMicroseconds(400);
      int vc_off_p = read_internal_adc_filtered(adc_pins[c], 4);
      pinMode(rlow_pins[e], INPUT);
      pinMode(r470_pins[b], OUTPUT); digitalWrite(r470_pins[b], LOW);
      pinMode(rlow_pins[c], OUTPUT); digitalWrite(rlow_pins[c], HIGH);
      delayMicroseconds(400);
      int vcb_f = read_internal_adc_filtered(adc_pins[b], 4);
      if (vc_off_p < 400 && vcb_f > 1400) {
        float ic_ma = (float)vc / r_load;
        float ib_ma = (float)vb / R_HIGH_REF;
        int hfe = (ib_ma > 0.0005f) ? (int)(ic_ma / ib_ma) : 0;
        if (hfe > 5 && hfe > best_hfe) {
          best_hfe = hfe;
          best_b = b; best_c = c; best_e = e;
          best_npn = false;
          
        }
      }
    }
  }
  tp_discharge();
  if (best_hfe > 0) {
    semi_set(res, SEMI_BJT, best_b, best_c, best_e, best_npn, false, !best_npn);
    snprintf(res.semi_result, sizeof(res.semi_result), "%s  hFE %d", best_npn ? "NPN" : "PNP", best_hfe);
    snprintf(res.semi_info, sizeof(res.semi_info), "B%d  C%d  E%d", PN(best_b), PN(best_c), PN(best_e));
    return;
  }

  // 4. SCR / TRIAC loại nhạy (kích được bằng dòng vài mA)
  for (uint8_t g = 0; g < 3; g++) {
    for (uint8_t k = 0; k < 2; k++) {
      if (SEMI_ABORT()) return;
      uint8_t an = (g + 1 + k) % 3, ka = (g + 2 - k) % 3;
      if (!tp_latch(g, an, ka, true)) continue;
      bool triac = tp_latch(g, an, ka, false);
      semi_set(res, triac ? SEMI_TRIAC : SEMI_SCR, g, an, ka, false, false, false);
      strcpy(res.semi_result, triac ? "TRIAC" : "SCR");
      if (triac) snprintf(res.semi_info, sizeof(res.semi_info), "G%d  T2=%d  T1=%d", PN(g), PN(an), PN(ka));
      else       snprintf(res.semi_info, sizeof(res.semi_info), "G%d  A%d  K%d", PN(g), PN(an), PN(ka));
      return;
    }
  }

  // 5. MOSFET cực G đúng kiểu nhưng 3.3V không đủ mở kênh: thấy tụ G + diode thân
  for (uint8_t g = 0; g < 3; g++) {
    uint8_t x = (g + 1) % 3, y = (g + 2) % 3;
    if (capg[g] && (cond[x][y] != cond[y][x])) {
      uint8_t an = cond[x][y] ? x : y, ka = cond[x][y] ? y : x;
      semi_set(res, SEMI_MOS_UNK, g, ka, an, false, true, false);
      snprintf(res.semi_result, sizeof(res.semi_result), "MOSFET? G%d", PN(g));
      snprintf(res.semi_info, sizeof(res.semi_info), "Vth cao  D %.2fV", drop[an][ka] / 1000.0f);
      return;
    }
  }

  // 6. Điện trở / chập / diode giữa các chân
  for (uint8_t i = 0; i < 3; i++) for (uint8_t j = i + 1; j < 3; j++) {
    if (!(cond[i][j] && cond[j][i])) continue;
    float r1 = (float)drop[i][j] / (float)vlow[i][j] * (R_LOW_REF + calib.r_rds_on);
    float r2 = (float)drop[j][i] / (float)vlow[j][i] * (R_LOW_REF + calib.r_rds_on);
    float r = (r1 + r2) * 0.5f;
    if (fabsf(r1 - r2) > 0.2f * r + 8.0f) continue;
    semi_set(res, SEMI_RES, i, j, 0, false, false, false);
    if (r < 10.0f) strcpy(res.semi_result, "CHAP");
    else           snprintf(res.semi_result, sizeof(res.semi_result), "R %.0f Ohm", r);
    snprintf(res.semi_info, sizeof(res.semi_info), "Chan %d - %d", PN(i), PN(j));
    return;
  }
  uint8_t n = 0, da[2] = {0, 0}, dk[2] = {0, 0};
  int dv[2] = {99999, 99999};
  for (uint8_t i = 0; i < 3; i++) for (uint8_t j = 0; j < 3; j++) {      // lấy 2 diode có Vf nhỏ nhất
    if (i == j || !cond[i][j] || cond[j][i] || drop[i][j] < 120 || drop[i][j] > 2500) continue;
    if (n < 2) n++;
    if (drop[i][j] < dv[0])      { dv[1] = dv[0]; da[1] = da[0]; dk[1] = dk[0]; dv[0] = drop[i][j]; da[0] = i; dk[0] = j; }
    else if (drop[i][j] < dv[1]) { dv[1] = drop[i][j]; da[1] = i; dk[1] = j; }
  }
  if (n == 1) {
    semi_set(res, SEMI_DIODE, 0, da[0], dk[0], false, false, false);
    snprintf(res.semi_result, sizeof(res.semi_result), "DIODE %.2fV", dv[0] / 1000.0f);
    snprintf(res.semi_info, sizeof(res.semi_info), "A%d  ->  K%d", PN(da[0]), PN(dk[0]));
    return;
  }
  if (n == 2) {
    semi_set(res, SEMI_DIODE, 0, 0, 0, false, false, false);
    strcpy(res.semi_result, "2 DIODE");
    if (dk[0] == dk[1])      snprintf(res.semi_info, sizeof(res.semi_info), "K chung %d  A %d,%d", PN(dk[0]), PN(da[0]), PN(da[1]));
    else if (da[0] == da[1]) snprintf(res.semi_info, sizeof(res.semi_info), "A chung %d  K %d,%d", PN(da[0]), PN(dk[0]), PN(dk[1]));
    else                     snprintf(res.semi_info, sizeof(res.semi_info), "%d>%d  %d>%d", PN(da[0]), PN(dk[0]), PN(da[1]), PN(dk[1]));
    return;
  }
  semi_set(res, SEMI_NONE, 0, 0, 0, false, false, false);
  strcpy(res.semi_result, "NO PART"); res.semi_info[0] = '\0';
}

float read_max6675(bool &is_open) {
  // GP38/GP39 dùng chung với trở 22k Que 1/2: chỉ lái SCK/đọc SO trong lúc đọc, xong trả về INPUT
  pinMode(PIN_MAX_SCK, OUTPUT); digitalWrite(PIN_MAX_SCK, LOW);
  pinMode(PIN_MAX_SO,  INPUT);
  digitalWrite(PIN_MAX_CS, LOW);
  delayMicroseconds(2);
  uint16_t d = 0;
  for (int8_t i = 15; i >= 0; i--) {
    digitalWrite(PIN_MAX_SCK, HIGH);
    delayMicroseconds(2);
    if (digitalRead(PIN_MAX_SO)) d |= (1 << i);
    digitalWrite(PIN_MAX_SCK, LOW);
    delayMicroseconds(2);
  }
  digitalWrite(PIN_MAX_CS, HIGH);
  pinMode(PIN_MAX_SCK, INPUT);
  pinMode(PIN_MAX_SO,  INPUT);

  if (d & 0x04) { is_open = true; return -999.0f; }
  is_open = false;
  return ((float)((d >> 3) & 0x0FFF) * 0.25f) + calib.temp_offset;
}

// ============================================================================
// 7. TASK INPUT (CORE 0)
// ============================================================================
void Task_Input(void *pvParameters) {
  pinMode(PIN_BTN_MAIN, INPUT_PULLUP);
  gpio_reset_pin((gpio_num_t)PIN_JOG_DOWN); // Giải phóng GP43 khỏi UART0 TX
  pinMode(PIN_JOG_UP,   INPUT_PULLUP);
  pinMode(PIN_JOG_DOWN, INPUT_PULLUP);

  uint32_t press_start = 0;
  uint32_t last_debounce_ms = 0;
  uint32_t last_release_ms = 0;
  bool btn_raw_last = HIGH;
  bool btn_stable = HIGH;
  bool long_sent = false;
  uint8_t click_count = 0;

  for (;;) {
    bool btn_raw = digitalRead(PIN_BTN_MAIN);
    uint32_t now = millis();

    if (btn_raw != btn_raw_last) {
      last_debounce_ms = now;
      btn_raw_last = btn_raw;
    }

    if ((now - last_debounce_ms) >= 25 && btn_raw != btn_stable) {
      btn_stable = btn_raw;
      if (btn_stable == LOW) {
        press_start = now;
        long_sent = false;
        g_btn_hold_ms = 1;
      } else {
        g_btn_hold_ms = 0;
        uint32_t press_dur = now - press_start;
        if (!long_sent && press_dur >= 35 && press_dur < 450) {
          click_count++;
          last_release_ms = now;
          if (click_count >= 3) {
            click_count = 0;
            InputCmdType cmd = CMD_BTN_TRIPLE;
            xQueueSend(q_input_cmd, &cmd, 0);
          }
        }
      }
    }

    // Hết cửa sổ chờ 280ms sau lần nhả cuối -> Gửi 1x hoặc 2x
    if (click_count > 0 && btn_stable == HIGH && (now - last_release_ms >= 280)) {
      InputCmdType cmd = (click_count == 1) ? CMD_BTN_SHORT : CMD_BTN_DOUBLE;
      click_count = 0;
      xQueueSend(q_input_cmd, &cmd, 0);
    }

    // Nhấn giữ: từ 0.5s hiện popup, đạt 1.5s tự động kích CMD_BTN_LONG ngay (không cần nhả nút!)
    if (btn_stable == LOW && !g_in_power_confirm) {
      uint32_t dur = now - press_start;
      g_btn_hold_ms = long_sent ? 0 : dur;
      if (!long_sent && dur >= 1500) {
        long_sent = true;
        click_count = 0;
        g_btn_hold_ms = 0;
        InputCmdType cmd = CMD_BTN_LONG;
        xQueueSend(q_input_cmd, &cmd, 0);
      }
    }

    // Cần gạt Lên/Xuống: debounce 18ms hai chiều; nhận lệnh NGAY khi gạt (không chờ nhả),
    // giữ > 320ms tự lặp (110ms -> 80ms sau 0.8s -> 55ms sau 1.6s); nhả cần là dừng ngay.
    // Mọi màn hình (Settings và menu con) đều lặp; riêng khi đang đo (UI_MEASURING) chỉ 1 bước/lần gạt.
    {
      static bool     j_raw[2] = { HIGH, HIGH }, j_st[2] = { HIGH, HIGH };
      static uint32_t j_chg[2] = { 0, 0 }, j_press[2] = { 0, 0 }, j_next[2] = { 0, 0 };
      const uint8_t       j_pin[2] = { PIN_JOG_UP, PIN_JOG_DOWN };
      const InputCmdType  j_cmd[2] = { CMD_JOG_UP, CMD_JOG_DOWN };
      bool allow_repeat = (g_current_ui_mode != UI_MEASURING);
      for (uint8_t k = 0; k < 2; k++) {
        bool r = digitalRead(j_pin[k]);
        if (r != j_raw[k]) { j_raw[k] = r; j_chg[k] = now; }
        if ((now - j_chg[k]) >= 18 && j_st[k] != j_raw[k]) {
          j_st[k] = j_raw[k];
          if (j_st[k] == LOW) {
            j_press[k] = now;
            j_next[k]  = now + 320;
            InputCmdType cmd = j_cmd[k];
            xQueueSend(q_input_cmd, &cmd, 0);
          }
        }
        if (j_st[k] == LOW && allow_repeat && (int32_t)(now - j_next[k]) >= 0) {
          // Chỉ đẩy lệnh lặp khi hàng đợi đã được xử lý hết => nhả cần là dừng ngay, không bị "trôi"
          if (uxQueueMessagesWaiting(q_input_cmd) == 0) {
            InputCmdType cmd = j_cmd[k];
            xQueueSend(q_input_cmd, &cmd, 0);
          }
          uint32_t held = now - j_press[k];
          j_next[k] = now + ((held > 1600) ? 55 : (held > 800 ? 80 : 110));
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void perform_deep_sleep_shutdown(MeasureResult &res) {
  stop_scope_stream();
  cal_pwm_set(false);
  buzzer_continuity_set(false);
  que_do_set_all_hiz();
  relay_set_mode(STATE_VOLTMETER);
  g_in_power_confirm = false;
  res.power_confirm = false;
  res.shutting_down = true;
  xQueueOverwrite(q_measure_result, &res);
  vTaskDelay(pdMS_TO_TICKS(500));

  vTaskSuspend(hTaskDisplay);
  vTaskSuspend(hTaskInput);
  tft.fillScreen(0x0000);
  tft.sendCommand(GC9A01A_DISPOFF);
  tft.sendCommand(GC9A01A_SLPIN);
  delay(120);

  // Đưa các chân SPI màn hình về INPUT (Hi-Z) để triệt tiêu dòng rò qua chip GC9A01
  pinMode(PIN_TFT_CS, INPUT);
  pinMode(PIN_TFT_DC, INPUT);
  pinMode(PIN_TFT_RST, INPUT);
  pinMode(PIN_TFT_SCL, INPUT);
  pinMode(PIN_TFT_SDA, INPUT);

  // Đưa tất cả các chân đo và analog về INPUT chống rò dòng
  pinMode(PIN_SCOPE_IN, INPUT);
  pinMode(PIN_QUE1_ADC, INPUT);
  pinMode(PIN_QUE2_ADC, INPUT);
  pinMode(PIN_QUE3_ADC, INPUT);
  if (PIN_CAL_PWM >= 0) pinMode(PIN_CAL_PWM, INPUT);

  // Cấu hình kéo lên cho nút Jog trước khi kiểm tra thả tay
  pinMode(PIN_JOG_CENTER, INPUT_PULLUP);
  rtc_gpio_pullup_en(GPIO_NUM_18);
  rtc_gpio_pulldown_dis(GPIO_NUM_18);

  // Chờ người dùng thả tay khỏi nút gạt hoàn toàn: nút phải ở mức HIGH liên tục ít nhất 250ms!
  // Loại trừ hoàn toàn hiện tượng LEVEL-TRIGGER gây thức dậy lập tức của ext0
  uint32_t t_wait_start = millis();
  uint32_t t_high_since = millis();
  while (millis() - t_wait_start < 2500) {
    if (digitalRead(PIN_JOG_CENTER) == LOW) {
      t_high_since = millis();
    } else {
      if (millis() - t_high_since >= 250) {
        break; // Đã nhả tay và ổn định mức HIGH 250ms liên tục
      }
    }
    delay(10);
  }
  delay(50);

  ledcDetach(PIN_BUZZER);
  pinMode(PIN_BUZZER, OUTPUT);       digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_RELAY_RLCD, OUTPUT);   digitalWrite(PIN_RELAY_RLCD, LOW);
  pinMode(PIN_RELAY_LC, OUTPUT);     digitalWrite(PIN_RELAY_LC, LOW);

#ifdef PIN_TFT_BL
  if (PIN_TFT_BL >= 0) {
    ledcDetach(PIN_TFT_BL);
    pinMode(PIN_TFT_BL, OUTPUT);     digitalWrite(PIN_TFT_BL, LOW);
    gpio_hold_en((gpio_num_t)PIN_TFT_BL);
  }
#endif

  // Khóa trạng thái LOW bảo vệ pin không bị hao dòng
  gpio_hold_en((gpio_num_t)PIN_BUZZER);
  gpio_hold_en((gpio_num_t)PIN_RELAY_RLCD);
  gpio_hold_en((gpio_num_t)PIN_RELAY_LC);
  gpio_deep_sleep_hold_en();

  // Đánh thức qua ngắt RTC GPIO18 (nút Giữa Jog) nếu chân đang ở mức HIGH
  // Chờ nhả nút giữa (tối đa 1.5s) để ext0 chắc chắn được bật
  { uint32_t t_rel = millis(); while (digitalRead(PIN_JOG_CENTER) == LOW && millis() - t_rel < 1500) delay(10); }
  rtc_gpio_pullup_en(GPIO_NUM_0);
  rtc_gpio_pulldown_dis(GPIO_NUM_0);
  if (digitalRead(PIN_JOG_CENTER) == HIGH) {
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_18, 0);
  }
  esp_sleep_enable_ext1_wakeup((1ULL << 0), ESP_EXT1_WAKEUP_ALL_LOW);

  // Ngắt cổng Serial USB và hạ xung để cắt sạch dòng rò trước khi ngủ
  Serial.flush();
  Serial.end();
  esp_deep_sleep_start();
}

// ============================================================================
// 8. TASK MEASURE (CORE 1) - CHỦ SỞ HỮU DUY NHẤT PHẦN CỨNG
// ============================================================================
// ============================================================================
// 8b. CALIB SCOPE (màn hình có dạng sóng), 0C HỞ QUE, LỆNH DIAG
// ============================================================================
// Calib 2 điểm từ mức mặt phẳng của xung CAL 1kHz: mức thấp = 0V -> scope_zero_mv; (cao - thấp) = Vpp chuẩn -> scope_gain;
// tần số đo được so với 1.000kHz -> scope_fs_corr (bù sai số tần số lấy mẫu ADC thực so với 83.333kSPS danh định).
bool scope_cal_apply(float ref_vpp) {
  if (!g_scope_sm_valid) return false;
  float lo = g_scope_sm_low, hi = g_scope_sm_high;
  float span_mv = hi - lo;
  if (span_mv < 40.0f || span_mv > 250.0f) return false; // Kỳ vọng ~91mV tại ADC (3.3V / 36.2)
  float f_nom = g_scope_sm_f_nom;
  calib.scope_zero_mv = lo - VOLT_VREF_MV;
  calib.scope_gain = constrain(ref_vpp / ((span_mv / 1000.0f) * DIVIDER_RATIO_VOLT), 0.50f, 1.80f);
  if (f_nom > 800.0f && f_nom < 1200.0f) calib.scope_fs_corr = constrain(1000.0f / f_nom, 0.90f, 1.10f);
  return true;
}

void scope_cal_enter(bool from_menu) {
  g_scope_cal_from_menu = from_menu;
  g_scope_cal_field = 0;
  g_scope_cal_tb = 1; // 500us/div: thấy đúng 2 chu kỳ của 1kHz
  g_scope_cal_ref_vpp = SCOPE_CAL_REF_VPP_DEF;
  g_scope_sm_valid = false;
  g_scope_cal_err_ms = 0;
  if (from_menu) relay_set_mode(STATE_OSCILLOSCOPE);
  cal_pwm_set(true);        // Giữ xung CAL 1kHz
  start_scope_stream();     // Giữ DMA chạy -> thấy dạng sóng thật
  g_current_ui_mode = UI_SCOPE_CAL;
}

void scope_cal_exit() {
  if (g_scope_cal_from_menu) {
    stop_scope_stream();
    cal_pwm_set(false);
    g_current_ui_mode = UI_CALIBRATION;
  } else {
    g_current_ui_mode = UI_MEASURING; // Vẫn đang ở Scope: DMA + xung CAL tiếp tục chạy
  }
}

// "0C HỞ QUE": để hở 2 que, đo điện dung ký sinh thật và lưu c_par_rc
bool calib_zero_c() {
  relay_set_mode(STATE_RES);
  if (!check_voltage_safety()) return false;
  g_last_raw_c = 0.0f;
  g_last_c_range = 1;
  measure_capacitance_que1_que2();
  if (g_last_c_range != 0 || g_last_raw_c <= 0.0f) return false;
  float par = g_last_raw_c * calib.c_gain_small;
  if (par < 1.0e-12f || par > 300.0e-12f) return false; // Quá lớn: đang có tụ/que chạm nhau
  calib.c_par_rc = par;
  return true;
}

// Lệnh Serial "DIAG": in toàn bộ số đo thô để kiểm tra phần cứng không cần màn hình
void run_diag(SystemState cur_state) {
  stop_scope_stream();
  cal_pwm_set(false);
  buzzer_continuity_set(false);
  Serial.println("\n===== DIAG v5.5 =====");
  relay_set_mode(STATE_RES);
  Serial.printf("Relay (RLCD): K1=%d K2=%d\n", (int)g_k1_on, (int)g_k2_on);
  que_do_set_all_hiz();
  vTaskDelay(pdMS_TO_TICKS(10));
  int q1 = read_internal_adc_filtered(PIN_QUE1_ADC, 16);
  int q2 = read_internal_adc_filtered(PIN_QUE2_ADC, 16);
  int q3 = read_internal_adc_filtered(PIN_QUE3_ADC, 16);
  Serial.printf("Hi-Z mV: Q1=%d Q2=%d Q3=%d | VBAT(adc)=%d mV\n", q1, q2, q3, read_internal_adc_filtered(PIN_VBAT_ADC, 16));
  for (uint8_t r = 0; r < 3; r++) {
    float rf = 0, rr = 0; bool cap = false;
    measure_res_single_range(r, rf, rr, cap);
    Serial.printf("R dai%u: fwd v1=%d v2=%d | rev v1=%d v2=%d | Rf=%.1f Rr=%.1f cap=%d\n",
                  r, g_dbg_rv[r][0], g_dbg_rv[r][1], g_dbg_rv[r][2], g_dbg_rv[r][3], rf, rr, cap ? 1 : 0);
  }
  float c = measure_capacitance_que1_que2();
  Serial.printf("C: ket qua=%.3e F | raw=%.3e F | dai=%d | c_par=%.1f pF\n", c, g_last_raw_c, (int)g_last_c_range, calib.c_par_rc * 1e12f);
  relay_set_mode(STATE_INDUCTOR);
  Serial.printf("Relay (L): K1=%d K2=%d\n", (int)g_k1_on, (int)g_k2_on);
  pinMode(PIN_PCNT_LC, INPUT);
  float f1 = measure_freq_pcnt_gpio(PIN_PCNT_LC, 100);
  Serial.printf("L: f=%.1f Hz | DC-short=%d (1=chap)\n", f1, (int)inductor_probe_dc_short());
  relay_set_mode(cur_state);
  if (cur_state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
  Serial.println("===== END DIAG =====");
}

float calib_get_step(uint8_t target, uint8_t step_idx) {
  if (target == 0 || target == 2) {
    const float steps[3] = { 0.01f, 0.10f, 1.00f };
    return steps[step_idx % 3];
  } else if (target == 4) {
    // Bước nhảy trở: 0.1 Ohm .. 1 MOhm (chỉnh nhanh hàng M/k và chỉnh số lẻ từng 0.1/1 Ohm)
    const float steps[8] = { 0.1f, 1.0f, 10.0f, 100.0f, 1000.0f, 10000.0f, 100000.0f, 1000000.0f };
    return steps[step_idx % 8];
  } else if (target == 5) {
    // Bước nhảy tụ: 0.1nF .. 100uF
    const float steps[7] = { 0.1f, 1.0f, 10.0f, 100.0f, 1000.0f, 10000.0f, 100000.0f };
    return steps[step_idx % 7];
  } else {
    // Bước nhảy cuộn cảm: 0.1uH .. 10mH
    const float steps[6] = { 0.1f, 1.0f, 10.0f, 100.0f, 1000.0f, 10000.0f };
    return steps[step_idx % 6];
  }
}

void calib_measure_live(uint8_t target) {
  if (target == 0) {
    int mv_bat = read_internal_adc_filtered(PIN_VBAT_ADC, 16);
    float vb = (((float)mv_bat * 2.0f) / 1000.0f) * calib.vbat_gain;
    g_calib_meas_val = vb;
    g_calib_meas_valid = (vb > 1.0f && vb < 6.0f);
  } else if (target == 2) {
    relay_set_mode(STATE_VOLTMETER);
    // Lấy trung bình 128 mẫu + lọc EMA: giá trị dùng để calib phải ổn định, không phải 1 lần đọc nhiễu
    static float mv_ema = 0.0f;
    read_voltmeter_dc(320);
    float mv = g_last_volt_mv;
    if (!g_calib_meas_valid || fabsf(mv - mv_ema) > 12.0f) mv_ema = mv;   // 12mV tại ADC ~ 0.4V
    else mv_ema += 0.25f * (mv - mv_ema);
    float v = volt_from_mv(mv_ema);
    g_calib_meas_mv = mv_ema;
    g_calib_meas_val = v;
    g_calib_meas_valid = (fabs(v) <= VOLT_MAX_DISPLAY);
  } else if (target == 4) {
    relay_set_mode(STATE_RES);
    if (!check_voltage_safety()) {
      g_calib_meas_valid = false;
      return;
    }
    float rf = 0, rr = 0; bool is_cap = false;
    measure_res_single_range(0, rf, rr, is_cap);
    if (is_cap || rf >= 2.0e6f || rr >= 2.0e6f) {
      g_calib_meas_valid = false;
      return;
    }
    float r_final = (rf + rr) / 2.0f;
    uint8_t r_rng = 0;
    if (r_final > 2500.0f) {
      float rfm, rrm; bool capm;
      measure_res_single_range(1, rfm, rrm, capm);
      if (rfm < 2.0e6f && rrm < 2.0e6f) {
        r_final = (rfm + rrm) / 2.0f;
        r_rng = 1;
        if (r_final > 120000.0f) {
          float rfh, rrh; bool caph;
          measure_res_single_range(2, rfh, rrh, caph);
          if (rfh < 2.0e6f && rrh < 2.0e6f) {
            r_final = (rfh + rrh) / 2.0f;
            r_rng = 2;
          }
        }
      }
    }
    g_calib_meas_val = r_final;
    g_calib_r_range = r_rng;
    g_calib_meas_valid = (r_final > 0.5f && r_final < 2000000.0f);
  } else if (target == 5) {
    relay_set_mode(STATE_RES);
    if (!check_voltage_safety()) {
      g_calib_meas_valid = false;
      return;
    }
    float c_val = measure_capacitance_que1_que2();
    // Bấm nút giữa lúc đang đo tụ lớn: phép đo bị ngắt -> GIỮ kết quả lần trước để còn LƯU được
    if (c_val <= 0.0f && uxQueueMessagesWaiting(q_input_cmd) > 0) return;
    g_calib_meas_val = (c_val > 0.0f) ? (c_val * 1.0e9f) : 0.0f;
    g_calib_raw_val = g_last_raw_c;
    g_calib_c_range = g_last_c_range;
    g_calib_meas_valid = (c_val > 50.0e-12f);
  } else if (target == 6) {
    relay_set_mode(STATE_INDUCTOR);
    float l_val = measure_inductance_oscillator();
    g_calib_meas_val = (l_val > 0.0f) ? (l_val * 1.0e6f) : 0.0f;
    g_calib_raw_val = g_last_raw_l;
    g_calib_meas_valid = (l_val > 1.0e-6f);
  }
}

bool calib_apply_reference() {
  if (!g_calib_meas_valid) return false;
  if (g_calib_edit_target == 0) {
    if (g_calib_meas_val > 1.0f && g_calib_ref_val > 1.0f) {
      calib.vbat_gain = constrain(calib.vbat_gain * (g_calib_ref_val / g_calib_meas_val), 0.50f, 1.80f);
      return true;
    }
  } else if (g_calib_edit_target == 2) {
    return volt_cal_set(g_vcal_slot, g_calib_meas_mv, g_calib_ref_val);
  } else if (g_calib_edit_target == 4) {
    if (g_calib_meas_val > 0.5f && g_calib_ref_val > 0.5f) {
      float factor = (g_calib_ref_val + calib.r_probe_series) / (g_calib_meas_val + calib.r_probe_series);
      if (g_calib_r_range == 0)      calib.r_gain_low  = constrain(calib.r_gain_low  * factor, 0.50f, 1.80f);
      else if (g_calib_r_range == 1) calib.r_gain_mid  = constrain(calib.r_gain_mid  * factor, 0.50f, 1.80f);
      else                           calib.r_gain_high = constrain(calib.r_gain_high * factor, 0.50f, 1.80f);
      return true;
    }
  } else if (g_calib_edit_target == 5) {
    if (g_calib_raw_val > 0.0f && g_calib_ref_val > 0.05f) {
      float ref_f = g_calib_ref_val * 1.0e-9f;
      if (g_calib_c_range == 0)      calib.c_gain_small = constrain((ref_f + calib.c_par_rc) / g_calib_raw_val, 0.20f, 5.0f);
      else if (g_calib_c_range == 1) calib.c_gain_mid   = constrain(ref_f / g_calib_raw_val, 0.20f, 5.0f);
      else if (g_calib_c_range == 3) calib.c_gain_22k   = constrain(ref_f / g_calib_raw_val, 0.20f, 5.0f);
      else                           calib.c_gain_large = constrain(ref_f / g_calib_raw_val, 0.20f, 5.0f);
      return true;
    }
  } else if (g_calib_edit_target == 6) {
    if (g_calib_raw_val > 0.0f && g_calib_ref_val > 0.5f) {
      float ref_h = g_calib_ref_val * 1.0e-6f;
      calib.l_gain = constrain((ref_h + calib.l_stray) / g_calib_raw_val, 0.40f, 2.50f);
      return true;
    }
  }
  return false;
}

// Bộ lọc ổn định hiển thị (Raw Value -> Filtered EMA -> Display Value với Deadband & Fast-Jump)
struct StableFilter {
  float    raw_val;
  float    filt_val;
  float    disp_val;
  bool     has_lock;
  uint8_t  fast_confirm_cnt;
  uint8_t  stable_cnt;
  float    m_buf[3];
  uint8_t  m_n;
  bool     use_median;   // Median-3 chống mẫu nhiễu đơn lẻ (tắt cho áp vì đã cắt mẫu trong burst)

  void reset() {
    raw_val = 0.0f; filt_val = 0.0f; disp_val = 0.0f;
    has_lock = false; fast_confirm_cnt = 0; stable_cnt = 0; m_n = 0;
    m_buf[0] = m_buf[1] = m_buf[2] = 0.0f;
    use_median = true;
  }

  float median3(float x) {
    if (m_n < 3) { m_buf[m_n++] = x; if (m_n < 3) return x; }
    else { m_buf[0] = m_buf[1]; m_buf[1] = m_buf[2]; m_buf[2] = x; }
    float a = m_buf[0], b = m_buf[1], c = m_buf[2];
    return fmaxf(fminf(a, b), fminf(fmaxf(a, b), c));
  }

  float update(float new_raw, float rel_deadband, float abs_deadband, float fast_rel, float fast_abs, float ema_alpha) {
    if (use_median) {
      // Bước nhảy lớn thật (đổi linh kiện) vẫn đi qua sau 2 mẫu: median của 3 mẫu liên tiếp
      new_raw = median3(new_raw);
    }
    raw_val = new_raw;
    if (!has_lock) {
      filt_val = new_raw;
      disp_val = new_raw;
      has_lock = true;
      fast_confirm_cnt = 0;
      return disp_val;
    }
    float diff_raw = fabsf(new_raw - disp_val);
    float ref_mag  = fmaxf(fabsf(disp_val), 1e-12f);
    float fast_thr = fmaxf(fast_abs, ref_mag * fast_rel);
    if (diff_raw > fast_thr) {
      fast_confirm_cnt++;
      if (fast_confirm_cnt >= 2) {
        filt_val = new_raw;
        disp_val = new_raw;
        fast_confirm_cnt = 0;
      }
      return disp_val;
    }
    fast_confirm_cnt = 0;
    float db_thr = fmaxf(abs_deadband, ref_mag * rel_deadband);
    // Giá trị ổn định lâu => lọc mạnh hơn (alpha/2); có biến động => alpha đầy đủ để bám kịp
    if (diff_raw < db_thr) { if (stable_cnt < 250) stable_cnt++; } else stable_cnt = 0;
    float a = (stable_cnt > 6) ? ema_alpha * 0.5f : ema_alpha;
    filt_val += a * (new_raw - filt_val);
    float diff_filt = fabsf(filt_val - disp_val);
    if (diff_filt > db_thr) {
      disp_val = filt_val;
    }
    return disp_val;
  }
};

// Nạp qua 330R trong 300ms: chênh áp giữa 2 que còn tăng = tụ lớn, đứng yên = ngắn mạch
static bool cap_still_charging() {
  discharge_que1_que2_safe(60);
  pinMode(PIN_RLOW_QUE1, OUTPUT); digitalWrite(PIN_RLOW_QUE1, HIGH);
  pinMode(PIN_RLOW_QUE2, OUTPUT); digitalWrite(PIN_RLOW_QUE2, LOW);
  delay(5);
  int d1 = read_internal_adc_filtered(PIN_QUE1_ADC, 16) - read_internal_adc_filtered(PIN_QUE2_ADC, 16);
  vTaskDelay(pdMS_TO_TICKS(300));
  int d2 = read_internal_adc_filtered(PIN_QUE1_ADC, 16) - read_internal_adc_filtered(PIN_QUE2_ADC, 16);
  que_do_set_all_hiz();
  return (d2 - d1) > 25;
}

// ============================================================================
// v6.6: CẬP NHẬT FIRMWARE QUA WI-FI (OTA). Thiết bị tự phát Wi-Fi, mở http://192.168.4.1 và chọn tệp .ino.bin
// ============================================================================
#define OTA_SSID        "VOM-OTA"
#define OTA_IDLE_MS     600000UL      // 10 phút không làm gì -> khởi động lại
static char          g_ota_pass[9] = "";
static volatile int  g_ota_state = 0;        // 0 chờ, 1 đang nạp, 2 xong, 3 lỗi
static volatile uint32_t g_ota_bytes = 0;
static WebServer     g_ota_srv(80);

static const char OTA_PAGE[] PROGMEM =
  "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
  "<title>VOM OTA</title><body style='font-family:sans-serif;margin:24px'><h2>VOM - nạp firmware</h2>"
  "<p>Chọn tệp <b>.ino.bin</b> (không chọn merged / bootloader / partitions).</p>"
  "<form method=POST action=/update enctype=multipart/form-data>"
  "<input type=file name=fw accept=.bin required> <button>Nạp</button>"
  "<p><label><input type=checkbox name=erase value=1> Xóa toàn bộ cài đặt và số hiệu chuẩn sau khi nạp</label></p></form>"
  "<p>Không tắt nguồn trong khi đang nạp.</p>";

static void ota_run() {                      // chạy trong Task_Measure, chỉ thoát bằng khởi động lại
  g_ota_state = 0; g_ota_bytes = 0;
  snprintf(g_ota_pass, sizeof(g_ota_pass), "%08lu", (unsigned long)(esp_random() % 100000000UL));
  WiFi.mode(WIFI_AP);
  WiFi.softAP(OTA_SSID, g_ota_pass);
  g_current_ui_mode = UI_OTA;

  static uint32_t last_ms;
  last_ms = millis();
  g_ota_srv.on("/", HTTP_GET, []() { g_ota_srv.send_P(200, "text/html", OTA_PAGE); });
  g_ota_srv.on("/update", HTTP_POST,
    []() {
      bool ok = (g_ota_state == 2);
      g_ota_srv.send(200, "text/plain; charset=utf-8", ok ? "OK. Thiet bi dang khoi dong lai." : "LOI. Firmware cu van giu nguyen.");
      if (ok) {
        if (g_ota_srv.hasArg("erase")) { nvs_flash_deinit(); nvs_flash_erase(); }   // chỉ xoá khi firmware mới đã ghi xong
        delay(1500); ESP.restart();
      }
    },
    []() {
      HTTPUpload &up = g_ota_srv.upload();
      last_ms = millis();
      if (up.status == UPLOAD_FILE_START) {
        g_ota_bytes = 0;
        g_ota_state = Update.begin(UPDATE_SIZE_UNKNOWN) ? 1 : 3;
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (g_ota_state == 1 && Update.write(up.buf, up.currentSize) != up.currentSize) g_ota_state = 3;
        g_ota_bytes = up.totalSize + up.currentSize;
      } else if (up.status == UPLOAD_FILE_END) {
        if (g_ota_state == 1) g_ota_state = Update.end(true) ? 2 : 3;
      } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort(); g_ota_state = 3;
      }
    });
  g_ota_srv.begin();

  for (;;) {
    g_ota_srv.handleClient();
    InputCmdType c;
    if (xQueueReceive(q_input_cmd, &c, 0) == pdTRUE && c != CMD_JOG_UP && c != CMD_JOG_DOWN) ESP.restart();
    if (millis() - last_ms > OTA_IDLE_MS) ESP.restart();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void Task_Measure(void *pvParameters) {
  MeasureResult res;
  memset(&res, 0, sizeof(MeasureResult));

  StableFilter flt_volt, flt_res, flt_cont, flt_cap, flt_diode, flt_ind, flt_temp;
  flt_volt.reset(); flt_res.reset(); flt_cont.reset();
  flt_cap.reset();  flt_diode.reset(); flt_ind.reset(); flt_temp.reset();
  uint8_t rlcd_open_streak = 0;
  uint8_t r_auto_range_last = 0;

  SystemState state = STATE_VOLTMETER;
  bool hold_active = false;
  bool auto_set_req = false;
  bool is_fahrenheit = false;
  bool low_bat_flag = false;
  float rel_zero_offset = 0.0f;
  uint8_t timebase_idx = 0;
  uint8_t scope_volt_idx = 0; // 0=AUTO, 1..6 = 0.5V..20V/div
  uint32_t last_bat_ms = 0;
  bool scope_hold = false;
  uint8_t scope_adj_mode = 0; // 0 = time/div, 1 = volt/div, 2 = HOLD
  g_last_activity_time = millis();

  for (;;) {
    InputCmdType cmd;
    while (xQueueReceive(q_input_cmd, &cmd, 0) == pdTRUE) {
      g_last_activity_time = millis();
      if (g_in_power_confirm) {
        if (cmd == CMD_BTN_SHORT) {
          // Nhấn 1 lần: Xác nhận tắt máy
          perform_deep_sleep_shutdown(res);
        } else if (cmd == CMD_BTN_DOUBLE) {
          // Nhấn double 2 lần: Hủy tắt máy, quay lại đo tiếp
          g_in_power_confirm = false;
          res.power_confirm = false;
          relay_set_mode(state);
          if (state == STATE_OSCILLOSCOPE) cal_pwm_set(true);
        }
        continue;
      }

      if (cmd == CMD_BTN_POWER_OFF || cmd == CMD_BTN_TRIPLE) {
        if (cmd == CMD_BTN_POWER_OFF) {
          perform_deep_sleep_shutdown(res);
        } else {
          // Nhấn 3 lần liên tiếp: Mở hộp thoại tắt nguồn ở mọi chế độ!
          stop_scope_stream();
          cal_pwm_set(false);
          buzzer_continuity_set(false);
          g_current_ui_mode = UI_MEASURING;
          g_in_power_confirm = true;
          res.power_confirm = true;
          xQueueOverwrite(q_measure_result, &res);
          break;
        }
      }

      if (g_current_ui_mode == UI_SYSTEM_MENU) {
        if (cmd != CMD_BTN_SHORT) g_wipe_armed_ms = 0;   // gạt đi hoặc thoát = huỷ xoá
        if (cmd == CMD_JOG_UP) {
          g_sys_menu_idx = (g_sys_menu_idx + SYS_MENU_N - 1) % SYS_MENU_N;
        } else if (cmd == CMD_JOG_DOWN) {
          g_sys_menu_idx = (g_sys_menu_idx + 1) % SYS_MENU_N;
        } else if (cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          g_current_ui_mode = UI_MEASURING;
          relay_set_mode(state);
          if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
        } else if (cmd == CMD_BTN_SHORT) {
          if (g_sys_menu_idx == 0) {
            hold_active = false; scope_hold = false; scope_adj_mode = 0;
            state = mode_step(state, +1);
            relay_set_mode(state);
            if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
            g_current_ui_mode = UI_MEASURING;
          } else if (g_sys_menu_idx == 1) {
            g_current_ui_mode = UI_CALIBRATION;
            g_calib_menu_idx = 0;
          } else if (g_sys_menu_idx == 2) {
            g_current_ui_mode = UI_BRIGHTNESS_EDIT;
          } else if (g_sys_menu_idx == 3) {
            g_current_ui_mode = UI_BUZZER_EDIT;
          } else if (g_sys_menu_idx == 4) {
            g_ui_menu_idx = 0;
            g_ui_editing = false;
            g_ui_edit_mode = (uint8_t)state;
            g_current_ui_mode = UI_THEME_MENU;
          } else if (g_sys_menu_idx == 5) {
            g_ms_idx = 0;
            g_ms_editing = false;
            g_current_ui_mode = UI_MENU_STYLE;
          } else if (g_sys_menu_idx == 6) {
            g_current_ui_mode = UI_AUTOOFF_EDIT;
          } else if (g_sys_menu_idx == 7) {
            g_settings.lang = (g_settings.lang == 0) ? 1 : 0;
            settings_save_nvs();
          } else if (g_sys_menu_idx == 8) {
            g_serial_log_enabled = !g_serial_log_enabled;
          } else if (g_sys_menu_idx == 9) {
            stop_scope_stream();
            cal_pwm_set(false);
            buzzer_continuity_set(false);
            que_do_set_all_hiz();
            relay_set_mode(STATE_VOLTMETER);   // nhả cả 2 relay
            ota_run();
          } else if (g_sys_menu_idx == 10) {
            if (g_wipe_armed_ms != 0 && millis() - g_wipe_armed_ms < 4000) {
              que_do_set_all_hiz();
              relay_set_mode(STATE_VOLTMETER);
              nvs_flash_deinit();
              nvs_flash_erase();              // xoá mọi cài đặt + hiệu chuẩn -> mặc định
              delay(200);
              ESP.restart();
            }
            g_wipe_armed_ms = millis();
          } else if (g_sys_menu_idx == 11) {
            perform_deep_sleep_shutdown(res);
          } else {
            g_current_ui_mode = UI_MEASURING;
            relay_set_mode(state);
            if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
          }
        }
        continue;
      }

      if (g_current_ui_mode == UI_THEME_MENU) {
        if (g_ui_editing) {
          // Đang chỉnh: gạt Lên = giá trị kế/tăng, gạt Xuống = giá trị trước/giảm (giữ cần để chạy liên tục)
          uint8_t em = g_ui_edit_mode % UI_MODES_N;
          uint8_t *p = ui_row_ptr((uint8_t)g_ui_menu_idx, em);
          uint8_t n  = (g_ui_menu_idx < UI_EDIT_N) ? kUiRowN[g_ui_menu_idx] : 0;
          if ((cmd == CMD_JOG_UP || cmd == CMD_JOG_DOWN) && p) {
            if (n == 0) *p = font_pt_step(*p, cmd == CMD_JOG_UP);        // cỡ chữ: từng nấc 1pt
            else *p = (cmd == CMD_JOG_UP) ? (uint8_t)((*p + 1) % n) : (uint8_t)((*p + n - 1) % n);
            if (g_ui_menu_idx == 0)       ui_apply_preset(*p);          // đổi theme tổng thể
            else                          ui_cfg_unify_modes();         // màu chỉnh 1 lần, áp cho TẤT CẢ chế độ
          } else if (cmd == CMD_BTN_SHORT || cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
            g_ui_editing = false;
            ui_cfg_save_nvs();
          }
        } else {
          if (cmd == CMD_JOG_UP) {
            g_ui_menu_idx = (g_ui_menu_idx + UI_ROWS_N - 1) % UI_ROWS_N;
          } else if (cmd == CMD_JOG_DOWN) {
            g_ui_menu_idx = (g_ui_menu_idx + 1) % UI_ROWS_N;
          } else if (cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
            ui_cfg_save_nvs();
            g_current_ui_mode = UI_SYSTEM_MENU;
          } else if (cmd == CMD_BTN_SHORT) {
            if (g_ui_menu_idx == UI_EDIT_N) {           // Khôi phục mặc định
              ui_cfg_load_defaults();
              ui_cfg_save_nvs();
              g_calib_saved_msg_ms = millis();
            } else if (g_ui_menu_idx == UI_EDIT_N + 1) { // Thoát
              ui_cfg_save_nvs();
              g_current_ui_mode = UI_SYSTEM_MENU;
            } else {
              g_ui_editing = true;
            }
          }
        }
        continue;
      }

      if (g_current_ui_mode == UI_MENU_STYLE) {
        if (g_ms_editing) {
          // Gạt đổi giá trị: menu đổi màu / cỡ chữ / font ngay lập tức để xem trước
          uint8_t *p = menu_row_ptr((uint8_t)g_ms_idx);
          if ((cmd == CMD_JOG_UP || cmd == CMD_JOG_DOWN) && p && g_ms_idx < MENU_EDIT_N) {
            uint8_t n = kMenuRowN[g_ms_idx];
            if (n == 0) *p = font_pt_step(*p, cmd == CMD_JOG_UP);        // cỡ chữ: từng nấc 1pt
            else *p = (cmd == CMD_JOG_UP) ? (uint8_t)((*p + 1) % n) : (uint8_t)((*p + n - 1) % n);
          } else if (cmd == CMD_BTN_SHORT || cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
            g_ms_editing = false;
            menu_cfg_save_nvs();
          }
        } else {
          if (cmd == CMD_JOG_UP) {
            g_ms_idx = (g_ms_idx + MENU_ROWS_N - 1) % MENU_ROWS_N;
          } else if (cmd == CMD_JOG_DOWN) {
            g_ms_idx = (g_ms_idx + 1) % MENU_ROWS_N;
          } else if (cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
            g_current_ui_mode = UI_SYSTEM_MENU;
          } else if (cmd == CMD_BTN_SHORT) {
            if (g_ms_idx == MENU_EDIT_N) {      // Mặc định
              menu_cfg_load_defaults();
              menu_cfg_save_nvs();
              g_calib_saved_msg_ms = millis();
            } else if (g_ms_idx == MENU_EDIT_N + 1) {   // Thoát
              g_current_ui_mode = UI_SYSTEM_MENU;
            } else {
              g_ms_editing = true;
            }
          }
        }
        continue;
      }

      if (g_current_ui_mode == UI_BRIGHTNESS_EDIT) {
        if (cmd == CMD_JOG_UP) {
          set_screen_backlight(g_settings.brightness_pct + 10);
        } else if (cmd == CMD_JOG_DOWN) {
          set_screen_backlight(g_settings.brightness_pct > 10 ? g_settings.brightness_pct - 10 : 10);
        } else if (cmd == CMD_BTN_SHORT) {
          settings_save_nvs();
          g_current_ui_mode = UI_SYSTEM_MENU;
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          settings_save_nvs();
          g_current_ui_mode = UI_MEASURING;
        }
        continue;
      }

      if (g_current_ui_mode == UI_BUZZER_EDIT) {
        if (cmd == CMD_JOG_UP) {
          if (g_settings.buzzer_vol <= 90) g_settings.buzzer_vol += 10;
          else g_settings.buzzer_vol = 100;
          buzzer_continuity_set(true);
          vTaskDelay(pdMS_TO_TICKS(40));
          buzzer_continuity_set(false);
        } else if (cmd == CMD_JOG_DOWN) {
          if (g_settings.buzzer_vol >= 10) g_settings.buzzer_vol -= 10;
          else g_settings.buzzer_vol = 0; // 0 = Tắt loa hoàn toàn (MUTE)
          if (g_settings.buzzer_vol > 0) {
            buzzer_continuity_set(true);
            vTaskDelay(pdMS_TO_TICKS(40));
            buzzer_continuity_set(false);
          } else {
            buzzer_continuity_set(false);
          }
        } else if (cmd == CMD_BTN_SHORT) {
          settings_save_nvs();
          g_current_ui_mode = UI_SYSTEM_MENU;
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          settings_save_nvs();
          g_current_ui_mode = UI_MEASURING;
        }
        continue;
      }

      if (g_current_ui_mode == UI_AUTOOFF_EDIT) {
        if (cmd == CMD_JOG_UP) {
          if (g_autooff_idx > 0) g_autooff_idx--;
          g_settings.auto_off_sec = kAutoOffSteps[g_autooff_idx];
        } else if (cmd == CMD_JOG_DOWN) {
          if (g_autooff_idx < 6) g_autooff_idx++;
          g_settings.auto_off_sec = kAutoOffSteps[g_autooff_idx];
        } else if (cmd == CMD_BTN_SHORT) {
          settings_save_nvs();
          g_current_ui_mode = UI_SYSTEM_MENU;
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          settings_save_nvs();
          g_current_ui_mode = UI_MEASURING;
        }
        continue;
      }

      if (g_current_ui_mode == UI_SCOPE_CAL) {
        // Gạt: chỉnh trường đang chọn | 1x: đổi trường (REF Vpp <-> TIMEBASE) | giữ 1.5s: ÁP DỤNG & LƯU | 2x: thoát
        if (cmd == CMD_JOG_UP || cmd == CMD_JOG_DOWN) {
          int8_t dir = (cmd == CMD_JOG_UP) ? 1 : -1;
          if (g_scope_cal_field == 0) {
            float r = g_scope_cal_ref_vpp + (float)dir * 0.01f;
            r = roundf(r * 100.0f) / 100.0f;
            g_scope_cal_ref_vpp = constrain(r, 3.00f, 3.40f);
          } else {
            int t = (int)g_scope_cal_tb + dir;
            if (t < 0) t = 0;
            if (t > 4) t = 4; // 200us .. 5ms/div
            g_scope_cal_tb = (uint8_t)t;
          }
        } else if (cmd == CMD_BTN_SHORT) {
          g_scope_cal_field ^= 1;
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          if (scope_cal_apply(g_scope_cal_ref_vpp)) {
            calib_save_nvs();
            g_calib_saved_msg_ms = millis();
            g_scope_cal_err_ms = 0;
          } else {
            g_scope_cal_err_ms = millis();
          }
        } else if (cmd == CMD_BTN_DOUBLE) {
          scope_cal_exit();
        }
        continue;
      }

      if (g_current_ui_mode == UI_CALIBRATION) {
        if (cmd == CMD_JOG_UP) {
          g_calib_menu_idx = (g_calib_menu_idx + 10) % 11;
        } else if (cmd == CMD_JOG_DOWN) {
          g_calib_menu_idx = (g_calib_menu_idx + 1) % 11;
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          calib_save_nvs();
          relay_set_mode(state);
          if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
          g_current_ui_mode = UI_MEASURING;
        } else if (cmd == CMD_BTN_SHORT) {
          if (g_calib_menu_idx == 1) {
            // 0V ZERO: Chuyển mode Volt, chờ ổn định 150ms, đọc 256 mẫu (~80ms) rồi lưu offset thực
            relay_set_mode(STATE_VOLTMETER);
            vTaskDelay(pdMS_TO_TICKS(150));
            read_voltmeter_dc(640);
            calib.volt_zero_raw = (float)g_last_raw_mv - VOLT_VREF_MV;
            calib_save_nvs();
            g_reset_filters_req = true;
            g_calib_saved_msg_ms = millis();
          } else if (g_calib_menu_idx == 2) {
            g_vcal_idx = 0;
            g_current_ui_mode = UI_VOLT_CAL;
          } else if (g_calib_menu_idx == 3) {
            // 0R QUE DO: Chập 2 que ở mode R rồi lưu trở dây
            relay_set_mode(STATE_RES);
            float rf = 0, rr = 0; bool is_cap = false;
            measure_res_single_range(0, rf, rr, is_cap);
            if (!is_cap && g_last_r_total < 50.0f) {
              calib.r_probe_series = g_last_r_total;
              calib_save_nvs();
              g_reset_filters_req = true;
              g_calib_saved_msg_ms = millis();
            } else {
              g_calib_fail_msg_ms = millis(); // Chưa chập 2 que (hoặc đang là tụ)
            }
          } else if (g_calib_menu_idx == 7) {
            // 0C HỞ QUE: để hở 2 que rồi nhấn -> lưu điện dung ký sinh thật
            if (calib_zero_c()) { calib_save_nvs(); g_reset_filters_req = true; g_calib_saved_msg_ms = millis(); }
            else                { g_calib_fail_msg_ms = millis(); }
          } else if (g_calib_menu_idx == 8) {
            // CALIB SCOPE có dạng sóng (Q1 -> pad CAL, Q2 -> GND)
            scope_cal_enter(true);
          } else if (g_calib_menu_idx == 9) {
            calib_load_defaults();
            calib_save_nvs();
            g_reset_filters_req = true;
            g_calib_saved_msg_ms = millis();
          } else if (g_calib_menu_idx == 10) {
            calib_save_nvs();
            relay_set_mode(state);
            if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
            g_current_ui_mode = UI_MEASURING;
          } else {
            // Vào màn hình nhập giá trị chuẩn cho: 0=VBAT, 4=R, 5=C, 6=L
            g_calib_from_scope = false;
            g_calib_edit_target = (uint8_t)g_calib_menu_idx;
            g_calib_step_idx = (g_calib_edit_target == 0 || g_calib_edit_target == 2) ? 0 : 1; // Pin/Volt bắt đầu bước 0.01V
            calib_measure_live(g_calib_edit_target);
            if (g_calib_meas_valid) {
              if (g_calib_edit_target == 0 || g_calib_edit_target == 2)
                g_calib_ref_val = roundf(g_calib_meas_val * 100.0f) / 100.0f;
              else
                g_calib_ref_val = g_calib_meas_val;
            } else {
              if (g_calib_edit_target == 0)      g_calib_ref_val = 3.90f;
              else if (g_calib_edit_target == 2) g_calib_ref_val = 5.00f;
              else if (g_calib_edit_target == 4) g_calib_ref_val = 1000.0f;
              else if (g_calib_edit_target == 5) g_calib_ref_val = 100.0f;
              else                               g_calib_ref_val = 100.0f;
            }
            g_current_ui_mode = UI_CALIB_EDIT;
          }
        }
        continue;
      }

      if (g_current_ui_mode == UI_VOLT_CAL) {
        const int8_t n = VCAL_N + 2;   // 5 điểm + Xóa hết + Thoát
        if (cmd == CMD_JOG_UP) {
          g_vcal_idx = (g_vcal_idx + n - 1) % n;
        } else if (cmd == CMD_JOG_DOWN) {
          g_vcal_idx = (g_vcal_idx + 1) % n;
        } else if (cmd == CMD_BTN_DOUBLE || cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          g_current_ui_mode = UI_CALIBRATION;
        } else if (cmd == CMD_BTN_SHORT) {
          if (g_vcal_idx < VCAL_N) {
            g_vcal_slot = (uint8_t)g_vcal_idx;
            g_calib_from_scope = false;
            g_calib_edit_target = 2;
            g_calib_step_idx = 0;
            g_calib_meas_valid = false;
            calib_measure_live(2);
            // Giá trị ban đầu: số máy đang đọc (chỉnh cho bằng nguồn chuẩn); hở que thì lấy điểm đã lưu / gợi ý
            if (g_calib_meas_valid && fabsf(g_calib_meas_val) > 0.3f && fabsf(g_calib_meas_val - volt_from_mv(VOLT_VREF_MV)) > 0.15f)
              g_calib_ref_val = roundf(g_calib_meas_val * 100.0f) / 100.0f;
            else
              g_calib_ref_val = (calib.vpt[g_vcal_slot].ref != 0.0f) ? calib.vpt[g_vcal_slot].ref : kVcalPreset[g_vcal_slot];
            g_current_ui_mode = UI_CALIB_EDIT;
          } else if (g_vcal_idx == VCAL_N) {
            memset(calib.vpt, 0, sizeof(calib.vpt));
            calib.volt_gain = 1.000f;
            calib_save_nvs();
            g_reset_filters_req = true;
            g_calib_saved_msg_ms = millis();
          } else {
            g_current_ui_mode = UI_CALIBRATION;
          }
        }
        continue;
      }

      if (g_current_ui_mode == UI_CALIB_EDIT) {
        float step = calib_get_step(g_calib_edit_target, g_calib_step_idx);
        if (cmd == CMD_JOG_UP) {
          g_calib_ref_val += step;
          if (g_calib_edit_target == 0 || g_calib_edit_target == 2)
            g_calib_ref_val = roundf(g_calib_ref_val * 100.0f) / 100.0f;
        } else if (cmd == CMD_JOG_DOWN) {
          g_calib_ref_val -= step;
          if (g_calib_edit_target != 2 && g_calib_ref_val < 0.0f) g_calib_ref_val = 0.0f;
          if (g_calib_edit_target == 0 || g_calib_edit_target == 2)
            g_calib_ref_val = roundf(g_calib_ref_val * 100.0f) / 100.0f;
        } else if (cmd == CMD_BTN_SHORT) {
          g_calib_step_idx++;
        } else if (cmd == CMD_BTN_DOUBLE) {
          if (g_calib_from_scope) {
            g_calib_from_scope = false;
            relay_set_mode(STATE_OSCILLOSCOPE);
            cal_pwm_set(true);
            start_scope_stream();
            g_current_ui_mode = UI_MEASURING;
          } else {
            g_current_ui_mode = (g_calib_edit_target == 2) ? UI_VOLT_CAL : UI_CALIBRATION;
          }
        } else if (cmd == CMD_BTN_LONG || cmd == CMD_BTN_MENU) {
          if (calib_apply_reference()) {
            calib_save_nvs();
            g_reset_filters_req = true;
            g_calib_saved_msg_ms = millis();
            g_calib_fail_msg_ms = 0;
          } else {
            g_calib_fail_msg_ms = millis();
          }
          if (g_calib_from_scope) {
            g_calib_from_scope = false;
            relay_set_mode(STATE_OSCILLOSCOPE);
            cal_pwm_set(true);
            start_scope_stream();
            g_current_ui_mode = UI_MEASURING;
          } else {
            g_current_ui_mode = (g_calib_edit_target == 2) ? UI_VOLT_CAL : UI_CALIBRATION;
          }
        }
        continue;
      }

      if (cmd == CMD_BTN_DOUBLE) {
        // Nhấn 2 lần liên tiếp: Mở SETTING ở mọi chế độ đo!
        stop_scope_stream();
        cal_pwm_set(false);
        buzzer_continuity_set(false);
        g_current_ui_mode = UI_SYSTEM_MENU;
        g_sys_menu_idx = 0;
        continue;
      } else if (cmd == CMD_JOG_UP) {
        if (state == STATE_OSCILLOSCOPE) {
          if (scope_adj_mode == 0) {
            if (timebase_idx < 6) timebase_idx++;
          } else if (scope_adj_mode == 1) {
            if (scope_volt_idx < VOLT_DIV_N - 1) scope_volt_idx++;
          } else if (scope_adj_mode == 4) {
            if (g_scope_pos < 12) g_scope_pos++;   // gạt lên: sóng đi lên
          } else if (scope_adj_mode == 3) {
            // Đang chọn [CAL] trong Scope -> Gạt mở màn hình CALIB SCOPE (thấy dạng sóng xung chuẩn 1kHz)
            scope_adj_mode = 0;
            scope_cal_enter(false);
          }
        } else {
          // Gạt Lên: Chuyển chế độ lùi (VOLT <- RLCD <- L <- BJT <- SCOPE <- TEMP)
          hold_active = false; scope_hold = false; scope_adj_mode = 0;
          stop_scope_stream(); cal_pwm_set(false); buzzer_continuity_set(false); que_do_set_all_hiz();
          state = mode_step(state, -1);
          relay_set_mode(state);
          if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
        }
      } else if (cmd == CMD_JOG_DOWN) {
        if (state == STATE_OSCILLOSCOPE) {
          if (scope_adj_mode == 0) {
            if (timebase_idx > 0) timebase_idx--;
          } else if (scope_adj_mode == 1) {
            if (scope_volt_idx > 0) scope_volt_idx--;
          } else if (scope_adj_mode == 4) {
            if (g_scope_pos > -12) g_scope_pos--;  // gạt xuống: sóng đi xuống
          } else if (scope_adj_mode == 3) {
            // Đang chọn [CAL] trong Scope -> Gạt mở màn hình CALIB SCOPE (thấy dạng sóng xung chuẩn 1kHz)
            scope_adj_mode = 0;
            scope_cal_enter(false);
          }
        } else {
          // Gạt Xuống: Chuyển chế độ tới (VOLT -> RLCD -> L -> BJT -> SCOPE -> TEMP)
          hold_active = false; scope_hold = false; scope_adj_mode = 0;
          stop_scope_stream(); cal_pwm_set(false); buzzer_continuity_set(false); que_do_set_all_hiz();
          state = mode_step(state, +1);
          relay_set_mode(state);
          if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
        }
      } else if (cmd == CMD_BTN_LONG) {
        // Nhấn giữ 2s -> Chuyển sang chế độ đo tiếp theo (hoạt động cả ở Scope!)
        hold_active = false; scope_hold = false; scope_adj_mode = 0;
        stop_scope_stream(); cal_pwm_set(false); buzzer_continuity_set(false); que_do_set_all_hiz();
        state = mode_step(state, +1);
        relay_set_mode(state);
        if (state == STATE_OSCILLOSCOPE) { cal_pwm_set(true); start_scope_stream(); }
      } else if (cmd == CMD_BTN_MENU) {
        // Nhấn giữ 4s -> Mở Menu Setting & Calib
        stop_scope_stream();
        cal_pwm_set(false);
        buzzer_continuity_set(false);
        g_current_ui_mode = UI_SYSTEM_MENU;
        g_sys_menu_idx = 0;
      } else if (cmd == CMD_BTN_SHORT) {
        if (state == STATE_VOLTMETER) {
          hold_active = !hold_active;
          res.relay_blocked_hv = false;
        } else if (state == STATE_RES || state == STATE_CAPD || state == STATE_INDUCTOR || state == STATE_BJT) {
          hold_active = !hold_active;
        } else if (state == STATE_OSCILLOSCOPE) {
          // Nhấn 1x xoay vòng: 0 (TIME/DIV) -> 1 (VOLT/DIV) -> 4 (POS dịch sóng) -> 2 (HOLD) -> 3 (CAL) -> 0
          static const uint8_t kAdjNext[5] = { 1, 4, 3, 0, 2 };
          scope_adj_mode = kAdjNext[scope_adj_mode % 5];
          scope_hold = (scope_adj_mode == 2);
          if (!scope_hold) auto_set_req = false;
        } else if (state == STATE_TEMPERATURE) {
          is_fahrenheit = !is_fahrenheit;
        }
      }
    }

    if (g_diag_request) { g_diag_request = false; run_diag(state); }

    // Cập nhật Pin 1 lần/giây (và tạm dừng DMA trong 2ms mỗi 5 giây khi ở Scope)
    uint32_t bat_interval = (state == STATE_OSCILLOSCOPE || g_current_ui_mode == UI_SCOPE_CAL) ? 5000 : 1000;
    if ((millis() - last_bat_ms >= bat_interval)) {
      last_bat_ms = millis();
      bool was_running = is_adc_continuous_running;
      if (was_running) stop_scope_stream();
      int mv_bat = read_internal_adc_filtered(PIN_VBAT_ADC, 16);
      if (was_running) start_scope_stream();

      res.vbat = (((float)mv_bat * 2.0f) / 1000.0f) * calib.vbat_gain;
      if (res.vbat <= 3.50f)      res.bat_percent = 0;
      else if (res.vbat >= 4.20f) res.bat_percent = 100;
      else res.bat_percent = (uint8_t)((res.vbat - 3.50f) / 0.70f * 100.0f);

      if (res.vbat < 3.50f)      low_bat_flag = true;
      else if (res.vbat >= 3.60f) low_bat_flag = false;
    }

    if (res.state != state || g_reset_filters_req) {
      g_reset_filters_req = false;
      flt_volt.reset(); flt_res.reset(); flt_cont.reset();
      flt_cap.reset();  flt_diode.reset(); flt_ind.reset(); flt_temp.reset();
      rlcd_open_streak = 0; r_auto_range_last = 0;
      if (res.state != state) {
        res.comp_type = MeasureResult::COMP_NONE;
        strcpy(res.info_detail, "OPEN");
      }
    }
    res.state = state;
    res.is_hold = hold_active;
    res.is_rel_zero = (rel_zero_offset > 0.0f);
    res.low_battery = low_bat_flag;
    res.power_confirm = g_in_power_confirm;
    res.is_fahrenheit = is_fahrenheit;
    res.scope_hold = scope_hold;
    res.scope_adj_mode = scope_adj_mode;
    res.scope_volt_idx = scope_volt_idx;
    res.timebase_idx = timebase_idx;

    // Kiểm tra hoạt động que đo để reset bộ đếm Auto-Sleep (KHÔNG nằm trong power_confirm!)
    bool probe_active = false;
    if (state == STATE_VOLTMETER)         probe_active = (fabs(res.voltage_dc) > 0.35f || res.volt_over_limit);
    else if (state == STATE_RES || state == STATE_CAPD) probe_active = (res.comp_type != MeasureResult::COMP_NONE);
    else if (state == STATE_INDUCTOR)     probe_active = (res.comp_type == MeasureResult::COMP_INDUCTOR);
    else if (state == STATE_BJT)          probe_active = (res.semi_result[0] != '\0' && strstr(res.semi_result, "NO PART") == nullptr);
    else if (state == STATE_OSCILLOSCOPE) probe_active = (res.scope_vpp > 0.35f);
    else if (state == STATE_TEMPERATURE)  probe_active = (!res.temp_open_circuit);
    if (probe_active) g_last_activity_time = millis();

    if (g_settings.auto_off_sec > 0 && !g_in_power_confirm &&
        (millis() - g_last_activity_time >= (uint32_t)g_settings.auto_off_sec * 1000UL)) {
      perform_deep_sleep_shutdown(res);
    }

    if (g_in_power_confirm) {
      xQueueOverwrite(q_measure_result, &res);
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }

    if (g_current_ui_mode == UI_CALIB_EDIT) {
      calib_measure_live(g_calib_edit_target);
      xQueueOverwrite(q_measure_result, &res);
      delay_check_cmd(150);
      continue;
    }
    if (g_current_ui_mode == UI_SCOPE_CAL) {
      // Màn CALIB SCOPE: DMA chạy liên tục, vẽ sóng thật + tính mức mặt phẳng/tần số/duty
      if (!is_adc_continuous_running) start_scope_stream();
      uint8_t tb_cal = g_scope_cal_tb;
      bool no_auto = false;
      process_oscilloscope_burst(res, tb_cal, 1, no_auto);
      xQueueOverwrite(q_measure_result, &res);
      delay_check_cmd(15);
      continue;
    }
    if (g_current_ui_mode != UI_MEASURING) {
      xQueueOverwrite(q_measure_result, &res);
      delay_check_cmd(80);
      continue;
    }

    switch (state) {
      case STATE_VOLTMETER: {
        stop_scope_stream();
        buzzer_continuity_set(false);
        relay_set_mode(STATE_VOLTMETER);
        if (!hold_active) {
          float v_raw = read_voltmeter_dc(320);   // cửa sổ 100ms, cắt mẫu nhiễu (triệt 50/60Hz)
          // Hở mạch: V_node = Vref => đọc ~ +1.65V. Quyết định trên giá trị THÔ, cần 2 lần đọc liên tiếp
          // để vào/ra vùng 0V (trễ rộng) => không còn nhảy 0V <-> 1.6V khi que hở/nhiễu cảm ứng.
          static bool    open_state = false;
          static uint8_t open_cnt = 0;
          float open_v = volt_from_mv(VOLT_VREF_MV);
          if (open_v > 0.3f) {
            float dv = fabsf(v_raw - open_v);
            bool want = open_state ? (dv < VOLT_OPEN_EXIT) : (dv < VOLT_OPEN_ENTER);   // trạng thái muốn ở
            if (want != open_state) {
              // Đang ở vùng "khác trạng thái hiện tại" => đếm xác nhận
              if (++open_cnt >= 2) { open_state = want; open_cnt = 0; flt_volt.reset(); flt_volt.use_median = false; }
            } else open_cnt = 0;
          } else { open_state = false; open_cnt = 0; }
          if (open_state) v_raw = 0.0f;
          flt_volt.use_median = false;
          float v = flt_volt.update(v_raw, 0.0006f, 0.012f, 0.03f, 0.15f, 0.30f);
          if (fabsf(v) < 0.025f) v = 0.0f;
          res.voltage_dc = v;
          res.volt_over_limit = (fabs(res.voltage_dc) > VOLT_MAX_DISPLAY);
          if (fabs(v) <= 0.50f) {
            res.has_voltage_hazard = false;
            res.relay_blocked_hv = false;
          }
        }
        delay_check_cmd(100);
        break;
      }

      case STATE_RES: {
        // ===== MODE ĐIỆN TRỞ / THÔNG MẠCH: chỉ đo trở (không chạy phép đo tụ nên nhanh và không nhầm) =====
        stop_scope_stream();
        relay_set_mode(STATE_RES);
        if (hold_active) {
          buzzer_continuity_set(false);
          delay_check_cmd(100);
          break;
        }
        // Kiểm tra an toàn điện áp tồn dư trên que đo (có tự xả tụ tồn dư)
        if (!hazard_gate(res)) {
          buzzer_continuity_set(false);
          delay_check_cmd(100);
          break;
        }

        float r_fwd_lo = 0, r_rev_lo = 0;
        bool is_cap_charge = false;
        measure_res_single_range(0, r_fwd_lo, r_rev_lo, is_cap_charge);

        const char *hint = "OPEN";   // lý do khi không có giá trị trở
        float r_final = -1.0f;
        uint8_t r_rng = 0;
        bool fwd_ok = (r_fwd_lo < 2.0e6f);
        bool rev_ok = (r_rev_lo < 2.0e6f);

        if (is_cap_charge) {
          hint = "CAP";
        } else if (fwd_ok && rev_ok) {
          float r_lo = (r_fwd_lo + r_rev_lo) / 2.0f;
          r_final = r_lo;
          float mid_enter = (r_auto_range_last >= 1) ? 2000.0f : 2500.0f; // Hysteresis chuyển dải 22k
          if (r_lo > mid_enter) {
            float rf_m, rr_m; bool cap_m;
            measure_res_single_range(1, rf_m, rr_m, cap_m);
            if (cap_m) { r_final = -1.0f; hint = "CAP"; }
            else if (rf_m < 2.0e6f && rr_m < 2.0e6f) {
              r_final = (rf_m + rr_m) / 2.0f;
              r_rng = 1;
              float hi_enter = (r_auto_range_last == 2) ? 100000.0f : 130000.0f; // Hysteresis chuyển dải 470k
              if (r_final > hi_enter) {
                float rf_h, rr_h; bool cap_h;
                measure_res_single_range(2, rf_h, rr_h, cap_h);
                if (rf_h < 2.0e6f && rr_h < 2.0e6f) { r_final = (rf_h + rr_h) / 2.0f; r_rng = 2; }
              }
            }
          }
        } else {
          float vf = 0.0f;
          char dir_buf[24];
          if (fwd_ok != rev_ok && measure_diode_confirmed(vf, dir_buf)) {
            hint = "DIODE";
          } else {
            // Dải thấp không đo được -> thử 22k rồi 470k
            float rf_hi = 9999999.0f, rr_hi = 9999999.0f; bool cap_hi = false;
            measure_res_single_range(1, rf_hi, rr_hi, cap_hi);
            if (rf_hi < 2.0e6f && rr_hi < 2.0e6f) {
              r_final = (rf_hi + rr_hi) / 2.0f; r_rng = 1;
              if (r_final > 130000.0f) {
                float rf_h2, rr_h2; bool cap_h2;
                measure_res_single_range(2, rf_h2, rr_h2, cap_h2);
                if (rf_h2 < 2.0e6f && rr_h2 < 2.0e6f) { r_final = (rf_h2 + rr_h2) / 2.0f; r_rng = 2; }
              }
            } else if (!cap_hi) {
              measure_res_single_range(2, rf_hi, rr_hi, cap_hi);
              if (rf_hi < 2.0e6f && rr_hi < 2.0e6f) { r_final = (rf_hi + rr_hi) / 2.0f; r_rng = 2; }
            }
            if (cap_hi) hint = "CAP";
          }
        }

        // v6.2: chỉ báo "CÓ TỤ" khi nhận dạng được 3 lần đo liên tiếp (lọc nhiễu khi hở que)
        static uint8_t cap_hint_cnt = 0;
        if (r_final < 0.0f && strcmp(hint, "CAP") == 0) {
          if (cap_hint_cnt < 255) cap_hint_cnt++;
          if (cap_hint_cnt < 3) hint = "OPEN";
        } else {
          cap_hint_cnt = 0;
        }

        if (r_final >= 0.0f && r_final < 2000000.0f) {
          rlcd_open_streak = 0;
          g_last_raw_r = r_final;
          g_last_r_range = r_rng;
          r_auto_range_last = r_rng;
          flt_cap.reset(); flt_diode.reset();
          if (r_rng == 0 && r_final < 40.0f) {
            flt_res.reset();
            res.comp_type = MeasureResult::COMP_CONTINUITY;
            res.val_primary = flt_cont.update(r_final, 0.02f, 0.3f, 0.15f, 2.0f, 0.35f);
            strcpy(res.info_detail, "CONT");
            buzzer_continuity_set(true); // CHỈ KÊU CÒI TẠI ĐÂY
          } else {
            buzzer_continuity_set(false);
            flt_cont.reset();
            res.comp_type = MeasureResult::COMP_RESISTOR;
            float r_rel = r_final - rel_zero_offset;
            if (r_rel < 0.0f) r_rel = 0.0f;
            res.val_primary = flt_res.update(r_rel, 0.012f, 0.4f, 0.08f, 2.0f, 0.30f);
          }
        } else {
          buzzer_continuity_set(false);
          if (r_final >= 2000000.0f) hint = "OL";
          rlcd_open_streak++;
          if (rlcd_open_streak >= 2 || res.comp_type == MeasureResult::COMP_NONE) {
            flt_res.reset(); flt_cont.reset(); r_auto_range_last = 0;
            res.comp_type = MeasureResult::COMP_NONE;
            strcpy(res.info_detail, hint);
          }
        }
        delay_check_cmd(120);
        break;
      }

      case STATE_CAPD: {
        // ===== MODE TỤ ĐIỆN / DIODE =====
        stop_scope_stream();
        buzzer_continuity_set(false);
        relay_set_mode(STATE_CAPD);
        if (hold_active) {
          delay_check_cmd(100);
          break;
        }
        if (!hazard_gate(res)) {
          delay_check_cmd(100);
          break;
        }

        float r_fwd_lo = 0, r_rev_lo = 0;
        bool is_cap_charge = false;
        measure_res_single_range(0, r_fwd_lo, r_rev_lo, is_cap_charge);

        const char *hint = nullptr;   // != null: không phải tụ/diode
        bool done = false;
        if (!is_cap_charge) {
          bool fwd_ok = (r_fwd_lo < 2.0e6f);
          bool rev_ok = (r_rev_lo < 2.0e6f);
          if (fwd_ok != rev_ok) {
            float vf = 0.0f;
            char dir_buf[24];
            if (measure_diode_confirmed(vf, dir_buf)) {
              rlcd_open_streak = 0;
              flt_cap.reset();
              res.comp_type = MeasureResult::COMP_DIODE;
              res.val_primary = flt_diode.update(vf, 0.01f, 0.008f, 0.10f, 0.05f, 0.35f);
              strcpy(res.info_detail, dir_buf);
              done = true;
            }
          }
          if (!done) {
            if (fwd_ok && rev_ok) {
              if ((r_fwd_lo + r_rev_lo) < 80.0f) {
                if (!cap_still_charging()) hint = "SHORT";   // tụ rất lớn lúc đầu giống ngắn mạch
              } else {
                float rfm, rrm; bool capm = false;
                if ((r_fwd_lo + r_rev_lo) > 5000.0f) measure_res_single_range(1, rfm, rrm, capm);
                if (!capm) hint = "RES";
              }
            } else {
              // Phân biệt điện trở lớn với tụ: dải 22k / 470k dẫn đều 2 chiều và không đổi theo thời gian => điện trở
              float rf = 9999999.0f, rr = 9999999.0f; bool cap_hi = false;
              measure_res_single_range(1, rf, rr, cap_hi);
              if (rf < 2.0e6f && rr < 2.0e6f) hint = "RES";
              else if (!cap_hi) {
                measure_res_single_range(2, rf, rr, cap_hi);
                if (rf < 2.0e6f && rr < 2.0e6f) hint = "RES";
              }
            }
          }
        }

        if (!done) {
          float c_val = 0.0f;
          if (hint == nullptr) {
            c_val = measure_capacitance_que1_que2();
            // Bấm nút giữa lúc đang đo tụ lớn: phép đo bị ngắt -> giữ nguyên kết quả đang hiện
            if (c_val <= 0.0f && uxQueueMessagesWaiting(q_input_cmd) > 0) break;
          }
          if (c_val > 0.0f) {
            rlcd_open_streak = 0;
            flt_diode.reset();
            res.comp_type = MeasureResult::COMP_CAPACITOR;
            res.val_primary = flt_cap.update(c_val, 0.015f, 5.0e-12f, 0.10f, 30.0e-12f, 0.30f);
          } else {
            rlcd_open_streak++;
            if (rlcd_open_streak >= 2 || res.comp_type == MeasureResult::COMP_NONE) {
              flt_cap.reset(); flt_diode.reset();
              res.comp_type = MeasureResult::COMP_NONE;
              const char *why = (c_val <= -2.5f) ? "DISCH" : (c_val <= -1.5f) ? "LEAK" : (c_val < 0.0f) ? "OL" : "OPEN";
            strcpy(res.info_detail, hint ? hint : why);
            }
          }
        }
        delay_check_cmd(120);
        break;
      }

      case STATE_INDUCTOR: {
        stop_scope_stream();
        buzzer_continuity_set(false);
        relay_set_mode(STATE_INDUCTOR); // Đóng CẢ K1 + K2 (K1 giữ que 2 không bị nối GND, LC_L2 bias Vref)
        if (!hold_active) {
          float l_val = measure_inductance_oscillator();
          if (l_val > 1.0e-6f) {
            res.comp_type = MeasureResult::COMP_INDUCTOR;
            res.val_primary = flt_ind.update(l_val, 0.015f, 0.5e-6f, 0.10f, 5.0e-6f, 0.30f);
          } else {
            flt_ind.reset();
            // Không dao động: chập 2 que (DC thông) hay hở?
            res.comp_type = MeasureResult::COMP_NONE;
            strcpy(res.info_detail, inductor_probe_dc_short() ? "NGAN MACH" : "OPEN");
          }
        }
        delay_check_cmd(120);
        break;
      }

      case STATE_BJT: {
        stop_scope_stream();
        buzzer_continuity_set(false);
        relay_set_mode(state);
        if (!hold_active) {
          if (hazard_gate(res)) measure_semiconductor_auto(res);
        }
        delay_check_cmd(350);
        break;
      }

      case STATE_OSCILLOSCOPE: {
        buzzer_continuity_set(false);
        relay_set_mode(STATE_OSCILLOSCOPE);   // K1/K2 TẮT (đã đúng thì không kích lại)
        cal_pwm_set(true);                    // luôn có xung CAL, kể cả khi thoát từ menu bằng nhấn giữ
        if (!is_adc_continuous_running) start_scope_stream();
        if (!scope_hold) {
          process_oscilloscope_burst(res, timebase_idx, scope_volt_idx, auto_set_req);
        }
        delay_check_cmd(20);
        break;
      }

      case STATE_TEMPERATURE: {
        stop_scope_stream();
        buzzer_continuity_set(false);
        float t_raw = read_max6675(res.temp_open_circuit);
        if (res.temp_open_circuit) {
          flt_temp.reset();
          res.temperature_c = 0.0f;
        } else {
          res.temperature_c = flt_temp.update(t_raw, 0.005f, 0.4f, 0.10f, 3.0f, 0.30f);
        }
        delay_check_cmd(1000); // Chia lát 25ms nên nhấn nút vẫn ăn ngay! (Sửa lỗi #13)
        break;
      }
    }

    // (Auto-Sleep đã được tính ở trên, trước power_confirm check - không cần lại ở đây)
    xQueueOverwrite(q_measure_result, &res);
  }
}

// ============================================================================
// 9. TASK DISPLAY (CẬP NHẬT ĐỊNH KỲ <= 200MS ĐỂ NHÁY ĐÈN ĐÚNG NHỊP)
// ============================================================================
// Bảng màu RGB565 + THEME riêng cho từng chế độ (nền / card / lưới / màu chủ đạo)
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

struct UiTheme { uint16_t bg, card, grid, accent; };
// 0 VOLT, 1 R-C-DIODE, 2 L, 3 BJT, 4 SCOPE, 5 NHIET DO, 6 MENU, 7 CALIB, 8 CANH BAO/TAT MAY
static const UiTheme UI_THEMES[10] = {
  { 0x0000, RGB565(8, 34, 66),   RGB565(30, 80, 130),  RGB565(0, 230, 255)  }, // 0 VOLT: Cyan sống động trên nền đen
  { 0x0000, RGB565(8, 54, 28),   RGB565(30, 115, 65),  RGB565(40, 255, 120) }, // 1 R-C-D: Xanh lục bảo neon trên nền đen
  { 0x0000, RGB565(12, 42, 62),  RGB565(32, 90, 125),  RGB565(110, 215, 250)}, // 2 L: Soft Pastel Sky Blue (KO DÙNG CAM!)
  { 0x0000, RGB565(52, 18, 84),  RGB565(120, 50, 180), RGB565(225, 130, 255)}, // 3 BJT: Tím hoàng gia rực rỡ
  { 0x0000, RGB565(2, 38, 42),   RGB565(10, 95, 95),   RGB565(255, 215, 0)  }, // 4 SCOPE: Vàng tươi Cyberpunk
  { 0x0000, RGB565(75, 16, 26),  RGB565(150, 45, 60),  RGB565(255, 95, 95)  }, // 5 NHIET DO: Đỏ san hô sống động
  { 0x0000, RGB565(20, 32, 64),  RGB565(50, 75, 140),  RGB565(0, 235, 255)  }, // 6 MENU: Slate Blue hiện đại
  { 0x0000, RGB565(64, 44, 10),  RGB565(140, 100, 30), RGB565(255, 210, 40) }, // 7 CALIB: Vàng hổ phách
  { 0x0000, RGB565(80, 12, 18),  RGB565(160, 32, 42),  RGB565(255, 60, 60)  },  // 8 POWER / WARN: Đỏ cảnh báo
  { 0x0000, RGB565(6, 40, 70),   RGB565(24, 96, 150),  RGB565(80, 190, 255) }   // 9 TU / DIODE: Xanh dương
};
static inline uint8_t mode_theme(uint8_t st) { return (st == STATE_CAPD) ? 9 : st; }
static UiTheme g_theme = { 0x0000, RGB565(24, 34, 66), RGB565(60, 76, 130), RGB565(0, 230, 255) };

#define CLR_BG      g_theme.bg
#define CLR_CARD    g_theme.card
#define CLR_GRID    g_theme.grid
struct UiPal { uint16_t text, muted, cyan, green, amber, purple, orange, red, pink, lime, sky, gold; };
static const UiPal PAL_DARK  = { 0xFFFF, RGB565(190, 205, 215), RGB565(60, 220, 245), RGB565(70, 230, 130), RGB565(255, 200, 0),
                                 RGB565(200, 120, 255), RGB565(255, 150, 60), RGB565(255, 95, 95), RGB565(250, 120, 200),
                                 RGB565(180, 255, 60), RGB565(90, 170, 255), RGB565(255, 225, 90) };
static const UiPal PAL_LIGHT = { RGB565(12, 22, 40), RGB565(80, 95, 115), RGB565(0, 125, 155), RGB565(10, 135, 65), RGB565(175, 115, 0),
                                 RGB565(120, 50, 190), RGB565(200, 90, 0), RGB565(205, 35, 35), RGB565(190, 40, 130),
                                 RGB565(85, 135, 0), RGB565(20, 100, 205), RGB565(160, 115, 0) };
static UiPal g_pal = PAL_DARK;
#define CLR_TEXT    g_pal.text
#define CLR_MUTED   g_pal.muted
#define CLR_CYAN    g_pal.cyan
#define CLR_GREEN   g_pal.green
#define CLR_AMBER   g_pal.amber
#define CLR_PURPLE  g_pal.purple
#define CLR_ORANGE  g_pal.orange
#define CLR_RED     g_pal.red
#define CLR_PINK    g_pal.pink
#define CLR_LIME    g_pal.lime
#define CLR_SKY     g_pal.sky
#define CLR_GOLD    g_pal.gold

// ----------------------------------------------------------------------------
// v6.3: 3 BỘ GIAO DIỆN ĐƠN GIẢN + 1 BỘ TÙY CHỈNH (đặt màu qua USB, không cần nạp lại firmware)
// Chữ trên nền màu luôn là chữ TRẮNG; nền màu (pill, nút chọn) đã làm đậm để chữ trắng vẫn rõ.
// ----------------------------------------------------------------------------
static const UiScheme kSchemes[8] = {
  // bg                  card                    grid                    accent                   pill                    text                    muted                    val                     unit                     lbl                      sub
  { 0x0000,              RGB565(16, 22, 30),     RGB565(38, 48, 60),     RGB565(51, 214, 240),    RGB565(11, 127, 153),   0xFFFF,                 RGB565(124, 135, 148),   0xFFFF,                 RGB565(51, 214, 240),    RGB565(180, 190, 200),   RGB565(124, 135, 148) },  // 0 Đen cổ điển
  { RGB565(7, 26, 46),   RGB565(13, 39, 66),     RGB565(29, 58, 87),     RGB565(77, 184, 255),    RGB565(28, 111, 181),   0xFFFF,                 RGB565(110, 140, 168),   RGB565(255, 216, 77),   0xFFFF,                  RGB565(143, 196, 240),   RGB565(110, 140, 168) },  // 1 Xanh đêm
  { RGB565(27, 32, 39),  RGB565(38, 45, 54),     RGB565(52, 60, 71),     RGB565(124, 240, 168),   RGB565(46, 139, 87),    RGB565(242, 245, 248),  RGB565(122, 134, 150),   RGB565(124, 240, 168),  RGB565(242, 245, 248),   RGB565(169, 180, 194),   RGB565(122, 134, 150) },  // 2 Xám than
  { RGB565(236, 240, 245), 0xFFFF,                 RGB565(200, 210, 222),  RGB565(14, 98, 170),     RGB565(14, 98, 170),    RGB565(12, 22, 40),     RGB565(80, 95, 115),     RGB565(10, 40, 110),    RGB565(14, 98, 170),     RGB565(60, 75, 95),      RGB565(90, 105, 125) },   // 3 Sáng (ngoài nắng)
  { RGB565(4, 22, 18),   RGB565(8, 36, 30),      RGB565(22, 62, 52),     RGB565(60, 230, 170),    RGB565(16, 120, 92),    0xFFFF,                 RGB565(110, 150, 140),   RGB565(120, 255, 170),  0xFFFF,                  RGB565(150, 205, 190),   RGB565(110, 150, 140) },  // 4 Xanh lục đêm
  { RGB565(24, 14, 4),   RGB565(40, 26, 10),     RGB565(74, 52, 24),     RGB565(255, 170, 40),    RGB565(150, 88, 8),     0xFFFF,                 RGB565(160, 135, 100),   RGB565(255, 200, 60),   0xFFFF,                  RGB565(210, 180, 140),   RGB565(160, 135, 100) },  // 5 Hổ phách
  { RGB565(20, 10, 40),  RGB565(34, 20, 62),     RGB565(62, 44, 100),    RGB565(255, 120, 200),   RGB565(140, 50, 140),   0xFFFF,                 RGB565(150, 135, 185),   0xFFFF,                 RGB565(255, 140, 210),   RGB565(190, 170, 230),   RGB565(150, 135, 185) },  // 6 Tím than
  { 0xFFFF,              RGB565(232, 242, 252),  RGB565(190, 208, 230),  RGB565(0, 90, 200),      RGB565(0, 90, 200),     RGB565(8, 24, 60),      RGB565(90, 105, 130),    RGB565(0, 60, 160),     RGB565(0, 90, 200),      RGB565(50, 70, 105),     RGB565(90, 105, 130) }    // 7 Trắng xanh biển
};
static const bool kSchemeLight[8] = { false, false, false, true, false, false, false, true };
static UiScheme g_sch = kSchemes[0];
static bool g_sch_light = false;   // nền sáng: dùng bảng màu chữ tối
static UiScheme ui_scheme_get(uint8_t p) { return kSchemes[p & 7]; }

// ----------------------------------------------------------------------------
// VẼ CHỮ CỠ BẤT KỲ: đúng cỡ 9/12/18/24 vẽ nguyên bản; cỡ khác nội suy từ font gốc gần nhất (khử răng cưa)
// ----------------------------------------------------------------------------
uint16_t rgb565_blend(uint16_t bg, uint16_t fg, uint8_t alpha);

static int16_t g_clip_x0 = 0, g_clip_x1 = 240;   // vùng cắt ngang (chữ chạy trong dòng menu)

static const GFXfont *const kFontTbl[3][2][4] = {
    { { &FreeSans9pt7b,  &FreeSans12pt7b,  &FreeSans18pt7b,  &FreeSans24pt7b },
      { &FreeSansBold9pt7b,  &FreeSansBold12pt7b,  &FreeSansBold18pt7b,  &FreeSansBold24pt7b } },
    { { &FreeMono9pt7b,  &FreeMono12pt7b,  &FreeMono18pt7b,  &FreeMono24pt7b },
      { &FreeMonoBold9pt7b,  &FreeMonoBold12pt7b,  &FreeMonoBold18pt7b,  &FreeMonoBold24pt7b } },
    { { &FreeSerif9pt7b, &FreeSerif12pt7b, &FreeSerif18pt7b, &FreeSerif24pt7b },
      { &FreeSerifBold9pt7b, &FreeSerifBold12pt7b, &FreeSerifBold18pt7b, &FreeSerifBold24pt7b } }
};
static const uint8_t kFontSrcPt[4] = { 9, 12, 18, 24 };

TFont tfont(uint8_t style, uint8_t pt, bool bold) {
  pt = constrain(pt, FONT_PT_MIN, FONT_PT_MAX);
  // v6.3: chỉ dùng bitmap gốc 9/12/18/24pt (vẽ nguyên bản, nét sắc như bản cũ). Mọi cỡ yêu cầu được làm tròn
  // về cỡ gốc gần nhất; không còn nội suy/thu phóng làm chữ mờ.
  // v6.5: cỡ 9/12/18/24 vẽ nguyên bản (sắc nét). Cỡ khác lấy font gốc lớn nhất không vượt quá rồi phóng/thu
  // cạnh sắc (lấy mẫu, không làm mờ). Cỡ > 24 phóng từ font 24pt.
  uint8_t k = 0;
  for (uint8_t i = 0; i < 4; i++) if (pt >= kFontSrcPt[i]) k = i;
  // Chữ nhỏ (<= 12pt) luôn dùng nét THƯỜNG mảnh như bản cũ (nét đậm 1-bit cỡ nhỏ bị bết, nhìn mờ); chữ lớn vẫn đậm
  float sc = (float)pt / kFontSrcPt[k];
  if (pt <= 24 && sc > 1.0f) sc = 1.0f;   // chữ nhỏ/vừa: giữ nguyên bitmap gốc cho sắc nét (không phóng giữa các cỡ gốc)
  TFont r = { kFontTbl[style % 3][(bold && pt >= 15) ? 1 : 0][k], sc };
  return r;
}

// Khung bao chữ (pixel đích) so với điểm đặt bút trên đường cơ sở
void tf_bounds(const char *txt, const TFont &t, int16_t &bx, int16_t &by, int16_t &w, int16_t &h) {
  int pen = 0, x0 = 32000, y0 = 32000, x1 = -32000, y1 = -32000;
  for (const char *p = txt; *p; p++) {
    uint8_t c = (uint8_t)*p;
    if (c < t.f->first || c > t.f->last) continue;
    const GFXglyph *g = &t.f->glyph[c - t.f->first];
    if (g->width && g->height) {
      x0 = min(x0, pen + g->xOffset);
      y0 = min(y0, (int)g->yOffset);
      x1 = max(x1, pen + g->xOffset + g->width);
      y1 = max(y1, g->yOffset + g->height);
    }
    pen += g->xAdvance;
  }
  if (x1 < x0) { bx = by = w = h = 0; return; }
  bx = (int16_t)floorf(x0 * t.s);
  by = (int16_t)floorf(y0 * t.s);
  w  = (int16_t)ceilf(x1 * t.s) - bx;
  h  = (int16_t)ceilf(y1 * t.s) - by;
}

static inline uint8_t tf_bit(const uint8_t *bm, int gw, int gh, int x, int y) {
  if (x < 0 || y < 0 || x >= gw || y >= gh) return 0;
  int i = y * gw + x;
  return (bm[i >> 3] >> (7 - (i & 7))) & 1;
}

void tf_draw(GFXcanvas16 *cv, float pen_x, int16_t base_y, const char *txt, const TFont &t, uint16_t color) {
  uint16_t *buf = cv->getBuffer();
  const float s = t.s, inv = 1.0f / s;
  const bool native = fabsf(s - 1.0f) < 0.001f;
  const int N = (s > 1.0f) ? 1 : ((s < 0.55f) ? 4 : 3);   // phóng to: 1 mẫu/điểm => cạnh sắc, không mờ
  for (const char *p = txt; *p; p++) {
    uint8_t c = (uint8_t)*p;
    if (c < t.f->first || c > t.f->last) continue;
    const GFXglyph *g = &t.f->glyph[c - t.f->first];
    const uint8_t *bm = t.f->bitmap + g->bitmapOffset;
    const int gw = g->width, gh = g->height;
    const float left = pen_x + g->xOffset * s, top = (float)base_y + g->yOffset * s;
    pen_x += g->xAdvance * s;
    int dx0 = max((int)floorf(left), (int)g_clip_x0), dx1 = min((int)ceilf(left + gw * s), (int)g_clip_x1);
    int dy0 = max((int)floorf(top), 0),              dy1 = min((int)ceilf(top + gh * s), 240);
    for (int y = dy0; y < dy1; y++) {
      for (int x = dx0; x < dx1; x++) {
        if (native) {
          if (tf_bit(bm, gw, gh, x - (int)left, y - (int)top)) buf[y * 240 + x] = color;
          continue;
        }
        int hit = 0;
        if (s < 1.0f) {
          // Thu nhỏ: lấy mẫu lưới NxN, mỗi mẫu là điểm ảnh gốc gần nhất => độ phủ (box filter) cho viền mịn
          for (int j = 0; j < N; j++) {
            int iv = (int)floorf((y + (j + 0.5f) / N - top) * inv);
            for (int i = 0; i < N; i++) {
              int iu = (int)floorf((x + (i + 0.5f) / N - left) * inv);
              hit += tf_bit(bm, gw, gh, iu, iv);
            }
          }
          if (!hit) continue;
          int al = hit * 255 / (N * N);
          al = min(255, al * 4 / 3);
          uint16_t &px = buf[y * 240 + x];
          px = (al >= 250) ? color : rgb565_blend(px, color, (uint8_t)al);
          continue;
        }
        for (int j = 0; j < N; j++) {
          float v = (y + (j + 0.5f) / N - top) * inv - 0.5f;
          int iv = (int)floorf(v); float fv = v - iv;
          for (int i = 0; i < N; i++) {
            float u = (x + (i + 0.5f) / N - left) * inv - 0.5f;
            int iu = (int)floorf(u); float fu = u - iu;
            float a = tf_bit(bm, gw, gh, iu, iv)     * (1 - fu) + tf_bit(bm, gw, gh, iu + 1, iv)     * fu;
            float b = tf_bit(bm, gw, gh, iu, iv + 1) * (1 - fu) + tf_bit(bm, gw, gh, iu + 1, iv + 1) * fu;
            if (a * (1 - fv) + b * fv >= 0.5f) hit++;
          }
        }
        if (!hit) continue;
        int al = hit * 255 / (N * N);
        if (s < 1.0f) al = min(255, al * 4 / 3);     // chữ nhỏ đậm hơn một chút cho dễ đọc
        uint16_t &px = buf[y * 240 + x];
        px = (al >= 250) ? color : rgb565_blend(px, color, (uint8_t)al);
      }
    }
  }
}

// Chiều cao chữ số "0": dùng để căn dọc cố định, chữ không nhảy khi đổi chuỗi
int16_t tf_cap(const TFont &t) {
  int16_t bx, by, w, h;
  tf_bounds("0", t, bx, by, w, h);
  return h;
}
int16_t tf_baseline(const TFont &t, int16_t cy) {
  int16_t bx, by, w, h;
  tf_bounds("0", t, bx, by, w, h);
  return cy - h / 2 - by;
}

// Vẽ một dòng chữ, căn dọc theo tâm cy. align: -1 = trái, 0 = giữa, 1 = phải
void gfx_text(GFXcanvas16 *cv, int16_t x, int16_t cy, const char *txt, const TFont &t, uint16_t color, int8_t align) {
  int16_t bx, by, w, h;
  tf_bounds(txt, t, bx, by, w, h);
  int16_t cur = (align < 0) ? (x - bx) : ((align > 0) ? (x - w - bx) : (x - w / 2 - bx));
  tf_draw(cv, cur, tf_baseline(t, cy), txt, t, color);
}

void tft_draw_text_gfx(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *txt, const GFXfont *font, uint16_t color) {
  TFont t = { font, 1.0f };
  gfx_text(cv, cx, cy, txt, t, color, 0);
}

int16_t gfx_width(const char *txt, const TFont &t) {
  int16_t bx, by, w, h;
  tf_bounds(txt, t, bx, by, w, h);
  return w;
}

// Cỡ lớn nhất (không quá pt) mà chữ vẫn vừa max_w
TFont fit_font(const char *txt, uint8_t style, uint8_t pt, bool bold, int16_t max_w) {
  pt = constrain(pt, FONT_PT_MIN, FONT_PT_MAX);
  TFont t = tfont(style, pt, bold);
  while (pt > FONT_PT_MIN && gfx_width(txt, t) > max_w) t = tfont(style, --pt, bold);
  return t;
}

void tft_draw_ohm_scaled(GFXcanvas16 *cv, int16_t x, int16_t y, uint8_t scale, uint16_t color) {
  for (uint8_t row = 0; row < 8; row++) {
    uint8_t bits = pgm_read_byte(&bitmap_ohm_8x8[row]);
    for (uint8_t col = 0; col < 8; col++) {
      if (bits & (0x80 >> col)) {
        cv->fillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

uint16_t rgb565_blend(uint16_t bg, uint16_t fg, uint8_t alpha) {
  uint16_t br = (bg >> 11) & 0x1F, bg_g = (bg >> 5) & 0x3F, bb = bg & 0x1F;
  uint16_t fr = (fg >> 11) & 0x1F, fg_g = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  uint16_t rr = br + (((int16_t)(fr - br) * alpha) >> 8);
  uint16_t rg = bg_g + (((int16_t)(fg_g - bg_g) * alpha) >> 8);
  uint16_t rb = bb + (((int16_t)(fb - bb) * alpha) >> 8);
  return (rr << 11) | (rg << 5) | rb;
}

const GFXfont* ui_get_font_24(uint8_t style) {
  if (style == 1) return &FreeMonoBold24pt7b;
  if (style == 2) return &FreeSerifBold24pt7b;
  return &FreeSansBold24pt7b;
}
const GFXfont* ui_get_font_18(uint8_t style) {
  if (style == 1) return &FreeMonoBold18pt7b;
  if (style == 2) return &FreeSerifBold18pt7b;
  return &FreeSansBold18pt7b;
}
const GFXfont* ui_get_font_12(uint8_t style) {
  if (style == 1) return &FreeMonoBold12pt7b;
  if (style == 2) return &FreeSerifBold12pt7b;
  return &FreeSansBold12pt7b;
}
const GFXfont* ui_get_font_9b(uint8_t style) {
  if (style == 1) return &FreeMonoBold9pt7b;
  if (style == 2) return &FreeSerifBold9pt7b;
  return &FreeSansBold9pt7b;
}
const GFXfont* ui_get_font_12r(uint8_t style) {
  if (style == 1) return &FreeMono12pt7b;
  if (style == 2) return &FreeSerif12pt7b;
  return &FreeSans12pt7b;
}
const GFXfont* ui_get_font_9(uint8_t style) {
  if (style == 1) return &FreeMono9pt7b;
  if (style == 2) return &FreeSerif9pt7b;
  return &FreeSans9pt7b;
}

// Chữ trên màn đo: dùng font người dùng chọn ở "Giao dien do"
void tft_draw_fit_text(GFXcanvas16 *cv, int16_t x, int16_t cy, const char *txt, uint8_t pt, bool bold, int16_t max_w, uint16_t color, int8_t align) {
  gfx_text(cv, x, cy, txt, fit_font(txt, g_ui_cfg.font_style, pt, bold, max_w), color, align);
}

// Viên thuốc (pill) tâm (cx, cy) có chữ, dùng cho tên chế độ / trạng thái; cao tối thiểu h
void tft_draw_pill(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *txt, uint16_t fill, uint16_t fg, int16_t h, int16_t max_w, uint8_t pt = 9) {
  TFont f = fit_font(txt, g_ui_cfg.font_style, pt, true, max_w - 14);
  int16_t w = gfx_width(txt, f) + 16;
  h = max((int)h, tf_cap(f) + 6);
  cv->fillRoundRect(cx - w / 2, cy - h / 2, w, h, min(h / 2, 12), fill);
  gfx_text(cv, cx, cy, txt, f, fg, 0);
}

uint16_t ui_get_val_color(uint8_t mode_idx, uint16_t def_col) {
  uint8_t idx = g_ui_cfg.modes[mode_idx % UI_MODES_N].val_idx;
  if (idx == 0) return (def_col == CLR_RED || def_col == CLR_ORANGE) ? def_col : g_sch.val;   // cảnh báo giữ màu đỏ/cam
  const uint16_t pal[8] = {
    CLR_TEXT, CLR_CYAN, CLR_GREEN, CLR_GOLD, CLR_ORANGE, CLR_PINK, CLR_PURPLE, RGB565(110, 215, 250)
  };
  return pal[(idx - 1) & 7];
}

uint16_t ui_get_lbl_color(uint8_t mode_idx, uint16_t def_col) {
  uint8_t idx = g_ui_cfg.modes[mode_idx % UI_MODES_N].lbl_idx;
  if (idx == 0) return (def_col == CLR_MUTED) ? g_sch.lbl : def_col;
  const uint16_t pal[6] = {
    CLR_TEXT, CLR_MUTED, CLR_CYAN, CLR_GOLD, CLR_GREEN, CLR_PINK
  };
  return pal[(idx - 1) % 6];
}

uint16_t ui_get_unit_color(uint8_t mode_idx, uint16_t def_col) {
  uint8_t idx = g_ui_cfg.modes[mode_idx % UI_MODES_N].unit_idx;
  if (idx == 0) return g_sch.unit;
  const uint16_t pal[6] = { CLR_TEXT, CLR_MUTED, CLR_CYAN, CLR_GOLD, CLR_GREEN, CLR_PINK };
  return pal[(idx - 1) % 6];
}

uint16_t ui_get_sub_color(uint8_t mode_idx, uint16_t def_col) {
  uint8_t idx = g_ui_cfg.modes[mode_idx % UI_MODES_N].sub_idx;
  if (idx == 0) return (def_col == CLR_MUTED) ? g_sch.sub : def_col;
  const uint16_t pal[6] = { CLR_TEXT, CLR_MUTED, CLR_CYAN, CLR_GOLD, CLR_GREEN, CLR_PINK };
  return pal[(idx - 1) % 6];
}

// Chữ chú thích: cỡ chọn trong Settings (3..50), tự thu nhỏ nếu vượt dây cung của màn tròn tại độ cao y
// Chữ nhỏ font 5x7 tích hợp (sắc nét), căn theo tâm dọc cy. align: -1 trái, 0 giữa, 1 phải
void tft_draw_tiny(GFXcanvas16 *cv, int16_t x, int16_t cy, const char *txt, uint16_t color, int8_t align) {
  cv->setFont(NULL);
  cv->setTextSize(1);
  cv->setTextWrap(false);
  int16_t bx, by; uint16_t w, h;
  cv->getTextBounds(txt, 0, 0, &bx, &by, &w, &h);
  int16_t left = (align < 0) ? x : ((align > 0) ? x - (int16_t)w : x - (int16_t)w / 2);
  cv->setTextColor(color);
  cv->setCursor(left - bx, cy - (int16_t)h / 2 - by);
  cv->print(txt);
}

void tft_draw_lbl_text(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *txt, uint8_t pt, uint16_t color) {
  float dy = fabsf((float)cy - 120.0f);
  if (dy > 112.0f) dy = 112.0f;
  int16_t max_w = (int16_t)(2.0f * sqrtf(14400.0f - dy * dy)) - 12;
  if (max_w > 216) max_w = 216;
  if (pt <= 8) {
    // Chữ nhỏ: font 5x7 tích hợp như file tham khảo (sắc, nhỏ gọn); từ 9pt trở lên dùng FreeSans
    cv->setFont(NULL);
    cv->setTextSize(1);
    cv->setTextWrap(false);
    int16_t bx, by; uint16_t w, h;
    cv->getTextBounds(txt, 0, 0, &bx, &by, &w, &h);
    cv->setTextColor(color);
    cv->setCursor(cx - (int16_t)w / 2 - bx, cy - (int16_t)h / 2 - by);
    cv->print(txt);
    return;
  }
  tft_draw_fit_text(cv, cx, cy, txt, pt, false, max_w, color, 0);
}

// ----------------------------------------------------------------------------
// GIAO DIỆN PHẦN SETTING: nền gradient, màu chữ/thanh chọn, cỡ chữ, font, hiệu ứng nổi
// ----------------------------------------------------------------------------
uint16_t rgb565_blend(uint16_t bg, uint16_t fg, uint8_t alpha);

static const UiMenuTheme MENU_THEMES[7] = {
  // nền trên        nền dưới         thẻ                     viền                    chữ                     chữ phụ                  thanh chọn
  { {12, 44, 96},   {6, 112, 128},   RGB565(24, 66, 112),    RGB565(80, 140, 190),   0xFFFF,                 RGB565(190, 225, 240),   RGB565(0, 230, 255)   }, // 0 Xanh biển
  { {58, 24, 82},   {160, 66, 44},   RGB565(98, 42, 82),     RGB565(190, 110, 120),  0xFFFF,                 RGB565(255, 215, 190),   RGB565(255, 190, 40)  }, // 1 Hoàng hôn
  { {4, 52, 42},    {12, 118, 74},   RGB565(14, 82, 60),     RGB565(70, 160, 120),   0xFFFF,                 RGB565(195, 240, 215),   RGB565(140, 255, 120) }, // 2 Ngọc lục
  { {34, 18, 82},   {108, 44, 142},  RGB565(66, 38, 118),    RGB565(140, 100, 200),  0xFFFF,                 RGB565(220, 200, 255),   RGB565(255, 130, 220) }, // 3 Tím mộng
  { {44, 52, 66},   {92, 104, 124},  RGB565(66, 76, 96),     RGB565(130, 145, 170),  0xFFFF,                 RGB565(215, 225, 235),   RGB565(255, 215, 80)  }, // 4 Xám khói
  { {240, 246, 252},{194, 214, 238}, 0xFFFF,                 RGB565(140, 170, 205),  RGB565(14, 28, 52),     RGB565(55, 75, 105),     RGB565(0, 105, 215)   }, // 5 Sáng
  { {0, 0, 0},      {0, 0, 0},       RGB565(18, 30, 48),     RGB565(45, 75, 110),    0xFFFF,                 RGB565(160, 185, 205),   RGB565(0, 230, 255)   }  // 6 Đen
};
static UiMenuColors g_mc;

// v6.4: bg = 7 -> menu Setting lấy màu theo bộ giao diện đang chọn (nền phẳng, đúng màu theme)
static UiMenuTheme g_mtheme_dyn;
static const UiMenuTheme &ui_mtheme() {
  if ((g_menu.bg % 8) < 7) return MENU_THEMES[g_menu.bg % 8];
  const uint16_t c = g_sch.bg;
  const uint8_t r = ((c >> 11) & 0x1F) << 3, g = ((c >> 5) & 0x3F) << 2, b = (c & 0x1F) << 3;
  g_mtheme_dyn = { {r, g, b}, {r, g, b}, g_sch.card, g_sch.grid, g_sch.text, g_sch.lbl, g_sch.pill };
  return g_mtheme_dyn;
}

uint8_t ui_luma(uint16_t c) {
  uint16_t r = ((c >> 11) & 0x1F) << 3, g = ((c >> 5) & 0x3F) << 2, b = (c & 0x1F) << 3;
  return (uint8_t)((r * 30 + g * 59 + b * 11) / 100);
}

// Tính bảng màu menu theo lựa chọn; màu nào quá giống nền thì tự đổi về màu an toàn để luôn đọc được
void ui_menu_colors() {
  const UiMenuTheme &t = ui_mtheme();
  const bool light = (g_menu.bg == 5) || (g_menu.bg == 7 && kSchemeLight[g_ui_cfg.preset & 7]);
  g_pal = light ? PAL_LIGHT : PAL_DARK;
  static const uint16_t text_pal[7] = { 0xFFFF, RGB565(255, 230, 80), RGB565(80, 240, 255), RGB565(130, 255, 140),
                                        RGB565(255, 170, 60), RGB565(255, 140, 210), RGB565(200, 205, 212) };
  static const uint16_t hl_pal[6]   = { RGB565(0, 230, 255), RGB565(255, 200, 30), RGB565(80, 240, 110),
                                        RGB565(255, 110, 190), RGB565(255, 140, 40), RGB565(180, 110, 255) };
  g_mc.card = t.card;
  g_mc.edge = t.edge;
  g_mc.hl   = (g_menu.hl == 0) ? t.hl : hl_pal[(g_menu.hl - 1) % 6];
  g_mc.text = (g_menu.text == 0) ? t.text : text_pal[(g_menu.text - 1) % 7];
  if (abs((int)ui_luma(g_mc.text) - (int)ui_luma(t.card)) < 60) g_mc.text = t.text;
  g_mc.sub  = (g_menu.text == 0) ? t.sub : g_mc.text;
  uint16_t bg_top = RGB565(t.top[0], t.top[1], t.top[2]);
  g_mc.title = (abs((int)ui_luma(g_mc.hl) - (int)ui_luma(bg_top)) < 60) ? g_mc.text : g_mc.hl;
  // v6.3: chữ trên thanh chọn luôn TRẮNG; thanh chọn sáng quá thì làm đậm lại để chữ trắng vẫn rõ
  g_mc.sel_text = 0xFFFF;
  if (ui_luma(g_mc.hl) > 105 && !light) g_mc.hl = rgb565_blend(g_mc.hl, 0x0000, 118);
  g_mc.good = light ? RGB565(0, 125, 55) : RGB565(120, 255, 150);
  g_mc.bad  = light ? RGB565(200, 20, 20) : RGB565(255, 120, 110);
}

uint16_t ui_menu_bg_color(int16_t y) {
  const UiMenuTheme &t = ui_mtheme();
  uint8_t c[3];
  for (uint8_t i = 0; i < 3; i++) c[i] = (uint8_t)(t.top[i] + ((int)t.bot[i] - (int)t.top[i]) * y / 239);
  return RGB565(c[0], c[1], c[2]);
}

// Nền gradient có dither (không bị sọc màu) cho dải hàng [y0, y1)
void ui_menu_bg(GFXcanvas16 *cv, int16_t y0, int16_t y1) {
  static const uint8_t bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
  const UiMenuTheme &t = ui_mtheme();
  uint16_t *buf = cv->getBuffer();
  for (int16_t y = y0; y < y1; y++) {
    int base[3];
    for (uint8_t i = 0; i < 3; i++) base[i] = t.top[i] + ((int)t.bot[i] - (int)t.top[i]) * y / 239;
    uint16_t pat[4];
    for (uint8_t x = 0; x < 4; x++) {
      uint8_t d = (g_menu.bg == 6 || g_menu.bg == 7) ? 0 : bayer[(y & 3) * 4 + x];
      pat[x] = RGB565(min(255, base[0] + d / 2), min(255, base[1] + d / 4), min(255, base[2] + d / 2));
    }
    uint16_t *row = buf + (int32_t)y * 240;
    for (int16_t x = 0; x < 240; x++) row[x] = pat[x & 3];
  }
}

// Khối nổi 3D: bóng đổ phía dưới + viền sáng cạnh trên + cạnh dưới tối
void ui_raised(GFXcanvas16 *cv, int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fill, uint16_t edge, int16_t depth) {
  if (g_menu.effect && depth > 0) {
    uint16_t shadow = rgb565_blend(ui_menu_bg_color(constrain(y + h, 0, 239)), 0x0000, 150);
    cv->fillRoundRect(x + 2, y + depth, w, h, r, shadow);
  }
  cv->fillRoundRect(x, y, w, h, r, fill);
  cv->drawRoundRect(x, y, w, h, r, edge);
  if (g_menu.effect) {
    cv->drawFastHLine(x + r, y + 1, w - 2 * r, rgb565_blend(fill, 0xFFFF, 110));
    cv->drawFastHLine(x + r, y + h - 2, w - 2 * r, rgb565_blend(fill, 0x0000, 70));
  }
}

float ui_ease_out(float p)  { float q = 1.0f - p; return 1.0f - q * q * q; }
float ui_ease_back(float p) { float q = p - 1.0f; return 1.0f + 2.9f * q * q * q + 1.9f * q * q; }

static UiAnim g_anim = { -1, 0, 0, 0, 0, 0, 0 };

// Đổi màn hình (key khác) -> chạy lại hiệu ứng mở
bool ui_anim_enter(int16_t key) {
  if (key == g_anim.key) return false;
  g_anim.key = key;
  g_anim.t_open = millis();
  return true;
}

float ui_anim_progress(uint32_t t0, uint32_t dur) {
  if (!g_menu.effect) return 1.0f;
  uint32_t el = millis() - t0;
  if (el >= dur) return 1.0f;
  g_ui_anim_busy = true;
  return (float)el / (float)dur;
}

// Chữ trong menu: luôn dùng font của "Mau menu"
void ui_mtext(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *txt, uint8_t pt, bool bold, int16_t max_w, uint16_t color) {
  gfx_text(cv, cx, cy, txt, fit_font(txt, g_menu.font, pt, bold, max_w), color, 0);
}
// Cỡ tiêu đề / chú thích người dùng chọn, giới hạn theo chỗ trống của màn đang vẽ
static inline uint8_t ui_tpt(uint8_t slot_max) { return min(g_menu.title, slot_max); }
static inline uint8_t ui_npt(uint8_t slot_max) { return min(g_menu.note, slot_max); }

// Danh sách menu dùng chung: mọi dòng cùng một cỡ chữ, cuộn mượt, dòng chọn nổi lên.
// Cỡ lớn: dòng cao lên, ít dòng hơn; nhãn dài hơn khung thì dòng đang chọn tự chạy ngang.
void ui_draw_list(GFXcanvas16 *cv, int16_t key, const char *title, const UiListItem *it, int n, int sel,
                  const char *hint, bool editing, const char *toast, uint16_t toast_col) {
  const int16_t AVAIL_PAD = 28;
  ui_menu_colors();

  // 1. Bố cục theo cỡ chữ: tiêu đề - danh sách - chân trang
  TFont tf_t = fit_font(title, g_menu.font, g_menu.title, true, 150);
  int16_t th = tf_cap(tf_t);
  int16_t tcy = max(27, 10 + th / 2);
  int16_t TB = max(42, tcy + th / 2 + 7);

  char vb[28];
  const bool has_val = (sel >= 0 && sel < n && it[sel].value[0]);
  if (toast)        snprintf(vb, sizeof(vb), "%s", toast);
  else if (has_val) snprintf(vb, sizeof(vb), editing ? "<  %s  >" : "%s", it[sel].value);
  else              snprintf(vb, sizeof(vb), "%s", hint);
  TFont tf_n = fit_font(vb, g_menu.font, g_menu.note, toast || has_val, 142);
  int16_t fh = max(23, tf_cap(tf_n) + 10);
  const bool compact = (fh <= 23);
  int16_t fcy = compact ? 196 : (214 - fh / 2);
  int16_t FT = compact ? 181 : (fcy - fh / 2 - 4);
  int16_t H = FT - TB;

  uint8_t rpt = g_menu.size;
  TFont tf_r = tfont(g_menu.font, rpt, g_menu.bold != 0);
  while (rpt > FONT_PT_MIN && tf_cap(tf_r) + 12 > H - 6) tf_r = tfont(g_menu.font, --rpt, g_menu.bold != 0);
  int16_t rh = max(27, tf_cap(tf_r) + 12);
  int16_t PITCH = rh + 6;
  int vis = max(1, (H + 6) / PITCH);
  int16_t ROW0 = TB + (H - (vis * PITCH - 6)) / 2 + rh / 2;

  // 2. Hoạt ảnh cuộn
  int top_t = constrain(sel - ((vis >= 3) ? 1 : 0), 0, (n > vis) ? (n - vis) : 0);
  uint32_t now = millis();
  if (ui_anim_enter(key)) {
    g_anim.sel = sel; g_anim.sel_from = sel;
    g_anim.top_from = g_anim.top_to = top_t;
    g_anim.t_move = now - 1000;
  } else if (sel != g_anim.sel) {
    float p0 = ui_anim_progress(g_anim.t_move, 200);
    float e0 = ui_ease_out(p0);
    float cur_sel = g_anim.sel_from + (g_anim.sel - g_anim.sel_from) * e0;
    float cur_top = g_anim.top_from + (g_anim.top_to - g_anim.top_from) * e0;
    bool wrap = abs(sel - g_anim.sel) > 1;   // quay vòng đầu <-> cuối: không cuộn ngược cả danh sách
    g_anim.sel_from = wrap ? (float)sel : cur_sel;
    g_anim.top_from = wrap ? (float)top_t : cur_top;
    g_anim.top_to = top_t;
    g_anim.sel = sel;
    g_anim.t_move = now;
  } else if (g_anim.top_to != (float)top_t) {  // đổi cỡ chữ => số dòng nhìn thấy đổi
    g_anim.top_from = g_anim.top_to = top_t;
  }
  float p = ui_anim_progress(g_anim.t_move, 200);
  float e = ui_ease_out(p);
  float sel_a = g_anim.sel_from + (g_anim.sel - g_anim.sel_from) * e;
  float top_a = g_anim.top_from + (g_anim.top_to - g_anim.top_from) * e;
  float open = ui_ease_out(ui_anim_progress(g_anim.t_open, 240));

  ui_menu_bg(cv, 0, 240);
  for (uint8_t pass = 0; pass < 2; pass++) {       // dòng được chọn vẽ sau cùng để bóng đè lên dòng khác
    for (int i = 0; i < n; i++) {
      if ((i == sel) != (pass == 1)) continue;
      float rel = (float)i - top_a;
      int16_t yc = ROW0 + (int16_t)lroundf(rel * PITCH);
      if (yc + rh / 2 < TB + 4 || yc - rh / 2 >= FT - 4) continue;
      float em = 1.0f - fabsf((float)i - sel_a);
      if (em < 0.0f) em = 0.0f;
      float lift = (i == sel && p < 1.0f) ? sinf(p * 3.14159f) : 0.0f;   // nảy lên khi vừa được chọn
      int16_t w = 176 + (int16_t)(14.0f * em + 8.0f * lift);
      int16_t h = rh + (int16_t)(5.0f * em + 3.0f * lift);
      int16_t depth = 2 + (int16_t)(3.0f * em + 2.0f * lift);
      int16_t xoff = (int16_t)((1.0f - open) * (50.0f + fabsf(rel) * 40.0f));
      int16_t x = 120 - w / 2 + xoff;
      int16_t y = yc - h / 2 - (int16_t)(2.0f * lift);
      uint16_t fill = rgb565_blend(g_mc.card, g_mc.hl, (uint8_t)(em * 255.0f));
      uint16_t edge = rgb565_blend(g_mc.edge, 0xFFFF, (uint8_t)(em * 180.0f));
      ui_raised(cv, x, y, w, h, 10, fill, edge, depth);
      bool on = (em > 0.5f);
      if (on) cv->fillTriangle(x + 6, y + h / 2 - 5, x + 6, y + h / 2 + 5, x + 11, y + h / 2, g_mc.sel_text);
      else    cv->fillRoundRect(x + 6, y + h / 2 - 7, 4, 14, 2, it[i].dot);
      uint16_t tc = on ? g_mc.sel_text : g_mc.text;
      int16_t tw = gfx_width(it[i].label, tf_r);
      int16_t avail = w - AVAIL_PAD;
      g_clip_x0 = max(0, x + 14); g_clip_x1 = min(240, x + w - 6);
      if (tw <= avail) {
        gfx_text(cv, 123 + xoff, y + h / 2, it[i].label, tf_r, tc, 0);
      } else {
        int16_t shift = 0;
        if (i == sel) {                  // chạy ngang: dừng 0.7s - chạy - dừng 0.7s - lặp
          int32_t over = tw - avail;
          uint32_t cyc = 1400 + (uint32_t)over * 25;
          int32_t t = (int32_t)((now - g_anim.t_move) % cyc) - 700;
          shift = (int16_t)constrain(t / 25, (int32_t)0, over);
          g_ui_anim_busy = true;
        }
        gfx_text(cv, x + 16 - shift, y + h / 2, it[i].label, tf_r, tc, -1);
      }
      g_clip_x0 = 0; g_clip_x1 = 240;
    }
  }

  // 3. Tiêu đề và chân trang (vẽ lại nền để cắt gọn dòng đang cuộn)
  ui_menu_bg(cv, 0, TB);
  ui_menu_bg(cv, FT, 240);
  gfx_text(cv, 120, tcy, title, tf_t, g_mc.title, 0);

  if (toast) {
    ui_raised(cv, 44, fcy - fh / 2, 152, fh, 11, toast_col, 0xFFFF, 3);
    gfx_text(cv, 120, fcy, vb, tf_n, (ui_luma(toast_col) > 120) ? 0x0000 : 0xFFFF, 0);
  } else if (has_val) {
    ui_raised(cv, 44, fcy - fh / 2, 152, fh, 11, editing ? g_mc.hl : g_mc.card, editing ? 0xFFFF : g_mc.edge, 3);
    gfx_text(cv, 120, fcy, vb, tf_n, editing ? g_mc.sel_text : g_mc.text, 0);
  } else {
    gfx_text(cv, 120, fcy, vb, tf_n, g_mc.sub, 0);
  }
  if (compact) {
    snprintf(vb, sizeof(vb), "%d / %d", sel + 1, n);
    ui_mtext(cv, 120, 220, vb, ui_npt(10), false, 110, g_mc.sub);
  }
}

// Màn chỉnh một giá trị (độ sáng / âm lượng / tự tắt): bảng nổi + thanh trượt
void ui_draw_adjust(GFXcanvas16 *cv, int16_t key, const char *title, const char *big, uint16_t big_col, float frac,
                    const char *l_lbl, const char *r_lbl, const char *hint1, const char *hint2) {
  ui_menu_colors();
  ui_anim_enter(key);
  float q = ui_anim_progress(g_anim.t_open, 260);
  float sc = g_menu.effect ? (0.65f + 0.35f * ui_ease_back(q)) : 1.0f;
  ui_menu_bg(cv, 0, 240);
  ui_mtext(cv, 120, 28, title, ui_tpt(18), true, 150, g_mc.title);
  int16_t pw = (int16_t)(192.0f * sc), ph = (int16_t)(106.0f * sc);
  ui_raised(cv, 120 - pw / 2, 99 - ph / 2, pw, ph, 16, g_mc.card, g_mc.edge, 6);
  ui_mtext(cv, 120, 72, big, 18, true, 170, big_col);
  frac = constrain(frac, 0.0f, 1.0f);
  cv->fillRoundRect(44, 101, 152, 16, 8, rgb565_blend(g_mc.card, 0x0000, 90));
  int16_t bw = (int16_t)(152.0f * frac);
  if (bw >= 16) cv->fillRoundRect(44, 101, bw, 16, 8, g_mc.hl);
  int16_t kx = constrain(44 + bw, 52, 188);
  ui_raised(cv, kx - 8, 97, 16, 24, 7, g_mc.hl, 0xFFFF, 4);
  if (l_lbl) gfx_text(cv, 44, 137, l_lbl, tfont(g_menu.font, ui_npt(12), false), g_mc.sub, -1);
  if (r_lbl) gfx_text(cv, 196, 137, r_lbl, tfont(g_menu.font, ui_npt(12), false), g_mc.sub, 1);
  ui_mtext(cv, 120, 173, hint1, ui_npt(14), false, 180, g_mc.sub);
  ui_mtext(cv, 120, 197, hint2, ui_npt(14), true, 150, g_mc.good);
}

// Giá trị kèm ký hiệu Ohm (font GFX không có ký tự Ohm)
void ui_value_ohm(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *txt, uint8_t pt, uint16_t color, bool ohm) {
  TFont f = fit_font(txt, g_menu.font, pt, true, 150);
  if (!ohm) { gfx_text(cv, cx, cy, txt, f, color, 0); return; }
  int16_t w = gfx_width(txt, f);
  int16_t sx = cx - (w + 20) / 2;
  gfx_text(cv, sx, cy, txt, f, color, -1);
  tft_draw_ohm_scaled(cv, sx + w + 5, cy - 8, 2, color);
}

// Tiêu đề chế độ đo: màu chữ và màu nền chọn riêng cho từng mode ở "Giao dien"
void ui_draw_title(GFXcanvas16 *cv, int16_t cy, const char *name, uint8_t m, uint16_t accent) {
  static const uint16_t pal[10] = { 0x0000, 0xFFFF, RGB565(60, 225, 245), RGB565(70, 230, 120), RGB565(255, 210, 30),
                                    RGB565(255, 140, 30), RGB565(255, 110, 190), RGB565(235, 45, 45), RGB565(40, 100, 235),
                                    RGB565(160, 90, 240) };
  uint8_t fi = g_title_fg[m % UI_MODES_N], bi = g_title_bg[m % UI_MODES_N];
  const bool no_bg = (bi == 1);
  uint16_t fill = (bi >= 2) ? pal[(bi - 2) % 10] : g_sch.pill;
  // v6.3: chữ trên nền màu luôn TRẮNG (nền pill của theme đã làm đậm), không dùng chữ đen
  uint16_t fg = (fi >= 1) ? pal[(fi - 1) % 10] : (no_bg ? accent : 0xFFFF);
  if (!no_bg && fg == fill) fg = 0xFFFF;   // chữ trùng màu nền => đổi sang trắng cho đọc được
  if (no_bg) tft_draw_fit_text(cv, 120, cy, name, g_ui_cfg.sz_title, true, 152, fg, 0);
  else       tft_draw_pill(cv, 120, cy, name, fill, fg, 19, 166, g_ui_cfg.sz_title);
}

void tft_draw_background(GFXcanvas16 *cv, uint16_t accent, bool draw_card, uint8_t mode_idx) {
  uint8_t th   = g_ui_cfg.modes[mode_idx % UI_MODES_N].bg_idx;
  uint8_t card = g_ui_cfg.modes[mode_idx % UI_MODES_N].card_idx;
  g_ui_cur_mode_idx = mode_idx % UI_MODES_N;
  g_sch_light = (th == 7) || kSchemeLight[g_ui_cfg.preset & 7];
  g_pal = g_sch_light ? PAL_LIGHT : PAL_DARK;   // bảng màu chữ theo nền sáng/tối => luôn đủ tương phản
  if (!g_sch_light) { g_pal.text = g_sch.text; g_pal.muted = g_sch.muted; }

  if (th == 0) {
    cv->fillScreen(g_sch.bg);   // nền theo bộ giao diện đang chọn
  } else if (th == 7) {
    cv->fillScreen(RGB565(236, 241, 246));
  } else if (th == 1) {
    // Nền XUYÊN THẤU (Glass HUD)
    for (int16_t y = 0; y < 240; y += 2) {
      uint8_t a = (uint8_t)((y * 34) / 240);
      uint16_t row_c = rgb565_blend(0x0000, accent, a);
      cv->drawFastHLine(0, y, 240, row_c);
      cv->drawFastHLine(0, y + 1, 240, row_c);
    }
    uint16_t dot_c = rgb565_blend(0x0000, accent, 28);
    for (int16_t gx = 24; gx <= 216; gx += 24) {
      for (int16_t gy = 48; gy <= 192; gy += 24) {
        cv->drawPixel(gx, gy, dot_c);
      }
    }
  } else {
    const uint16_t solid_cols[5] = {
      RGB565(4, 14, 38),  // 2: Xanh Đêm
      RGB565(22, 6, 38),  // 3: Tím Than
      RGB565(4, 26, 14),  // 4: Xanh Rêu
      RGB565(32, 4, 10),  // 5: Đỏ Đô
      RGB565(18, 22, 30)  // 6: Xám Đậm
    };
    cv->fillScreen(solid_cols[(th - 2) % 5]);
  }
  // v6.3: đã bỏ "Khung số" (nền khu vực giá trị đo); tham số draw_card / card không còn tác dụng
  (void)card; (void)draw_card;
}

void tft_draw_value_unit_gfx(GFXcanvas16 *cv, int16_t cx, int16_t cy, const char *val, const char *unit, uint16_t val_col, uint16_t unit_col) {
  unit_col = ui_get_unit_color(g_ui_cur_mode_idx, unit_col);
  bool is_ohm = false;
  const char *ohm_pfx = "";
  if (unit) {
    if (strcmp(unit, "Ohm") == 0 || strcmp(unit, "ohm") == 0)        { is_ohm = true; ohm_pfx = ""; }
    else if (strcmp(unit, "kOhm") == 0 || strcmp(unit, "kohm") == 0) { is_ohm = true; ohm_pfx = "k"; }
    else if (strcmp(unit, "MOhm") == 0 || strcmp(unit, "Mohm") == 0) { is_ohm = true; ohm_pfx = "M"; }
  }

  const uint8_t fst = g_ui_cfg.font_style;
  // Bắt đầu từ cỡ đã chọn (3..50), giảm từng 1pt cho tới khi vừa khung 190px
  uint8_t pt = g_ui_cfg.sz_val;
  TFont vf, uf;
  int16_t vx = 0, vy = 0, vw = 0, vh = 0, ux = 0, uy = 0, uw = 0, uh = 0, gap = 0, total_w = 0;
  uint8_t ohm_sc = 2;
  for (;;) {
    uint8_t upt = (pt <= 12) ? min(pt, (uint8_t)9) : max(9, (pt + 1) / 2);
    vf = tfont(fst, pt, true);
    uf = tfont(fst, upt, true);
    ohm_sc = max(1, (tf_cap(uf) + 7) / 8);
    tf_bounds(val, vf, vx, vy, vw, vh);
    uw = 0; ux = 0;
    if (is_ohm) {
      if (ohm_pfx[0]) { tf_bounds(ohm_pfx, uf, ux, uy, uw, uh); uw += 2; }
      uw += 8 * ohm_sc;
    } else if (unit && unit[0]) {
      tf_bounds(unit, uf, ux, uy, uw, uh);
    }
    gap = (uw > 0) ? 6 : 0;
    total_w = vw + gap + uw;
    if (total_w <= 196 || pt <= FONT_PT_MIN) break;
    pt--;
  }

  int16_t start_x = cx - total_w / 2;
  int16_t by = tf_baseline(vf, cy);   // baseline cố định => số không nhảy khi đổi chuỗi
  tf_draw(cv, start_x - vx, by, val, vf, val_col);

  int16_t u_pos = start_x + vw + gap;
  if (is_ohm) {
    if (ohm_pfx[0]) {
      tf_draw(cv, u_pos - ux, by, ohm_pfx, uf, unit_col);
      u_pos += (uw - 8 * ohm_sc);
    }
    tft_draw_ohm_scaled(cv, u_pos, by - 8 * ohm_sc, ohm_sc, unit_col);
  } else if (uw > 0) {
    tf_draw(cv, u_pos - ux, by, unit, uf, unit_col);
  }
}

void tft_draw_arc_gauge(GFXcanvas16 *cv, float frac, uint16_t fg_color, uint16_t bg_color) {
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  const float start_deg = -125.0f;
  const float sweep_deg = 250.0f;
  const float r = 113.0f;
  for (float d = 0.0f; d <= sweep_deg; d += 2.0f) {
    float rad = (start_deg + d - 90.0f) * 0.01745329f;
    int16_t px = 120 + (int16_t)(cosf(rad) * r);
    int16_t py = 120 + (int16_t)(sinf(rad) * r);
    uint16_t col = (d <= sweep_deg * frac) ? fg_color : bg_color;
    cv->fillCircle(px, py, 2, col);
  }
}

static volatile uint32_t g_fade_start_ms = 0;   // !=0: đang fade-in màn mới sau chuyển cảnh
static void tft_scale_buf(uint16_t *buf, int32_t n, uint32_t scale) {
  for (int32_t i = 0; i < n; i++) {
    uint16_t c = buf[i];
    if (c == 0) continue;
    uint16_t r = (((c >> 11) & 0x1F) * scale) >> 8;
    uint16_t g = (((c >> 5)  & 0x3F) * scale) >> 8;
    uint16_t b = ((c & 0x1F)         * scale) >> 8;
    buf[i] = (r << 11) | (g << 5) | b;
  }
}

// Đẩy một dải hàng [y0, y0+h) của canvas (dùng cho chuyển cảnh, nhanh hơn đẩy cả khung)
void tft_push_band(GFXcanvas16 *cv, int16_t y0, int16_t h) {
  if (!cv) return;
  uint16_t *buf = cv->getBuffer() + (int32_t)y0 * 240;
  uint8_t pct = g_settings.brightness_pct;
  if (pct < 100) tft_scale_buf(buf, (int32_t)h * 240, (uint32_t)pct * 256 / 100);
  tft.drawRGBBitmap(0, y0, buf, 240, h);
}

void tft_push_canvas(GFXcanvas16 *cv) {
  if (!cv) return;
  if (g_backlight_dirty) {
    g_backlight_dirty = false;
  }
  uint8_t pct = g_settings.brightness_pct;
  uint32_t scale = (uint32_t)pct * 256 / 100;
  if (g_fade_start_ms != 0) {
    uint32_t el = millis() - g_fade_start_ms;
    if (el >= 200) g_fade_start_ms = 0;
    else scale = (scale * (40 + (el * 216) / 200)) >> 8;   // fade-in 200ms từ ~16% lên 100%
  }
  if (scale < 256) tft_scale_buf(cv->getBuffer(), 240 * 240, scale);
  tft.drawRGBBitmap(0, 0, cv->getBuffer(), 240, 240);
}

void tft_play_mode_transition(GFXcanvas16 *cv, SystemState prev_state, SystemState new_state, uint16_t accent, const char *mode_name) {
  // Thẻ Mode trượt vào theo thời gian thực (smoothstep), chỉ đẩy dải y=56..180 => nhanh, mượt
  const uint32_t dur_ms = 240;
  int diff = (int)mode_pos(new_state) - (int)mode_pos(prev_state);
  int8_t dir = (diff == 1 || diff == -(MODE_N - 1)) ? 1 : -1;
  char sub_buf[16];
  snprintf(sub_buf, sizeof(sub_buf), TR("CHE DO %d / 7", "MODE %d / 7"), (int)mode_pos(new_state) + 1);

  const int16_t band_y = 56, band_h = 124;
  uint32_t t0 = millis();
  bool first = true;
  for (;;) {
    uint32_t el = millis() - t0;
    float t = (el >= dur_ms) ? 1.0f : (float)el / (float)dur_ms;
    float ease = t * t * (3.0f - 2.0f * t);   // smoothstep

    if (first) cv->fillScreen(CLR_BG);
    else       cv->fillRect(0, band_y, 240, band_h, CLR_BG);

    int16_t offset_x = (int16_t)((1.0f - ease) * 150.0f * dir);
    int16_t box_x = 24 + offset_x, box_y = 66, box_w = 192, box_h = 104;
    cv->fillRoundRect(box_x, box_y, box_w, box_h, 14, CLR_CARD);
    cv->drawRoundRect(box_x, box_y, box_w, box_h, 14, accent);
    cv->fillRoundRect(box_x + 12, box_y + 10, box_w - 24, 3, 1, accent);
    tft_draw_text_gfx(cv, 120 + offset_x, 94, sub_buf, &FreeSans9pt7b, accent);
    tft_draw_text_gfx(cv, 120 + offset_x, 126, mode_name, &FreeSansBold12pt7b, CLR_TEXT);

    if (first) {
      for (uint8_t m = 0; m < MODE_N; m++) {
        int16_t dx = 84 + m * 12;
        if (m == mode_pos(new_state)) cv->fillRoundRect(dx - 5, 214, 10, 5, 2, accent);
        else                         cv->fillCircle(dx, 216, 2, CLR_GRID);
      }
      tft_push_canvas(cv);          // khung đầu: xóa sạch màn cũ
      first = false;
    } else {
      tft_push_band(cv, band_y, band_h);
    }
    if (el >= dur_ms) break;
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  vTaskDelay(pdMS_TO_TICKS(40));
  g_fade_start_ms = millis();       // màn mới sẽ fade-in
}

// v6.3: đoạn thẳng dày 2px (cho ký hiệu linh kiện)
static void ui_ln(GFXcanvas16 *cv, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) {
  cv->drawLine(x0, y0, x1, y1, c);
  if (abs(x1 - x0) >= abs(y1 - y0)) cv->drawLine(x0, y0 + 1, x1, y1 + 1, c);
  else                              cv->drawLine(x0 + 1, y0, x1 + 1, y1, c);
}

// Ký hiệu FET đầy đủ, tâm (cx, cy), kéo dài khoảng x -26..+30, y -24..+24.
// kind: 0 = MOSFET (kênh 3 đoạn + mũi tên + diode thân), 1 = JFET (kênh liền, mũi tên ở gate), 2 = IGBT
// p: kênh P (mũi tên ngược). Chân D/C ở trên, S/E ở dưới, G bên trái.
static void ui_draw_fet_symbol(GFXcanvas16 *cv, int16_t cx, int16_t cy, uint8_t kind, bool p, uint16_t c) {
  auto L = [&](int a, int b, int d, int e) { ui_ln(cv, cx + a, cy + b, cx + d, cy + e, c); };
  if (kind == 0) {
    L(-26, 0, -12, 0);  L(-12, -14, -12, 14);                          // gate + tấm gate
    L(-7, -16, -7, -8); L(-7, -4, -7, 4); L(-7, 8, -7, 16);            // kênh 3 đoạn: D, thân, S
    L(-7, -12, 12, -12); L(12, -12, 12, -24);                          // drain
    L(-7, 12, 12, 12);   L(12, 12, 12, 24);                            // source
    L(-7, 0, 12, 0);     L(12, 0, 12, 12);                             // thân nối source
    if (!p) cv->fillTriangle(cx - 7, cy, cx + 2, cy - 4, cx + 2, cy + 4, c);   // N: mũi tên vào kênh
    else    cv->fillTriangle(cx + 3, cy, cx - 6, cy - 4, cx - 6, cy + 4, c);   // P: mũi tên ra khỏi kênh
    L(22, -12, 22, 12); L(12, -12, 22, -12); L(12, 12, 22, 12);       // diode thân
    cv->fillTriangle(cx + 22, cy - 4, cx + 16, cy + 4, cx + 28, cy + 4, c);
    L(16, 4, 28, 4);
  } else if (kind == 1) {
    L(-26, 0, -4, 0);   L(-4, -16, -4, 16);                            // gate nối thẳng vào kênh liền
    L(-4, -12, 14, -12); L(14, -12, 14, -24);
    L(-4, 12, 14, 12);   L(14, 12, 14, 24);
    if (!p) cv->fillTriangle(cx - 4, cy, cx - 13, cy - 4, cx - 13, cy + 4, c);  // N: mũi tên vào kênh
    else    cv->fillTriangle(cx - 14, cy, cx - 5, cy - 4, cx - 5, cy + 4, c);   // P: mũi tên ra
  } else {
    L(-26, 0, -12, 0);  L(-12, -14, -12, 14);                          // gate cách ly
    L(-6, -16, -6, 16);                                                // vùng nền (collector - emitter)
    L(-6, -10, 12, -18); L(12, -18, 12, -24);                          // collector
    L(-6, 10, 12, 18);   L(12, 18, 12, 24);                            // emitter
    cv->fillTriangle(cx + 12, cy + 18, cx + 4, cy + 17, cx + 8, cy + 10, c);   // mũi tên emitter
  }
}

void Task_Display(void *pvParameters) {
  MeasureResult res;
  memset(&res, 0, sizeof(MeasureResult));
  bool has_data = false;
  bool has_prev_state = false;
  SystemState prev_state = STATE_VOLTMETER;
  char buf[36];

  for (;;) {
    // BẮT BUỘC nghỉ mỗi khung: khi vẽ lâu hơn chu kỳ gửi dữ liệu, hàng đợi luôn có sẵn nên xQueueReceive không chờ,
    // IDLE0 không được chạy quá 5s -> Task Watchdog reset máy.
    vTaskDelay(pdMS_TO_TICKS(4));
    MeasureResult new_res;
    uint32_t wait_ms = (g_btn_hold_ms > 0 || g_in_power_confirm) ? 50 : 150;
    if (g_ui_anim_busy) wait_ms = 5;
    if (xQueueReceive(q_measure_result, &new_res, pdMS_TO_TICKS(wait_ms)) == pdTRUE) {
      res = new_res;
      has_data = true;
    }
    if (!has_data || tft_canvas == nullptr) continue;
    g_ui_anim_busy = false;   // các hàm vẽ sẽ bật lại nếu hiệu ứng còn chạy

    GFXcanvas16 *cv = tft_canvas;

    {
      uint8_t th_id = 6; // Menu / cài đặt
      if (res.shutting_down || res.power_confirm) th_id = 8;
      else if (g_current_ui_mode == UI_MEASURING) th_id = mode_theme((uint8_t)res.state);
      else if (g_current_ui_mode == UI_SCOPE_CAL) th_id = 4;
      else if (g_current_ui_mode == UI_CALIBRATION || g_current_ui_mode == UI_CALIB_EDIT) th_id = 7;
      g_theme = UI_THEMES[th_id];
      // v6.3: bộ giao diện đang chọn quyết định nền / lưới / màu nhấn cho mọi chế độ (trừ cảnh báo tắt máy)
      g_sch = ui_scheme_get(g_ui_cfg.preset);
      if (th_id != 8) { g_theme.card = g_sch.card; g_theme.grid = g_sch.grid; g_theme.accent = g_sch.accent; }
    }

    if (res.shutting_down) {
      ui_menu_colors();
      ui_menu_bg(cv, 0, 240);
      ui_mtext(cv, 120, 120, TR("DANG TAT...", "SHUTTING DOWN"), 12, true, 200, g_mc.text);
      tft_push_canvas(cv);
      continue;
    }

    if (res.power_confirm) {
      ui_menu_colors();
      ui_anim_enter(100);
      float q = ui_anim_progress(g_anim.t_open, 260);
      float sc = g_menu.effect ? (0.65f + 0.35f * ui_ease_back(q)) : 1.0f;
      ui_menu_bg(cv, 0, 240);
      int16_t pw = (int16_t)(184.0f * sc), ph = (int16_t)(132.0f * sc);
      ui_raised(cv, 120 - pw / 2, 120 - ph / 2, pw, ph, 16, g_mc.card, g_mc.bad, 6);
      ui_mtext(cv, 120, 82,  TR("TAT NGUON?", "POWER OFF?"), 12, true, 164, g_mc.bad);
      ui_mtext(cv, 120, 120, TR("1x: Tat may", "1x: Confirm"), 9, true, 160, g_mc.text);
      ui_mtext(cv, 120, 153, TR("2x: Huy", "2x: Cancel"), 9, true, 160, g_mc.sub);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_BRIGHTNESS_EDIT) {
      ui_menu_colors();
      char b_buf[12];
      snprintf(b_buf, sizeof(b_buf), "%u%%", g_settings.brightness_pct);
      ui_draw_adjust(cv, 101, TR("DO SANG", "BRIGHTNESS"), b_buf, g_mc.text, g_settings.brightness_pct / 100.0f,
                     "10%", "100%", TR("Gat: Chinh", "Jog: Adjust"), TR("1x: Luu", "1x: Save"));
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_AUTOOFF_EDIT) {
      ui_menu_colors();
      uint8_t ai = g_autooff_idx;
      const char* cur_lbl = (ai >= 6) ? TR("KHONG TAT", "OFF") :
                            (kAutoOffSteps[ai] <= 30)  ? TR("30 giay", "30 s") :
                            (kAutoOffSteps[ai] == 60)  ? TR("60 giay", "60 s") :
                            (kAutoOffSteps[ai] == 120) ? TR("2 phut", "2 min") :
                            (kAutoOffSteps[ai] == 180) ? TR("3 phut", "3 min") :
                            (kAutoOffSteps[ai] == 300) ? TR("5 phut", "5 min") : TR("10 phut", "10 min");
      ui_draw_adjust(cv, 102, TR("TU TAT", "AUTO SLEEP"), cur_lbl, g_mc.text, ai / 6.0f,
                     "30s", TR("TAT", "OFF"), TR("Gat: Chinh", "Jog: Adjust"), TR("1x: Luu", "1x: Save"));
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_BUZZER_EDIT) {
      ui_menu_colors();
      char v_buf[16];
      if (g_settings.buzzer_vol == 0) snprintf(v_buf, sizeof(v_buf), "%s", TR("TAT LOA", "MUTE"));
      else                            snprintf(v_buf, sizeof(v_buf), "%u%%", g_settings.buzzer_vol);
      ui_draw_adjust(cv, 103, TR("AM LUONG", "VOLUME"), v_buf, (g_settings.buzzer_vol == 0) ? g_mc.bad : g_mc.text,
                     g_settings.buzzer_vol / 100.0f, "0%", "100%", TR("Gat: Chinh", "Jog: Adjust"), TR("1x: Luu", "1x: Save"));
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_OTA) {
      ui_menu_colors();
      ui_menu_bg(cv, 0, 240);
      cv->setFont(NULL);
      auto line = [&](int y, uint8_t sz, const char *t) {
        cv->setTextSize(sz); cv->setTextColor(g_mc.text);
        cv->setCursor(120 - (int)strlen(t) * 3 * sz, y); cv->print(t);
      };
      line(34, 2, TR("CAP NHAT WIFI", "WIFI UPDATE"));
      line(68, 1, TR("Ket noi Wi-Fi:", "Join Wi-Fi:"));
      line(82, 2, OTA_SSID);
      line(108, 1, TR("Mat khau:", "Password:"));
      line(122, 2, g_ota_pass);
      line(148, 1, TR("Mo trinh duyet:", "Open browser:"));
      line(162, 2, "192.168.4.1");
      char st[32];
      if (g_ota_state == 1)      snprintf(st, sizeof(st), TR("Dang nap %lu KB", "Writing %lu KB"), (unsigned long)(g_ota_bytes / 1024));
      else if (g_ota_state == 2) snprintf(st, sizeof(st), "%s", TR("XONG - khoi dong lai", "DONE - rebooting"));
      else if (g_ota_state == 3) snprintf(st, sizeof(st), "%s", TR("LOI - thu lai", "ERROR - retry"));
      else                       snprintf(st, sizeof(st), "%s", TR("Dang cho tep...", "Waiting file..."));
      line(188, 1, st);
      line(206, 1, TR("Nhan Jog: thoat", "Press Jog: exit"));
      cv->setTextSize(1);
      tft_push_canvas(cv);
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    if (g_current_ui_mode == UI_SYSTEM_MENU) {
      ui_menu_colors();
      UiListItem it[SYS_MENU_N] = {
        { TR("Doi mode", "Mode select"),  "", CLR_CYAN },
        { TR("Hieu chuan", "Calibration"),   "", CLR_AMBER },
        { TR("Do sang", "Brightness"),       "", CLR_GREEN },
        { TR("Am luong", "Volume"),          "", CLR_GOLD },
        { TR("Giao dien", "Display"),     "", CLR_PINK },
        { TR("Mau menu", "Menu style"),      "", CLR_ORANGE },
        { TR("Tu tat", "Auto sleep"),        "", CLR_SKY },
        { TR("Ngon ngu", "Language"),        "", CLR_PURPLE },
        { "Serial",                          "", CLR_LIME },
        { TR("Cap nhat WiFi", "WiFi update"), "", CLR_CYAN },
        { TR("Xoa sach", "Factory reset"),   "", CLR_RED },
        { TR("Tat nguon", "Power off"),      "", CLR_RED },
        { TR("Thoat", "Back"),               "", CLR_MUTED }
      };
      snprintf(it[2].value, sizeof(it[2].value), "%u%%", g_settings.brightness_pct);
      if (g_settings.buzzer_vol == 0) snprintf(it[3].value, sizeof(it[3].value), "%s", TR("Tat loa", "Mute"));
      else                            snprintf(it[3].value, sizeof(it[3].value), "%u%%", g_settings.buzzer_vol);
      if (g_settings.auto_off_sec == 0) snprintf(it[6].value, sizeof(it[6].value), "%s", TR("Khong tat", "Off"));
      else                              snprintf(it[6].value, sizeof(it[6].value), "%u s", g_settings.auto_off_sec);
      snprintf(it[7].value, sizeof(it[7].value), "%s", TR("Tieng Viet", "English"));
      snprintf(it[8].value, sizeof(it[8].value), "%s", g_serial_log_enabled ? TR("Bat", "On") : TR("Tat", "Off"));
      if (g_wipe_armed_ms != 0 && millis() - g_wipe_armed_ms < 4000)
        snprintf(it[10].value, sizeof(it[10].value), "%s", TR("Nhan lai!", "Again!"));
      ui_draw_list(cv, 10, TR("CAI DAT", "SETTINGS"), it, SYS_MENU_N, g_sys_menu_idx,
                   TR("1x:Chon  2x:Ra", "1x:OK  2x:Back"), false, nullptr, 0);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_MENU_STYLE) {
      ui_menu_colors();
      const char* bg_n[8]   = { TR("Xanh bien", "Ocean"), TR("Hoang hon", "Sunset"), TR("Ngoc luc", "Emerald"), TR("Tim", "Violet"),
                                TR("Xam khoi", "Smoke"), TR("Sang", "Light"), TR("Den", "Black"), TR("Theo theme", "Theme") };
      const char* tc_n[8]   = { TR("Tu dong", "Auto"), TR("Trang", "White"), TR("Vang", "Yellow"), "Cyan", TR("Xanh la", "Green"),
                                TR("Cam", "Orange"), TR("Hong", "Pink"), TR("Xam", "Gray") };
      const char* hl_n[7]   = { TR("Tu dong", "Auto"), "Cyan", TR("Vang", "Gold"), TR("Xanh la", "Green"), TR("Hong", "Pink"),
                                TR("Cam", "Orange"), TR("Tim", "Purple") };
      const char* font_n[3] = { "Sans", "Mono", "Serif" };
      UiListItem it[MENU_ROWS_N] = {
        { TR("Mau nen", "Background"),  "", CLR_CYAN },
        { TR("Mau chu", "Text color"),  "", CLR_GOLD },
        { TR("Mau chon", "Highlight"),  "", CLR_PINK },
        { TR("Co chu", "Text size"),    "", CLR_GREEN },
        { TR("Co tieu de", "Title size"), "", CLR_LIME },
        { TR("Co ghi chu", "Note size"),  "", CLR_AMBER },
        { TR("Kieu font", "Font"),      "", CLR_PURPLE },
        { TR("Chu dam", "Bold text"),   "", CLR_ORANGE },
        { TR("Hieu ung", "Effects"),    "", CLR_SKY },
        { TR("Mac dinh", "Defaults"),   "", CLR_RED },
        { TR("Thoat", "Back"),          "", CLR_MUTED }
      };
      snprintf(it[0].value, 20, "%s", bg_n[g_menu.bg % 8]);
      snprintf(it[1].value, 20, "%s", tc_n[g_menu.text % 8]);
      snprintf(it[2].value, 20, "%s", hl_n[g_menu.hl % 7]);
      snprintf(it[3].value, 20, "%u", g_menu.size);
      snprintf(it[4].value, 20, "%u", g_menu.title);
      snprintf(it[5].value, 20, "%u", g_menu.note);
      snprintf(it[6].value, 20, "%s", font_n[g_menu.font % 3]);
      snprintf(it[7].value, 20, "%s", g_menu.bold ? TR("Bat", "On") : TR("Tat", "Off"));
      snprintf(it[8].value, 20, "%s", g_menu.effect ? TR("Bat", "On") : TR("Tat", "Off"));
      const char *toast = nullptr;
      uint16_t toast_col = CLR_GREEN;
      if (millis() - g_calib_saved_msg_ms < 1200) toast = TR("DA KHOI PHUC!", "RESTORED!");
      ui_draw_list(cv, 20, TR("MAU MENU", "MENU STYLE"), it, MENU_ROWS_N, g_ms_idx,
                   TR("1x:Chon  2x:Ra", "1x:OK  2x:Back"), g_ms_editing, toast, toast_col);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_THEME_MENU) {
      uint8_t em = g_ui_edit_mode % UI_MODES_N;
      ui_menu_colors();

      const char* preset_n[8] = { TR("Den co dien", "Classic"), TR("Xanh dem", "Night blue"), TR("Xam than", "Charcoal"), TR("Sang ngoai nang", "Daylight"),
                                  TR("Xanh luc dem", "Night green"), TR("Ho phach", "Amber"), TR("Tim than", "Purple"), TR("Trang xanh bien", "White blue") };
      const char* mode_n[7]   = { TR("Dien ap", "Voltage"), TR("Dien tro", "Resistor"), TR("Cuon cam", "Inductor"), "Transistor", "Scope", TR("Nhiet do", "Temp"), TR("Tu-Diode", "Cap-Diode") };
      const char* bg_n[8]     = { TR("Theo theme", "Theme"), TR("Kinh mo", "Glass"), TR("Xanh dam", "Navy"), TR("Tim than", "Violet"), TR("Xanh reu", "Forest"), TR("Do do", "Ruby"), TR("Xam dam", "Slate"), TR("Sang", "Light") };
      const char* cd_n[7]     = { TR("Khong", "None"), TR("Kinh mo", "Glass"), TR("Toi", "Dark"), TR("Xanh", "Navy"), TR("Luc", "Green"), TR("Tim", "Purple"), TR("Do", "Ruby") };
      const char* vc_n[9]     = { TR("Tu dong", "Auto"), TR("Trang", "White"), "Cyan", TR("Luc", "Green"), TR("Vang", "Gold"), TR("Cam", "Orange"), TR("Hong", "Pink"), TR("Tim", "Purple"), TR("Xanh nhat", "Sky") };
      const char* lc_n[7]     = { TR("Tu dong", "Auto"), TR("Trang", "White"), TR("Xam", "Gray"), "Cyan", TR("Vang", "Gold"), TR("Luc", "Green"), TR("Hong", "Pink") };
      const char* fs_n[3]     = { "Sans", "Mono", "Serif" };

      UiListItem it[UI_ROWS_N] = {
        { TR("Bo mau", "Theme"),                "", CLR_PINK },
        { TR("Mau so", "Value color"),          "", CLR_GOLD },
        { TR("Mau don vi", "Unit color"),       "", CLR_ORANGE },
        { TR("Mau nhan", "Label color"),        "", CLR_GREEN },
        { TR("Mau phu", "Info color"),          "", CLR_LIME },
        { TR("Kieu font", "Font"),              "", CLR_PURPLE },
        { TR("Co so do", "Value size"),         "", CLR_AMBER },
        { TR("Co tieu de", "Title size"),       "", CLR_PINK },
        { TR("Co nhan", "Label size"),          "", CLR_CYAN },
        { TR("Co chu phu", "Info size"),        "", CLR_GOLD },
        { TR("Nen tieu de", "Title bg"),        "", CLR_ORANGE },
        { TR("Chu tieu de", "Title text"),      "", CLR_GREEN },
        { TR("Mac dinh", "Defaults"),           "", CLR_RED },
        { TR("Thoat", "Back"),                  "", CLR_MUTED }
      };
      const ModeColorCfg &mc = g_ui_cfg.modes[em];
      snprintf(it[0].value, 20, "%s", preset_n[g_ui_cfg.preset % 8]);
      snprintf(it[1].value, 20, "%s", vc_n[mc.val_idx % 9]);
      snprintf(it[2].value, 20, "%s", lc_n[mc.unit_idx % 7]);
      snprintf(it[3].value, 20, "%s", lc_n[mc.lbl_idx % 7]);
      snprintf(it[4].value, 20, "%s", lc_n[mc.sub_idx % 7]);
      snprintf(it[5].value, 20, "%s", fs_n[g_ui_cfg.font_style % 3]);
      snprintf(it[6].value, 20, "%u", g_ui_cfg.sz_val);
      snprintf(it[7].value, 20, "%u", g_ui_cfg.sz_title);
      snprintf(it[8].value, 20, "%u", g_ui_cfg.sz_lbl);
      snprintf(it[9].value, 20, "%u", g_ui_cfg.sz_sub);
      {
        const char* tn[10] = { TR("Den", "Black"), TR("Trang", "White"), "Cyan", TR("Luc", "Green"), TR("Vang", "Gold"), TR("Cam", "Orange"), TR("Hong", "Pink"), TR("Do", "Red"), TR("Xanh duong", "Blue"), TR("Tim", "Purple") };
        uint8_t tb = g_title_bg[em % UI_MODES_N], tf = g_title_fg[em % UI_MODES_N];
        snprintf(it[10].value, 20, "%s", tb == 0 ? TR("Theo bo mau", "Theme") : (tb == 1 ? TR("Khong nen", "None") : tn[(tb - 2) % 10]));
        snprintf(it[11].value, 20, "%s", tf == 0 ? TR("Tu dong", "Auto") : tn[(tf - 1) % 10]);
      }

      if (g_ui_editing && g_ui_menu_idx < UI_EDIT_N) {
        // ===== MÀN XEM TRƯỚC TRỰC TIẾP: mọi thay đổi hiện ngay =====
        ui_anim_enter(31);
        tft_draw_background(cv, UI_THEMES[mode_theme(em)].accent, true, em);
        uint16_t acc = g_sch.accent;
        ui_draw_title(cv, 32, mode_n[em], em, acc);
        tft_draw_value_unit_gfx(cv, 120, 90, "12.34", "V", ui_get_val_color(em, CLR_GREEN), acc);
        tft_draw_lbl_text(cv, 120, 126, TR("THANG DO +-50V", "RANGE +-50V"), g_ui_cfg.sz_lbl, ui_get_lbl_color(em, CLR_MUTED));
        tft_draw_lbl_text(cv, 120, 148, TR("2x:Menu  3x:Tat", "2x:Menu  3x:Off"), g_ui_cfg.sz_sub, ui_get_sub_color(em, CLR_MUTED));
        ui_menu_colors();
        char vb[28];
        snprintf(vb, sizeof(vb), "<  %s  >", it[g_ui_menu_idx].value);
        ui_raised(cv, 30, 164, 180, 28, 12, g_mc.hl, 0xFFFF, 4);
        ui_mtext(cv, 120, 178, vb, 9, true, 168, g_mc.sel_text);
        tft_draw_fit_text(cv, 120, 208, it[g_ui_menu_idx].label, 9, false, 140, RGB565(200, 215, 225), 0);
        tft_push_canvas(cv);
        continue;
      }

      const char *toast = (millis() - g_calib_saved_msg_ms < 1200) ? TR("DA KHOI PHUC!", "RESTORED!") : nullptr;
      ui_draw_list(cv, 30, TR("GIAO DIEN DO", "DISPLAY"), it, UI_ROWS_N, g_ui_menu_idx,
                   TR("1x:Chon  2x:Ra", "1x:Edit  2x:Back"), false, toast, CLR_GREEN);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_CALIBRATION) {
      ui_menu_colors();
      UiListItem it[11] = {
        { TR("Pin VBAT", "Battery"),       "", CLR_GREEN },
        { "Zero 0V",                       "", CLR_SKY },
        { TR("Dien ap", "Voltage"),        "", CLR_CYAN },
        { TR("Tro que do", "Probe R"),     "", CLR_ORANGE },
        { TR("Dien tro", "Resistor"),      "", CLR_GOLD },
        { TR("Tu dien", "Capacitor"),      "", CLR_PURPLE },
        { TR("Cuon cam", "Inductor"),      "", CLR_AMBER },
        { TR("C ky sinh", "Stray C"),      "", CLR_PINK },
        { TR("Calib Scope", "Scope"),      "", CLR_LIME },
        { TR("Mac dinh", "Defaults"),      "", CLR_RED },
        { TR("Thoat", "Back"),             "", CLR_MUTED }
      };
      snprintf(it[0].value, 20, "x%.3f", calib.vbat_gain);
      snprintf(it[1].value, 20, "%.0f mV", calib.volt_zero_raw);
      snprintf(it[2].value, 20, TR("%u/5 diem", "%u/5 points"), volt_cal_count());
      snprintf(it[3].value, 20, "%.1f Ohm", calib.r_probe_series);
      snprintf(it[4].value, 20, "x%.2f", calib.r_gain_low);
      snprintf(it[5].value, 20, "%.2f/%.2f/%.2f", calib.c_gain_small, calib.c_gain_mid, calib.c_gain_large);
      snprintf(it[6].value, 20, "x%.2f", calib.l_gain);
      snprintf(it[7].value, 20, "%.0f pF", calib.c_par_rc * 1e12f);
      snprintf(it[8].value, 20, "x%.3f", calib.scope_gain);

      const char *toast = nullptr;
      uint16_t toast_col = CLR_GREEN;
      if (millis() - g_calib_saved_msg_ms < 1200) toast = TR("DA LUU!", "SAVED!");
      else if (g_calib_fail_msg_ms != 0 && millis() - g_calib_fail_msg_ms < 1500) {
        toast = TR("KHONG THUC HIEN", "NOT ALLOWED");
        toast_col = CLR_RED;
      }
      ui_draw_list(cv, 40, TR("HIEU CHUAN", "CALIBRATION"), it, 11, g_calib_menu_idx,
                   TR("1x:Chon  Giu:Ra", "1x:OK  Hold:Exit"), false, toast, toast_col);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_VOLT_CAL) {
      ui_menu_colors();
      UiListItem it[VCAL_N + 2] = {
        { TR("Diem 1", "Point 1"), "", CLR_GREEN },
        { TR("Diem 2", "Point 2"), "", CLR_CYAN },
        { TR("Diem 3", "Point 3"), "", CLR_GOLD },
        { TR("Diem 4", "Point 4"), "", CLR_ORANGE },
        { TR("Diem 5", "Point 5"), "", CLR_PINK },
        { TR("Xoa het", "Clear all"), "", CLR_RED },
        { TR("Thoat", "Back"), "", CLR_MUTED }
      };
      for (uint8_t i = 0; i < VCAL_N; i++) {
        if (calib.vpt[i].ref != 0.0f) snprintf(it[i].value, 20, "%.2f V", calib.vpt[i].ref);
        else snprintf(it[i].value, 20, TR("Trong ~%.0fV", "Empty ~%.0fV"), kVcalPreset[i]);
      }
      const char *toast = nullptr;
      uint16_t toast_col = CLR_GREEN;
      if (millis() - g_calib_saved_msg_ms < 1200) toast = TR("DA LUU!", "SAVED!");
      else if (g_calib_fail_msg_ms != 0 && millis() - g_calib_fail_msg_ms < 1500) {
        toast = TR("DIEM KHONG HOP LE", "BAD POINT");
        toast_col = CLR_RED;
      }
      ui_draw_list(cv, 50, "CALIB VOLT", it, VCAL_N + 2, g_vcal_idx,
                   TR("1x:Chon  2x:Ra", "1x:OK  2x:Back"), false, toast, toast_col);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_CALIB_EDIT) {
      ui_menu_colors();
      ui_anim_enter(104);
      float q = ui_anim_progress(g_anim.t_open, 260);
      float sc = g_menu.effect ? (0.65f + 0.35f * ui_ease_back(q)) : 1.0f;
      ui_menu_bg(cv, 0, 240);
      const char *title = (g_calib_edit_target == 0) ? TR("HC PIN", "BATTERY") :
                          (g_calib_edit_target == 2) ? TR("HC DIEN AP", "VOLTAGE") :
                          (g_calib_edit_target == 4) ? TR("HC DIEN TRO", "RESISTOR") :
                          (g_calib_edit_target == 5) ? TR("HC TU DIEN", "CAPACITOR") : TR("HC CUON CAM", "INDUCTOR");
      char tbuf[24];
      if (g_calib_edit_target == 2) {
        snprintf(tbuf, sizeof(tbuf), TR("DIEM %u", "POINT %u"), g_vcal_slot + 1);
        title = tbuf;
      } else if (g_calib_edit_target == 5 && g_calib_meas_valid) {
        title = (g_calib_c_range == 0) ? TR("TU NHO", "CAP LOW") : (g_calib_c_range == 1) ? TR("TU VUA", "CAP MID") : TR("TU LON", "CAP HIGH");
      }
      ui_mtext(cv, 120, 25, title, ui_tpt(16), true, 146, g_mc.title);

      auto fmt_cal_val = [](uint8_t tgt, float v, char *out, size_t n) {
        if (tgt == 0 || tgt == 2) {
          snprintf(out, n, "%.2f V", v);
        } else if (tgt == 4) {
          if (v >= 1000000.0f)      snprintf(out, n, "%.3fM", v / 1e6f);
          else if (v >= 1000.0f)    snprintf(out, n, "%.3fk", v / 1e3f);
          else                      snprintf(out, n, "%.1f", v);
        } else if (tgt == 5) {
          if (v >= 1000.0f)         snprintf(out, n, "%.3f uF", v / 1000.0f);
          else                      snprintf(out, n, "%.2f nF", v);
        } else {
          if (v >= 1000.0f)         snprintf(out, n, "%.3f mH", v / 1000.0f);
          else                      snprintf(out, n, "%.2f uH", v);
        }
      };

      char meas_buf[24], ref_buf[24], step_buf[24];
      if (g_calib_meas_valid) fmt_cal_val(g_calib_edit_target, g_calib_meas_val, meas_buf, sizeof(meas_buf));
      else                    snprintf(meas_buf, sizeof(meas_buf), "%s", TR("CHO TAI...", "WAITING..."));
      fmt_cal_val(g_calib_edit_target, g_calib_ref_val, ref_buf, sizeof(ref_buf));

      float st = calib_get_step(g_calib_edit_target, g_calib_step_idx);
      if (g_calib_edit_target == 0 || g_calib_edit_target == 2) {
        snprintf(step_buf, sizeof(step_buf), "%.2f V", st);
      } else if (g_calib_edit_target == 4) {
        if (st >= 1000000.0f)      snprintf(step_buf, sizeof(step_buf), "1 M");
        else if (st >= 1000.0f)    snprintf(step_buf, sizeof(step_buf), "%.0f k", st / 1e3f);
        else if (st >= 1.0f)       snprintf(step_buf, sizeof(step_buf), "%.0f", st);
        else                       snprintf(step_buf, sizeof(step_buf), "0.1");
      } else if (g_calib_edit_target == 5) {
        if (st >= 1000.0f)         snprintf(step_buf, sizeof(step_buf), "%.0f uF", st / 1000.0f);
        else if (st >= 1.0f)       snprintf(step_buf, sizeof(step_buf), "%.0f nF", st);
        else                       snprintf(step_buf, sizeof(step_buf), "0.1 nF");
      } else {
        if (st >= 1000.0f)         snprintf(step_buf, sizeof(step_buf), "%.0f mH", st / 1000.0f);
        else if (st >= 1.0f)       snprintf(step_buf, sizeof(step_buf), "%.0f uH", st);
        else                       snprintf(step_buf, sizeof(step_buf), "0.1 uH");
      }
      const bool is_r = (g_calib_edit_target == 4);

      ui_mtext(cv, 120, 48, TR("Do duoc", "Measured"), ui_npt(11), false, 170, g_mc.sub);
      ui_value_ohm(cv, 120, 71, meas_buf, 12, g_calib_meas_valid ? g_mc.good : g_mc.bad, is_r && g_calib_meas_valid);

      int16_t pw = (int16_t)(192.0f * sc), ph = (int16_t)(62.0f * sc);
      ui_raised(cv, 120 - pw / 2, 119 - ph / 2, pw, ph, 14, g_mc.card, g_mc.hl, 5);
      ui_mtext(cv, 120, 102, TR("Gia tri chuan", "Reference"), ui_npt(11), false, 170, g_mc.sub);
      ui_value_ohm(cv, 120, 132, ref_buf, 18, g_mc.text, is_r);

      char sb[32];
      snprintf(sb, sizeof(sb), "%s +/-%s", TR("Buoc", "Step"), step_buf);
      ui_value_ohm(cv, 120, 166, sb, 9, g_mc.title, is_r);
      ui_mtext(cv, 120, 188, TR("1x:Buoc  2x:Huy", "1x:Step  2x:Cancel"), ui_npt(11), false, 180, g_mc.sub);
      ui_mtext(cv, 120, 209, TR("Giu 1.5s: LUU", "Hold 1.5s: SAVE"), ui_npt(12), true, 150, g_mc.good);
      tft_push_canvas(cv);
      continue;
    }

    if (g_current_ui_mode == UI_SCOPE_CAL) {
      // ===== MÀN HÌNH CALIB SCOPE: thấy dạng sóng xung chuẩn 1kHz =====
      const int16_t gx = 22, gy = 54, gw = SCOPE_DISPLAY_WIDTH, gh = 80;
      ui_menu_colors();
      ui_anim_enter(105);
      ui_menu_bg(cv, 0, 240);
      ui_mtext(cv, 120, 24, "CALIB SCOPE", ui_tpt(11), true, 140, g_mc.title);

      bool  sig   = res.scope_cal_ok;
      float ref   = g_scope_cal_ref_vpp;
      float vpp_m = res.scope_vhigh - res.scope_vlow;
      float e_v   = sig ? fabsf(vpp_m - ref) / ref : 1.0f;
      float e_f   = (sig && res.scope_freq > 1.0f) ? fabsf(res.scope_freq - 1000.0f) / 1000.0f : 1.0f;
      uint16_t st_col = !sig ? g_mc.bad
                      : ((e_v < 0.02f && e_f < 0.005f) ? g_mc.good
                      : ((e_v < 0.06f && e_f < 0.02f) ? CLR_AMBER : g_mc.bad));

      if (sig) ui_mtext(cv, 120, 43, "Q1: CAL   Q2: GND", 9, false, 180, g_mc.sub);
      else     ui_mtext(cv, 120, 43, TR("KHONG THAY XUNG", "NO CAL PULSE"), 9, true, 180, g_mc.bad);

      // Lưới: dọc mỗi 1 div, ngang mỗi 1V (0V..3V), 0V đậm hơn
      const uint16_t plot_bg = RGB565(2, 24, 30), grid_c = UI_THEMES[4].grid, zero_c = RGB565(150, 180, 190);
      cv->fillRoundRect(gx, gy, gw, gh, 4, plot_bg);
      for (int16_t i = 1; i < 4; i++) cv->drawFastVLine(gx + i * (gw / 4), gy + 2, gh - 4, grid_c);
      for (int v = 0; v <= 3; v++) {
        int16_t yy = gy + 1 + ((80 - 24 * v) * (gh - 4)) / 96;
        cv->drawFastHLine(gx + 2, yy, gw - 4, (v == 0) ? zero_c : grid_c);
      }
      for (uint8_t x = 0; x < SCOPE_DISPLAY_WIDTH - 1; x++) {
        int16_t y1 = gy + 1 + (res.wave_data[x] * (gh - 4)) / 96;
        int16_t y2 = gy + 1 + (res.wave_data[x + 1] * (gh - 4)) / 96;
        cv->drawLine(gx + x, y1, gx + x + 1, y2, RGB565(255, 225, 90));
        cv->drawLine(gx + x, y1 + 1, gx + x + 1, y2 + 1, RGB565(255, 225, 90));
      }
      cv->drawRoundRect(gx, gy, gw, gh, 4, st_col);
      cv->drawRoundRect(gx + 1, gy + 1, gw - 2, gh - 2, 3, st_col);

      snprintf(buf, sizeof(buf), "Vpp %.2f / %.2f", sig ? vpp_m : 0.0f, ref);
      ui_mtext(cv, 120, 145, buf, 9, true, 200, st_col);
      snprintf(buf, sizeof(buf), "Lo %+.2f  Hi %+.2f", sig ? res.scope_vlow : 0.0f, sig ? res.scope_vhigh : 0.0f);
      ui_mtext(cv, 120, 162, buf, 9, false, 200, g_mc.text);
      snprintf(buf, sizeof(buf), "%.3fkHz   %.0f%%", res.scope_freq / 1000.0f, res.scope_duty);
      ui_mtext(cv, 120, 179, buf, 9, false, 190, (sig && e_f < 0.005f) ? g_mc.good : g_mc.text);

      // 2 trường chỉnh: REF Vpp | TIMEBASE (1x đổi trường, gạt chỉnh)
      char f0[16], f1[16];
      snprintf(f0, sizeof(f0), "%.2fV", ref);
      snprintf(f1, sizeof(f1), "%s", TIME_DIV_LABELS[g_scope_cal_tb < 7 ? g_scope_cal_tb : 0]);
      for (uint8_t k = 0; k < 2; k++) {
        int16_t px = (k == 0) ? 46 : 124;
        bool act = (g_scope_cal_field == k);
        ui_raised(cv, px, 188, 70, 19, 9, act ? g_mc.hl : g_mc.card, act ? 0xFFFF : g_mc.edge, act ? 4 : 2);
        ui_mtext(cv, px + 35, 197, (k == 0) ? f0 : f1, 9, true, 64, act ? g_mc.sel_text : g_mc.text);
      }
      ui_mtext(cv, 120, 217, TR("Giu:Luu 2x:Ra", "Hold:OK 2x:Exit"), ui_npt(9), false, 130, g_mc.sub);

      if (millis() - g_calib_saved_msg_ms < 1500) {
        tft_draw_pill(cv, 120, gy + gh / 2, TR("DA LUU!", "SAVED!"), RGB565(20, 120, 60), 0xFFFF, 26, 180);
      } else if (g_scope_cal_err_ms != 0 && millis() - g_scope_cal_err_ms < 1500) {
        tft_draw_pill(cv, 120, gy + gh / 2, TR("LOI: KIEM TRA CAL", "CHECK CAL WIRE"), CLR_RED, 0xFFFF, 26, 190);
      }
      tft_push_canvas(cv);
      continue;
    }

    g_anim.key = -1;   // rời menu: lần mở sau chạy lại hiệu ứng
    bool is_en = (g_settings.lang == 1);
    uint16_t accent = g_theme.accent;
    const char *mode_name = is_en ? "DC VOLTAGE" : "VOLT +DC";
    switch (res.state) {
      case STATE_VOLTMETER:    mode_name = is_en ? "DC VOLTAGE" : "VOLT +DC";     break;
      case STATE_RES:          mode_name = is_en ? "RESISTANCE" : "DIEN TRO";      break;
      case STATE_CAPD:         mode_name = is_en ? "CAP - DIODE" : "TU - DIODE";   break;
      case STATE_INDUCTOR:     mode_name = is_en ? "INDUCTOR L" : "CUON CAM L";   break;
      case STATE_BJT:          mode_name = "TRANSISTOR";                           break;
      case STATE_OSCILLOSCOPE: mode_name = is_en ? "OSCILLOSCOPE" : "DAO DONG KY";  break;
      case STATE_TEMPERATURE:  mode_name = is_en ? "TEMPERATURE" : "NHIET DO K";  break;
    }

    // Hiệu ứng chuyển mode khi đổi trạng thái
    if (has_prev_state && res.state != prev_state) {
      tft_play_mode_transition(cv, prev_state, res.state, accent, mode_name);
    }
    prev_state = res.state;
    has_prev_state = true;

    uint8_t m_idx = (uint8_t)res.state % UI_MODES_N;
    tft_draw_background(cv, accent, res.state != STATE_OSCILLOSCOPE, m_idx);
    // Bỏ vòng viền đôi ngoài theo yêu cầu người dùng

    // 1. Pin trên đỉnh tròn (y = 8..18)
    bool bat_blink_on = !res.low_battery || ((millis() / 350) % 2);
    uint16_t bat_col = res.low_battery ? CLR_RED : (res.bat_percent < 40 ? CLR_AMBER : CLR_GREEN);
    // v6.2: pin nhỏ gọn (14x7) + chữ % cỡ 7, cả cụm căn giữa đỉnh màn hình
    cv->drawRoundRect(100, 10, 14, 7, 1, res.low_battery ? CLR_RED : CLR_MUTED);
    cv->fillRect(114, 12, 2, 3, res.low_battery ? CLR_RED : CLR_MUTED);
    int16_t bat_w = (int16_t)((10 * res.bat_percent) / 100);
    if (bat_w > 0 && bat_blink_on) cv->fillRect(102, 12, bat_w, 3, bat_col);
    if (bat_blink_on) {
      snprintf(buf, sizeof(buf), "%d%%", res.bat_percent);
      tft_draw_fit_text(cv, 119, 14, buf, 7, false, 30, res.low_battery ? CLR_RED : CLR_TEXT, -1);
    }

    // 2. Tên chế độ: dạng mini-pill
    ui_draw_title(cv, 34, mode_name, m_idx, accent);

    // 3. Vùng hiển thị chính (tùy chỉnh màu sắc & phông chữ theo Settings)
    switch (res.state) {
      case STATE_VOLTMETER:
        if (res.volt_over_limit) {
          tft_draw_text_gfx(cv, 120, 100, "OL (>50V)", ui_get_font_18(g_ui_cfg.font_style), CLR_RED);
        } else {
          float av = fabsf(res.voltage_dc);
          float v_show = (av < 0.005f) ? 0.0f : res.voltage_dc;
          uint16_t def_vcol = (av >= 36.0f) ? CLR_RED : ((v_show < -0.005f) ? CLR_ORANGE : CLR_GREEN);
          uint16_t vcol = ui_get_val_color(0, def_vcol);
          uint16_t lcol = ui_get_lbl_color(0, CLR_MUTED);
          const char *v_unit = "V";
          if (v_show != 0.0f && fabsf(v_show) < 1.0f) {
            // Dưới 1V hiển thị mV, làm tròn bước 10mV (đúng với độ phân giải thực của mạch chia 36x)
            snprintf(buf, sizeof(buf), "%.0f", roundf(v_show * 100.0f) * 10.0f);
            v_unit = "mV";
          } else {
            snprintf(buf, sizeof(buf), "%.2f", v_show);
          }
          tft_draw_value_unit_gfx(cv, 120, 100, buf, v_unit, vcol, accent);

          // Thang đo dịch xuống dưới để nhường không gian cho số đo to rõ
          tft_draw_lbl_text(cv, 120, 150, is_en ? "RANGE +-50V" : "THANG DO +-50V", g_ui_cfg.sz_lbl, lcol);
          cv->fillRoundRect(46, 172, 148, 6, 3, RGB565(15, 25, 40));
          cv->drawRoundRect(46, 172, 148, 6, 3, CLR_GRID);
          cv->drawFastVLine(120, 170, 10, CLR_TEXT); // Vạch 0V ở tâm
          int16_t vw = (int16_t)(72.0f * constrain(av / 50.0f, 0.0f, 1.0f));
          if (vw > 0) {
            if (res.voltage_dc >= 0.0f) cv->fillRoundRect(121, 173, vw, 4, 1, vcol);
            else                        cv->fillRoundRect(120 - vw, 173, vw, 4, 1, vcol);
          }
        }
        break;

      case STATE_RES:
      case STATE_CAPD: {
        const bool cmode = (res.state == STATE_CAPD);
        const uint8_t ci = cmode ? 6 : 1;                     // ô cấu hình màu của mode này
        const char *big_txt = is_en ? "OPEN" : "HO MACH";
        uint16_t big_col = CLR_MUTED;
        const char *sub_lbl = cmode ? (is_en ? "CAP / DIODE" : "TU DIEN / DIODE") : (is_en ? "RESISTANCE / CONT" : "DIEN TRO / TH.MACH");
        uint16_t def_sub_col = CLR_MUTED;
        if (res.comp_type == MeasureResult::COMP_CONTINUITY)      { sub_lbl = is_en ? "CONTINUITY" : "THONG MACH"; def_sub_col = CLR_ORANGE; }
        else if (res.comp_type == MeasureResult::COMP_RESISTOR)   { sub_lbl = is_en ? "RESISTOR" : "DIEN TRO";   def_sub_col = CLR_GOLD; }
        else if (res.comp_type == MeasureResult::COMP_CAPACITOR)  { sub_lbl = is_en ? "CAPACITOR" : "TU DIEN";    def_sub_col = CLR_CYAN; }
        else if (res.comp_type == MeasureResult::COMP_DIODE)      { sub_lbl = "DIODE";      def_sub_col = CLR_PINK; }

        else {
          // Không có giá trị: giải thích lý do / gợi ý sang đúng mode
          if (strcmp(res.info_detail, "CAP") == 0)        { big_txt = is_en ? "CAPACITOR" : "CO TU DIEN"; big_col = CLR_CYAN;  sub_lbl = is_en ? "USE CAP-DIODE MODE" : "SANG MODE TU-DIODE"; }
          else if (strcmp(res.info_detail, "DIODE") == 0) { big_txt = "DIODE";                            big_col = CLR_PINK;  sub_lbl = is_en ? "USE CAP-DIODE MODE" : "SANG MODE TU-DIODE"; }
          else if (strcmp(res.info_detail, "RES") == 0)   { big_txt = is_en ? "RESISTOR" : "DIEN TRO";    big_col = CLR_GOLD;  sub_lbl = is_en ? "USE RESISTANCE MODE" : "SANG MODE DIEN TRO"; }
          else if (strcmp(res.info_detail, "SHORT") == 0) { big_txt = is_en ? "SHORT" : "NGAN MACH";      big_col = CLR_RED;   sub_lbl = is_en ? "CHECK PROBES" : "KIEM TRA QUE DO"; }
          else if (strcmp(res.info_detail, "LEAK") == 0)  { big_txt = is_en ? "LEAKY" : "TU RO";           big_col = CLR_RED;   sub_lbl = is_en ? "CAP LEAKAGE" : "TU BI RO DIEN"; }
          else if (strcmp(res.info_detail, "DISCH") == 0) { big_txt = is_en ? "CHARGED" : "CON DIEN";      big_col = CLR_AMBER; sub_lbl = is_en ? "DISCHARGE FIRST" : "HAY XA TU TRUOC"; }
          else if (strcmp(res.info_detail, "OL") == 0)    { big_txt = "OL";                                big_col = CLR_AMBER; sub_lbl = is_en ? "OVER RANGE" : "QUA DAI DO"; }
        }

        uint16_t sub_col = ui_get_lbl_color(ci, def_sub_col);

        // Giá trị đo hiển thị ở trên, đơn vị Ohm dùng ký tự Latinh, màu sắc & font theo Settings
        if (res.comp_type == MeasureResult::COMP_CONTINUITY) {
          char val_str[16];
          if (res.val_primary < 10.0f) snprintf(val_str, sizeof(val_str), "%.1f", res.val_primary);
          else                         snprintf(val_str, sizeof(val_str), "%.0f", res.val_primary);
          uint16_t vc = ui_get_val_color(ci, CLR_LIME);
          tft_draw_value_unit_gfx(cv, 120, 96, val_str, "Ohm", vc, vc);
        } else if (res.comp_type == MeasureResult::COMP_RESISTOR) {
          char val_str[16];
          const char *u_str = "Ohm";
          if (res.val_primary >= 1000000.0f) {
            snprintf(val_str, sizeof(val_str), "%.2f", res.val_primary / 1000000.0f);
            u_str = "MOhm";
          } else if (res.val_primary >= 1000.0f) {
            snprintf(val_str, sizeof(val_str), "%.2f", res.val_primary / 1000.0f);
            u_str = "kOhm";
          } else {
            snprintf(val_str, sizeof(val_str), "%.1f", res.val_primary);
            u_str = "Ohm";
          }
          tft_draw_value_unit_gfx(cv, 120, 96, val_str, u_str, ui_get_val_color(ci, CLR_GOLD), CLR_TEXT);
        } else if (res.comp_type == MeasureResult::COMP_CAPACITOR) {
          char val_str[16];
          const char *u_str = "uF";
          if (res.val_primary >= 1.0e-6f) {
            snprintf(val_str, sizeof(val_str), "%.2f", res.val_primary * 1.0e6f);
            u_str = "uF";
          } else if (res.val_primary >= 1.0e-9f) {
            snprintf(val_str, sizeof(val_str), "%.2f", res.val_primary * 1.0e9f);
            u_str = "nF";
          } else {
            snprintf(val_str, sizeof(val_str), "%.0f", res.val_primary * 1.0e12f);
            u_str = "pF";
          }
          tft_draw_value_unit_gfx(cv, 120, 96, val_str, u_str, ui_get_val_color(ci, CLR_CYAN), CLR_TEXT);
        } else if (res.comp_type == MeasureResult::COMP_DIODE) {
          char val_str[16];
          snprintf(val_str, sizeof(val_str), "%.3f", res.val_primary);
          tft_draw_value_unit_gfx(cv, 120, 96, val_str, "V", ui_get_val_color(ci, CLR_PINK), CLR_TEXT);
        } else {
          tft_draw_fit_text(cv, 120, 96, big_txt, 24, true, 200, big_col, 0);
        }

        // Chữ trạng thái / chưa có linh kiện đưa xuống DƯỚI giá trị đo
        if (res.comp_type == MeasureResult::COMP_DIODE) {
          tft_draw_lbl_text(cv, 120, 134, res.info_detail, g_ui_cfg.sz_lbl, ui_get_lbl_color(ci, CLR_PINK));
        } else {
          tft_draw_lbl_text(cv, 120, 134, sub_lbl, g_ui_cfg.sz_lbl, sub_col);
        }

        // Ký hiệu linh kiện R / C / Diode / Thông mạch (y = 160)
        // Thứ tự chân chuẩn thực tế: Trái = 2 (Que Đen COM), Phải = 1 (Que Đỏ)
        if (res.comp_type == MeasureResult::COMP_RESISTOR) {
          int16_t rx = 120, ry = 170;
          cv->drawFastHLine(rx - 38, ry, 14, CLR_GOLD);
          cv->drawLine(rx - 24, ry, rx - 20, ry - 7, CLR_GOLD);
          cv->drawLine(rx - 20, ry - 7, rx - 12, ry + 7, CLR_GOLD);
          cv->drawLine(rx - 12, ry + 7, rx - 4, ry - 7, CLR_GOLD);
          cv->drawLine(rx - 4, ry - 7, rx + 4, ry + 7, CLR_GOLD);
          cv->drawLine(rx + 4, ry + 7, rx + 12, ry - 7, CLR_GOLD);
          cv->drawLine(rx + 12, ry - 7, rx + 20, ry + 7, CLR_GOLD);
          cv->drawLine(rx + 20, ry + 7, rx + 24, ry, CLR_GOLD);
          cv->drawFastHLine(rx + 24, ry, 14, CLR_GOLD);
          tft_draw_text_gfx(cv, rx - 50, ry, "1", ui_get_font_9b(g_ui_cfg.font_style), CLR_SKY);
          tft_draw_text_gfx(cv, rx + 50, ry, "2", ui_get_font_9b(g_ui_cfg.font_style), CLR_GOLD);
        } else if (res.comp_type == MeasureResult::COMP_CAPACITOR) {
          int16_t cx = 120, cy = 170;
          cv->drawFastHLine(cx - 36, cy, 30, CLR_CYAN);
          cv->drawFastVLine(cx - 6, cy - 12, 24, CLR_CYAN);
          cv->drawFastVLine(cx - 5, cy - 12, 24, CLR_CYAN);
          cv->drawFastVLine(cx + 5, cy - 12, 24, CLR_CYAN);
          cv->drawFastVLine(cx + 6, cy - 12, 24, CLR_CYAN);
          cv->drawFastHLine(cx + 6, cy, 30, CLR_CYAN);
          tft_draw_text_gfx(cv, cx - 50, cy, "1", ui_get_font_9b(g_ui_cfg.font_style), CLR_SKY);
          tft_draw_text_gfx(cv, cx + 50, cy, "2", ui_get_font_9b(g_ui_cfg.font_style), CLR_GOLD);
        } else if (res.comp_type == MeasureResult::COMP_DIODE) {
          int16_t dx = 120, dy = 170;
          // Trái = 1 (que ĐEN COM), Phải = 2 (que ĐỎ)
          // rev = true (A:1(DEN) -> K:2(DO)): Anode bên trái (1), Cathode bên phải (2) -> mũi tên SANG PHẢI |>
          // rev = false (A:2(DO) -> K:1(DEN)): Anode bên phải (2), Cathode bên trái (1) -> mũi tên SANG TRÁI <|
          bool rev = (strstr(res.info_detail, "A:1(DEN)") != nullptr);
          cv->drawFastHLine(dx - 36, dy, 24, CLR_PINK);
          cv->drawFastHLine(dx + 12, dy, 24, CLR_PINK);
          if (rev) {
            cv->fillTriangle(dx - 12, dy - 10, dx - 12, dy + 10, dx + 10, dy, CLR_PINK);
            cv->drawFastVLine(dx + 10, dy - 11, 22, CLR_TEXT);
            cv->drawFastVLine(dx + 11, dy - 11, 22, CLR_TEXT);
            tft_draw_text_gfx(cv, dx - 52, dy, "1A", ui_get_font_9b(g_ui_cfg.font_style), CLR_SKY);
            tft_draw_text_gfx(cv, dx + 52, dy, "2K", ui_get_font_9b(g_ui_cfg.font_style), CLR_GOLD);
          } else {
            cv->fillTriangle(dx + 12, dy - 10, dx + 12, dy + 10, dx - 10, dy, CLR_PINK);
            cv->drawFastVLine(dx - 11, dy - 11, 22, CLR_TEXT);
            cv->drawFastVLine(dx - 10, dy - 11, 22, CLR_TEXT);
            tft_draw_text_gfx(cv, dx - 52, dy, "1K", ui_get_font_9b(g_ui_cfg.font_style), CLR_SKY);
            tft_draw_text_gfx(cv, dx + 52, dy, "2A", ui_get_font_9b(g_ui_cfg.font_style), CLR_GOLD);
          }
        } else if (res.comp_type == MeasureResult::COMP_CONTINUITY) {
          int16_t sx = 120, sy = 170;
          cv->fillRect(sx - 18, sy - 4, 7, 8, CLR_ORANGE);
          cv->fillTriangle(sx - 11, sy - 4, sx - 11, sy + 4, sx - 2, sy - 10, CLR_ORANGE);
          cv->fillTriangle(sx - 11, sy - 4, sx - 11, sy + 4, sx - 2, sy + 10, CLR_ORANGE);
          cv->drawFastVLine(sx + 4, sy - 5, 10, CLR_AMBER);
          cv->drawFastVLine(sx + 9, sy - 8, 16, CLR_AMBER);
          cv->drawFastVLine(sx + 14, sy - 11, 22, CLR_RED);
        }
        break;
      }

      case STATE_INDUCTOR: {
        bool l_ok = (res.comp_type == MeasureResult::COMP_INDUCTOR);
        bool l_short = (!l_ok && strstr(res.info_detail, "NGAN") != nullptr);
        uint16_t l_vcol = ui_get_val_color(2, accent);
        uint16_t l_lcol = ui_get_lbl_color(2, CLR_SKY);
        if (l_ok) {
          char val_str[16];
          const char *u_str = "uH";
          if (res.val_primary >= 1.0e-3f) {
            snprintf(val_str, sizeof(val_str), "%.2f", res.val_primary * 1.0e3f);
            u_str = "mH";
          } else {
            snprintf(val_str, sizeof(val_str), "%.1f", res.val_primary * 1.0e6f);
            u_str = "uH";
          }
          tft_draw_value_unit_gfx(cv, 120, 96, val_str, u_str, l_vcol, CLR_TEXT);
          snprintf(buf, sizeof(buf), "f = %.2f kHz", g_last_f_l / 1000.0f);
          tft_draw_lbl_text(cv, 120, 134, buf, g_ui_cfg.sz_lbl, l_lcol);
        } else if (l_short) {
          tft_draw_text_gfx(cv, 120, 96, is_en ? "SHORT" : "NGAN MACH", ui_get_font_18(g_ui_cfg.font_style), CLR_RED);
          tft_draw_lbl_text(cv, 120, 134, is_en ? "CHECK L1 - L2" : "KIEM TRA L1 - L2", g_ui_cfg.sz_lbl, CLR_RED);
        } else {
          tft_draw_text_gfx(cv, 120, 96, TR("HO MACH", "OPEN"), ui_get_font_24(g_ui_cfg.font_style), CLR_MUTED);
          tft_draw_lbl_text(cv, 120, 134, is_en ? "PORT: L1 - L2" : "CONG DO: L1 - L2", g_ui_cfg.sz_lbl, ui_get_lbl_color(2, accent));
        }
        // Ký hiệu cuộn cảm 4 vòng dây (dùng màu Soft Pastel Sky Blue, không dùng màu cam)
        int16_t lx = 120, ly = 170;
        cv->drawFastHLine(lx - 42, ly, 12, accent);
        for (int8_t k = 0; k < 4; k++) {
          int16_t cx_arc = lx - 24 + k * 14;
          cv->drawCircleHelper(cx_arc, ly, 7, 1, accent);
          cv->drawCircleHelper(cx_arc, ly, 7, 2, accent);
        }
        cv->drawFastHLine(lx + 25, ly, 15, accent);
        tft_draw_text_gfx(cv, lx - 56, ly, "1", ui_get_font_9b(g_ui_cfg.font_style), CLR_SKY);
        tft_draw_text_gfx(cv, lx + 56, ly, "2", ui_get_font_9b(g_ui_cfg.font_style), CLR_GOLD);
        break;
      }

      case STATE_OSCILLOSCOPE: {
        // v6.2: khung sóng to hơn (196x120, 6 ô dọc x 20px), các nút phía dưới nhỏ lại; Vpp/Hz nằm trong khung
        const int16_t gx = 22, gy = 49, gw = SCOPE_DISPLAY_WIDTH, gh = SCOPE_H;
        cv->fillRoundRect(gx, gy, gw, gh, 4, CLR_CARD);
        for (int16_t i = 1; i < 4; i++) cv->drawFastVLine(gx + i * (gw / 4), gy + 2, gh - 4, CLR_GRID);
        for (int16_t i = 1; i < 6; i++) cv->drawFastHLine(gx + 2, gy + i * 20, gw - 4, (i == 3) ? CLR_MUTED : CLR_GRID);
        // Vạch chia nhỏ trên trục giữa (5 vạch/ô) như máy sóng thật
        for (int16_t i = 1; i < 30; i++) {
          if (i % 5 == 0) continue;
          cv->drawFastHLine(gx + gw / 2 - 2, gy + i * 4, 5, CLR_MUTED);
        }
        for (int16_t i = 1; i < 20; i++) {
          if (i % 5 == 0) continue;
          cv->drawFastVLine(gx + (i * gw) / 20, gy + gh / 2 - 2, 5, CLR_MUTED);
        }
        uint8_t v_idx = (res.scope_volt_idx < VOLT_DIV_N) ? res.scope_volt_idx : 0;
        uint8_t t_idx = (res.timebase_idx < 7) ? res.timebase_idx : 0;
        const int16_t y_max = gy + gh - 3;
        const int16_t zy = res.scope_zero_y;
        const bool zero_in = (zy >= 2 && zy <= gh - 3);
        if (zero_in) {
          if (zy != gh / 2) for (int16_t x = gx + 2; x < gx + gw - 2; x += 6) cv->drawFastHLine(x, gy + zy, 3, CLR_TEXT);
          // Mũi tên đánh dấu mức 0V (GND) ở mép trái, như máy sóng thật
          cv->fillTriangle(gx + 1, gy + zy - 4, gx + 1, gy + zy + 4, gx + 8, gy + zy, CLR_TEXT);
        }
        for (uint8_t x = 0; x < SCOPE_DISPLAY_WIDTH - 1; x++) {
          int16_t y1 = constrain(gy + res.wave_data[x], gy + 1, y_max);
          int16_t y2 = constrain(gy + res.wave_data[x + 1], gy + 1, y_max);
          cv->drawLine(gx + x, y1, gx + x + 1, y2, CLR_GOLD);
          cv->drawLine(gx + x, y1 + 1, gx + x + 1, y2 + 1, CLR_GOLD);
        }
        cv->drawRoundRect(gx, gy, gw, gh, 4, g_theme.grid);

        // Chữ trong khung: trên-trái V/div thực (kể cả AUTO), trên-phải tần số; dưới-trái Vpp, dưới-phải điện áp TB
        char vd[10];
        fmt_vdiv(vd, sizeof(vd), res.scope_vdiv_val > 0.0f ? res.scope_vdiv_val : 1.0f);
        snprintf(buf, sizeof(buf), "%s/d", vd);
        tft_draw_tiny(cv, gx + 12, gy + 9, buf, CLR_SKY, -1);
        if (res.scope_freq >= 1000.0f) snprintf(buf, sizeof(buf), "%.2fkHz", res.scope_freq / 1000.0f);
        else                           snprintf(buf, sizeof(buf), "%.0fHz", res.scope_freq);
        tft_draw_tiny(cv, gx + gw - 5, gy + 9, buf, CLR_LIME, 1);
        if (res.scope_vpp < 10.0f) snprintf(buf, sizeof(buf), "Vpp %.2f", res.scope_vpp);
        else                       snprintf(buf, sizeof(buf), "Vpp %.1f", res.scope_vpp);
        tft_draw_tiny(cv, gx + 12, gy + gh - 9, buf, CLR_CYAN, -1);
        snprintf(buf, sizeof(buf), "TB %.2fV", res.scope_mean);
        tft_draw_tiny(cv, gx + gw - 5, gy + gh - 9, buf, CLR_TEXT, 1);
        if (!zero_in) {
          tft_draw_tiny(cv, gx + 12, (zy < 2) ? gy + 24 : gy + gh - 24, (zy < 2) ? "0V ^" : "0V v", CLR_MUTED, -1);
        }

        // Hàng nút: V/div, T/div, POS, CAL (nhỏ gọn)
        char vlbl[12], plbl[8];
        snprintf(vlbl, sizeof(vlbl), "%s", VOLT_DIV_LABELS[v_idx]);
        if (res.scope_pos != 0) snprintf(plbl, sizeof(plbl), "%+.1f", (float)res.scope_pos * 0.25f);
        else                    snprintf(plbl, sizeof(plbl), "POS");
        const int16_t   bx[4]    = { 30, 80, 130, 168 };
        const int16_t   bw4[4]   = { 47, 47, 35, 40 };
        const uint8_t   bmode[4] = { 1, 0, 4, 3 };
        const uint16_t  bcol[4]  = { CLR_SKY, CLR_AMBER, CLR_PURPLE, CLR_GREEN };
        const char     *btxt[4]  = { vlbl, TIME_DIV_LABELS[t_idx], plbl, "CAL" };
        for (uint8_t k = 0; k < 4; k++) {
          bool act = (res.scope_adj_mode == bmode[k]);
          if (act) cv->fillRoundRect(bx[k], 177, bw4[k], 19, 5, g_sch_light ? bcol[k] : g_sch.pill);
          else     cv->drawRoundRect(bx[k], 177, bw4[k], 19, 5, bcol[k]);
          tft_draw_tiny(cv, bx[k] + bw4[k] / 2, 187, btxt[k], act ? 0xFFFF : bcol[k], 0);
        }

        if (res.scope_hold) {
          tft_draw_pill(cv, 120, 62, "HOLD", CLR_RED, 0xFFFF, 18, 100);
        }
        break;
      }

      case STATE_BJT: {
        bool is_no_part = (res.semi_result[0] == 'N' && res.semi_result[1] == 'O');
        uint16_t sym_col = CLR_MUTED;
        if (!is_no_part) {
          if (res.semi_is_fet) sym_col = res.semi_is_ptype ? CLR_PINK : CLR_LIME;
          else                 sym_col = res.semi_is_ptype ? CLR_ORANGE : CLR_CYAN;
        }
        const bool has_symbol = (res.semi_kind == SEMI_BJT || res.semi_kind == SEMI_MOS || res.semi_kind == SEMI_IGBT ||
                                 res.semi_kind == SEMI_JFET || res.semi_kind == SEMI_MOS_UNK);
        if (!is_no_part && !has_symbol) {
          uint16_t kc = (res.semi_kind == SEMI_SCR || res.semi_kind == SEMI_TRIAC) ? CLR_PINK
                      : (res.semi_kind == SEMI_DIODE) ? CLR_LIME : CLR_GOLD;
          sym_col = kc;
          tft_draw_fit_text(cv, 120, 88,  res.semi_result, 18, true, 200, kc, 0);
          tft_draw_fit_text(cv, 120, 128, res.semi_info,   12, false, 206, CLR_TEXT, 0);
          tft_draw_fit_text(cv, 84,  162, "1", 12, true, 30, CLR_SKY, 0);
          tft_draw_fit_text(cv, 120, 162, "2", 12, true, 30, CLR_GOLD, 0);
          tft_draw_fit_text(cv, 156, 162, "3", 12, true, 30, CLR_GREEN, 0);
          break;
        }
        // Không vẽ viền chữ nhật bao ngoài, để biểu tượng nổi trên nền đen
        if (is_no_part) {
          tft_draw_text_gfx(cv, 120, 92, is_en ? "NO COMPONENT" : "KHONG CO LK", &FreeSansBold9pt7b, CLR_MUTED);
          tft_draw_fit_text(cv, 84,  143, "1", 12, true, 30, CLR_SKY, 0);
          tft_draw_fit_text(cv, 120, 143, "2", 12, true, 30, CLR_GOLD, 0);
          tft_draw_fit_text(cv, 156, 143, "3", 12, true, 30, CLR_GREEN, 0);
        } else {
          int16_t ox = 120, oy = 88; // tâm ký hiệu (v6.5: đẩy lên trên chữ)
          const uint16_t col_b = CLR_GOLD, col_c = CLR_SKY, col_e = CLR_GREEN;
          if (res.semi_is_fet) {
            // v6.3: ký hiệu đầy đủ: MOSFET (kênh 3 đoạn, mũi tên, diode thân), JFET (kênh liền, mũi tên gate), IGBT
            const bool igbt = (res.semi_kind == SEMI_IGBT), jfet = (res.semi_kind == SEMI_JFET);
            ui_draw_fet_symbol(cv, ox - 4, oy, igbt ? 2 : (jfet ? 1 : 0), res.semi_is_ptype, sym_col);
            char pin_d[4]; snprintf(pin_d, 4, "%c%d", igbt ? 'C' : 'D', DISP_PIN(res.semi_pin_c));
            tft_draw_fit_text(cv, ox + 14, oy - 28, pin_d, 9, true, 40, col_c, -1);
            char pin_s[4]; snprintf(pin_s, 4, "%c%d", igbt ? 'E' : 'S', DISP_PIN(res.semi_pin_e));
            tft_draw_fit_text(cv, ox + 14, oy + 28, pin_s, 9, true, 40, col_e, -1);
            char pin_g[4]; snprintf(pin_g, 4, "G%d", DISP_PIN(res.semi_pin_b));
            tft_draw_fit_text(cv, ox - 34, oy, pin_g, 9, true, 40, col_b, 1);
          } else {
            cv->drawCircle(ox + 2, oy, 28, CLR_GRID);
            cv->drawFastVLine(ox - 6, oy - 22, 44, sym_col);
            cv->drawFastHLine(ox - 20, oy, 14, sym_col);
            if (!res.semi_is_ptype) {
              cv->drawLine(ox - 6, oy - 10, ox + 16, oy - 24, sym_col);
              cv->drawLine(ox - 6, oy + 10, ox + 16, oy + 24, sym_col);
              cv->fillTriangle(ox + 12, oy + 22, ox + 20, oy + 24, ox + 16, oy + 16, sym_col);
            } else {
              cv->drawLine(ox - 6, oy - 10, ox + 16, oy - 24, sym_col);
              cv->drawLine(ox - 6, oy + 10, ox + 16, oy + 24, sym_col);
              cv->fillTriangle(ox - 2, oy + 8, ox + 6, oy + 10, ox + 2, oy + 16, sym_col);
            }
            char pb[4], pc[4], pe[4];
            snprintf(pb, 4, "B%d", DISP_PIN(res.semi_pin_b));
            snprintf(pc, 4, "C%d", DISP_PIN(res.semi_pin_c));
            snprintf(pe, 4, "E%d", DISP_PIN(res.semi_pin_e));
            tft_draw_fit_text(cv, ox - 24, oy,      pb, 9, true, 40, col_b, 1);
            tft_draw_fit_text(cv, ox + 28, oy - 21, pc, 9, true, 40, col_c, -1);
            tft_draw_fit_text(cv, ox + 28, oy + 23, pe, 9, true, 40, col_e, -1);
          }
          tft_draw_fit_text(cv, 120, 150, res.semi_result, 12, true, 200, sym_col, 0);
          tft_draw_fit_text(cv, 120, 172, res.semi_info, 9, false, 200, CLR_TEXT, 0);
        }
        break;
      }

      case STATE_TEMPERATURE:
        if (res.temp_open_circuit) {
          tft_draw_text_gfx(cv, 120, 98, TR("HO MACH TC", "OPEN TC"), ui_get_font_18(g_ui_cfg.font_style), CLR_RED);
        } else {
          float tc = res.temperature_c;
          uint16_t tcol = (tc < 30.0f) ? CLR_SKY : (tc < 60.0f) ? CLR_GREEN : (tc < 100.0f) ? CLR_AMBER : (tc < 200.0f) ? CLR_ORANGE : CLR_RED;
          uint16_t tval_col = ui_get_val_color(5, tcol);
          uint16_t tlbl_col = ui_get_lbl_color(5, CLR_MUTED);
          float t_disp = res.is_fahrenheit ? (tc * 1.8f + 32.0f) : tc;
          snprintf(buf, sizeof(buf), "%.1f", t_disp);
          tft_draw_value_unit_gfx(cv, 120, 98, buf, res.is_fahrenheit ? "oF" : "oC", tval_col, tlbl_col);

          tft_draw_lbl_text(cv, 120, 150, is_en ? "K-TYPE MAX6675" : "TC-K  MAX6675", g_ui_cfg.sz_lbl, tlbl_col);
          // Thanh nhiệt 0..400C
          cv->fillRoundRect(36, 168, 168, 6, 3, RGB565(15, 20, 25));
          cv->drawRoundRect(36, 168, 168, 6, 3, CLR_GRID);
          int16_t tw = (int16_t)(164.0f * constrain(tc / 400.0f, 0.0f, 1.0f));
          if (tw > 3) cv->fillRoundRect(38, 169, tw, 4, 1, tval_col);
        }
        break;
    }

    // 4. Thanh cảnh báo / tiến trình giữ nút (hiện từ 0.5s, tự chuyển tại 1.5s) / trạng thái dưới
    uint32_t hold_ms = g_btn_hold_ms;
    if (hold_ms >= 500) {
      cv->fillRoundRect(40, 195, 160, 19, 9, CLR_CARD);
      int16_t pw = (int16_t)(160.0f * constrain((float)(hold_ms - 500) / 1000.0f, 0.0f, 1.0f));
      if (pw > 0) cv->fillRoundRect(40, 195, pw, 19, 9, accent);
      // Chữ viền tối để đọc được cả khi thanh tiến trình chạy qua
      const char *ht = is_en ? "HOLD: MODE" : "GIU: DOI MODE";
      tft_draw_fit_text(cv, 121, 205, ht, 9, true, 150, 0x0000, 0);
      tft_draw_fit_text(cv, 120, 204, ht, 9, true, 150, 0xFFFF, 0);
    } else if (res.relay_blocked_hv || res.has_voltage_hazard) {
      if ((millis() / 250) % 2) {
        tft_draw_pill(cv, 120, 204, is_en ? "! HAZARD !" : "! CO DIEN AP !", CLR_RED, 0xFFFF, 19, 170);
      }
    } else if (res.is_hold) {
      tft_draw_pill(cv, 120, 204, "HOLD", RGB565(176, 112, 0), 0xFFFF, 19, 120);
    } else if (res.is_rel_zero) {
      tft_draw_pill(cv, 120, 204, TR("TUONG DOI 0", "REL ZERO"), g_sch.pill, 0xFFFF, 19, 150);
    } else {
      tft_draw_lbl_text(cv, 120, 204, is_en ? "2x:Menu  3x:Off" : "2x:Menu  3x:Tat", g_ui_cfg.sz_sub, ui_get_sub_color(m_idx, CLR_MUTED));
    }

    // 7 chấm chỉ báo trang ở đáy (y = 220)
    for (uint8_t m = 0; m < MODE_N; m++) {
      int16_t dx = 84 + m * 12;
      if (m == mode_pos(res.state)) cv->fillCircle(dx, 220, 4, accent);
      else                         cv->fillCircle(dx, 220, 2, CLR_GRID);
    }

    tft_push_canvas(cv);
  }
}

// ============================================================================
// 10. SERIAL CLI HIỆU CHUẨN TÁCH RIÊNG TỪNG DẢI (SỬA LỖI #9)
// ============================================================================
void process_serial_cli() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd.equalsIgnoreCase("LOG:OFF")) {
    g_serial_log_enabled = false;
    Serial.println("OK: SERIAL_LOG_OFF");
  } else if (cmd.equalsIgnoreCase("LOG:ON")) {
    g_serial_log_enabled = true;
    Serial.println("OK: SERIAL_LOG_ON");
  } else if (cmd.startsWith("THEME:")) {
    // THEME:0..7 - doi bo giao dien ngay, khong can nap lai
    int n = cmd.substring(6).toInt();
    if (n >= 0 && n <= 7) {
      g_ui_cfg.preset = (uint8_t)n;
      ui_apply_preset((uint8_t)n);
      ui_cfg_save_nvs();
      Serial.printf("OK: THEME=%d\n", n);
    } else Serial.println("ERR: THEME 0..7");
  } else if (cmd.equalsIgnoreCase("THEME?")) {
    Serial.printf("THEME=%u\n", g_ui_cfg.preset);
  } else if (cmd.equalsIgnoreCase("READ") || cmd.equalsIgnoreCase("HELP")) {
    Serial.printf("RAW V=%.3fV | R(d%d)=%.2f | C(d%d)=%.3enF | L=%.3euH\n",
                  g_last_raw_volt, g_last_r_range, g_last_raw_r, g_last_c_range, g_last_raw_c * 1e9f, g_last_raw_l * 1e6f);
    Serial.printf("CAL V: z=%.3f g=%.4f | R_ser=%.1f gL=%.3f gM=%.3f gH=%.3f | C: pF=%.1f gS=%.3f gL=%.3f | L: g=%.3f str=%.2fuH\n",
                  calib.volt_zero_raw, calib.volt_gain, calib.r_probe_series, calib.r_gain_low, calib.r_gain_mid, calib.r_gain_high,
                  calib.c_par_rc * 1e12f, calib.c_gain_small, calib.c_gain_large, calib.l_gain, calib.l_stray * 1e6f);
    Serial.printf("CAL C mid=%.3f | V points:", calib.c_gain_mid);
    for (uint8_t i = 0; i < VCAL_N; i++) if (calib.vpt[i].ref != 0.0f) Serial.printf(" [%u] %.2fV@%.1fmV", i + 1, calib.vpt[i].ref, calib.vpt[i].mv);
    Serial.println();
    Serial.printf("CAL SCOPE: zero=%.2fmV gain=%.4f fs_corr=%.5f | f_L=%.1fHz\n",
                  calib.scope_zero_mv, calib.scope_gain, calib.scope_fs_corr, g_last_f_l);
    Serial.println("LENH: DIAG, BJT:DBG, CAL:ZERO, CAL:VOLT=<V>, CAL:R=<Ohm>, CAL:C=<F>, CAL:L=<H>, CAL:SCOPE[=<Vpp>], CAL:SCOPE:RESET, CAL:RESET");
  } else if (cmd.equalsIgnoreCase("CAL:ZERO")) {
    if (is_relay_on) {
      // Đang ở RLCD -> đo nối tắt 2 que để lấy tổng trở dây + trở bảo vệ nối tiếp!
      calib.r_probe_series = g_last_r_total;
      calib_save_nvs();
      Serial.printf("OK: R_PROBE_SERIES=%.2f\n", calib.r_probe_series);
    } else {
      // Lưu độ lệch mV tại mốc 0V (tính theo mV thực tế tại ADC - VOLT_VREF_MV)
      calib.volt_zero_raw = (float)g_last_raw_mv - VOLT_VREF_MV;
      calib_save_nvs();
      Serial.printf("OK: VOLT_ZERO_SAVED (delta=%.2f mV)\n", calib.volt_zero_raw);
    }
  } else if (cmd.startsWith("CAL:VOLT=")) {
    float real_v = cmd.substring(9).toFloat();
    // Thêm / sửa một điểm calib: ô đã lưu gần giá trị này (< 1.5V), không có thì ô trống đầu tiên
    int slot = -1;
    for (uint8_t i = 0; i < VCAL_N; i++) if (calib.vpt[i].ref != 0.0f && fabsf(calib.vpt[i].ref - real_v) < 1.5f) { slot = i; break; }
    for (uint8_t i = 0; i < VCAL_N && slot < 0; i++) if (calib.vpt[i].ref == 0.0f) slot = i;
    if (slot >= 0 && volt_cal_set((uint8_t)slot, g_last_volt_mv, real_v)) {
      calib_save_nvs();
      g_reset_filters_req = true;
      Serial.printf("OK: VOLT_POINT_%d_SAVED (%.2fV)\n", slot + 1, real_v);
    } else Serial.println("ERR: INVALID_VOLT (hoac da du 5 diem)");
  } else if (cmd.startsWith("CAL:R=")) {
    float real_r = cmd.substring(6).toFloat();
    if (real_r > 1.0f && g_last_r_total > 1.0f) {
      float factor = (real_r + calib.r_probe_series) / g_last_r_total;
      if (g_last_r_range == 0)      calib.r_gain_low  *= factor;
      else if (g_last_r_range == 1) calib.r_gain_mid  *= factor;
      else                          calib.r_gain_high *= factor;
      calib_save_nvs();
      Serial.printf("OK: R_GAIN_D%d_SAVED\n", g_last_r_range);
    } else Serial.println("ERR: INVALID_R");
  } else if (cmd.startsWith("CAL:C=")) {
    float real_c = cmd.substring(6).toFloat();
    if (real_c > 50.0e-12f && g_last_raw_c > 0.0f) {
      if (g_last_c_range == 0)      calib.c_gain_small = (real_c + calib.c_par_rc) / g_last_raw_c;
      else if (g_last_c_range == 1) calib.c_gain_mid   = real_c / g_last_raw_c;
      else if (g_last_c_range == 3) calib.c_gain_22k   = real_c / g_last_raw_c;
      else                          calib.c_gain_large = real_c / g_last_raw_c;
      calib_save_nvs();
      Serial.println("OK: C_GAIN_SAVED");
    } else Serial.println("ERR: INVALID_C");
  } else if (cmd.startsWith("CAL:L=")) {
    float real_l = cmd.substring(6).toFloat();
    if (real_l > 1.0e-6f && g_last_raw_l > 0.0f) {
      calib.l_gain = (real_l + calib.l_stray) / g_last_raw_l;
      calib_save_nvs();
      Serial.println("OK: L_GAIN_SAVED");
    } else Serial.println("ERR: INVALID_L");
  } else if (cmd.equalsIgnoreCase("CAL:SCOPE:RESET")) {
    calib.scope_zero_mv = VOLT_ZERO_DEFAULT_MV;
    calib.scope_gain    = 1.000f;
    calib.scope_fs_corr = 1.000f;
    calib_save_nvs();
    Serial.println("OK: SCOPE_CAL_RESET");
  } else if (cmd.startsWith("CAL:SCOPE")) {
    // Vào chế độ SCOPE, Q1 -> pad CAL, Q2 -> GND rồi gửi CAL:SCOPE (mặc định 3.30Vpp) hoặc CAL:SCOPE=3.28
    float ref = SCOPE_CAL_REF_VPP_DEF;
    int eq = cmd.indexOf('=');
    if (eq > 0) ref = cmd.substring(eq + 1).toFloat();
    if (ref < 3.00f || ref > 3.40f) {
      Serial.println("ERR: REF_VPP phai trong 3.00..3.40");
    } else if ((millis() - g_scope_last_ms) > 1500 || !scope_cal_apply(ref)) {
      Serial.println("ERR: Vao che do SCOPE, noi Q1->pad CAL, Q2->GND roi thu lai");
    } else {
      calib_save_nvs();
      Serial.printf("OK: SCOPE zero=%.2fmV gain=%.4f fs_corr=%.5f (ref %.2fVpp)\n",
                    calib.scope_zero_mv, calib.scope_gain, calib.scope_fs_corr, ref);
    }
  } else if (cmd.equalsIgnoreCase("DIAG")) {
    g_diag_request = true; // Task_Measure (chủ sở hữu phần cứng) sẽ chạy và in kết quả
    Serial.println("OK: DIAG_REQUEST");
  } else if (cmd.equalsIgnoreCase("BJT:DBG")) {
    g_dbg_bjt = !g_dbg_bjt;
    Serial.printf("OK: BJT_DBG=%d\n", (int)g_dbg_bjt);
  } else if (cmd.equalsIgnoreCase("CAL:RESET")) {
    calib_load_defaults();
    calib_save_nvs();
    Serial.println("OK: RESET");
  } else {
    Serial.println("ERR: UNKNOWN_CMD");
  }
}

// ============================================================================
// 11. SETUP & LOOP
// ============================================================================
void setup() {
  // Nhả khóa chân Deep Sleep nếu vừa thức dậy
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)PIN_BUZZER);
  gpio_hold_dis((gpio_num_t)PIN_RELAY_RLCD);
  gpio_hold_dis((gpio_num_t)PIN_RELAY_LC);
  gpio_hold_dis((gpio_num_t)PIN_JOG_CENTER);

  Serial.begin(115200);
  unsigned long t_ser_wait = millis();
  while (!Serial && (millis() - t_ser_wait < 1500)) { delay(10); }
  Serial.printf("\n=== VOM-S3 v6.1 BOOTED (ResetReason=%d) ===\n", (int)esp_reset_reason());
  Serial.println("Lenh Serial: READ, DIAG, LOG:ON, LOG:OFF, CAL:ZERO, CAL:VOLT=<V>, CAL:R=<Ohm>, CAL:SCOPE, CAL:RESET");

  q_measure_result = xQueueCreate(1, sizeof(MeasureResult));
  q_input_cmd      = xQueueCreate(8, sizeof(InputCmdType));

  // Khởi tạo điều khiển Relay K1 và K2 (luôn ngắt LOW khi khởi động)
  pinMode(PIN_RELAY_RLCD, OUTPUT); digitalWrite(PIN_RELAY_RLCD, LOW);
  pinMode(PIN_RELAY_LC,   OUTPUT); digitalWrite(PIN_RELAY_LC,   LOW);

  // Khởi tạo Còi chíp Buzzer (GP17)
  pinMode(PIN_BUZZER, OUTPUT);     digitalWrite(PIN_BUZZER, LOW);
  ledcAttach(PIN_BUZZER, BUZZER_FREQ_CONT, BUZZER_LEDC_RES);
  ledcWrite(PIN_BUZZER, 0); // Tắt còi khi khởi động (duty=0)

  // Màn hình 7 chân không dùng chân BLK (GP18 đã chuyển sang PIN_JOG_CENTER)

  // Khởi tạo Chân CAL PWM (GP21)
  pinMode(PIN_CAL_PWM, OUTPUT);    digitalWrite(PIN_CAL_PWM, LOW);

  // Khởi tạo Giao tiếp Chờ sẵn cho Cảm biến Nhiệt độ MAX6675 (SPI)
  pinMode(PIN_MAX_CS,  OUTPUT);    digitalWrite(PIN_MAX_CS, HIGH);
  // GP38/GP39 (SCK/SO) để INPUT: dùng chung trở 22k, chỉ lái trong read_max6675()

  // Cấu hình phím Jog Switch
  pinMode(PIN_JOG_CENTER, INPUT_PULLUP);
  pinMode(PIN_JOG_DOWN,   INPUT_PULLUP);
  pinMode(PIN_JOG_UP,     INPUT_PULLUP);

  que_do_set_all_hiz();
  calib_read_nvs();
  settings_read_nvs();
  ui_cfg_read_nvs();
  menu_cfg_read_nvs();
  init_adc_cali_once();
  g_last_activity_time = millis();

  delay(50); // Chờ nguồn 3V3 và GC9A01 ổn định sau khi bật máy
  tftSPI.begin(PIN_TFT_SCL, -1, PIN_TFT_SDA, PIN_TFT_CS);
  tft.begin(27000000); // 27MHz ổn định trên dây nối đồng thời vẫn mượt
  tft.setRotation(0);
  tft_canvas = new GFXcanvas16(240, 240);
  if (tft_canvas) {
    tft_canvas->setTextWrap(false);
    ui_menu_colors();
    ui_menu_bg(tft_canvas, 0, 240);
    tft_canvas->drawCircle(120, 120, 119, g_mc.hl);
    tft_canvas->drawCircle(120, 120, 118, g_mc.edge);
    ui_mtext(tft_canvas, 120, 58, "VOM-S3", 18, true, 170, g_mc.text);
    ui_raised(tft_canvas, 86, 78, 68, 24, 12, g_mc.hl, 0xFFFF, 4);
    ui_mtext(tft_canvas, 120, 90, "v6.3", 9, true, 60, g_mc.sel_text);
    ui_mtext(tft_canvas, 120, 124, "R  C  L  Diode  BJT", 9, true, 200, g_mc.title);
    ui_mtext(tft_canvas, 120, 147, "Scope +-50V", 9, false, 190, g_mc.text);
    ui_mtext(tft_canvas, 120, 170, "MAX6675 Ready", 9, false, 180, g_mc.sub);
    {
      // Nếu lần chạy trước bị reset bất thường thì hiện lý do để dễ tìm lỗi
      const char *why = nullptr;
      switch (esp_reset_reason()) {
        case ESP_RST_PANIC:    why = "RESET: LOI PHAN MEM"; break;
        case ESP_RST_TASK_WDT:
        case ESP_RST_INT_WDT:
        case ESP_RST_WDT:      why = "RESET: WATCHDOG"; break;
        case ESP_RST_BROWNOUT: why = "RESET: SUT NGUON"; break;
        default: break;
      }
      ui_mtext(tft_canvas, 120, 193, why ? why : "Auto Relay K1/K2", 9, why != nullptr, 160, why ? g_mc.bad : g_mc.sub);
      if (why) vTaskDelay(pdMS_TO_TICKS(2500));
    }
    tft_push_canvas(tft_canvas);
  }
  vTaskDelay(pdMS_TO_TICKS(1200));

  xTaskCreatePinnedToCore(Task_Input,   "Task_Input",   4096, NULL, 2, &hTaskInput,   0);
  xTaskCreatePinnedToCore(Task_Display, "Task_Display", 12288, NULL, 1, &hTaskDisplay, 0);  // vẽ chữ phóng to + danh sách menu cần stack rộng
  xTaskCreatePinnedToCore(Task_Measure, "Task_Measure", 10240, NULL, 3, &hTaskMeasure, 1);
}

void loop() {
  process_serial_cli();

  static uint32_t last_log_ms = 0;
  if (g_serial_log_enabled && (millis() - last_log_ms >= 1000)) {
    last_log_ms = millis();
    MeasureResult snap;
    if (q_measure_result && xQueuePeek(q_measure_result, &snap, 0) == pdTRUE) {
      switch (snap.state) {
        case STATE_VOLTMETER:
          if (snap.volt_over_limit) Serial.println("[VOLT] OL");
          else Serial.printf("[VOLT] %.2f V\n", snap.voltage_dc);
          break;
        case STATE_RES:
          if (snap.comp_type == MeasureResult::COMP_RESISTOR)        Serial.printf("[R] %.2f Ohm\n", snap.val_primary);
          else if (snap.comp_type == MeasureResult::COMP_CONTINUITY) Serial.printf("[R] CONT %.2f Ohm\n", snap.val_primary);
          else                                                       Serial.printf("[R] %s\n", snap.info_detail);
          break;
        case STATE_CAPD:
          if (snap.comp_type == MeasureResult::COMP_CAPACITOR)       Serial.printf("[CD] C = %.3e F\n", snap.val_primary);
          else if (snap.comp_type == MeasureResult::COMP_DIODE)      Serial.printf("[CD] DIODE %.3f V\n", snap.val_primary);
          else                                                       Serial.printf("[CD] %s\n", snap.info_detail);
          break;
        case STATE_INDUCTOR:
          if (snap.comp_type == MeasureResult::COMP_INDUCTOR)
            Serial.printf("[L] %.2f uH\n", snap.val_primary * 1e6f);
          else
            Serial.printf("[L] %s (f=%.1fHz)\n", snap.info_detail[0] ? snap.info_detail : "OPEN", g_last_f_l);
          break;
        case STATE_BJT:
          Serial.printf("[BJT] %s %s\n", snap.semi_result[0] ? snap.semi_result : "NONE", snap.semi_info);
          break;
        case STATE_OSCILLOSCOPE:
          Serial.printf("[SCOPE] Vpp=%.2f V | F=%.1f Hz\n", snap.scope_vpp, snap.scope_freq);
          break;
        case STATE_TEMPERATURE:
          if (snap.temp_open_circuit) Serial.println("[TEMP] OPEN");
          else Serial.printf("[TEMP] %.1f C\n", snap.temperature_c);
          break;
      }
    }
  }
  vTaskDelay(pdMS_TO_TICKS(20));
}
