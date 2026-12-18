#include <SoftwareSerial.h>
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// 1. Cấu hình chân kết nối
SoftwareSerial BT(2, 3);   // D2 = TX (HC-05), D3 = RX (HC-05 qua cầu phân áp)

const int FAN_RELAY  = 4;  // Module Relay điều khiển Quạt 5V
const int LIGHT_PIN  = 5;  // Đèn LED trắng nối trực tiếp chân D5 (không relay)
const int LED_RING_PIN = 6;// Chân DI của Vòng LED tròn (NeoPixel)
const int SERVO_PIN  = 9;  // Chân tín hiệu điều khiển Servo cửa

const int NUMPIXELS  = 9;  // Vòng LED 9 bit

// 2. Khai báo đối tượng
Servo doorServo;
Adafruit_NeoPixel pixels(NUMPIXELS, LED_RING_PIN, NEO_GRB + NEO_KHZ800);

char command;

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  // Cấu hình chân Output
  pinMode(FAN_RELAY, OUTPUT);
  pinMode(LIGHT_PIN, OUTPUT);

  // Trạng thái ban đầu: Tắt toàn bộ thiết bị
  digitalWrite(FAN_RELAY, HIGH); // Relay kích LOW -> để HIGH để TẮT
  digitalWrite(LIGHT_PIN, LOW);  // LED nối trực tiếp -> để LOW để TẮT

  // Khởi tạo Servo cửa
  doorServo.attach(SERVO_PIN);
  doorServo.write(0);            // 0 độ: Cửa ĐÓNG

  // Khởi tạo Vòng LED tròn
  pixels.begin();
  pixels.show();                 // Tắt hết LED
  
  Serial.println(F("=== HE THONG BLUETOOTH DA SAN SANG ==="));
}

void loop() {
  if (BT.available() > 0) {
    command = BT.read();
    Serial.print(F("Lenh nhan duoc: "));
    Serial.println(command);

    switch (command) {
      // ----------------------------------------------------
      // SWITCH 1: QUẠT 5V (Điều khiển qua Relay)
      // ----------------------------------------------------
      case '1': // Switch 1 ON
        digitalWrite(FAN_RELAY, LOW); 
        BT.println("QUAT: ON");
        break;
      case '2': // Switch 1 OFF
        digitalWrite(FAN_RELAY, HIGH); 
        BT.println("QUAT: OFF");
        break;

      // ----------------------------------------------------
      // SWITCH 2: ĐÈN LED TRẮNG (Nối trực tiếp chân D5)
      // ----------------------------------------------------
      case '3': // Switch 2 ON
        digitalWrite(LIGHT_PIN, HIGH); 
        BT.println("DEN: ON");
        break;
      case '4': // Switch 2 OFF
        digitalWrite(LIGHT_PIN, LOW); 
        BT.println("DEN: OFF");
        break;

      // ----------------------------------------------------
      // SWITCH 3: VÒNG LED TRÒN 9 BIT (Hiển thị hoa văn)
      // ----------------------------------------------------
      case '5': // Switch 3 ON -> Chạy hiệu ứng hoa văn
        runLEDAnimation();
        BT.println("VONG_LED: ON");
        break;
      case '6': // Switch 3 OFF -> Tắt toàn bộ LED
        setAllLEDs(pixels.Color(0, 0, 0));
        BT.println("VONG_LED: OFF");
        break;

      // ----------------------------------------------------
      // SWITCH 4: ĐỘNG CƠ SERVO (Đóng / Mở cửa)
      // ----------------------------------------------------
      case '7': // Switch 4 ON -> Mở cửa (Góc 90 độ)
        doorServo.write(90); 
        BT.println("CUA: MO");
        break;
      case '8': // Switch 4 OFF -> Đóng cửa (Góc 0 độ)
        doorServo.write(0);  
        BT.println("CUA: DONG");
        break;
        
      default:
        break;
    }
  }
}

// Hàm tạo hiệu ứng sáng vòng LED 9 bit
void runLEDAnimation() {
  for (int i = 0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(i, pixels.Color(0, 180, 200)); // Màu xanh sáng
    pixels.show();
    delay(80);
  }
}

// Hàm tắt/đổi màu nhanh toàn bộ LED
void setAllLEDs(uint32_t color) {
  for (int i = 0; i < pixels.numPixels(); i++) {
    pixels.setPixelColor(i, color);
  }
  pixels.show();
}