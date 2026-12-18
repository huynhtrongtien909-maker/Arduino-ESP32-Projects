#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Servo.h>

// Định nghĩa thông số màn hình OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Định nghĩa các chân kết nối
const int touchPin = 2;    // Cảm biến chạm TTP223
const int buzzerPin = 3;   // Còi Buzzer
const int ledPin = 4;      // Đèn LED báo hiệu
const int btnOpenPin = 5;  // Nút nhấn Mở cửa (Nút 1)
const int btnDenyPin = 6;  // Nút nhấn Từ chối (Nút 2)
const int servoPin = 9;    // Động cơ Servo

Servo doorServo;

// Các biến trạng thái
bool isWaitingForAction = false; 
unsigned long doorOpenTime = 0;
bool isDoorOpen = false;
const int openDuration = 10000; // Thời gian mở cửa 10 giây (10000 ms)
unsigned long blinkTimer = 0;
bool blinkState = false;

// KHAI BÁO NGUYÊN MẪU HÀM (Khắc phục lỗi 'not declared in this scope')
void triggerBell();
void openDoor();
void denyAccess();
void closeDoor();
void showWaitScreen();

void setup() {
  Serial.begin(9600);
  
  // Khởi tạo các chân I/O
  pinMode(touchPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(btnOpenPin, INPUT_PULLUP); 
  pinMode(btnDenyPin, INPUT_PULLUP); 
  
  digitalWrite(buzzerPin, LOW);
  digitalWrite(ledPin, LOW);
  
  // Khởi tạo Servo
  doorServo.attach(servoPin);
  doorServo.write(0); // Mặc định đóng cửa (0 độ)
  
  // Khởi tạo màn hình OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("Loi OLED SSD1306"));
    for(;;); 
  }
  
  showWaitScreen();
}

void loop() {
  // 1. Quá trình kiểm tra cửa đang mở
  if (isDoorOpen) {
    if (millis() - doorOpenTime >= openDuration) {
      closeDoor(); // Tự động đóng cửa sau 10s
    }
    return;
  }

  // 2. Chờ thao tác sau khi có người chạm chuông
  if (isWaitingForAction) {
    // Tạo hiệu ứng nhấp nháy LED báo động
    if (millis() - blinkTimer > 500) {
      blinkTimer = millis();
      blinkState = !blinkState;
      digitalWrite(ledPin, blinkState);
    }
    
    int btnOpenState = digitalRead(btnOpenPin);
    int btnDenyState = digitalRead(btnDenyPin);
    
    if (btnOpenState == LOW) {
      digitalWrite(ledPin, LOW); 
      openDoor();
      delay(200); 
    } else if (btnDenyState == LOW) {
      digitalWrite(ledPin, LOW); 
      denyAccess();
      delay(200);
    }
    return; 
  }

  // 3. Đọc trạng thái cảm biến chạm TTP223
  int touchState = digitalRead(touchPin);
  if (touchState == HIGH) {
    triggerBell();
  }
}

// ================= ĐỊNH NGHĨA CÁC HÀM XỬ LÝ =================

// Hàm hiển thị màn hình chờ ban đầu
void showWaitScreen() {
  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.drawLine(0, 32, SCREEN_WIDTH, 32, SSD1306_WHITE);
  
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 12);
  display.println(F("HE THONG KHOA CUA"));
  
  display.setCursor(20, 45);
  display.println(F("Dang cho khach..."));
  
  display.display();
}

// Hàm xử lý Đóng cửa
void closeDoor() {
  doorServo.write(0); // Quay servo về góc 0 độ
  isDoorOpen = false;
  showWaitScreen();
}

// Hàm xử lý Mở cửa
void openDoor() {
  display.clearDisplay();
  display.drawRoundRect(10, 10, 108, 44, 5, SSD1306_WHITE);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 25);
  display.println(F("MO CUA..."));
  display.display();
  
  doorServo.write(90); // Quay servo góc 90 độ
  
  isDoorOpen = true;
  isWaitingForAction = false;
  doorOpenTime = millis(); 
}

// Hàm xử lý Từ chối
void denyAccess() {
  display.clearDisplay();
  display.fillCircle(SCREEN_WIDTH/2, 20, 15, SSD1306_WHITE);
  display.setTextSize(2);
  display.setTextColor(SSD1306_BLACK); 
  display.setCursor(SCREEN_WIDTH/2 - 5, 13);
  display.print("X");
  
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(25, 45);
  display.println(F("TU CHOI"));
  display.display();
  
  delay(2000); 
  showWaitScreen(); 
  isWaitingForAction = false;
}

// Hàm xử lý khi có người chạm chuông
void triggerBell() {
  digitalWrite(ledPin, HIGH);
  digitalWrite(buzzerPin, HIGH);
  delay(200);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(ledPin, LOW);
  delay(100);
  digitalWrite(buzzerPin, HIGH);
  digitalWrite(ledPin, HIGH);
  delay(200);
  digitalWrite(buzzerPin, LOW);
  
  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.fillRect(2, 2, SCREEN_WIDTH-4, 20, SSD1306_WHITE);
  
  display.setTextSize(2);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(10, 5);
  display.println(F("CO KHACH!"));
  
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 30);
  display.println(F("> Nut 1: Mo Cua"));
  display.setCursor(10, 45);
  display.println(F("> Nut 2: Tu Choi"));
  
  display.display();
  
  isWaitingForAction = true;
  blinkTimer = millis();
  
  while(digitalRead(touchPin) == HIGH) { delay(50); } 
}