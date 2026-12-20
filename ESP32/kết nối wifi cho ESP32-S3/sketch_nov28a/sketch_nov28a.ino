#include <WiFi.h>

// Thay đổi thông tin WiFi của bạn tại đây
const char* ssid = "Nhập tên wifi của bạn";
const char* password = "Mật khẩu wifi của bạn";

// Định nghĩa chân LED RGB trên ESP32-S3 (Thường là chân 48 hoặc 38 tùy phiên bản bo mạch)
#define LED_PIN RGB_BUILTIN 

// Các biến phục vụ việc nhấp nháy đèn không dùng delay()
unsigned long previousMillis = 0;
const long interval = 500; // Tốc độ nháy đèn (500ms sáng, 500ms tắt)
bool ledState = false;

void setup() {
  Serial.begin(115200);
  delay(10);

  // Bật nguồn cho mạch LED tích hợp (nếu bo mạch của bạn yêu cầu)
  #ifdef RGB_PWR
    pinMode(RGB_PWR, OUTPUT);
    digitalWrite(RGB_PWR, HIGH);
  #endif

  Serial.println();
  Serial.print("Dang ket noi vao mang: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  // Đèn đứng im màu ĐỎ trong khi đang đợi kết nối WiFi
  neopixelWrite(LED_PIN, 50, 0, 0); // Đỏ nhẹ (R=50, G=0, B=0)

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi da duoc ket noi!");
  Serial.print("Dia chi IP: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Nếu WiFi kết nối thành công, bắt đầu nhấp nháy đèn XANH LÁ
  if (WiFi.status() == WL_CONNECTED) {
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
      ledState = !ledState; // Đảo trạng thái đèn

      if (ledState) {
        // Bật đèn màu XANH LÁ (Green = 50), giữ độ sáng vừa phải để không bị chói
        neopixelWrite(LED_PIN, 0, 50, 0); 
      } else {
        // Tắt đèn hoàn toàn (R=0, G=0, B=0)
        neopixelWrite(LED_PIN, 0, 0, 0); 
      }
    }
  } else {
    // Nếu mất kết nối WiFi giữa chừng, đèn lập tức chuyển sang màu ĐỎ cảnh báo
    neopixelWrite(LED_PIN, 50, 0, 0);
  }

  // Bạn có thể viết thêm các logic chương trình khác ở đây mà không sợ bị delay() làm gián đoạn
}
