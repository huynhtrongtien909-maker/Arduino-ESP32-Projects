// Khai báo các chân kết nối linh kiện
const int gasPin = A0;     // Chân đọc dữ liệu từ cảm biến gas MQ-2
const int buzzerPin = 8;   // Chân điều khiển còi báo động (Buzzer)
const int ledPin = 13;     // Chân điều khiển đèn LED cảnh báo
const int fanPin = 7;      // Chân điều khiển Module Relay (để bật/tắt quạt 5V)

// Ngưỡng cảnh báo rò rỉ (Từ 300 trở lên sẽ kích hoạt báo động)
const int threshold = 300; 

void setup() {
  pinMode(gasPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(fanPin, OUTPUT);   // Thiết lập chân điều khiển quạt là đầu ra
  
  // TẮT QUẠT KHI MỚI KHỞI ĐỘNG:
  // Hầu hết các module Relay 5V hiện nay trên thị trường là loại kích mức THẤP (Active Low).
  // Vì vậy, ta xuất mức HIGH ban đầu để đảm bảo Relay KHÔNG đóng, quạt không tự quay khi vừa bật nguồn.
  digitalWrite(fanPin, HIGH); 
  
  // Khởi động cổng Serial để truyền dữ liệu lên máy tính
  // Bạn NHỚ CHỈNH cửa sổ Serial Monitor thành 9600 baud để không bị lỗi chữ rác nhé!
  Serial.begin(9600); 
}

void loop() {
  int gasValue = analogRead(gasPin); // Đọc giá trị nồng độ gas thực tế từ chân A0
  
  // In giá trị lên màn hình máy tính để bạn tiện theo dõi
  Serial.print("Nồng độ khí Gas hiện tại: ");
  Serial.println(gasValue);
  
  // KIỂM TRA ĐIỀU KIỆN CẢNH BÁO
  if (gasValue >= threshold) {
    // --- TRẠNG THÁI 1: PHÁT HIỆN RÒ RỈ GAS (GIÁ TRỊ >= 300) ---
    digitalWrite(ledPin, HIGH);    // Bật sáng đèn LED đỏ
    digitalWrite(fanPin, LOW);     // Kích mở Relay để cấp nguồn 5V cho Quạt quay hút mùi
    
    // Tạo tiếng còi kêu tít tít ngắt quãng liên tục để gây chú ý
    digitalWrite(buzzerPin, HIGH); 
    delay(100);
    digitalWrite(buzzerPin, LOW); 
    delay(100);
    
  } else {
    // --- TRẠNG THÁI 2: MÔI TRƯỜNG AN TOÀN (GIÁ TRỊ < 300) ---
    digitalWrite(ledPin, LOW);     // Tắt đèn LED
    digitalWrite(buzzerPin, LOW);  // Tắt còi báo động
    digitalWrite(fanPin, HIGH);    // Ngắt Relay để TẮT QUẠT hoàn toàn
    
    delay(500); // Nếu an toàn, đợi 0.5 giây rồi mới tiến hành đo lại
  }
}
