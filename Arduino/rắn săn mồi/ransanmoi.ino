#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h> // Thư viện lưu điểm vào bộ nhớ EEPROM

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Chân kết nối Joystick PS2
#define JOY_X  A0
#define JOY_Y  A1
#define JOY_SW 2

#define BLOCK_SIZE 4
#define MAX_LENGTH 100
#define EEPROM_ADDR 0 // Địa chỉ lưu điểm kỷ lục trong EEPROM

int snakeX[MAX_LENGTH];
int snakeY[MAX_LENGTH];
int snakeLength = 4;

int dirX = 1, dirY = 0;
int nextDirX = 1, nextDirY = 0; // Bộ đệm nhận lệnh điều khiển ngay lập tức

int foodX, foodY;
int score = 0;
int highScore = 0; // Biến lưu điểm cao nhất
bool gameOver = false;

unsigned long lastMoveTime = 0;
int moveInterval = 150; // TỐC ĐỘ RẮN: 150ms (Con số càng lớn rắn di chuyển càng chậm)

void spawnFood() {
  foodX = random(0, SCREEN_WIDTH / BLOCK_SIZE) * BLOCK_SIZE;
  foodY = random(0, SCREEN_HEIGHT / BLOCK_SIZE) * BLOCK_SIZE;
}

void resetGame() {
  snakeLength = 4;
  for (int i = 0; i < snakeLength; i++) {
    snakeX[i] = (SCREEN_WIDTH / 2) - i * BLOCK_SIZE;
    snakeY[i] = SCREEN_HEIGHT / 2;
  }
  dirX = 1; dirY = 0;
  nextDirX = 1; nextDirY = 0;
  score = 0;
  gameOver = false;
  spawnFood();
}

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  
  Wire.begin();
  Wire.setClock(400000L); // Tăng tốc độ giao tiếp màn hình OLED lên 400kHz (giảm độ trễ)

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;);
  }
  
  // Đọc điểm cao nhất từng lưu trong EEPROM
  EEPROM.get(EEPROM_ADDR, highScore);
  if (highScore < 0 || highScore > 9999) {
    highScore = 0;
    EEPROM.put(EEPROM_ADDR, highScore);
  }

  randomSeed(analogRead(A2)); // Tạo hạt giống ngẫu nhiên cho vị trí mồi
  resetGame();
}

// Hàm đọc Joystick liên tục với ngưỡng nhạy cao
void readJoystick() {
  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);

  if (xVal < 400 && dirX == 0)      { nextDirX = -1; nextDirY = 0; } // Sang Trái
  else if (xVal > 600 && dirX == 0) { nextDirX = 1;  nextDirY = 0; } // Sang Phải
  else if (yVal < 400 && dirY == 0) { nextDirX = 0;  nextDirY = -1;} // Lên Trên
  else if (yVal > 600 && dirY == 0) { nextDirX = 0;  nextDirY = 1; } // Xuống Dưới
}

void loop() {
  // --- MÀN HÌNH GAME OVER ---
  if (gameOver) {
    // Cập nhật kỷ lục mới nếu điểm hiện tại cao hơn
    if (score > highScore) {
      highScore = score;
      EEPROM.put(EEPROM_ADDR, highScore); // Ghi lại vào EEPROM
    }

    display.clearDisplay();
    
    // Tiêu đề
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 2);
    display.print("GAME OVER");
    
    // Điểm hiện tại
    display.setTextSize(1);
    display.setCursor(10, 26);
    display.print("Diem hien tai: ");
    display.print(score);
    
    // Điểm cao nhất
    display.setCursor(10, 40);
    display.print("Diem cao nhat: ");
    display.print(highScore);

    // Hướng dẫn chơi lại
    display.setCursor(10, 54);
    display.print("> Nhan de choi lai <");
    
    display.display();

    // Nhấn Joystick hoặc gạt cần để chơi lại
    if (digitalRead(JOY_SW) == LOW || analogRead(JOY_X) < 300 || analogRead(JOY_X) > 700) {
      resetGame();
      delay(250);
    }
    return;
  }

  // --- LUÔN ĐỌC TÍN HIỆU JOYSTICK ---
  readJoystick();

  // --- CẬP NHẬT CHUYỂN ĐỘNG THEO CHU KỲ BẰNG MILLIS ---
  if (millis() - lastMoveTime >= moveInterval) {
    lastMoveTime = millis();
    
    dirX = nextDirX;
    dirY = nextDirY;

    // Cập nhật vị trí thân rắn
    for (int i = snakeLength - 1; i > 0; i--) {
      snakeX[i] = snakeX[i - 1];
      snakeY[i] = snakeY[i - 1];
    }

    // Cập nhật vị trí đầu rắn
    snakeX[0] += dirX * BLOCK_SIZE;
    snakeY[0] += dirY * BLOCK_SIZE;

    // Xử lý va chạm tường
    if (snakeX[0] < 0 || snakeX[0] >= SCREEN_WIDTH || snakeY[0] < 0 || snakeY[0] >= SCREEN_HEIGHT) {
      gameOver = true;
    }

    // Xử lý va chạm chính thân rắn
    for (int i = 1; i < snakeLength; i++) {
      if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i]) {
        gameOver = true;
      }
    }

    // Xử lý ăn mồi
    if (abs(snakeX[0] - foodX) < BLOCK_SIZE && abs(snakeY[0] - foodY) < BLOCK_SIZE) {
      if (snakeLength < MAX_LENGTH) snakeLength++;
      score += 10;
      spawnFood();
    }

    // --- VẼ KHUNG HÌNH TRÊN OLED ---
    display.clearDisplay();
    
    // Vẽ mồi
    display.fillRect(foodX, foodY, BLOCK_SIZE, BLOCK_SIZE, SSD1306_WHITE);
    
    // Vẽ rắn
    for (int i = 0; i < snakeLength; i++) {
      display.fillRect(snakeX[i], snakeY[i], BLOCK_SIZE - 1, BLOCK_SIZE - 1, SSD1306_WHITE);
    }
    
    display.display();
  }
}