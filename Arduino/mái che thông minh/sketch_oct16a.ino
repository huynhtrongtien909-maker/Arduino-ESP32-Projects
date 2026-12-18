#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const int rainSensorPin = 2;  // Chân Digital cảm biến mưa TH029
const int in1 = 3;          // L298N IN1
const int in2 = 4;          // L298N IN2
const int buzzerPin = 5;    // Còi Buzzer 5V

bool isRainingLast = false;
unsigned long motorRunTime = 3000; // Thời gian chạy động cơ để cuốn/mở mái che (3 giây - tùy chỉnh theo cơ khí thực tế)

void stopMotor() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
}

void setup() {
  pinMode(rainSensorPin, INPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  
  stopMotor();

  // Khởi động màn hình OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Khoi dong Mai Che...");
  display.display();
  delay(1500);
}

void loop() {
  // Module TH029 thường xuất mức LOW khi có nước mưa, HIGH khi khô ráo
  int rainVal = digitalRead(rainSensorPin);
  bool currentRaining = (rainVal == LOW); 

  display.clearDisplay();
  display.setCursor(0,0);
  display.println("=== MAI CHE TU DONG ===");

  if (currentRaining) {
    display.setCursor(0, 16);
    display.println("Trang thai: CO MUA!");
    display.setCursor(0, 32);
    display.println("Hanh dong: DONG MAI");
    
    // Nếu vừa bắt đầu có mưa -> Kích hoạt đóng mái che
    if (!isRainingLast) {
      digitalWrite(buzzerPin, HIGH);
      delay(400);
      digitalWrite(buzzerPin, LOW);

      // Quay motor theo chiều ĐÓNG mái
      digitalWrite(in1, HIGH);
      digitalWrite(in2, LOW);
      delay(motorRunTime); // Chạy đủ thời gian cuốn bạt
      stopMotor();
      
      isRainingLast = true;
    }
  } else {
    display.setCursor(0, 16);
    display.println("Trang thai: TROI QUANG");
    display.setCursor(0, 32);
    display.println("Hanh dong: MO MAI");
    
    // Nếu từ mưa chuyển sang tạnh -> Kích hoạt mở mái cho cây đón nắng
    if (isRainingLast) {
      // Quay motor theo chiều MỞ mái (đảo chiều)
      digitalWrite(in1, LOW);
      digitalWrite(in2, HIGH);
      delay(motorRunTime); // Chạy đủ thời gian thả bạt
      stopMotor();
      
      isRainingLast = false;
    }
  }

  display.display();
  delay(500);
}