#include <Arduino.h>
#include <IRremote.hpp>

const int IR_RECEIVE_PIN = 2; // Chân D2 nối với mắt nhận VS1838B

// Các chân điều khiển Module L298N
const int ENA = 9;  // Chân PWM điều khiển tốc độ quạt (nhớ rút Jumper Cap trên L298N)
const int IN1 = 7;  // Chân điều khiển chiều quay 1
const int IN2 = 8;  // Chân điều khiển chiều quay 2

// Các mã Hex chính xác từ Remote của bạn:
#define BUTTON_0    0x19  // Nút 0: Dừng / Tắt quạt
#define BUTTON_1    0x45  // Nút 1: Gió nhẹ
#define BUTTON_2    0x46  // Nút 2: Gió vừa
#define BUTTON_3    0x47  // Nút 3: Gió mạnh

void setup() {
  Serial.begin(115200);
  
  // Cấu hình các chân điều khiển L298N là ngõ ra
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  
  // Cố định chiều quay cho quạt DC 12V
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  
  // Ban đầu khởi động ở trạng thái tắt quạt
  analogWrite(ENA, 0);

  // Khởi động mắt nhận hồng ngoại
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  
  Serial.println(F("=== HE THONG QUAT 12V L298N & IR SAN SANG ==="));
}

void loop() {
  // Kiểm tra xem có tín hiệu hồng ngoại gửi đến hay không
  if (IrReceiver.decode()) {
    unsigned long cmd = IrReceiver.decodedIRData.command;
    
    // In mã HEX nhận được ra Serial Monitor để theo dõi
    Serial.print(F("Ma Hex nhan duoc: 0x"));
    Serial.println(cmd, HEX);

    if (cmd != 0) { // Bỏ qua mã rác hoặc tín hiệu giữ phím
      switch (cmd) {
        case BUTTON_0:
          analogWrite(ENA, 0); // Đưa PWM về 0 để dừng quạt
          Serial.println(F("-> [NUT 0]: DUNG QUAT HOAN TOAN"));
          break;
          
        case BUTTON_1:
          analogWrite(ENA, 120); // PWM 120 - Gió nhẹ (~45% công suất)
          Serial.println(F("-> [NUT 1]: CAP DO 1 - Gió nhẹ"));
          break;
          
        case BUTTON_2:
          analogWrite(ENA, 180); // PWM 180 - Gió vừa (~70% công suất)
          Serial.println(F("-> [NUT 2]: CAP DO 2 - Gió vừa"));
          break;
          
        case BUTTON_3:
          analogWrite(ENA, 255); // PWM 255 - Gió mạnh tối đa (100% công suất)
          Serial.println(F("-> [NUT 3]: CAP DO 3 - Gió mạnh"));
          break;
          
        default:
          Serial.println(F("Phim bấm không được định nghĩa cho quạt!"));
          break;
      }
    }

    // Sẵn sàng nhận tín hiệu tiếp theo từ remote
    IrReceiver.resume(); 
  }
}