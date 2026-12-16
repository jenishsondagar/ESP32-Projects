#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define SDA_PIN 8
#define SCL_PIN 9

#define DHT_PIN 4
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1
);

void setup()
{
    Serial.begin(115200);

    // OLED
    Wire.begin(SDA_PIN, SCL_PIN);

    display.begin(
        SSD1306_SWITCHCAPVCC,
        0x3C
    );

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // DHT
    dht.begin();
}

void loop()
{
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // OLED clear
    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("DHT11 SENSOR");

    display.setTextSize(2);

    display.setCursor(0, 18);
    display.print("T:");
    display.print(temperature, 1);
    display.println(" C");

    display.setCursor(0, 42);
    display.print("H:");
    display.print(humidity, 1);
    display.println(" %");

    display.display();

    // Serial Monitor
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    delay(2000);
}