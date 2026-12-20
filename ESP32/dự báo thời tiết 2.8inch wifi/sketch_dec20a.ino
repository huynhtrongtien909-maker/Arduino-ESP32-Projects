/*
 * TRẠM THỜI TIẾT WI-FI ESP32-S3 - MÀN 2.8" TPM408-2.8 (CẢM ỨNG XPT2046)
 * Giao diện tối mô phỏng Google Thời tiết - Tiếng Việt
 * Khu vực: Xã Giao Long, Tỉnh Vĩnh Long, Việt Nam (10.3044 N, 106.4190 E)
 *
 * Cấu hình đã xác thực trên phần cứng thật:
 *   - SPI: 16 MHz (ổn định qua breadboard)
 *   - Hệ màu: RGB (rgb_order = true)
 *   - MADCTL (0x36): 0x40 (14 chân bên TRÁI) hoặc 0x80 (14 chân bên PHẢI)
 */

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>

// ===================== CẤU HÌNH WI-FI & VỊ TRÍ =====================
const char* WIFI_SSID = "Dai Ly Bia Tri Tin";
const char* WIFI_PASS = "tritin909";

// Tọa độ Xã Giao Long, Tỉnh Vĩnh Long (Vĩ độ / Kinh độ)
const float LOC_LAT = 10.3044f;
const float LOC_LON = 106.4190f;

// Chiều ngang 320x240 đã xác thực trên màn TPM408-2.8:
//   0x40 = hàng 14 chân cắm nằm bên TRÁI
//   0x80 = hàng 14 chân cắm nằm bên PHẢI
#define MADCTL_VAL 0x40

// ===================== CẤU HÌNH CHÂN (KHÔNG TRÙNG LẶP) =====================
// Nhóm hiển thị - SPI2_HOST
#define PIN_TFT_CS    10
#define PIN_TFT_RST   9
#define PIN_TFT_DC    8
#define PIN_TFT_MOSI  11
#define PIN_TFT_SCK   12
#define PIN_TFT_LED   4
#define PIN_TFT_MISO  13

// Nhóm cảm ứng XPT2046 - SPI3_HOST (tách riêng hoàn toàn)
#define PIN_TOUCH_CLK 15
#define PIN_TOUCH_CS  14
#define PIN_TOUCH_DIN 16
#define PIN_TOUCH_DO  17
#define PIN_TOUCH_IRQ 18  // Nếu module bị lỗi chân T_IRQ, đổi thành -1

// ===================== BẢNG MÀU GOOGLE THỜI TIẾT (DARK) =====================
#define COL_BG         ((uint32_t)0x1F1F1F)
#define COL_CARD       ((uint32_t)0x2D2E30)
#define COL_CARD_ACT   ((uint32_t)0x35373A)
#define COL_BORDER     ((uint32_t)0x4B4E52)
#define COL_TEXT       ((uint32_t)0xE8EAED)
#define COL_MUTED      ((uint32_t)0x9AA0A6)
#define COL_LINK       ((uint32_t)0x8AB4F8)
#define COL_YELLOW     ((uint32_t)0xFABB05)
#define COL_YELLOW_BG  ((uint32_t)0x4A3D16)
#define COL_BLUE       ((uint32_t)0x4C8DF6)
#define COL_BLUE_BG    ((uint32_t)0x27344E)
#define COL_GREEN      ((uint32_t)0x81C995)
#define COL_RED        ((uint32_t)0xF28B82)

// ===================== CẤU HÌNH LOVYANGFX =====================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;
  lgfx::Touch_XPT2046 _touch_instance;

public:
  LGFX(void) {
    // 1. Bus SPI2 cho màn hình (16 MHz ổn định trên breadboard)
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 16000000;
      cfg.freq_read   = 4000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_TFT_SCK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = PIN_TFT_MISO;
      cfg.pin_dc      = PIN_TFT_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    // 2. Panel TPM408-2.8 (240x320 native, ghi đè MADCTL 0x36 = 0x40/0x80)
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = PIN_TFT_CS;
      cfg.pin_rst          = PIN_TFT_RST;
      cfg.pin_busy         = -1;
      cfg.panel_width      = 240;
      cfg.panel_height     = 320;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = true;
      cfg.invert           = false;
      cfg.rgb_order        = true;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = false;
      _panel_instance.config(cfg);
    }

    // 3. Đèn nền PWM
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = PIN_TFT_LED;
      cfg.invert      = false;
      cfg.freq        = 12000;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }

    // 4. Cảm ứng XPT2046 trên SPI3 riêng biệt
    {
      auto cfg = _touch_instance.config();
      cfg.x_min           = 300;
      cfg.x_max           = 3900;
      cfg.y_min           = 300;
      cfg.y_max           = 3900;
      cfg.pin_int         = PIN_TOUCH_IRQ;
      cfg.bus_shared      = false;
      cfg.offset_rotation = 0;
      cfg.spi_host        = SPI3_HOST;
      cfg.freq            = 2500000;
      cfg.pin_sclk        = PIN_TOUCH_CLK;
      cfg.pin_mosi        = PIN_TOUCH_DIN;
      cfg.pin_miso        = PIN_TOUCH_DO;
      cfg.pin_cs          = PIN_TOUCH_CS;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }

    setPanel(&_panel_instance);
  }
};

LGFX lcd;
LGFX_Sprite spr(&lcd);
Preferences prefs;

// Font tiếng Việt có dấu UTF-8 từ thư viện U8g2
static const lgfx::U8g2font fontVi(u8g2_font_unifont_t_vietnamese2);

// Khóa cứng hướng ngang 320x240 + đúng màu RGB cho TPM408-2.8
void applyPanelOrientation() {
  lcd.startWrite();
  lcd.writeCommand(0x36);
  lcd.writeData(MADCTL_VAL);
  lcd.endWrite();
}

// ===================== CẤU TRÚC DỮ LIỆU THỜI TIẾT =====================
struct HourPoint {
  char    hourLabel[6];
  float   tempC;
  uint8_t rainProb;
  float   windSpeed;
  int16_t windDir;
  int16_t weatherCode;
};

struct DayForecast {
  char    dateStr[12];
  char    shortDate[6];
  char    shortDay[12];
  char    fullDay[16];
  float   tempMaxC;
  float   tempMinC;
  uint8_t rainProbMax;
  float   uvMax;
  char    sunrise[6];
  char    sunset[6];
  int16_t weatherCode;
};

struct WeatherData {
  bool    valid = false;
  float   tempC = 0;
  float   feelsLikeC = 0;
  uint8_t humidity = 0;
  uint8_t rainProb = 0;
  float   windSpeed = 0;
  int16_t windDir = 0;
  float   pressure = 0;
  uint8_t cloudCover = 0;
  int16_t weatherCode = 0;
  bool    isDay = true;
  char    obsTime[6] = "--:--";
  int     obsHour = 12;
  int     obsWday = 0;

  int     hourlyCount = 0;
  float   hTemp[168];
  uint8_t hRain[168];
  float   hWindSpd[168];
  int16_t hWindDir[168];
  int16_t hCode[168];

  int     dailyCount = 0;
  DayForecast days[7];

  char    lastFetchStr[24] = "Chưa cập nhật";
  String  lastError = "";
} wx;

// ===================== TRẠNG THÁI GIAO DIỆN & CẢM ỨNG =====================
int     currentPage   = 0;     // 0: Google Thời tiết, 1: Chi tiết tuần, 2: Hệ thống
int     activeTab     = 0;     // 0: Nhiệt độ, 1: Lượng mưa, 2: Gió
int     selectedDay   = 0;     // 0..6
bool    useFahrenheit = false;
uint8_t brightnessPct = 100;

uint16_t calData[8] = {0};
unsigned long lastFetchMs    = 0;
unsigned long lastClockMs    = 0;
unsigned long lastWifiChkMs  = 0;
const unsigned long FETCH_INTERVAL_MS = 15UL * 60UL * 1000UL; // 15 phút

bool          touchActive = false;
int32_t       tStartX = 0, tStartY = 0, tLastX = 0, tLastY = 0;
unsigned long tReleaseMs = 0;

void renderUI();
bool fetchWeather();
void runTouchCalibration(bool force);

// ===================== HÀM TIỆN ÍCH =====================
float dispTemp(float tempC) {
  return useFahrenheit ? (tempC * 9.0f / 5.0f + 32.0f) : tempC;
}

int computeDayOfWeek(int y, int m, int d) {
  struct tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon  = m - 1;
  t.tm_mday = d;
  t.tm_hour = 12;
  mktime(&t);
  return t.tm_wday;
}

const char* wdayShortVi(int wday) {
  static const char* names[] = {"CN", "Thứ 2", "Thứ 3", "Thứ 4", "Thứ 5", "Thứ 6", "Thứ 7"};
  return (wday >= 0 && wday <= 6) ? names[wday] : "--";
}

const char* wdayFullVi(int wday) {
  static const char* names[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
  return (wday >= 0 && wday <= 6) ? names[wday] : "--";
}

const char* getWmoDescShort(int code) {
  switch (code) {
    case 0:  return "Quang mây";
    case 1:  return "Ít mây";
    case 2:  return "Có mây";
    case 3:  return "Nhiều mây";
    case 45:
    case 48: return "Sương mù";
    case 51:
    case 53:
    case 55: return "Mưa phùn";
    case 61: return "Mưa nhỏ";
    case 63: return "Mưa vừa";
    case 65: return "Mưa to";
    case 80:
    case 81:
    case 82: return "Mưa rào";
    case 95: return "Có giông";
    case 96:
    case 99: return "Giông mạnh";
    default: return "Nhiều mây";
  }
}

void drawDegreeCircle(int x, int y, int r, uint32_t color) {
  spr.drawCircle(x, y, r, color);
  if (r >= 3) {
    spr.drawCircle(x, y, r - 1, color);
  }
}

void drawHeaderDots(int page) {
  for (int i = 0; i < 3; i++) {
    int dx = 294 + i * 8;
    if (i == page) {
      spr.fillSmoothCircle(dx, 10, 3, COL_YELLOW);
    } else {
      spr.drawCircle(dx, 10, 2, COL_MUTED);
    }
  }
}

void drawWeatherIcon(int cx, int cy, int size, int code, bool isDay) {
  float s = size / 32.0f;
  bool hasSun   = (code == 0 || code == 1 || code == 2 || code == 80 || code == 95);
  bool hasCloud = (code >= 1);
  bool hasRain  = (code >= 51 && code <= 82) || (code >= 95);
  bool heavy    = (code == 63 || code == 65 || code == 81 || code == 82 || code >= 95);
  bool hasBolt  = (code >= 95);
  bool isFog    = (code == 45 || code == 48);

  if (code == 0) {
    if (isDay) {
      spr.fillSmoothCircle(cx, cy, (int)(9 * s), (uint32_t)0xFB8C00);
      spr.fillSmoothCircle(cx, cy, (int)(7 * s), COL_YELLOW);
    } else {
      spr.fillSmoothCircle(cx, cy, (int)(8 * s), (uint32_t)0xFDD663);
      spr.fillSmoothCircle(cx + (int)(4 * s), cy - (int)(2 * s), (int)(7 * s), COL_BG);
    }
    return;
  }

  if (hasSun) {
    int sx = (code == 1) ? cx - (int)(2 * s) : cx - (int)(5 * s);
    int sy = (code == 1) ? cy - (int)(3 * s) : cy - (int)(5 * s);
    uint32_t sunCol = isDay ? (uint32_t)0xFB8C00 : (uint32_t)0xF9AB00;
    spr.fillSmoothCircle(sx, sy, (int)(6.5f * s), sunCol);
    spr.fillSmoothCircle(sx, sy, (int)(5.0f * s), COL_YELLOW);
  }

  if (hasCloud) {
    int cOffY = hasRain ? -(int)(3 * s) : (int)(1 * s);
    uint32_t cCol = (code >= 61 || code >= 95) ? (uint32_t)0x9AA0A6 : (uint32_t)0xD2D6DC;
    uint32_t cHi  = (code >= 61 || code >= 95) ? (uint32_t)0xBDC1C6 : (uint32_t)0xF1F3F4;

    spr.fillSmoothCircle(cx - (int)(5 * s), cy + cOffY, (int)(5.5f * s), cCol);
    spr.fillSmoothCircle(cx + (int)(1 * s), cy + cOffY - (int)(3 * s), (int)(7.0f * s), cHi);
    spr.fillSmoothCircle(cx + (int)(7 * s), cy + cOffY + (int)(1 * s), (int)(4.8f * s), cCol);
    spr.fillSmoothRoundRect(cx - (int)(10 * s), cy + cOffY, (int)(21 * s), (int)(7 * s), (int)(3 * s), cCol);
  }

  if (isFog) {
    for (int i = 0; i < 3; i++) {
      int fy = cy + (int)((6 + i * 3) * s);
      spr.drawWideLine(cx - (int)(9 * s), fy, cx + (int)(9 * s), fy, 1.0f, (uint32_t)0x9AA0A6);
    }
  }

  if (hasRain) {
    int ry = cy + (int)(7 * s);
    spr.fillSmoothCircle(cx - (int)(5 * s), ry + (int)(2 * s), max(1, (int)(1.8f * s)), COL_BLUE);
    if (heavy) {
      spr.fillSmoothCircle(cx + (int)(4 * s), ry + (int)(3 * s), max(1, (int)(1.8f * s)), COL_BLUE);
    }
    if (!hasBolt) {
      spr.fillSmoothCircle(cx, ry + (int)(4 * s), max(1, (int)(1.5f * s)), COL_BLUE);
    }
  }

  if (hasBolt) {
    int bx = cx + (int)(1 * s);
    int by = cy + (int)(3 * s);
    uint32_t boltCol = (uint32_t)0xFF9800;
    spr.fillTriangle(bx, by, bx - (int)(4 * s), by + (int)(6 * s), bx + (int)(1 * s), by + (int)(6 * s), boltCol);
    spr.fillTriangle(bx + (int)(3 * s), by + (int)(5 * s), bx - (int)(1 * s), by + (int)(5 * s), bx - (int)(2 * s), by + (int)(11 * s), boltCol);
  }
}

void drawWindArrow(int cx, int cy, int len, float meteorDirDeg, uint32_t color) {
  float rad = (meteorDirDeg + 180.0f) * PI / 180.0f;
  float vx = sinf(rad);
  float vy = -cosf(rad);
  float px = -vy;
  float py = vx;

  int x0 = cx - (int)(vx * len * 0.5f);
  int y0 = cy - (int)(vy * len * 0.5f);
  int x1 = cx + (int)(vx * len * 0.5f);
  int y1 = cy + (int)(vy * len * 0.5f);

  spr.drawWideLine(x0, y0, x1, y1, 1.1f, color);

  int tipX = x1 + (int)(vx * 3.0f);
  int tipY = y1 + (int)(vy * 3.0f);
  int bx1  = x1 - (int)(vx * 4.0f - px * 4.0f);
  int by1  = y1 - (int)(vy * 4.0f - py * 4.0f);
  int bx2  = x1 - (int)(vx * 4.0f + px * 4.0f);
  int by2  = y1 - (int)(vy * 4.0f + py * 4.0f);
  spr.fillTriangle(tipX, tipY, bx1, by1, bx2, by2, color);
}

void drawSplash(const String& line1, const String& line2) {
  spr.fillScreen(COL_BG);
  spr.setFont(&fontVi);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(COL_TEXT);
  spr.drawString(line1, 160, 104);
  spr.setTextColor(COL_LINK);
  spr.drawString(line2, 160, 130);
  spr.pushSprite(0, 0);
}

// ===================== LẤY DỮ LIỆU TỪ OPEN-METEO API =====================
bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) {
      delay(200);
    }
    if (WiFi.status() != WL_CONNECTED) {
      wx.lastError = "Mất kết nối Wi-Fi";
      return false;
    }
  }

  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + String(LOC_LAT, 4)
             + "&longitude=" + String(LOC_LON, 4)
             + "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
               "precipitation_probability,weather_code,wind_speed_10m,wind_direction_10m,"
               "surface_pressure,cloud_cover,is_day"
             + "&hourly=temperature_2m,precipitation_probability,weather_code,"
               "wind_speed_10m,wind_direction_10m"
             + "&daily=weather_code,temperature_2m_max,temperature_2m_min,"
               "sunrise,sunset,uv_index_max,precipitation_probability_max"
             + "&timezone=Asia%2FHo_Chi_Minh&forecast_days=7";

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(15000);
  http.useHTTP10(true);

  if (!http.begin(client, url)) {
    wx.lastError = "Không mở được HTTPS";
    return false;
  }

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    wx.lastError = "Lỗi HTTP " + String(httpCode);
    Serial.println(wx.lastError);
    http.end();
    return false;
  }

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument filter;
  JsonDocument doc;
#else
  StaticJsonDocument<768> filter;
  DynamicJsonDocument doc(24576);
#endif

  filter["current"]["time"] = true;
  filter["current"]["temperature_2m"] = true;
  filter["current"]["relative_humidity_2m"] = true;
  filter["current"]["apparent_temperature"] = true;
  filter["current"]["precipitation_probability"] = true;
  filter["current"]["weather_code"] = true;
  filter["current"]["wind_speed_10m"] = true;
  filter["current"]["wind_direction_10m"] = true;
  filter["current"]["surface_pressure"] = true;
  filter["current"]["cloud_cover"] = true;
  filter["current"]["is_day"] = true;

  filter["hourly"]["temperature_2m"] = true;
  filter["hourly"]["precipitation_probability"] = true;
  filter["hourly"]["weather_code"] = true;
  filter["hourly"]["wind_speed_10m"] = true;
  filter["hourly"]["wind_direction_10m"] = true;

  filter["daily"]["time"] = true;
  filter["daily"]["weather_code"] = true;
  filter["daily"]["temperature_2m_max"] = true;
  filter["daily"]["temperature_2m_min"] = true;
  filter["daily"]["sunrise"] = true;
  filter["daily"]["sunset"] = true;
  filter["daily"]["uv_index_max"] = true;
  filter["daily"]["precipitation_probability_max"] = true;

  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();

  if (err) {
    wx.lastError = String("Lỗi JSON: ") + err.c_str();
    Serial.println(wx.lastError);
    return false;
  }

  JsonObject cur = doc["current"];
  wx.tempC       = cur["temperature_2m"] | 0.0f;
  wx.feelsLikeC  = cur["apparent_temperature"] | wx.tempC;
  wx.humidity    = cur["relative_humidity_2m"] | 0;
  wx.rainProb    = cur["precipitation_probability"] | 0;
  wx.weatherCode = cur["weather_code"] | 0;
  wx.windSpeed   = cur["wind_speed_10m"] | 0.0f;
  wx.windDir     = cur["wind_direction_10m"] | 0;
  wx.pressure    = cur["surface_pressure"] | 1013.0f;
  wx.cloudCover  = cur["cloud_cover"] | 0;
  wx.isDay       = (cur["is_day"] | 1) == 1;

  const char* curTime = cur["time"] | "2026-01-01T12:00";
  if (strlen(curTime) >= 16) {
    strncpy(wx.obsTime, curTime + 11, 5);
    wx.obsTime[5] = '\0';
    wx.obsHour = atoi(curTime + 11);
    int y = atoi(curTime);
    int m = atoi(curTime + 5);
    int d = atoi(curTime + 8);
    wx.obsWday = computeDayOfWeek(y, m, d);
  }

  JsonObject hourly = doc["hourly"];
  JsonArray hT  = hourly["temperature_2m"];
  JsonArray hR  = hourly["precipitation_probability"];
  JsonArray hWS = hourly["wind_speed_10m"];
  JsonArray hWD = hourly["wind_direction_10m"];
  JsonArray hWC = hourly["weather_code"];

  wx.hourlyCount = min((int)hT.size(), 168);
  for (int i = 0; i < wx.hourlyCount; i++) {
    wx.hTemp[i]    = hT[i] | 0.0f;
    wx.hRain[i]    = hR[i] | 0;
    wx.hWindSpd[i] = hWS[i] | 0.0f;
    wx.hWindDir[i] = hWD[i] | 0;
    wx.hCode[i]    = hWC[i] | 0;
  }

  JsonObject daily = doc["daily"];
  JsonArray dTime = daily["time"];
  JsonArray dCode = daily["weather_code"];
  JsonArray dMax  = daily["temperature_2m_max"];
  JsonArray dMin  = daily["temperature_2m_min"];
  JsonArray dSunR = daily["sunrise"];
  JsonArray dSunS = daily["sunset"];
  JsonArray dUV   = daily["uv_index_max"];
  JsonArray dRMax = daily["precipitation_probability_max"];

  wx.dailyCount = min((int)dTime.size(), 7);
  for (int i = 0; i < wx.dailyCount; i++) {
    const char* ds = dTime[i] | "2026-01-01";
    snprintf(wx.days[i].dateStr, sizeof(wx.days[i].dateStr), "%s", ds);
    if (strlen(ds) >= 10) {
      int y = atoi(ds);
      int m = atoi(ds + 5);
      int d = atoi(ds + 8);
      int w = computeDayOfWeek(y, m, d);
      snprintf(wx.days[i].shortDate, sizeof(wx.days[i].shortDate), "%02d/%02d", d, m);
      snprintf(wx.days[i].shortDay, sizeof(wx.days[i].shortDay), "%s", wdayShortVi(w));
      snprintf(wx.days[i].fullDay, sizeof(wx.days[i].fullDay), "%s", wdayFullVi(w));
    }
    wx.days[i].weatherCode = dCode[i] | 0;
    wx.days[i].tempMaxC    = dMax[i] | 0.0f;
    wx.days[i].tempMinC    = dMin[i] | 0.0f;
    wx.days[i].rainProbMax = dRMax[i] | 0;
    wx.days[i].uvMax       = dUV[i] | 0.0f;

    const char* sr = dSunR[i] | "0000-00-00T06:00";
    const char* ss = dSunS[i] | "0000-00-00T18:00";
    snprintf(wx.days[i].sunrise, sizeof(wx.days[i].sunrise), "%s", (strlen(sr) >= 16) ? (sr + 11) : "06:00");
    snprintf(wx.days[i].sunset,  sizeof(wx.days[i].sunset),  "%s", (strlen(ss) >= 16) ? (ss + 11) : "18:00");
  }

  struct tm ti;
  if (getLocalTime(&ti, 50)) {
    snprintf(wx.lastFetchStr, sizeof(wx.lastFetchStr), "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec);
  } else {
    snprintf(wx.lastFetchStr, sizeof(wx.lastFetchStr), "%s", wx.obsTime);
  }

  wx.valid = true;
  wx.lastError = "";
  Serial.printf("[WX] HTTP=%d hourly=%d daily=%d Temp=%.1fC Am=%d%% Mua=%d%%\n",
                httpCode, wx.hourlyCount, wx.dailyCount, wx.tempC, wx.humidity, wx.rainProb);
  return true;
}

void buildChartPoints(struct HourPoint* outPts) {
  int startIdx = 2;
  if (selectedDay == 0) {
    startIdx = wx.obsHour + 1;
    if (startIdx + 21 >= wx.hourlyCount) {
      startIdx = max(0, wx.hourlyCount - 22);
    }
  } else {
    startIdx = selectedDay * 24 + 2;
    if (startIdx + 21 >= wx.hourlyCount) {
      startIdx = max(0, wx.hourlyCount - 22);
    }
  }

  for (int k = 0; k < 8; k++) {
    int idx = min(startIdx + k * 3, max(0, wx.hourlyCount - 1));
    int hr  = idx % 24;
    snprintf(outPts[k].hourLabel, 6, "%02d:00", hr);
    outPts[k].tempC       = wx.hTemp[idx];
    outPts[k].rainProb    = wx.hRain[idx];
    outPts[k].windSpeed   = wx.hWindSpd[idx];
    outPts[k].windDir     = wx.hWindDir[idx];
    outPts[k].weatherCode = wx.hCode[idx];
  }
}

// ===================== TRANG 1: GOOGLE THỜI TIẾT =====================
void renderPage0() {
  spr.fillScreen(COL_BG);

  // Header (y = 0..22)
  spr.fillTriangle(10, 6, 5, 11, 15, 11, COL_MUTED);
  spr.fillRect(7, 11, 6, 5, COL_MUTED);

  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(COL_TEXT);
  spr.drawString("Giao Long, Vĩnh Long", 20, 3);

  char clkBuf[16];
  struct tm ti;
  if (getLocalTime(&ti, 10)) {
    snprintf(clkBuf, sizeof(clkBuf), "%02d:%02d %s", ti.tm_hour, ti.tm_min, wdayShortVi(ti.tm_wday));
  } else {
    snprintf(clkBuf, sizeof(clkBuf), "%s %s", wx.obsTime, wdayShortVi(wx.obsWday));
  }
  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(COL_LINK);
  spr.drawString(clkBuf, 284, 3);
  drawHeaderDots(0);

  // Khu vực hiện tại (y = 24..76)
  int heroCode   = (selectedDay == 0) ? wx.weatherCode : wx.days[selectedDay].weatherCode;
  float heroTemp = (selectedDay == 0) ? wx.tempC       : wx.days[selectedDay].tempMaxC;
  int heroRain   = (selectedDay == 0) ? wx.rainProb    : wx.days[selectedDay].rainProbMax;
  bool heroDay   = (selectedDay == 0) ? wx.isDay       : true;

  drawWeatherIcon(27, 50, 36, heroCode, heroDay);

  char tNum[8];
  snprintf(tNum, sizeof(tNum), "%d", (int)roundf(dispTemp(heroTemp)));
  spr.setFont(&fonts::DejaVu40);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor((uint32_t)0xFFFFFF);
  spr.drawString(tNum, 52, 31);
  int numW = spr.textWidth(tNum);

  int ux = 54 + numW;
  spr.setFont(&fonts::DejaVu12);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(!useFahrenheit ? COL_TEXT : COL_MUTED);
  drawDegreeCircle(ux + 3, 36, 2, !useFahrenheit ? COL_TEXT : COL_MUTED);
  spr.drawString("C", ux + 7, 33);

  spr.drawFastVLine(ux + 19, 34, 12, COL_BORDER);

  spr.setTextColor(useFahrenheit ? COL_TEXT : COL_MUTED);
  drawDegreeCircle(ux + 25, 36, 2, useFahrenheit ? COL_TEXT : COL_MUTED);
  spr.drawString("F", ux + 29, 33);

  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(COL_MUTED);
  char lineBuf[28];
  snprintf(lineBuf, sizeof(lineBuf), "Mưa: %d%%", heroRain);
  spr.drawString(lineBuf, 142, 24);
  snprintf(lineBuf, sizeof(lineBuf), "Độ ẩm: %d%%", wx.humidity);
  spr.drawString(lineBuf, 142, 40);
  snprintf(lineBuf, sizeof(lineBuf), "Gió: %d km/h", (int)roundf(wx.windSpeed));
  spr.drawString(lineBuf, 142, 56);

  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(COL_TEXT);
  spr.drawString("Thời tiết", 314, 24);
  spr.setTextColor(COL_MUTED);
  spr.drawString((selectedDay == 0) ? wdayFullVi(wx.obsWday) : wx.days[selectedDay].fullDay, 314, 40);
  spr.setTextColor(COL_LINK);
  spr.drawString(getWmoDescShort(heroCode), 314, 56);

  // Thanh 3 Tab (y = 77..99)
  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  const char* tabNames[3] = {"Nhiệt độ", "Lượng mưa", "Gió"};
  int tabX[3] = {10, 102, 212};
  int tabW[3] = {66, 76, 30};

  for (int i = 0; i < 3; i++) {
    spr.setTextColor((activeTab == i) ? COL_TEXT : COL_MUTED);
    spr.drawString(tabNames[i], tabX[i], 79);
    if (activeTab == i) {
      spr.fillRect(tabX[i], 96, tabW[i], 2, COL_YELLOW);
    }
  }
  spr.drawFastVLine(90, 81, 13, COL_BORDER);
  spr.drawFastVLine(196, 81, 13, COL_BORDER);
  spr.drawFastHLine(8, 98, 304, (uint32_t)0x333538);

  // Biểu đồ (y = 100..176)
  HourPoint pts[8];
  buildChartPoints(pts);

  const int xCol[8] = {20, 60, 100, 140, 180, 220, 260, 300};
  const int plotTop = 118;
  const int plotBot = 159;

  if (activeTab == 0) {
    float minT = 100.0f, maxT = -100.0f;
    for (int i = 0; i < 8; i++) {
      float t = dispTemp(pts[i].tempC);
      if (t < minT) minT = t;
      if (t > maxT) maxT = t;
    }
    if (maxT - minT < 3.0f) maxT = minT + 3.0f;

    int py[8];
    for (int i = 0; i < 8; i++) {
      float t = dispTemp(pts[i].tempC);
      py[i] = plotBot - 6 - (int)((t - minT) / (maxT - minT) * (plotBot - plotTop - 8));
    }

    for (int i = 0; i < 7; i++) {
      const int steps = 10;
      float prevX = xCol[i];
      float prevY = py[i];
      for (int s = 1; s <= steps; s++) {
        float mu = (float)s / steps;
        float mu2 = (1.0f - cosf(mu * PI)) * 0.5f;
        float curX = xCol[i] + (xCol[i + 1] - xCol[i]) * mu;
        float curY = py[i] * (1.0f - mu2) + py[i + 1] * mu2;

        int ix0 = (int)roundf(prevX);
        int ix1 = (int)roundf(curX);
        for (int fx = ix0; fx <= ix1; fx++) {
          float frac = (ix1 == ix0) ? 0.0f : (float)(fx - ix0) / (ix1 - ix0);
          int fy = (int)roundf(prevY + (curY - prevY) * frac);
          if (fy < plotBot) {
            spr.drawFastVLine(fx, fy, plotBot - fy, COL_YELLOW_BG);
          }
        }
        spr.drawWideLine((int)roundf(prevX), (int)roundf(prevY), (int)roundf(curX), (int)roundf(curY), 1.1f, COL_YELLOW);
        prevX = curX;
        prevY = curY;
      }
    }
    spr.drawFastHLine(20, plotBot, 280, (uint32_t)0x6D5A1E);

    spr.setFont(&fonts::DejaVu9);
    spr.setTextDatum(BC_DATUM);
    for (int i = 0; i < 8; i++) {
      char lbl[8];
      snprintf(lbl, sizeof(lbl), "%d", (int)roundf(dispTemp(pts[i].tempC)));
      spr.setTextColor((i == 0) ? COL_TEXT : COL_MUTED);
      spr.drawString(lbl, xCol[i], py[i] - 4);
    }
  } else if (activeTab == 1) {
    spr.setFont(&fonts::DejaVu9);
    spr.setTextDatum(BC_DATUM);
    for (int i = 0; i < 8; i++) {
      int prob = pts[i].rainProb;
      int barH = max(2, (int)(prob * (plotBot - plotTop) / 100.0f));
      int bx   = xCol[i] - 18;
      int by   = plotBot - barH;
      spr.fillRect(bx, by, 36, barH, COL_BLUE_BG);
      spr.drawFastHLine(bx, by, 36, COL_BLUE);
      spr.drawFastHLine(bx, by + 1, 36, COL_BLUE);

      char lbl[8];
      snprintf(lbl, sizeof(lbl), "%d%%", prob);
      spr.setTextColor((uint32_t)0xA8C7FA);
      spr.drawString(lbl, xCol[i], plotTop - 4);
    }
    spr.drawFastHLine(2, plotBot, 316, COL_BORDER);
  } else {
    spr.setFont(&fonts::DejaVu9);
    spr.setTextDatum(BC_DATUM);
    for (int i = 0; i < 8; i++) {
      char lbl[10];
      snprintf(lbl, sizeof(lbl), "%d", (int)roundf(pts[i].windSpeed));
      spr.setTextColor(COL_TEXT);
      spr.drawString(lbl, xCol[i], plotTop - 4);

      int arrowLen = constrain((int)(pts[i].windSpeed * 0.7f) + 8, 9, 18);
      drawWindArrow(xCol[i], 139, arrowLen, pts[i].windDir, (uint32_t)0xB8C4D0);
    }
    spr.setTextDatum(TR_DATUM);
    spr.setTextColor(COL_MUTED);
    spr.drawString("km/h", 314, 150);
  }

  spr.setFont(&fonts::DejaVu9);
  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(COL_MUTED);
  for (int i = 0; i < 8; i++) {
    spr.drawString(pts[i].hourLabel, xCol[i], 163);
  }

  // Dải dự báo 7 ngày (y = 178..238)
  for (int i = 0; i < wx.dailyCount; i++) {
    int cx = 3 + i * 45;
    int cw = 43;
    int cy = 179;
    int ch = 58;

    if (i == selectedDay) {
      spr.fillSmoothRoundRect(cx, cy, cw, ch, 6, COL_CARD_ACT);
      spr.drawRoundRect(cx, cy, cw, ch, 6, COL_BORDER);
    }

    spr.setFont(&fontVi);
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor((i == selectedDay) ? COL_TEXT : COL_MUTED);
    spr.drawString(wx.days[i].shortDay, cx + cw / 2, cy + 2);

    drawWeatherIcon(cx + cw / 2, cy + 29, 18, wx.days[i].weatherCode, true);

    spr.setFont(&fonts::DejaVu9);
    spr.setTextDatum(TC_DATUM);
    char mmBuf[14];
    snprintf(mmBuf, sizeof(mmBuf), "%d/%d",
             (int)roundf(dispTemp(wx.days[i].tempMaxC)),
             (int)roundf(dispTemp(wx.days[i].tempMinC)));
    spr.setTextColor((i == selectedDay) ? COL_TEXT : COL_MUTED);
    spr.drawString(mmBuf, cx + cw / 2, cy + 45);
  }

  spr.pushSprite(0, 0);
}

// ===================== TRANG 2: CHI TIẾT & DỰ BÁO 7 NGÀY =====================
void renderPage1() {
  spr.fillScreen(COL_BG);

  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(COL_TEXT);
  spr.drawString("Chi tiết & 7 ngày - Giao Long", 8, 3);
  drawHeaderDots(1);
  spr.drawFastHLine(8, 22, 304, COL_BORDER);

  spr.fillSmoothRoundRect(8, 26, 148, 32, 6, COL_CARD);
  spr.fillSmoothRoundRect(164, 26, 148, 32, 6, COL_CARD);
  spr.fillSmoothRoundRect(8, 62, 148, 32, 6, COL_CARD);
  spr.fillSmoothRoundRect(164, 62, 148, 32, 6, COL_CARD);

  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  char b[36];

  spr.setTextColor(COL_MUTED);
  spr.drawString("Cảm giác như", 15, 28);
  spr.setTextColor(COL_TEXT);
  snprintf(b, sizeof(b), "%.1f %s", dispTemp(wx.feelsLikeC), useFahrenheit ? "F" : "C");
  spr.drawString(b, 15, 42);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Áp suất / Mây", 171, 28);
  spr.setTextColor(COL_TEXT);
  snprintf(b, sizeof(b), "%d hPa / %d%%", (int)roundf(wx.pressure), wx.cloudCover);
  spr.drawString(b, 171, 42);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Bình minh / Lặn", 15, 64);
  spr.setTextColor(COL_YELLOW);
  snprintf(b, sizeof(b), "%s - %s", wx.days[0].sunrise, wx.days[0].sunset);
  spr.drawString(b, 15, 78);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Chỉ số UV tối đa", 171, 64);
  spr.setTextColor(COL_LINK);
  snprintf(b, sizeof(b), "UV %.1f  (Mưa %d%%)", wx.days[0].uvMax, wx.days[0].rainProbMax);
  spr.drawString(b, 171, 78);

  for (int i = 0; i < wx.dailyCount; i++) {
    int ry = 100 + i * 19;
    if (i % 2 == 0) {
      spr.fillRect(8, ry, 304, 18, (uint32_t)0x242527);
    }

    spr.setFont(&fontVi);
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor((i == 0) ? COL_YELLOW : COL_TEXT);
    snprintf(b, sizeof(b), "%s (%s)", wx.days[i].shortDay, wx.days[i].shortDate);
    spr.drawString(b, 12, ry + 1);

    drawWeatherIcon(118, ry + 9, 13, wx.days[i].weatherCode, true);

    spr.setTextColor(COL_MUTED);
    spr.drawString(getWmoDescShort(wx.days[i].weatherCode), 134, ry + 1);

    spr.setTextDatum(TR_DATUM);
    spr.setTextColor(COL_BLUE);
    snprintf(b, sizeof(b), "%d%%", wx.days[i].rainProbMax);
    spr.drawString(b, 250, ry + 1);

    spr.setTextColor(COL_TEXT);
    snprintf(b, sizeof(b), "%d°/%d°",
             (int)roundf(dispTemp(wx.days[i].tempMaxC)),
             (int)roundf(dispTemp(wx.days[i].tempMinC)));
    spr.drawString(b, 308, ry + 1);
  }

  spr.pushSprite(0, 0);
}

// ===================== TRANG 3: HỆ THỐNG & WI-FI =====================
void renderPage2() {
  spr.fillScreen(COL_BG);

  spr.setFont(&fontVi);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(COL_TEXT);
  spr.drawString("Hệ thống & Kết nối Wi-Fi", 8, 3);
  drawHeaderDots(2);
  spr.drawFastHLine(8, 22, 304, COL_BORDER);

  spr.fillSmoothRoundRect(8, 28, 304, 98, 8, COL_CARD);

  bool okWifi = (WiFi.status() == WL_CONNECTED);
  char b[64];

  spr.setTextColor(COL_MUTED);
  spr.drawString("Mạng Wi-Fi:", 16, 34);
  spr.setTextColor(COL_TEXT);
  spr.drawString(WIFI_SSID, 112, 34);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Trạng thái:", 16, 52);
  spr.setTextColor(okWifi ? COL_GREEN : COL_RED);
  if (okWifi) {
    snprintf(b, sizeof(b), "Đã kết nối (%d dBm)", WiFi.RSSI());
  } else {
    snprintf(b, sizeof(b), "Chưa kết nối");
  }
  spr.drawString(b, 112, 52);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Địa chỉ IP:", 16, 70);
  spr.setTextColor(COL_LINK);
  spr.drawString(okWifi ? WiFi.localIP().toString() : "0.0.0.0", 112, 70);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Khu vực:", 16, 88);
  spr.setTextColor(COL_TEXT);
  spr.drawString("Xã Giao Long, Vĩnh Long", 112, 88);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Cập nhật:", 16, 106);
  spr.setTextColor(wx.lastError.length() ? COL_RED : COL_YELLOW);
  spr.drawString(wx.lastError.length() ? wx.lastError : String(wx.lastFetchStr), 112, 106);

  spr.setTextColor(COL_TEXT);
  spr.drawString("Độ sáng:", 10, 144);
  const uint8_t levels[4] = {25, 50, 75, 100};
  for (int i = 0; i < 4; i++) {
    int bx = 88 + i * 56;
    bool sel = (brightnessPct == levels[i]);
    spr.fillSmoothRoundRect(bx, 136, 50, 30, 6, sel ? COL_BLUE : COL_CARD);
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(sel ? (uint32_t)0xFFFFFF : COL_MUTED);
    snprintf(b, sizeof(b), "%d%%", levels[i]);
    spr.drawString(b, bx + 25, 151);
  }

  spr.fillSmoothRoundRect(8, 178, 146, 38, 8, COL_BLUE);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor((uint32_t)0xFFFFFF);
  spr.drawString("Cập nhật ngay", 81, 197);

  spr.fillSmoothRoundRect(166, 178, 146, 38, 8, COL_CARD_ACT);
  spr.drawRoundRect(166, 178, 146, 38, 8, COL_BORDER);
  spr.setTextColor(COL_YELLOW);
  spr.drawString("Hiệu chỉnh chạm", 239, 197);

  spr.setTextColor(COL_MUTED);
  spr.drawString("Vuốt xuống để quay lại giao diện Thời tiết", 160, 229);

  spr.pushSprite(0, 0);
}

void renderUI() {
  if (!wx.valid && currentPage != 2) {
    drawSplash("Không tải được dữ liệu thời tiết", wx.lastError);
    return;
  }
  if (currentPage == 0) renderPage0();
  else if (currentPage == 1) renderPage1();
  else renderPage2();
}

// ===================== HIỆU CHỈNH CẢM ỨNG & LƯU NVS =====================
void runTouchCalibration(bool force) {
  bool hasSaved = false;
  prefs.begin("wx_v2", false);
  brightnessPct = prefs.getUChar("bright", 100);
  uint8_t savedMad = prefs.getUChar("cal_mad", 255);
  size_t calLen = prefs.getBytesLength("touch_cal");

  if (!force && savedMad == MADCTL_VAL && calLen == sizeof(calData)) {
    prefs.getBytes("touch_cal", calData, sizeof(calData));
    hasSaved = true;
  }

  lcd.setBrightness(map(brightnessPct, 0, 100, 15, 255));
  applyPanelOrientation();

  if (hasSaved) {
    lcd.setTouchCalibrate(calData);
    prefs.end();
    return;
  }

  lcd.fillScreen(COL_BG);
  lcd.setFont(&fontVi);
  lcd.setTextDatum(MC_DATUM);
  lcd.setTextColor(COL_YELLOW);
  lcd.drawString("HIỆU CHỈNH CẢM ỨNG", 160, 95);
  lcd.setTextColor(COL_TEXT);
  lcd.drawString("Chạm lần lượt 4 mũi tên ở góc màn hình", 160, 122);
  delay(800);

  lcd.calibrateTouch(calData, COL_YELLOW, COL_BG, 24);
  lcd.setTouchCalibrate(calData);
  applyPanelOrientation();

  prefs.putBytes("touch_cal", calData, sizeof(calData));
  prefs.putUChar("cal_mad", MADCTL_VAL);
  prefs.end();
}

// ===================== XỬ LÝ CHẠM & VUỐT =====================
void handleTap(int x, int y) {
  if (currentPage == 0) {
    if (y >= 24 && y <= 76 && x >= 50 && x <= 140) {
      useFahrenheit = !useFahrenheit;
      renderUI();
      return;
    }

    if (y >= 75 && y <= 103) {
      if (x < 92)       activeTab = 0;
      else if (x < 198) activeTab = 1;
      else if (x < 280) activeTab = 2;
      renderUI();
      return;
    }

    if (y >= 178) {
      int idx = (x - 3) / 45;
      if (idx >= 0 && idx < wx.dailyCount) {
        selectedDay = idx;
        renderUI();
      }
      return;
    }
  } else if (currentPage == 2) {
    if (y >= 134 && y <= 170 && x >= 86) {
      const uint8_t levels[4] = {25, 50, 75, 100};
      int idx = (x - 88) / 56;
      if (idx >= 0 && idx < 4) {
        brightnessPct = levels[idx];
        lcd.setBrightness(map(brightnessPct, 0, 100, 15, 255));
        prefs.begin("wx_v2", false);
        prefs.putUChar("bright", brightnessPct);
        prefs.end();
        renderUI();
      }
      return;
    }

    if (y >= 176 && y <= 220 && x >= 8 && x <= 156) {
      drawSplash("Đang cập nhật thời tiết...", "Xã Giao Long, Vĩnh Long");
      fetchWeather();
      lastFetchMs = millis();
      currentPage = 0;
      renderUI();
      return;
    }

    if (y >= 176 && y <= 220 && x >= 164 && x <= 312) {
      runTouchCalibration(true);
      renderUI();
      return;
    }
  }
}

void handleSwipe(int dx, int dy) {
  if (abs(dx) >= 42 && abs(dx) > (int)(abs(dy) * 1.2f)) {
    if (currentPage == 0) {
      if (dx < 0) activeTab = (activeTab + 1) % 3;
      else        activeTab = (activeTab + 2) % 3;
      renderUI();
    }
    return;
  }

  if (abs(dy) >= 38 && abs(dy) > (int)(abs(dx) * 1.2f)) {
    if (dy < 0) {
      if (currentPage < 2) {
        currentPage++;
        renderUI();
      }
    } else {
      if (currentPage > 0) {
        currentPage--;
        renderUI();
      } else {
        drawSplash("Đang làm mới dữ liệu...", "Xã Giao Long, Vĩnh Long");
        fetchWeather();
        lastFetchMs = millis();
        renderUI();
      }
    }
  }
}

// ===================== SETUP & LOOP =====================
void setup() {
  Serial.begin(115200);
  delay(300);

  lcd.init();
  lcd.setRotation(1);
  applyPanelOrientation(); // Khóa đúng hướng ngang 320x240 + RGB cho TPM408-2.8

  spr.setColorDepth(16);
  spr.createSprite(320, 240);
  if (!spr.getBuffer()) {
    spr.setColorDepth(8);
    spr.createSprite(320, 240);
  }

  runTouchCalibration(false);

  drawSplash("Đang kết nối Wi-Fi...", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long tStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - tStart < 15000) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WiFi] Da ket noi, IP: ");
    Serial.println(WiFi.localIP());
    configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com", "vn.pool.ntp.org");
    drawSplash("Đang tải thời tiết Giao Long...", "Vĩnh Long, Việt Nam");
    fetchWeather();
  } else {
    wx.lastError = "Không kết nối được Wi-Fi";
    currentPage = 2;
  }

  lastFetchMs = millis();
  lastClockMs = millis();
  renderUI();
}

void loop() {
  unsigned long now = millis();

  lgfx::touch_point_t tp;
  if (lcd.getTouch(&tp)) {
    if (!touchActive) {
      touchActive = true;
      tStartX = tp.x;
      tStartY = tp.y;
    }
    tLastX = tp.x;
    tLastY = tp.y;
    tReleaseMs = now;
  } else if (touchActive && (now - tReleaseMs > 40)) {
    touchActive = false;
    int dx = tLastX - tStartX;
    int dy = tLastY - tStartY;
    if (abs(dx) < 18 && abs(dy) < 18) {
      handleTap(tLastX, tLastY);
    } else {
      handleSwipe(dx, dy);
    }
  }

  if (currentPage == 0 && (now - lastClockMs >= 30000)) {
    lastClockMs = now;
    renderUI();
  }

  if (now - lastFetchMs >= FETCH_INTERVAL_MS) {
    lastFetchMs = now;
    if (fetchWeather()) {
      renderUI();
    }
  }

  if (now - lastWifiChkMs >= 30000) {
    lastWifiChkMs = now;
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.reconnect();
    }
  }

  delay(10);
}