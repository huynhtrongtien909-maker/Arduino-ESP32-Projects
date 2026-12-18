#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Khởi tạo màn hình LCD 16x2, địa chỉ I2C thường là 0x27 hoặc 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Định nghĩa chân kết nối cảm biến khoảng cách
const int trigPin = 2;
const int echoPin = 3;

void setup() {
  Serial.begin(115200);
  
  // Cấu hình chân cảm biến
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Khởi tạo màn hình LCD
  lcd.init();                      
  lcd.backlight(); // Bật đèn nền LCD
  
  // Hiển thị thông tin khởi động
  lcd.setCursor(0, 0);
  lcd.print(" THUOC DO DIEN TU ");
  lcd.setCursor(0, 1);
  lcd.print("  Dang khoi dong  ");
  delay(2000);
  lcd.clear();
}

void loop() {
  // Phát một xung điện 10 micro giây từ chân Trig
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Đo thời gian sóng âm phản hồi về chân Echo (tính bằng micro giây)
  long duration = pulseIn(echoPin, HIGH);

  // Tính khoảng cách (cm)
  float distance = duration * 0.034 / 2;

  // Hiển thị kết quả lên màn hình LCD 1602
  lcd.setCursor(0, 0);
  lcd.print("Dist: ");
  if (distance >= 400 || distance <= 2) {
    lcd.print("Out range   ");
  } else {
    lcd.print(distance, 1);
    lcd.print(" cm    ");
  }

  // Dòng thứ 2 hiển thị trạng thái
  lcd.setCursor(0, 1);
  if (distance > 0 && distance < 10) {
    lcd.print("Trang thai: Gan! ");
  } else if (distance >= 400) {
    lcd.print("Trang thai: Xa   ");
  } else {
    lcd.print("Trang thai: San sang");
  }
  
  delay(300); // Đợi 0.3 giây trước lần đo tiếp theo
}