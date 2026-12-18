#include <SoftwareSerial.h>
#include <DHT.h>

// Khai bao chan giao tiep Bluetooth HC-05
SoftwareSerial BTSerial(2, 3); // D2 noi TX HC-05, D3 noi RX HC-05

// Khai bao cam bien DHT11
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);
  dht.begin();
  
  Serial.println(F("MACH PHAT THOI TIET SAN SANG..."));
}

void loop() {
  // Doc do am va nhiet do
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // Kiem tra neu cam bien doc loi
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("Loi doc cam bien DHT!"));
    delay(2000);
    return;
  }

  // Dong goi du lieu dang <NhietDo,DoAm> gui qua Bluetooth
  BTSerial.print("<");
  BTSerial.print(temperature, 1);
  BTSerial.print(",");
  BTSerial.print(humidity, 1);
  BTSerial.println(">");

  // In ra Serial Monitor may tinh de kiem tra
  Serial.print(F("Da gui: <"));
  Serial.print(temperature, 1);
  Serial.print(F(","));
  Serial.print(humidity, 1);
  Serial.println(F(">"));

  delay(2000); // Gui cap nhat moi 2 giay
}