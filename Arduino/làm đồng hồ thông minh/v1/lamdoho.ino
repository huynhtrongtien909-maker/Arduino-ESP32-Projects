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

// Chân cắm còi Buzzer 5V loại 2 chân trên mạch mở rộng
#define BUZZER_PIN 3 

const char* daysOfWeek[] = {"Chu Nhat", "Thu Hai", "Thu Ba", "Thu Tu", "Thu Nam", "Thu Sau", "Thu Bay"};
int lastSecond = -1;

// Biến điều khiển còi chip đếm thời gian bằng millis() để không gây trễ giờ
unsigned long buzzerOnTime = 0;
bool isBuzzerCounting = false;

void setup() {
  Serial.begin(9600);
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Tắt còi khi vừa khởi động

  // Khởi động màn hình OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Khong tim thay oled"));
    for(;;);
  }
  
  // Khởi động module RTC
  if (!rtc.begin()) {
    Serial.println(F("Khong tim thay RTC"));
    while (1);
  }

  // KHÔNG CÓ LỆNH RTC.ADJUST() TẠI ĐÂY
  // Đồng hồ chạy độc lập vĩnh viễn bằng thời gian lưu trong viên pin dự phòng của module TG
  
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  DateTime now = rtc.now(); // Đọc thời gian hiện tại từ chip RTC
  unsigned long currentMillis = millis();

  // 1. PHÁT HIỆN ĐỔI GIÂY - BẬT CÒI KÊU TÍCH TẮC
  if (now.second() != lastSecond) {
    digitalWrite(BUZZER_PIN, HIGH); // Bật còi Buzzer 5V
    buzzerOnTime = currentMillis;  // Ghi lại mốc thời gian bắt đầu bật
    isBuzzerCounting = true;
    lastSecond = now.second(); 
  }

  // 2. TỰ ĐỘNG TẮT CÒI SAU 2 MILI-GIÂY KHÔNG DÙNG DELAY
  if (isBuzzerCounting && (currentMillis - buzzerOnTime >= 2)) {
    digitalWrite(BUZZER_PIN, LOW);  // Tắt còi
    isBuzzerCounting = false;
  }

  // 3. HIỂN THỊ THÔNG TIN LÊN OLED
  display.clearDisplay();

  // Hiển thị Thứ (Góc trên bên trái)
  display.setTextSize(1);
  display.setCursor(0, 2);
  display.print(daysOfWeek[now.dayOfTheWeek()]);

  // Hiển thị Ngày / Tháng / Năm (Góc trên bên phải)
  display.setCursor(65, 2);
  if(now.day() < 10) display.print('0');
  display.print(now.day());
  display.print('/');
  if(now.month() < 10) display.print('0');
  display.print(now.month());
  display.print('/');
  display.print(now.year() % 100); // Lấy 2 số cuối của năm

  // Đường kẻ ngang trang trí phân cách
  display.drawFastHLine(0, 14, 128, SSD1306_WHITE);

  // Hiển thị GIỜ : PHÚT : GIÂY (Chữ to nằm chính giữa màn hình)
  display.setTextSize(2);
  display.setCursor(16, 30);
  
  if(now.hour() < 10) display.print('0');
  display.print(now.hour());
  display.print(':');
  
  if(now.minute() < 10) display.print('0');
  display.print(now.minute());
  display.print(':');
  
  if(now.second() < 10) display.print('0');
  display.print(now.second());

  display.display(); // Xuất toàn bộ dữ liệu ra màn hình
}
