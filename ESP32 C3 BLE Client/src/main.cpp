#include "BLEDevice.h"
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>

// Default Temperature is in Celsius
#define temperatureCelsius

// BLE Server name (Je Server code aapne pela banavyo hato taro name)
#define bleServerName "DHT11_ESP32"

// UUID's of the service and characteristics (Server sathe match thavu joiye)
static BLEUUID bmeServiceUUID("91bad492-b950-4226-aa2b-4ede9fa42f59");
static BLEUUID temperatureCharacteristicUUID("cba1d466-344c-4be3-ab3f-189f80dd7518");
static BLEUUID humidityCharacteristicUUID("ca73b3ba-39f6-4ab3-91ae-186dc9577d99");

// Flags
static boolean doConnect = false;
static boolean connected = false;
static BLEAddress *pServerAddress;

static BLERemoteCharacteristic* temperatureCharacteristic;
static BLERemoteCharacteristic* humidityCharacteristic;

// Activate notify
const uint8_t notificationOn[] = {0x1, 0x0};

#define SCREEN_WIDTH 128 // OLED display width
#define SCREEN_HEIGHT 64 // OLED display height

// Declaration for SSD1306 display connected to I2C (ESP32-C3 standard SDA/SCL pins or custom)
// Note: ESP32-C3 ma default I2C pins GPIO 8 (SDA) ane GPIO 9 (SCL) hoy che
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

char temperatureChar[10];
char humidityChar[10];

boolean newTemperature = false;
boolean newHumidity = false;

// Forward declaration
static void temperatureNotifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);
static void humidityNotifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);

bool connectToServer(BLEAddress pAddress) {
  BLEClient* pClient = BLEDevice::createClient();
  Serial.println(" - Creating client");

  if (!pClient->connect(pAddress)) {
    Serial.println(" - Failed to connect to server");
    return false;
  }
  Serial.println(" - Connected to server");

  BLERemoteService* pRemoteService = pClient->getService(bmeServiceUUID);
  if (pRemoteService == nullptr) {
    Serial.print("Failed to find our service UUID: ");
    Serial.println(bmeServiceUUID.toString().c_str());
    pClient->disconnect();
    return false;
  }

  temperatureCharacteristic = pRemoteService->getCharacteristic(temperatureCharacteristicUUID);
  humidityCharacteristic = pRemoteService->getCharacteristic(humidityCharacteristicUUID);

  if (temperatureCharacteristic == nullptr || humidityCharacteristic == nullptr) {
    Serial.print("Failed to find our characteristic UUID\n");
    pClient->disconnect();
    return false;
  }
  Serial.println(" - Found our characteristics");

  temperatureCharacteristic->registerForNotify(temperatureNotifyCallback);
  humidityCharacteristic->registerForNotify(humidityNotifyCallback);
  return true;
}

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    // ESP32-C3 mate name check secure banavva mate
    if (advertisedDevice.haveName() && advertisedDevice.getName() == bleServerName) {
      advertisedDevice.getScan()->stop();
      pServerAddress = new BLEAddress(advertisedDevice.getAddress());
      doConnect = true;
      Serial.println("Device found. Connecting!");
    }
  }
};

static void temperatureNotifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, 
                                        uint8_t* pData, size_t length, bool isNotify) {
  memset(temperatureChar, 0, sizeof(temperatureChar));
  int len = length < sizeof(temperatureChar) - 1 ? length : sizeof(temperatureChar) - 1;
  memcpy(temperatureChar, pData, len);
  temperatureChar[len] = '\0';
  newTemperature = true;
}

static void humidityNotifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, 
                                    uint8_t* pData, size_t length, bool isNotify) {
  memset(humidityChar, 0, sizeof(humidityChar));
  int len = length < sizeof(humidityChar) - 1 ? length : sizeof(humidityChar) - 1;
  memcpy(humidityChar, pData, len);
  humidityChar[len] = '\0';
  newHumidity = true;
}

void printReadings(){
  display.clearDisplay();  
  
  // Display Temperature
  display.setTextSize(1);
  display.setCursor(0,0);
  display.print("Temperature: ");
  display.setTextSize(2);
  display.setCursor(0,10);
  display.print(temperatureChar);
  display.setTextSize(1);
  display.cp437(true);
  display.write(167); // Degree symbol
  display.setTextSize(2);
  display.print("C");

  // Display Humidity 
  display.setTextSize(1);
  display.setCursor(0, 35);
  display.print("Humidity: ");
  display.setTextSize(2);
  display.setCursor(0, 45);
  display.print(humidityChar);
  display.print("%");
  
  display.display();

  Serial.print("Temperature: ");
  Serial.print(temperatureChar);
  Serial.print("C - Humidity: ");
  Serial.print(humidityChar); 
  Serial.println("%");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting ESP32-C3 BLE Client application...");

  // ESP32-C3 mate I2C Pins (Usually SDA = GPIO 8, SCL = GPIO 9, OLED address 0x3C)
  Wire.begin(8, 9); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE, 0);
  display.setCursor(0,25);
  display.print("BLE Client");
  display.display();

  BLEDevice::init("");
 
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true);
  pBLEScan->start(30);
}

void loop() {
  if (doConnect == true) {
    if (connectToServer(*pServerAddress)) {
      Serial.println("We are now connected to the BLE Server.");
      
      if(temperatureCharacteristic->canNotify())
        temperatureCharacteristic->getDescriptor(BLEUUID((uint16_t)0x2902))->writeValue((uint8_t*)notificationOn, 2, true);
      
      if(humidityCharacteristic->canNotify())
        humidityCharacteristic->getDescriptor(BLEUUID((uint16_t)0x2902))->writeValue((uint8_t*)notificationOn, 2, true);
      
      connected = true;
    } else {
      Serial.println("Failed to connect to server.");
    }
    doConnect = false;
  }

  if (newTemperature && newHumidity){
    newTemperature = false;
    newHumidity = false;
    printReadings();
  }
  
  delay(1000);
}