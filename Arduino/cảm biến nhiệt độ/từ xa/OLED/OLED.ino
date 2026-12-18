#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Khai bao Bluetooth HC-05
SoftwareSerial BTSerial(2, 3); // D2 noi TX HC-05, D3 noi RX HC-05

// Khai bao man hinh OLED 128x64 I2C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

float temp = 0.0;
float hum = 0.0;
bool isConnected = false;
unsigned long lastReceiveTime = 0;

void updateOLED();

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);

  // Khoi tao man hinh OLED dia chi 0x3C
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Khong tim thay man hinh OLED!"));
    while (1);
  }

  // Man hinh chao mung
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(12, 18);
  display.println(F("TRAM THOI TIET"));
  display.setCursor(22, 36);
  display.println(F("KHONG DAY..."));
  display.display();
  delay(2000);
}

void loop() {
  // Kiem tra du lieu gui ve tu Bluetooth
  if (BTSerial.available() > 0) {
    // Tim ky tu bat dau goi tin '<'
    if (BTSerial.read() == '<') {
      String dataStr = BTSerial.readStringUntil('>'); // Doc den ky tu '>'
      
      int commaIndex = dataStr.indexOf(',');
      if (commaIndex > 0) {
        String tempStr = dataStr.substring(0, commaIndex);
        String humStr = dataStr.substring(commaIndex + 1);
        
        temp = tempStr.toFloat();
        hum = humStr.toFloat();
        
        isConnected = true;
        lastReceiveTime = millis();
        
        Serial.print(F("Nhan duoc -> Nhiet do: "));
        Serial.print(temp);
        Serial.print(F(" C | Do am: "));
        Serial.print(hum);
        Serial.println(F(" %"));
      }
    }
  }

  // Neu qua 6 giay khong nhan duoc du lieu moi -> Bao mat ket noi
  if (millis() - lastReceiveTime > 6000) {
    isConnected = false;
  }

  updateOLED();
  delay(200);
}

void updateOLED() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Dong tieu de
  display.setTextSize(1);
  display.setCursor(8, 0);
  display.print(F("WEATHER STATION"));
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  if (isConnected) {
    // Hien thi Nhiet do
    display.setTextSize(1);
    display.setCursor(0, 18);
    display.print(F("Nhiet do:"));
    
    display.setTextSize(2);
    display.setCursor(58, 15);
    display.print(temp, 1);
    display.setTextSize(1);
    display.print(F(" C"));

    // Hien thi Do am
    display.setTextSize(1);
    display.setCursor(0, 42);
    display.print(F("Do am   :"));
    
    display.setTextSize(2);
    display.setCursor(58, 39);
    display.print(hum, 0);
    display.setTextSize(1);
    display.print(F(" %"));
  } else {
    // Man hinh cho khi chua ket noi duoc voi tram phat
    display.setTextSize(1);
    display.setCursor(15, 28);
    display.println(F("Dang cho tin hieu"));
    display.setCursor(28, 42);
    display.println(F("Bluetooth..."));
  }

  display.display();
}