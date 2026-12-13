#include <SPI.h>
#include <MFRC522.h>

// RFID Pins (SCK = 18, MISO = 19, MOSI = 23)
#define SS_PIN    5
#define RST_PIN   22

// LED Pins
#define GREEN_LED 26
#define RED_LED   27

// Buzzer Pin
#define BUZZER    25

MFRC522 rfid(SS_PIN, RST_PIN);

// true after the desktop application sends "APP"
bool appMode = false;

// UID of the allowed card when running without the application
byte allowedUID[] = {0xDE, 0xAD, 0xBE, 0xEF};

bool checkCard() {
  if (rfid.uid.size != sizeof(allowedUID)) return false;
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] != allowedUID[i]) return false;
  }
  return true;
}

// Reads one line from the application ("" if nothing arrives)
String readCommand() {
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd == "APP") appMode = true;
  return cmd;
}

// Sends the UID as  CARD:DE:AD:BE:EF
void sendUID() {
  Serial.print("CARD:");
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (i > 0) Serial.print(":");
    if (rfid.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }
  Serial.println();
}

// Waits up to 3 seconds for OPEN or DENY
bool waitForDecision() {
  unsigned long start = millis();
  while (millis() - start < 3000) {
    if (Serial.available()) {
      String cmd = readCommand();
      if (cmd == "OPEN") return true;
      if (cmd == "DENY") return false;
    }
  }
  return false;
}

void showResult(bool granted) {
  digitalWrite(granted ? GREEN_LED : RED_LED, HIGH);
  if (granted) tone(BUZZER, 2000, 200);
  else         tone(BUZZER, 500, 700);
  delay(1500);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  noTone(BUZZER);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  SPI.begin(18, 19, 23, SS_PIN);
  rfid.PCD_Init();
}

void loop() {
  if (Serial.available()) readCommand();

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  sendUID();
  showResult(appMode ? waitForDecision() : checkCard());

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
