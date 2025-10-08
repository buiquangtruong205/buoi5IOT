#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

#define RST_PIN 9
#define SS_PIN 10
#define LED_GREEN 7
#define LED_RED   4
#define BUZZER    3
#define SERVO_PIN 5
#define IR_PIN    2

MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27,16,2);
Servo myServo;

// UID thẻ hợp lệ
byte validUID[4] = {0x59, 0x88, 0x7C, 0x05};

void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Quet the RFID");

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(IR_PIN, INPUT);

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(BUZZER, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(0); // Servo ban đầu 0 độ

  Serial.println("Place your card near the reader...");
}

void loop() {
  // Tắt LED và buzzer trước khi đọc thẻ
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(BUZZER, LOW);

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  // Lấy UID
  String uidString = "";
  for (byte i=0; i<rfid.uid.size; i++){
    if(rfid.uid.uidByte[i] < 0x10) uidString += "0";
    uidString += String(rfid.uid.uidByte[i], HEX);
    if(i < rfid.uid.size - 1) uidString += " ";
  }
  uidString.toUpperCase();
  Serial.print("Card UID: "); Serial.println(uidString);

  // So sánh UID
  bool match = true;
  if(rfid.uid.size == 4){
    for(byte i=0;i<4;i++){
      if(rfid.uid.uidByte[i] != validUID[i]){
        match = false;
        break;
      }
    }
  } else match = false;

  lcd.clear();
  if(match){
    lcd.setCursor(0,0); lcd.print("The dung");
    lcd.setCursor(0,1); lcd.print("UID: " + uidString);
    digitalWrite(LED_GREEN,HIGH);
    digitalWrite(LED_RED,LOW);

    // Buzzer beep 1 lần ngắn
    digitalWrite(BUZZER,HIGH);
    delay(150);
    digitalWrite(BUZZER,LOW);

    Serial.println("The dung");

    // Quay Servo 180 độ
    myServo.write(180);
    Serial.println("Servo quay 180, chờ vật qua IR...");

    // Chờ vật qua cảm biến IR
    while(digitalRead(IR_PIN) == HIGH){ 
      // nếu IR HIGH nghĩa chưa có vật đi qua
      delay(50); 
    }
    Serial.println("Vật đã qua IR, Servo hạ xuống 0°");
    myServo.write(0); // hạ servo

  } else {
    lcd.setCursor(0,0); lcd.print("The sai");
    lcd.setCursor(0,1); lcd.print("UID: " + uidString);
    digitalWrite(LED_GREEN,LOW);
    digitalWrite(LED_RED,HIGH);

    // Buzzer kêu liên tục 5 giây
    unsigned long startTime = millis();
    while(millis() - startTime < 5000){
      digitalWrite(BUZZER,HIGH);
      delay(200);
      digitalWrite(BUZZER,LOW);
      delay(200);
    }

    Serial.println("The sai");
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  delay(500);
}
