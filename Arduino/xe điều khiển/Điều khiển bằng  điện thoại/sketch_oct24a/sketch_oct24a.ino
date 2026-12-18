#include <SoftwareSerial.h>

// Khai báo chân Bluetooth HC-05 (RX nối D3 qua cầu phân áp, TX nối D2)
SoftwareSerial BTSerial(2, 3); 

// Khai báo chân L298N
const int ENA = 9;  // PWM bánh trái
const int ENB = 10; // PWM bánh phải
const int IN1 = 4;  // Động cơ trái
const int IN2 = 5;  // Động cơ trái
const int IN3 = 6;  // Động cơ phải
const int IN4 = 7;  // Động cơ phải

// Khai báo chân còi và đèn
const int BUZZER_PIN = 8;
const int LIGHT_PIN = 12;

// Biến lưu tốc độ mặc định (từ 0 đến 255)
int motorSpeed = 180; 

// Biến trạng thái bật/tắt (Toggle) cho còi và đèn
bool buzzerState = false;
bool lightState = false;

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LIGHT_PIN, OUTPUT);

  // Thiết lập tốc độ ban đầu cho động cơ
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  
  Serial.println("XE BLUETOOTH DA SAN SANG!");
}

void loop() {
  if (BTSerial.available() > 0) {
    char command = BTSerial.read();
    Serial.print("Lenh nhan: ");
    Serial.println(command);

    // 1. Xử lý thay đổi tốc độ từ mức 1 đến 10
    switch (command) {
      case '1': motorSpeed = 70;  break;
      case '2': motorSpeed = 90;  break;
      case '3': motorSpeed = 110; break;
      case '4': motorSpeed = 130; break;
      case '5': motorSpeed = 150; break;
      case '6': motorSpeed = 175; break;
      case '7': motorSpeed = 200; break;
      case '8': motorSpeed = 220; break;
      case '9': motorSpeed = 240; break;
      case '0': 
      case 'q': motorSpeed = 255; break; // Mức 10 tối đa

      // 2. Điều hướng xe
      case 'F': moveForward(); break;
      case 'B': moveBackward(); break;
      case 'L': turnLeft(); break;
      case 'R': turnRight(); break;
      case 'S': stopCar(); break;

      // 3. CÒI: Bấm lần 1 kêu, bấm lần 2 tắt
      case 'Y': 
      case 'y':
        buzzerState = !buzzerState;
        digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
        break;

      // 4. ĐÈN: Bấm lần 1 sáng, bấm lần 2 tắt
      case 'X': 
      case 'x':
        lightState = !lightState;
        digitalWrite(LIGHT_PIN, lightState ? HIGH : LOW);
        break;
    }

    // Cập nhật tốc độ mới cho cả hai động cơ ngay lập tức
    analogWrite(ENA, motorSpeed);
    analogWrite(ENB, motorSpeed);
  }
}

// Hàm cho xe tiến (OUT1(-), OUT2(+) và OUT3(+), OUT4(-))
void moveForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// Hàm cho xe lùi
void moveBackward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// Hàm quay trái tại chỗ
void turnLeft() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// Hàm quay phải tại chỗ
void turnRight() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// Hàm dừng xe
void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}