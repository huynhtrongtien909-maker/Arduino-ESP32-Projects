#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); 

// Cấu hình ma trận bàn phím 4x3
const byte ROWS = 4; 
const byte COLS = 3; 

char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'} // '*' dùng để đổi phép tính, '#' dùng làm dấu bằng (=) hoặc Xóa (Clear)
};

// Định nghĩa các chân cắm thực tế trên mạch mở rộng Nano
byte rowPins[ROWS] = {2, 3, 4, 5}; 
byte colPins[COLS] = {6, 7, 8}; // Dùng đến cổng D8

Keypad customKeypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

long firstNum = 0;
long secondNum = 0;
double total = 0;
char ops[] = {'+', '-', '*', '/'};
int opIndex = 0;
char currentOp = ' ';
boolean presentValue = false;
boolean nextValue = false;
String inputString = "";

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("  Arduino Nano  ");
  lcd.setCursor(0, 1);
  lcd.print(" Calculator 4x3 ");
  delay(2000);
  lcd.clear();
}

void loop() {
  char key = customKeypad.getKey();

  if (key != NO_KEY) {
    // Nút '*' dùng để lựa chọn vòng lặp phép toán (+ , - , * , /)
    if (key == '*') {
      if (inputString != "" && !presentValue) {
        firstNum = inputString.toInt();
        presentValue = true;
        inputString = "";
        currentOp = ops[opIndex];
        lcd.print(currentOp);
      } 
      else if (presentValue && !nextValue) {
        // Đổi sang phép toán tiếp theo nếu bấm tiếp nút * trước khi nhập số thứ 2
        opIndex = (opIndex + 1) % 4;
        currentOp = ops[opIndex];
        
        // Đã sửa đổi: Xóa màn hình và in lại số đầu kèm toán tử mới thay vì dùng PADDING
        lcd.clear();
        lcd.print(firstNum);
        lcd.print(currentOp);
      }
    }
    // Các phím số từ 0 - 9
    else if (key >= '0' && key <= '9') {
      inputString += key;
      lcd.print(key);
      if (presentValue) {
        secondNum = inputString.toInt();
        nextValue = true;
      }
    }
    // Nút '#' xử lý kết quả xuất ra màn hình hoặc Xóa toàn bộ
    else if (key == '#') {
      if (nextValue) {
        lcd.setCursor(0, 1);
        lcd.print("=");
        
        switch (currentOp) {
          case '+': total = firstNum + secondNum; break;
          case '-': total = firstNum - secondNum; break;
          case '*': total = firstNum * secondNum; break;
          case '/': 
            if (secondNum == 0) {
              lcd.print("Error! Div 0");
              return;
            } else {
              total = (double)firstNum / secondNum; 
            }
            break;
        }
        
        lcd.print(total);
        firstNum = total; 
        nextValue = false;
        presentValue = false;
        inputString = String(firstNum);
        opIndex = 0;
      } else {
        // Nếu không có phép tính chờ, nhấn '#' sẽ Clear toàn bộ hệ thống để nhập lại
        lcd.clear();
        firstNum = 0;
        secondNum = 0;
        total = 0;
        currentOp = ' ';
        opIndex = 0;
        inputString = "";
        presentValue = false;
        nextValue = false;
      }
    }
  }
}
