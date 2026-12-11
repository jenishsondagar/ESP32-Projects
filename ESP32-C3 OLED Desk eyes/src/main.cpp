#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "esp_sleep.h"

// =====================================================
// OLED
// =====================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_SDA 8
#define OLED_SCL 10
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    OLED_RESET
);

// =====================================================
// ESP32-C3 BOOT BUTTON
// =====================================================

#define BUTTON_PIN 9

// =====================================================
// SEQUENCE
// =====================================================

int stepNumber = 0;

// 0 = Normal Eyes
// 1 = Atmosphere
// 2 = Random Clock
// 3 = WiFi ON
// 4 = Bluetooth ON
// 5 = Thank You
// 6 = Angry Eyes
// 7 = Deep Sleep

// =====================================================
// BUTTON DEBOUNCE
// =====================================================

bool lastButtonState = HIGH;
bool stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// =====================================================
// EYES
// =====================================================

int eyeX = 0;

bool blinking = false;

unsigned long lastEyeMove = 0;
unsigned long lastBlink = 0;

const unsigned long eyeMoveInterval = 1800;
const unsigned long blinkInterval = 3500;

// =====================================================
// RANDOM CLOCK
// =====================================================

int clockHour;
int clockMinute;
int clockSecond;

unsigned long lastClockUpdate = 0;

// =====================================================
// WIFI
// =====================================================

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

bool wifiConnected = false;

// =====================================================
// BLUETOOTH
// =====================================================

// IMPORTANT:
// Actual BLE library નથી રાખી.
// એટલે flash size ઓછું રહેશે.
// OLED પર Bluetooth ON બતાવશે.

bool bluetoothOn = true;

// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

void checkButton();

void showTransitionEyes();

void animateEyes();
void drawEyes();

void drawAtmosphere();
void drawClock();
void drawWiFi();
void drawBluetooth();
void drawThankYou();
void drawAngryEyes();

void connectWiFi();

void setupRandomClock();
void updateRandomClock();

void drawWiFiIcon(int x, int y);
void drawBluetoothIcon(int x, int y);

void goToDeepSleep();

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==============================");
    Serial.println("ESP32-C3 DESK BUDDY");
    Serial.println("==============================");

    // BOOT button
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // OLED
    Wire.begin(OLED_SDA, OLED_SCL);

    if (!display.begin(
            SSD1306_SWITCHCAPVCC,
            OLED_ADDRESS))
    {
        Serial.println("OLED NOT FOUND!");

        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("OLED OK");

    // Random seed
    randomSeed(micros());

    // Random clock
    setupRandomClock();

    // WiFi
    connectWiFi();

    // Start with eyes
    display.clearDisplay();
    display.display();

    drawEyes();

    Serial.println("READY");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    checkButton();

    // Clock continuously update
    updateRandomClock();

    // Normal Eyes
    if (stepNumber == 0)
    {
        animateEyes();
    }

    // Random Clock
    if (stepNumber == 2)
    {
        drawClock();
    }

    delay(20);
}

// =====================================================
// BUTTON CHECK
// =====================================================

void checkButton()
{
    bool reading = digitalRead(BUTTON_PIN);

    if (reading != lastButtonState)
    {
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > debounceDelay)
    {
        if (reading != stableButtonState)
        {
            stableButtonState = reading;

            // BUTTON PRESSED
            if (stableButtonState == LOW)
            {
                Serial.print("BUTTON PRESS -> ");

                // -----------------------------------------
                // NEXT STEP
                // -----------------------------------------

                stepNumber++;

                // -----------------------------------------
                // STEP 1
                // Atmosphere
                // -----------------------------------------

                if (stepNumber == 1)
                {
                    showTransitionEyes();

                    delay(300);

                    drawAtmosphere();

                    Serial.println("ATMOSPHERE");
                }

                // -----------------------------------------
                // STEP 2
                // Random Clock
                // -----------------------------------------

                else if (stepNumber == 2)
                {
                    showTransitionEyes();

                    delay(300);

                    drawClock();

                    Serial.println("RANDOM CLOCK");
                }

                // -----------------------------------------
                // STEP 3
                // WiFi
                // -----------------------------------------

                else if (stepNumber == 3)
                {
                    showTransitionEyes();

                    delay(300);

                    drawWiFi();

                    Serial.println("WIFI ON");
                }

                // -----------------------------------------
                // STEP 4
                // Bluetooth
                // -----------------------------------------

                else if (stepNumber == 4)
                {
                    showTransitionEyes();

                    delay(300);

                    drawBluetooth();

                    Serial.println("BLUETOOTH ON");
                }

                // -----------------------------------------
                // STEP 5
                // THANK YOU
                // -----------------------------------------

                else if (stepNumber == 5)
                {
                    showTransitionEyes();

                    delay(300);

                    drawThankYou();

                    Serial.println("THANK YOU");
                }

                // -----------------------------------------
                // STEP 6
                // ANGRY EYES
                // -----------------------------------------

                else if (stepNumber == 6)
                {
                    showTransitionEyes();

                    delay(300);

                    drawAngryEyes();

                    Serial.println("ANGRY EYES");

                    // Angry eyes થોડું દેખાય
                    delay(2500);

                    // Deep sleep
                    goToDeepSleep();
                }
            }
        }
    }

    lastButtonState = reading;
}

// =====================================================
// TRANSITION EYES
// દરેક button press પછી Left/Right eyes
// =====================================================

void showTransitionEyes()
{
    display.clearDisplay();

    // LEFT EYE
    display.fillRoundRect(
        15,
        17,
        36,
        31,
        8,
        SSD1306_WHITE
    );

    // RIGHT EYE
    display.fillRoundRect(
        77,
        17,
        36,
        31,
        8,
        SSD1306_WHITE
    );

    // Pupils LEFT
    display.fillCircle(
        29,
        32,
        7,
        SSD1306_BLACK
    );

    // Pupils RIGHT
    display.fillCircle(
        91,
        32,
        7,
        SSD1306_BLACK
    );

    // Shine
    display.fillCircle(
        27,
        30,
        2,
        SSD1306_WHITE
    );

    display.fillCircle(
        89,
        30,
        2,
        SSD1306_WHITE
    );

    display.display();

    delay(350);

    // RIGHT
    display.clearDisplay();

    display.fillRoundRect(
        15,
        17,
        36,
        31,
        8,
        SSD1306_WHITE
    );

    display.fillRoundRect(
        77,
        17,
        36,
        31,
        8,
        SSD1306_WHITE
    );

    display.fillCircle(
        37,
        32,
        7,
        SSD1306_BLACK
    );

    display.fillCircle(
        99,
        32,
        7,
        SSD1306_BLACK
    );

    display.fillCircle(
        35,
        30,
        2,
        SSD1306_WHITE
    );

    display.fillCircle(
        97,
        30,
        2,
        SSD1306_WHITE
    );

    display.display();

    delay(350);
}

// =====================================================
// NORMAL EYES ANIMATION
// =====================================================

void animateEyes()
{
    unsigned long now = millis();

    // Blink
    if (!blinking &&
        now - lastBlink > blinkInterval)
    {
        blinking = true;

        lastBlink = now;

        drawEyes();

        delay(120);

        blinking = false;

        drawEyes();
    }

    // Eye movement
    if (now - lastEyeMove > eyeMoveInterval)
    {
        lastEyeMove = now;

        eyeX++;

        if (eyeX > 3)
        {
            eyeX = -3;
        }

        drawEyes();
    }
}

// =====================================================
// NORMAL EYES
// =====================================================

void drawEyes()
{
    display.clearDisplay();

    if (blinking)
    {
        display.drawLine(
            18,
            32,
            48,
            32,
            SSD1306_WHITE
        );

        display.drawLine(
            80,
            32,
            110,
            32,
            SSD1306_WHITE
        );
    }
    else
    {
        // LEFT EYE
        display.fillRoundRect(
            15,
            17,
            36,
            31,
            8,
            SSD1306_WHITE
        );

        // RIGHT EYE
        display.fillRoundRect(
            77,
            17,
            36,
            31,
            8,
            SSD1306_WHITE
        );

        // LEFT PUPIL
        display.fillCircle(
            33 + eyeX,
            32,
            7,
            SSD1306_BLACK
        );

        // RIGHT PUPIL
        display.fillCircle(
            95 + eyeX,
            32,
            7,
            SSD1306_BLACK
        );

        // Shine
        display.fillCircle(
            31 + eyeX,
            30,
            2,
            SSD1306_WHITE
        );

        display.fillCircle(
            93 + eyeX,
            30,
            2,
            SSD1306_WHITE
        );
    }

    display.display();
}

// =====================================================
// ATMOSPHERE SCREEN
// =====================================================

void drawAtmosphere()
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);

    display.setCursor(30, 2);
    display.print("ATMOSPHERE");

    display.drawLine(
        0,
        12,
        127,
        12,
        SSD1306_WHITE
    );

    // Sun
    display.fillCircle(
        32,
        34,
        9,
        SSD1306_WHITE
    );

    // Sun rays
    display.drawLine(32, 20, 32, 15, SSD1306_WHITE);
    display.drawLine(32, 48, 32, 53, SSD1306_WHITE);

    display.drawLine(18, 34, 13, 34, SSD1306_WHITE);
    display.drawLine(46, 34, 51, 34, SSD1306_WHITE);

    display.drawLine(22, 24, 18, 20, SSD1306_WHITE);
    display.drawLine(42, 24, 46, 20, SSD1306_WHITE);

    // Cloud
    display.fillCircle(
        78,
        37,
        8,
        SSD1306_WHITE
    );

    display.fillCircle(
        88,
        34,
        10,
        SSD1306_WHITE
    );

    display.fillCircle(
        99,
        38,
        7,
        SSD1306_WHITE
    );

    display.fillRect(
        77,
        37,
        29,
        9,
        SSD1306_WHITE
    );

    // Small rain
    display.drawLine(84, 49, 82, 54, SSD1306_WHITE);
    display.drawLine(94, 49, 92, 54, SSD1306_WHITE);
    display.drawLine(102, 49, 100, 54, SSD1306_WHITE);

    display.setCursor(43, 56);
    display.print("28 C");

    display.display();
}

// =====================================================
// RANDOM CLOCK
// =====================================================

void setupRandomClock()
{
    clockHour = random(0, 24);
    clockMinute = random(0, 60);
    clockSecond = random(0, 60);

    lastClockUpdate = millis();
}

// =====================================================
// CLOCK UPDATE
// =====================================================

void updateRandomClock()
{
    unsigned long now = millis();

    if (now - lastClockUpdate >= 1000)
    {
        lastClockUpdate += 1000;

        clockSecond++;

        if (clockSecond >= 60)
        {
            clockSecond = 0;
            clockMinute++;

            if (clockMinute >= 60)
            {
                clockMinute = 0;
                clockHour++;

                if (clockHour >= 24)
                {
                    clockHour = 0;
                }
            }
        }
    }
}

// =====================================================
// CLOCK SCREEN
// =====================================================

void drawClock()
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);

    display.setCursor(43, 3);
    display.print("RANDOM CLOCK");

    display.drawLine(
        0,
        14,
        127,
        14,
        SSD1306_WHITE
    );

    display.setTextSize(2);

    display.setCursor(25, 27);

    if (clockHour < 10)
        display.print("0");

    display.print(clockHour);

    display.print(":");

    if (clockMinute < 10)
        display.print("0");

    display.print(clockMinute);

    display.print(":");

    if (clockSecond < 10)
        display.print("0");

    display.print(clockSecond);

    display.display();
}

// =====================================================
// WIFI SCREEN
// =====================================================

void drawWiFi()
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    // WiFi icon
    drawWiFiIcon(64, 8);

    display.setTextSize(2);

    display.setCursor(25, 30);
    display.print("WiFi ON");

    display.setTextSize(1);

    if (wifiConnected)
    {
        display.setCursor(31, 51);
        display.print("Connected");
    }
    else
    {
        display.setCursor(28, 51);
        display.print("Not Connected");
    }

    display.display();
}

// =====================================================
// WIFI CONNECT
// =====================================================

void connectWiFi()
{
    // WiFi details નાખ્યા નથી
    if (strcmp(WIFI_SSID, "YOUR_WIFI_NAME") == 0)
    {
        wifiConnected = false;

        Serial.println("WiFi credentials not set.");

        return;
    }

    Serial.println("Connecting WiFi...");

    WiFi.mode(WIFI_STA);

    WiFi.begin(
        WIFI_SSID,
        WIFI_PASSWORD
    );

    unsigned long startTime = millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - startTime < 8000
    )
    {
        Serial.print(".");
        delay(300);
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        wifiConnected = true;

        Serial.println("WiFi Connected!");

        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        wifiConnected = false;

        Serial.println("WiFi Not Connected");
    }
}

// =====================================================
// WIFI ICON
// =====================================================

void drawWiFiIcon(int x, int y)
{
    // Outer arc
    display.drawCircle(
        x,
        y + 12,
        15,
        SSD1306_WHITE
    );

    display.fillRect(
        x - 17,
        y,
        35,
        13,
        SSD1306_BLACK
    );

    // Middle arc
    display.drawCircle(
        x,
        y + 12,
        9,
        SSD1306_WHITE
    );

    display.fillRect(
        x - 11,
        y + 3,
        23,
        9,
        SSD1306_BLACK
    );

    // Inner dot
    display.fillCircle(
        x,
        y + 12,
        3,
        SSD1306_WHITE
    );
}

// =====================================================
// BLUETOOTH SCREEN
// =====================================================

void drawBluetooth()
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    // Bluetooth icon
    drawBluetoothIcon(64, 5);

    display.setTextSize(2);

    display.setCursor(17, 32);
    display.print("Bluetooth");

    display.setTextSize(1);

    display.setCursor(46, 51);
    display.print("ON");

    display.display();
}

// =====================================================
// BLUETOOTH ICON
// =====================================================

void drawBluetoothIcon(int x, int y)
{
    // Vertical
    display.drawLine(
        x,
        y,
        x,
        y + 30,
        SSD1306_WHITE
    );

    // Top
    display.drawLine(
        x,
        y,
        x + 12,
        y + 9,
        SSD1306_WHITE
    );

    display.drawLine(
        x + 12,
        y + 9,
        x,
        y + 16,
        SSD1306_WHITE
    );

    // Bottom
    display.drawLine(
        x,
        y + 30,
        x + 12,
        y + 21,
        SSD1306_WHITE
    );

    display.drawLine(
        x + 12,
        y + 21,
        x,
        y + 14,
        SSD1306_WHITE
    );

    // Cross
    display.drawLine(
        x - 10,
        y + 8,
        x + 9,
        y + 23,
        SSD1306_WHITE
    );

    display.drawLine(
        x - 10,
        y + 23,
        x + 9,
        y + 8,
        SSD1306_WHITE
    );
}

// =====================================================
// THANK YOU
// =====================================================

void drawThankYou()
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(2);

    display.setCursor(22, 15);
    display.print("THANK");

    display.setCursor(30, 38);
    display.print("YOU");

    display.display();

    delay(1800);
}

// =====================================================
// ANGRY EYES
// =====================================================

void drawAngryEyes()
{
    display.clearDisplay();

    // LEFT angry eyebrow
    display.drawLine(
        13,
        15,
        51,
        24,
        SSD1306_WHITE
    );

    display.drawLine(
        77,
        24,
        115,
        15,
        SSD1306_WHITE
    );

    // LEFT EYE
    display.fillRoundRect(
        15,
        25,
        36,
        25,
        7,
        SSD1306_WHITE
    );

    // RIGHT EYE
    display.fillRoundRect(
        77,
        25,
        36,
        25,
        7,
        SSD1306_WHITE
    );

    // Pupils
    display.fillCircle(
        34,
        37,
        7,
        SSD1306_BLACK
    );

    display.fillCircle(
        94,
        37,
        7,
        SSD1306_BLACK
    );

    // Angry small shine
    display.fillCircle(
        32,
        35,
        2,
        SSD1306_WHITE
    );

    display.fillCircle(
        92,
        35,
        2,
        SSD1306_WHITE
    );

    // Angry mouth
    display.drawLine(
        51,
        57,
        64,
        53,
        SSD1306_WHITE
    );

    display.drawLine(
        64,
        53,
        77,
        57,
        SSD1306_WHITE
    );

    display.display();
}

// =====================================================
// DEEP SLEEP
// =====================================================

void goToDeepSleep()
{
    Serial.println();
    Serial.println("==============================");
    Serial.println("THANK YOU");
    Serial.println("GOING TO DEEP SLEEP...");
    Serial.println("==============================");

    delay(500);

    display.clearDisplay();
    display.display();

    delay(200);

    // Deep sleep
    esp_deep_sleep_start();
}