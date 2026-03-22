#define BLYNK_TEMPLATE_ID "TMPL6P31tDVIX"
#define BLYNK_TEMPLATE_NAME "OpenbyWifi"
#define BLYNK_AUTH_TOKEN "bW99jZtexU62U5LQtyGfzAEIjPR9nwkF"
#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// ================= WIFI =================
char ssid[] = "ca";
char pass[] = "00000000";

// ================= RFID =================
#define SS_PIN 5
#define RST_PIN 4
MFRC522 mfrc522(SS_PIN, RST_PIN);

// ================= SERVO =================
Servo doorServo;
int servoPin = 15;

// ================= KEYPAD ================
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {32, 33, 25, 26};
byte colPins[COLS] = {27, 14, 12, 13};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

String password = "1234";
String inputPass = "";

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);
String validUID = "A9027";

void openDoor() {
    doorServo.write(90);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Door Open");

    // Chỉ gửi dữ liệu lên Blynk nếu có kết nối
    if (Blynk.connected()) {
        Blynk.virtualWrite(V1, "OPEN");
    }

    delay(3000);

    doorServo.write(0);
    lcd.clear();
    lcd.print("Scan Card");
}

BLYNK_WRITE(V2) {
    if(param.asInt() == 1) {
        openDoor();
    }
}

void setup() {
    Serial.begin(115200);

    // RFID
    SPI.begin(18, 19, 23, 5);
    mfrc522.PCD_Init();

    // SERVO
    doorServo.attach(servoPin);
    doorServo.write(0);

    // LCD
    lcd.init();
    lcd.backlight();
    lcd.print("System Starting");

    // WIFI - Khởi tạo kết nối nhưng không chờ đợi mãi mãi
    WiFi.begin(ssid, pass);
    Serial.println("Connecting to WiFi...");
    
    // Thử kết nối trong 10 giây, nếu không được thì bỏ qua để chạy Offline
    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi Connected");
        Blynk.config(BLYNK_AUTH_TOKEN); // Sử dụng config thay vì begin để không bị treo
    } else {
        Serial.println("\nWiFi Failed - Running in Offline Mode");
    }

    lcd.clear();
    lcd.print("Scan Card");
}

void loop() {
    // Chỉ chạy Blynk.run() khi có Internet
    if (WiFi.status() == WL_CONNECTED) {
        Blynk.run();
    }

    // ===== RFID =====
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
        String uid = "";
        for (byte i = 0; i < mfrc522.uid.size; i++) {
            uid += String(mfrc522.uid.uidByte[i], HEX);
        }
        uid.toUpperCase();
        Serial.print("UID: "); Serial.println(uid);

        if (Blynk.connected()) Blynk.virtualWrite(V0, uid);

        if(uid == validUID) {
            lcd.clear();
            lcd.print("Access Granted");
            openDoor();
        } else {
            lcd.clear();
            lcd.print("Access Denied");
            if (Blynk.connected()) Blynk.virtualWrite(V1, "DENIED");
            delay(2000);
            lcd.clear();
            lcd.print("Scan Card");
        }
        delay(1000);
    }

    // ===== KEYPAD =====
    char key = keypad.getKey();
    if (key) {
        if (key == '#') {
            if (inputPass == password) {
                lcd.clear();
                lcd.print("Correct Pass");
                openDoor();
            } else {
                lcd.clear();
                lcd.print("Wrong Pass");
                delay(2000);
                lcd.clear();
                lcd.print("Scan Card");
            }
            inputPass = "";
        } else if (key == '*') {
            inputPass = "";
            lcd.clear();
            lcd.print("Cleared");
            delay(1000);
            lcd.clear();
            lcd.print("Scan Card");
        } else {
            inputPass += key;
            lcd.clear();
            lcd.print("Pass:");
            lcd.setCursor(0,1);
            for(int i=0; i<inputPass.length(); i++) lcd.print("*");
        }
    }
}