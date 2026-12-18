#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "RTClib.h"

// Cấu hình màn hình OLED 128x64
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Khởi tạo module RTC DS1307
RTC_DS1307 rtc;

// Định nghĩa các chân cắm nút bấm và còi trên mạch mở rộng
#define BUZZER_PIN 3 
#define BTN_MODE   4
#define BTN_UP     5
#define BTN_DOWN   6

const char* daysOfWeek[] = {"Chu Nhat", "Thu Hai", "Thu Ba", "Thu Tu", "Thu Nam", "Thu Sau", "Thu Bay"};
int lastSecond = -1;

// Biến điều khiển còi tích tắc không delay bằng Microseconds
unsigned long buzzerOnTimeMicro = 0;
bool isBuzzerCounting = false;

// Quản lý Chế độ -> 0: Xem giờ, 1: Bấm giờ thể thao, 2: Cài báo thức
int currentMode = 0; 

// Các biến phục vụ chống rung phím bằng millis()
bool lastModeState = HIGH;
bool lastUpState = HIGH;
bool lastDownState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50; 

// Biến cho Chế độ 1: Đo thời gian (Bấm giờ thể thao)
unsigned long stopwatchStart = 0;
unsigned long stopwatchElapsed = 0;
bool stopwatchRunning = false;

// Biến cho Chế độ 2: Hẹn giờ (Báo thức)
int alarmHour = 6;
int alarmMinute = 0;
bool alarmActive = false;
bool alarmTriggered = false;

void setup() {
  Serial.begin(9600);
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Đảm bảo còi tắt lúc khởi động

  // Kích hoạt điện trở kéo lên nội bộ cho 3 nút nhấn (Chân S chập xuống G là LOW)
  pinMode(BTN_MODE, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { for(;;); }
  if (!rtc.begin()) { while (1); }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  DateTime now = rtc.now(); // Đọc thời gian thực từ chip RTC
  unsigned long currentMillis = millis();
  unsigned long currentMicros = micros(); // Lấy thời gian chạy dạng micro-giây

  // =========================================================================
  // 1. ĐỌC VÀ XỬ LÝ CHỐNG RUNG PHÍM BẰNG MILLIS() - KHÔNG DÙNG DELAY()
  // =========================================================================
  bool readingMode = digitalRead(BTN_MODE);
  bool readingUp   = digitalRead(BTN_UP);
  bool readingDown = digitalRead(BTN_DOWN);

  if (currentMillis - lastDebounceTime > debounceDelay) {
    if (readingMode == LOW && lastModeState == HIGH) {
      currentMode++;
      if (currentMode > 2) currentMode = 0;
      lastDebounceTime = currentMillis;
    }
    lastModeState = readingMode;

    if (readingUp == LOW && lastUpState == HIGH) {
      if (alarmTriggered) { 
        alarmTriggered = false;
        digitalWrite(BUZZER_PIN, LOW);
      } 
      else if (currentMode == 1) { 
        if (!stopwatchRunning) {
          stopwatchStart = millis() - stopwatchElapsed;
          stopwatchRunning = true;
        } else {
          stopwatchRunning = false;
        }
      } 
      else if (currentMode == 2) { 
        alarmMinute += 5;
        if (alarmMinute >= 60) {
          alarmMinute = 0;
          alarmHour++;
          if (alarmHour >= 24) alarmHour = 0;
        }
      }
      lastDebounceTime = currentMillis;
    }
    lastUpState = readingUp;

    if (readingDown == LOW && lastDownState == HIGH) {
      if (alarmTriggered) { 
        alarmTriggered = false;
        digitalWrite(BUZZER_PIN, LOW);
      } 
      else if (currentMode == 1) { 
        stopwatchRunning = false;
        stopwatchElapsed = 0;
      } 
      else if (currentMode == 2) { 
        alarmActive = !alarmActive;
      }
      lastDebounceTime = currentMillis;
    }
    lastDownState = readingDown;
  }

  // =========================================================================
  // 2. ĐIỀU KHIỂN CÒI TÍCH TẮC SIÊU NHỎ MỖI GIÂY
  // =========================================================================
  if (currentMode == 0 && !alarmTriggered) {
    if (now.second() != lastSecond) {
      digitalWrite(BUZZER_PIN, HIGH); // Bật còi 5V
      buzzerOnTimeMicro = currentMicros; // Lưu mốc thời gian micro-giây
      isBuzzerCounting = true;
      lastSecond = now.second();
    }
    // HẠ XUỐNG 30 MICRO-GIÂY: Còi phát tiếng "tạch" siêu nhỏ, không gây ồn
    if (isBuzzerCounting && (currentMicros - buzzerOnTimeMicro >= 30)) {
      digitalWrite(BUZZER_PIN, LOW);  // Tắt còi
      isBuzzerCounting = false;
    }
  }

  // =========================================================================
  // 3. HỆ THỐNG KIỂM TRA VÀ KÍCH HOẠT CHUÔNG BÁO THỨC (Giữ nguyên âm lượng to)
  // =========================================================================
  if (alarmActive && now.hour() == alarmHour && now.minute() == alarmMinute && now.second() == 0) {
    alarmTriggered = true; 
  }
  
  if (alarmTriggered) {
    if ((currentMillis / 150) % 2 == 0) {
      digitalWrite(BUZZER_PIN, HIGH);
    } else {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }

  // =========================================================================
  // 4. THIẾT KẾ ĐỒ HỌA MÀN HÌNH OLED
  // =========================================================================
  display.clearDisplay();

  if (currentMode == 0) {
    display.setTextSize(1);
    display.setCursor(0, 2);
    display.print(daysOfWeek[now.dayOfTheWeek()]);

    display.setCursor(65, 2);
    if(now.day() < 10) display.print('0'); display.print(now.day()); display.print('/');
    if(now.month() < 10) display.print('0'); display.print(now.month()); display.print('/');
    display.print(now.year() % 100);

    display.drawFastHLine(0, 14, 128, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(16, 32);
    if(now.hour() < 10) display.print('0'); display.print(now.hour());
    if(now.second() % 2 == 0) display.print(':'); else display.print(' ');
    if(now.minute() < 10) display.print('0'); display.print(now.minute());
    if(now.second() % 2 == 0) display.print(':'); else display.print(' ');
    if(now.second() < 10) display.print('0'); display.print(now.second());
    
    if (alarmActive) {
      display.setTextSize(1);
      display.setCursor(0, 55);
      display.print("Bao thuc: ON [");
      if(alarmHour < 10) display.print('0'); display.print(alarmHour); display.print(':');
      if(alarmMinute < 10) display.print('0'); display.print(alarmMinute);
      display.print("]");
    }
  } 
  else if (currentMode == 1) {
    if (stopwatchRunning) {
      stopwatchElapsed = currentMillis - stopwatchStart;
    }
    unsigned long totalSeconds = stopwatchElapsed / 1000;
    unsigned long milliS = (stopwatchElapsed % 1000) / 10; 
    unsigned long mins = totalSeconds / 60;
    unsigned long secs = totalSeconds % 60;

    display.setTextSize(1);
    display.setCursor(0, 2);
    display.print("MODE: BAM GIO THE THAO");
    display.drawFastHLine(0, 14, 128, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(10, 32);
    if(mins < 10) display.print('0'); display.print(mins); display.print(':');
    if(secs < 10) display.print('0'); display.print(secs); display.print('.');
    if(milliS < 10) display.print('0'); display.print(milliS);

    display.setTextSize(1);
    display.setCursor(0, 55);
    display.print("UP: Run/Stop | DOWN: Reset");
  } 
  else if (currentMode == 2) {
    display.setTextSize(1);
    display.setCursor(0, 2);
    display.print("MODE: CAI DAT BAO THUC");
    display.drawFastHLine(0, 14, 128, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(34, 28);
    if(alarmHour < 10) display.print('0'); display.print(alarmHour); display.print(':');
    if(alarmMinute < 10) display.print('0'); display.print(alarmMinute);

    display.setTextSize(1);
    display.setCursor(0, 55);
    display.print("UP: +5 Phut | DOWN: ");
    if (alarmActive) display.print("ON (Bat)"); else display.print("OFF (Tat)");
  }

  display.display(); 
}