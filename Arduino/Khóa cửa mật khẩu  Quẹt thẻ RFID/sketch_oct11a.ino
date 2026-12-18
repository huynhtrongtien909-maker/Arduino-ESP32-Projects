#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>
#include <IRremote.h>
#include <SoftwareSerial.h>
#include <Servo.h>

#define RST_PIN 9
#define SS_PIN 10
MFRC522 mfrc522(SS_PIN, RST_PIN);

SoftwareSerial BTSerial(2, 3); 
Servo doorServo;
const int SERVO_PIN = 8; 
const int IR_RECEIVE_PIN = 4;
const int MOTION_PIN = 5;
const int LED_PIN = 6;
const int BUZZER_PIN = 7;
const int LIGHT_SENSOR_PIN = A0;

// THAY ĐỔI NGƯỠNG NÀY HOẶC BỎ QUA KIỂM TRA ÁNH SÁNG ĐỂ TEST
const int LIGHT_THRESHOLD = 500; 

LiquidCrystal_I2C lcd(0x27, 16, 2);

String masterPassword = "1909"; 
String inputPassword = "";
String validUID = "F0 D1 36 1F"; 

bool isSystemActive = false;
unsigned long motionActiveStartTime = 0;
const unsigned long activeDuration = 10000; 

unsigned long lastIrValue = 0;
unsigned long lastIrTime = 0;

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  
  doorServo.attach(SERVO_PIN);
  doorServo.write(0); 
  
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MOTION_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(LIGHT_SENSOR_PIN, INPUT);
  digitalWrite(LED_PIN, LOW); 

  lcd.init();                      
  lcd.backlight(); 
  
  showWaitScreen(); 
  BTSerial.println("HE THONG DA SAN SANG");
}

void loop() {
  if (BTSerial.available()) {
    char cmd = BTSerial.read();
    if (cmd == '1') {
      unlockDoor("DIEN_THOAI");
    }
  }

  // Đọc giá trị ánh sáng và chuyển động liên tục để theo dõi qua Serial Monitor
  int lightValue = analogRead(LIGHT_SENSOR_PIN); 
  int motionState = digitalRead(MOTION_PIN);

  // In ra Serial Monitor để bạn dễ dàng kiểm tra giá trị thực tế trong phòng
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 1000) {
    lastPrint = millis();
    Serial.print("Anh sang (AO): ");
    Serial.print(lightValue);
    Serial.print(" | Chuyen dong (SR602): ");
    Serial.println(motionState);
  }

  if (motionState == HIGH) {
    // TẠM THỜI: Nếu bạn muốn đèn SÁNG BẤT KỂ TRỜI SÁNG HAY TỐI để test, 
    // hãy xóa dòng điều kiện ánh sáng đi và để thẳng digitalWrite(LED_PIN, HIGH);
    if (lightValue < LIGHT_THRESHOLD) {
      digitalWrite(LED_PIN, HIGH); 
      Serial.println("-> Tro toi: Bat den LED!");
    } else {
      digitalWrite(LED_PIN, LOW);  
      Serial.println("-> Tro sang: Tat den LED!");
    }

    if (!isSystemActive) {
      isSystemActive = true;
      BTSerial.println("Thong bao: Co nguoi den gan!");
      showActiveScreen();
    }
    motionActiveStartTime = millis(); 
  }

  if (IrReceiver.decode()) {
    unsigned long irValue = IrReceiver.decodedIRData.command;
    
    if (irValue != 0 && irValue != 0xFFFFFFFF) {
      if (!(irValue == lastIrValue && millis() - lastIrTime < 300)) {
        lastIrValue = irValue;
        lastIrTime = millis();

        char key = convertIrToChar(irValue);
        
        if (key != '\0') {
          if (!isSystemActive) {
            isSystemActive = true;
            if (analogRead(LIGHT_SENSOR_PIN) < LIGHT_THRESHOLD) {
              digitalWrite(LED_PIN, HIGH);
            }
            showActiveScreen();
          }
          motionActiveStartTime = millis(); 

          if (key == '#') { 
            if (inputPassword == masterPassword) {
              unlockDoor("MAT_KHAU_IR");
            } else {
              wrongAction();
            }
            inputPassword = ""; 
          } else if (key == '*') { 
            inputPassword = "";
            beepShort();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Da xoa MK!");
            delay(1000);
            showActiveScreen();
            BTSerial.println("Da xoa chuoi nhap!");
          } else {
            inputPassword += key; 
            beepShort(); 
            lcd.setCursor(0, 1);
            lcd.print("MK: ");
            lcd.print(inputPassword);
            lcd.print("                "); 
          }
        }
      }
    }
    IrReceiver.resume(); 
  }

  if (isSystemActive) {
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
      String currentUID = "";
      for (byte i = 0; i < mfrc522.uid.size; i++) {
        currentUID += String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
        currentUID += String(mfrc522.uid.uidByte[i], HEX);
      }
      currentUID.trim();
      currentUID.toUpperCase();

      if (currentUID == validUID) {
        unlockDoor("THE_RFID");
      } else {
        wrongAction();
      }
      mfrc522.PICC_HaltA();
    }
  }

  if (isSystemActive && inputPassword.length() == 0 && (millis() - motionActiveStartTime > activeDuration)) {
    isSystemActive = false;
    digitalWrite(LED_PIN, LOW); 
    showWaitScreen();
    Serial.println("He thong tro ve trang thai cho.");
  }
}

char convertIrToChar(unsigned long code) {
  switch (code) {
    case 0x45: return '1'; 
    case 0x9:  return '9'; 
    case 0x19: return '0'; 
    case 0xD:  return '#'; 
    case 0x16: return '*'; 
    default:   return '\0';
  }
}

void showWaitScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("He Thong Cua");
  lcd.setCursor(0, 1);
  lcd.print("Thong Minh");
}

void showActiveScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("MO CUA: RFID/IR");
  lcd.setCursor(0, 1);
  lcd.print("MK: ");
}

void unlockDoor(String reason) {
  doorServo.write(90); 
  digitalWrite(BUZZER_PIN, HIGH);
  delay(200);
  digitalWrite(BUZZER_PIN, LOW);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" DA MO CUA!     ");
  lcd.setCursor(0, 1);
  if (reason == "DIEN_THOAI") {
    lcd.print("Bang: Dien thoai");
    BTSerial.println("Mo cua bang: Dien thoai");
  } else if (reason == "THE_RFID") {
    lcd.print("Bang: The RFID  ");
    BTSerial.println("Mo cua bang: The RFID");
  } else if (reason == "MAT_KHAU_IR") {
    lcd.print("Bang: Mat khau IR");
    BTSerial.println("Mo cua bang: Mat khau IR");
  }
  
  delay(5000); 
  
  doorServo.write(0); 
  inputPassword = ""; 
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  DA KHOA CUA   ");
  BTSerial.println("Trang thai: Da khoa cua");
  delay(1500);
  
  if (digitalRead(MOTION_PIN) == HIGH) {
    isSystemActive = true;
    motionActiveStartTime = millis();
    if (analogRead(LIGHT_SENSOR_PIN) < LIGHT_THRESHOLD) {
      digitalWrite(LED_PIN, HIGH);
    } else {
      digitalWrite(LED_PIN, LOW);
    }
    showActiveScreen();
  } else {
    isSystemActive = false;
    digitalWrite(LED_PIN, LOW);
    showWaitScreen();
  }
}

void wrongAction() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(500);
  digitalWrite(BUZZER_PIN, LOW);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  TU CHOI TRUY  ");
  lcd.setCursor(0, 1);
  lcd.print("    CAP SAI !   ");
  
  BTSerial.println("Canh bao: Truong cap bi tu choi!");
  delay(2000);
  
  inputPassword = ""; 
  if (isSystemActive) {
    showActiveScreen();
  } else {
    showWaitScreen();
  }
}

void beepShort() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(50);
  digitalWrite(BUZZER_PIN, LOW);
}