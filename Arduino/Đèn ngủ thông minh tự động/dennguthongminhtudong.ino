#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Định nghĩa chân kết nối trên đế mở rộng Arduino Nano
#define LDRPIN A0       // Chân S của mô-đun quang trở nối vào cụm A0
#define LIGHT_RELAY 5   // Chân IN của Relay Đèn LED nối vào cụm D5

// Thiết lập màn hình LCD với địa chỉ 0x27 chính xác của bạn
LiquidCrystal_I2C lcd(0x27, 16, 2); 

void setup() {
  // Cấu hình chân điều khiển Relay là Đầu ra
  pinMode(LIGHT_RELAY, OUTPUT);
  
  // Mặc định xuất mức CAO (HIGH) để TẮT đèn khi vừa khởi động
  digitalWrite(LIGHT_RELAY, HIGH); 

  // --- CẤU HÌNH ĐỒNG BỘ PHẦN CỨNG LCD CHỐNG NGƯỢC ---
  Wire.begin();
  lcd.init();
  
  // Lệnh ép màn hình hiển thị ký tự chạy từ trái sang phải theo thứ tự chuẩn
  lcd.leftToRight(); 
  
  lcd.backlight(); // Bật đèn nền
  lcd.clear();     // Giải phóng toàn bộ bộ nhớ đệm bị lỗi trước đó
  
  // Chạy thử ký tự test lúc khởi động
  lcd.setCursor(0, 0);
  lcd.print("He thong: READY");
  delay(1500);
  lcd.clear();
}

void loop() {
  int lightVal = analogRead(LDRPIN); // Đọc giá trị từ cảm biến ánh sáng

  // DÒNG 1: Hiển thị giá trị ánh sáng thực tế
  lcd.setCursor(0, 0);
  lcd.print("Anh sang: ");
  lcd.print(lightVal);
  lcd.print("    "); // Khoảng trắng để xóa ký tự thừa khi số thay đổi

  // DÒNG 2: Logic điều khiển Đèn theo cảm biến ánh sáng
  // TRỜI TỐI: Giá trị từ cảm biến quang trở (S, -, R1) TĂNG CAO vượt mức 600
  if (lightVal > 600) { 
    digitalWrite(LIGHT_RELAY, LOW);  // Xuất mức THẤP (LOW) để BẬT Đèn
    lcd.setCursor(0, 1);
    lcd.print("DEN: ON      ");
  } 
  // TRỜI SÁNG: Giá trị ánh sáng giảm xuống dưới mức 600
  else {
    digitalWrite(LIGHT_RELAY, HIGH); // Xuất mức CAO (HIGH) để TẮT Đèn
    lcd.setCursor(0, 1);
    lcd.print("DEN: OFF     ");
  }

  delay(300); // Cập nhật trạng thái sau mỗi 0.3 giây
}
