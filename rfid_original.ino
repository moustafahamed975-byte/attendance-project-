#include <SPI.h>
#include <MFRC522.h>

// RFID Pins
#define SS_PIN   5
#define RST_PIN  22

// LED Pins
#define GREEN_LED 26
#define RED_LED   27

// Buzzer Pin
#define BUZZER 25

MFRC522 rfid(SS_PIN, RST_PIN);

// ضع UID الكارت المسموح هنا بعد قراءته
byte allowedUID[] = {0xDE, 0xAD, 0xBE, 0xEF};

bool checkCard() {
  if (rfid.uid.size != sizeof(allowedUID)) {
    return false;
  }

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] != allowedUID[i]) {
      return false;
    }
  }

  return true;
}

void setup() {
  Serial.begin(115200);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);

  SPI.begin(18, 19, 23, SS_PIN);

  rfid.PCD_Init();

  Serial.println("RFID Access Control Started");
  Serial.println("Scan Your Card...");
}

void loop() {

  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print("Card UID: ");

  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }

  Serial.println();

  if (checkCard()) {

    Serial.println("ACCESS GRANTED");

    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);

    tone(BUZZER, 2000, 200);
    delay(1500);

  } else {

    Serial.println("ACCESS DENIED");

    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);

    tone(BUZZER, 500, 700);
    delay(1500);
  }

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  noTone(BUZZER);

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  Serial.println("Scan Your Card Again...");
}
