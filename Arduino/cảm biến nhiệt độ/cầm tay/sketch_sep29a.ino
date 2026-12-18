#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

// Cấu hình chân kết nối
#define DHTPIN        2     // Chân Data của DHT11
#define DHTTYPE       DHT11
#define RELAY_PIN     3     // Relay điều khiển quạt
#define LED_FAN_PIN   4     // LED báo quạt chạy
#define BTN_MODE_PIN  5     // Nút 1: Đổi AUTO/MANUAL
#define BTN_SET_PIN   6     // Nút 2: Tăng ngưỡng / Bật tắt quạt
#define LED_ALARM_PIN 7     // LED báo quá nhiệt
#define BUZZER_PIN    8     // Còi Buzzer

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHTPIN, DHTTYPE);

// CÀI ĐẶT NGƯỠNG MẶC ĐỊNH LÀ 35°C
float setTemperature = 35.0; 
bool isAutoMode = true;
bool isFanOn = false;
bool isOverheat = false;
bool sensorError = false;

float currentTemp = 0.0;
float currentHumidity = 0.0;

unsigned long lastDHTRead = 0;
unsigned long lastAnimTime = 0;
int fanFrame = 0;

void setup() {
  Serial.begin(9600); // Mở Serial Monitor để soi nhiệt độ

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_FAN_PIN, OUTPUT);
  pinMode(LED_ALARM_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, HIGH); // Relay kích LOW (HIGH = TẮT)
  digitalWrite(LED_FAN_PIN, LOW);
  digitalWrite(LED_ALARM_PIN, LOW);

  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BTN_SET_PIN, INPUT_PULLUP);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.println(F("DA CAT DAT 35C"));
  display.setCursor(10, 40);
  display.println(F("Kiem tra cam bien..."));
  display.display();
  delay(1500);
}

void loop() {
  // 1. Đọc nút nhấn
  static unsigned long lastBtn1 = 0;
  static unsigned long lastBtn2 = 0;

  // Nút 1: Chuyển AUTO <-> MANUAL
  if (digitalRead(BTN_MODE_PIN) == LOW && (millis() - lastBtn1 > 250)) {
    lastBtn1 = millis();
    tone(BUZZER_PIN, 1800, 40);
    isAutoMode = !isAutoMode;
  }

  // Nút 2: Tăng ngưỡng nhiệt độ (từ 35°C đến 45°C) hoặc Bật/Tắt tay
  if (digitalRead(BTN_SET_PIN) == LOW && (millis() - lastBtn2 > 250)) {
    lastBtn2 = millis();
    tone(BUZZER_PIN, 1800, 40);
    if (isAutoMode) {
      setTemperature += 1.0;
      if (setTemperature > 45.0) setTemperature = 35.0; // Vòng lặp từ 35°C - 45°C
    } else {
      isFanOn = !isFanOn;
    }
  }

  // 2. Đọc cảm biến DHT11 mỗi 1.5 giây
  if (millis() - lastDHTRead >= 1500) {
    lastDHTRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      sensorError = true;
      Serial.println(F("Loi! Khong doc duoc DHT11. Kiem tra lai day D2!"));
    } else {
      sensorError = false;
      currentTemp = t;
      currentHumidity = h;
      
      // In ra máy tính để kiểm tra
      Serial.print(F("Nhiet do do duoc: "));
      Serial.print(currentTemp);
      Serial.print(F(" C | Nguong cai dat: "));
      Serial.print(setTemperature);
      Serial.println(F(" C"));
    }
  }

  // 3. Logic bật/tắt quạt theo ngưỡng 35°C
  if (isAutoMode && !sensorError) {
    // Đạt hoặc vượt 35°C -> BẬT QUẠT
    if (currentTemp >= setTemperature && !isFanOn) {
      isFanOn = true;
      tone(BUZZER_PIN, 880, 200); // Kêu bíp báo bật quạt
    } 
    // Dưới 33.5°C -> TẮT QUẠT
    else if (currentTemp < (setTemperature - 1.5) && isFanOn) {
      isFanOn = false;
      tone(BUZZER_PIN, 440, 200); // Kêu bíp báo tắt quạt
    }
  }

  // Điều khiển Relay và LED
  digitalWrite(RELAY_PIN, isFanOn ? LOW : HIGH);
  digitalWrite(LED_FAN_PIN, isFanOn ? HIGH : LOW);

  // Hiệu ứng cánh quạt
  if (isFanOn && (millis() - lastAnimTime > 120)) {
    lastAnimTime = millis();
    fanFrame = (fanFrame + 1) % 2;
  }

  // 4. Cập nhật giao diện OLED
  renderUI();
}

void renderUI() {
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  display.drawLine(0, 14, 128, 14, SSD1306_WHITE);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 3);
  display.print(F("NHIET DO PHONG"));

  display.setCursor(85, 3);
  if (isAutoMode) display.print(F("[AUTO]"));
  else display.print(F("[MANU]"));

  if (sensorError) {
    display.setCursor(15, 28);
    display.print(F("LOI CAM BIEN!"));
    display.setCursor(15, 42);
    display.print(F("Kiem tra D2/VCC"));
  } else {
    // Hiển thị nhiệt độ đo thực tế
    display.setTextSize(2);
    display.setCursor(15, 20);
    display.print(currentTemp, 1);
    display.setTextSize(1);
    display.print((char)247);
    display.print(F("C"));

    display.setCursor(80, 22);
    display.print(F("H:"));
    display.print((int)currentHumidity);
    display.print(F("%"));

    // Vẽ biểu tượng quạt
    display.drawCircle(110, 28, 6, SSD1306_WHITE);
    if (isFanOn) {
      if (fanFrame == 0) display.drawLine(104, 28, 116, 28, SSD1306_WHITE);
      else display.drawLine(110, 22, 110, 34, SSD1306_WHITE);
    }

    display.drawLine(10, 42, 118, 42, SSD1306_WHITE);

    // Hiển thị ngưỡng bật quạt
    display.setCursor(15, 48);
    if (isAutoMode) {
      display.print(F("Nguong bat: "));
      display.print(setTemperature, 0); // Sẽ hiện đúng 35C
      display.print(F("C"));
    } else {
      display.print(F("Chieu: Nut 2 Bat/Tat"));
    }
  }

  display.display();
}