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
#include <Preferences.h>

char ssid[] = "ca";
char pass[] = "00000000";

#define SS_PIN 5
#define RST_PIN 4
MFRC522 mfrc522(SS_PIN, RST_PIN);

Servo doorServo;
int servoPin = 15;

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};
byte rowPins[ROWS] = {32, 33, 25, 26};
byte colPins[COLS] = {27, 14, 12, 13};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

// Biến hệ thống
String password;
String inputPass = "";
String validUID = "A9027";

// ================= CÁC HÀM CHỨC NĂNG =================

void openDoor()
{
    doorServo.write(90);
    lcd.clear();
    lcd.print("DOOR OPENED");
    if (Blynk.connected())
        Blynk.virtualWrite(V1, "OPEN");
    delay(3000);
    doorServo.write(0);
    lcd.clear();
    lcd.print("Scan Card/Pass");
}

String getPassFromKeypad(String title)
{
    String typed = "";
    lcd.clear();
    lcd.print(title);
    lcd.setCursor(0, 1);
    while (true)
    {
        char key = keypad.getKey();
        if (key)
        {
            if (key == '#')
                return typed;
            if (key == '*')
                return "";
            typed += key;
            lcd.setCursor(typed.length() - 1, 1);
            lcd.print("*");
        }
        if (WiFi.status() == WL_CONNECTED)
            Blynk.run();
        yield();
    }
}

void changePassword()
{
    String oldCheck = getPassFromKeypad("Old Pass:");
    if (oldCheck == password)
    {
        String newP = getPassFromKeypad("New Pass:");
        if (newP.length() > 0)
        {
            String confirmP = getPassFromKeypad("Confirm Pass:");
            if (newP == confirmP)
            {
                password = newP;
                prefs.putString("password", newP);
                lcd.clear();
                lcd.print("SUCCESS!");
                delay(2000);
            }
            else
            {
                lcd.clear();
                lcd.print("NOT MATCH!");
                delay(2000);
            }
        }
    }
    else
    {
        lcd.clear();
        lcd.print("WRONG OLD PASS");
        delay(2000);
    }
    lcd.clear();
    lcd.print("Scan Card/Pass");
}

BLYNK_WRITE(V2)
{
    if (param.asInt() == 1)
        openDoor();
}

// ================= SETUP =================
void setup()
{
    Serial.begin(115200);

    // 1. KHỞI TẠO FLASH & SET PASSWORD
    prefs.begin("doorlock", false);

    // --- MẸO: Nếu bạn muốn xoá sạch hoàn toàn để test, hãy bỏ comment dòng dưới 1 lần ---
    prefs.clear();

    // Lấy mật khẩu từ Flash, nếu không tìm thấy key "password" thì trả về "1234"
    password = prefs.getString("password", "1234");

    // Nếu lần đầu tiên chạy, ta chủ động ghi luôn "1234" vào Flash cho chắc chắn
    if (!prefs.isKey("password"))
    {
        prefs.putString("password", "1234");
        password = "1234";
    }

    Serial.println("System Password: " + password);

    // RFID & SERVO
    SPI.begin(18, 19, 23, 5);
    mfrc522.PCD_Init();

    doorServo.attach(servoPin);
    doorServo.write(0);

    // LCD
    lcd.init();
    lcd.backlight();
    lcd.print("RESET & READY");
    delay(1500);

    // WIFI & BLYNK
    WiFi.begin(ssid, pass);
    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 8000)
    {
        delay(500);
    }
    if (WiFi.status() == WL_CONNECTED)
        Blynk.config(BLYNK_AUTH_TOKEN);

    lcd.clear();
    lcd.print("Scan Card/Pass");
}

// ================= LOOP =================
void loop()
{
    if (WiFi.status() == WL_CONNECTED)
        Blynk.run();

    // RFID
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial())
    {
        String uid = "";
        for (byte i = 0; i < mfrc522.uid.size; i++)
        {
            uid += String(mfrc522.uid.uidByte[i], HEX);
        }
        uid.toUpperCase();
        if (uid == validUID)
        {
            lcd.clear();
            lcd.print("ACCESS GRANTED");
            openDoor();
        }
        else
        {
            lcd.clear();
            lcd.print("INVALID CARD");
            delay(2000);
            lcd.clear();
            lcd.print("Scan Card/Pass");
        }
        mfrc522.PICC_HaltA();
    }

    // KEYPAD
    char key = keypad.getKey();
    if (key)
    {
        if (key == 'C')
        {
            changePassword();
            inputPass = "";
        }
        else if (key == '#')
        {
            if (inputPass == password)
            {
                openDoor();
            }
            else
            {
                lcd.clear();
                lcd.print("WRONG PASS");
                delay(2000);
                lcd.clear();
                lcd.print("Scan Card/Pass");
            }
            inputPass = "";
        }
        else if (key == '*')
        {
            inputPass = "";
            lcd.clear();
            lcd.print("CLEARED");
            delay(1000);
            lcd.clear();
            lcd.print("Scan Card/Pass");
        }
        else
        {
            inputPass += key;
            lcd.setCursor(0, 0);
            lcd.print("INPUT PASS:     ");
            lcd.setCursor(0, 1);
            String stars = "";
            for (int i = 0; i < inputPass.length(); i++)
                stars += "*";
            lcd.print(stars + "                ");
        }
    }
}