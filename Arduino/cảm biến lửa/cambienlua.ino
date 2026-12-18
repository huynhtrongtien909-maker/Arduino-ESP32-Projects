// 1. Khai báo các chân kết nối
const int FLAME_DIGITAL = 2; // Chân DO cảm biến lửa
const int FLAME_ANALOG = A0;  // Chân AO cảm biến lửa
const int BUZZER = 8;         // Chân còi báo động
const int LED_ALERT = 9;      // Chân đèn LED đỏ

void setup() {
  // 2. Thiết lập chế độ chân (Input / Output)
  pinMode(FLAME_DIGITAL, INPUT);
  pinMode(FLAME_ANALOG, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LED_ALERT, OUTPUT);

  // Khởi tạo cổng Serial để theo dõi dữ liệu trên máy tính
  Serial.begin(9600);
  Serial.println("--- HE THONG BAO CHAY THONG MINH KHOI DONG RAO ---");
}

void loop() {
  // 3. Đọc dữ liệu từ cảm biến lửa
  int isFlameDetected = digitalRead(FLAME_DIGITAL); // Mức LOW = Có lửa, HIGH = An toàn
  int flameValue = analogRead(FLAME_ANALOG);       // Giá trị từ 0 (Lửa rất lớn) đến 1023 (Không có lửa)

  // In giá trị lên Serial Monitor để kiểm tra độ nhạy
  Serial.print("Trang thai DO: ");
  Serial.print(isFlameDetected == LOW ? "CO LUA ! " : "AN TOAN   ");
  Serial.print(" | Gia tri Analog (AO): ");
  Serial.println(flameValue);

  // 4. Xử lý thuật toán báo động thông minh theo 3 cấp độ
  
  if (flameValue <= 300 || isFlameDetected == LOW) {
    // --- CẤP ĐỘ 3: CHÁY LỚN HOẶC Ở RẤT GẦN ---
    // Còi hú liên tục, LED sáng đỏ rực không ngắt
    digitalWrite(BUZZER, HIGH);
    digitalWrite(LED_ALERT, HIGH);
    Serial.println(">>> NGUY HIEM: BAO DONG CAP DO KHAN CAP!!! <<<");
  } 
  else if (flameValue > 300 && flameValue <= 700) {
    // --- CẤP ĐỘ 2: CÓ TIA LỬA NHỎ HOẶC Ở XA ---
    // Còi kêu và LED chớp nháy nhanh dồn dập
    digitalWrite(BUZZER, HIGH);
    digitalWrite(LED_ALERT, HIGH);
    delay(100);
    digitalWrite(BUZZER, LOW);
    digitalWrite(LED_ALERT, LOW);
    delay(100);
    Serial.println(">>> CANH BAO: Phat hien nguon nhiet nghi van <<<");
  } 
  else {
    // --- CẤP ĐỘ 1: AN TOÀN ---
    // Tắt toàn bộ thiết bị cảnh báo
    digitalWrite(BUZZER, LOW);
    digitalWrite(LED_ALERT, LOW);
  }

  delay(100); // Đợi 100ms trước khi lặp lại chu kỳ mới
}
