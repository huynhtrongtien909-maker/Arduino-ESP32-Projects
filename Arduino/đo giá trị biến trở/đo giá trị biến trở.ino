#include <Wire.h> 
#include <LiquidCrystal_I2C.h>

// Khởi tạo màn hình LCD1602 với địa chỉ I2C thông dụng là 0x27 (hoặc 0x3F)
// Nếu màn hình không hiển thị chữ, bạn hãy thử đổi 0x27 thành 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int potentiometerPin = A0; // Khai báo chân đọc Biến trở là A0
int potValue = 0;                // Biến lưu giá trị đọc được

void setup() {
  lcd.init();                    // Khởi động màn hình LCD
  lcd.backlight();               // Bật đèn nền LCD
  
  // Hiển thị lời chào ban đầu
  lcd.setCursor(0, 0);           // Đặt con trỏ tại cột 0, dòng 0
  lcd.print("  Arduino Nano  ");
  lcd.setCursor(0, 1);           // Đặt con trỏ tại cột 0, dòng 1
  lcd.print(" LCD I2C Ready! ");
  delay(2000);                   // Chờ 2 giây
  lcd.clear();                   // Xóa màn hình
}

void loop() {
  // Đọc giá trị Analog từ module biến trở (Giá trị từ 0 - 1023)
  potValue = analogRead(potentiometerPin);
  
  // Hiển thị dòng chữ cố định ở dòng 1
  lcd.setCursor(0, 0);
  lcd.print("Bien Tro Analog:");
  
  // Hiển thị giá trị thay đổi ở dòng 2
  lcd.setCursor(0, 1);
  lcd.print("Gia tri: ");
  lcd.print(potValue);
  lcd.print("    "); // Thêm khoảng trắng để xóa các chữ số thừa khi giá trị giảm xuống
  
  delay(200); // Cập nhật dữ liệu mỗi 0.2 giây
}
