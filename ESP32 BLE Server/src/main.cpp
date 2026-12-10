#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <DHT.h>

// Define DHT pin and type
#define DHTPIN 4     // Digital pin connected to the DHT sensor
#define DHTTYPE DHT11   // Using DHT11 sensor

DHT dht(DHTPIN, DHTTYPE);

//BLE server name
#define bleServerName "DHT11_ESP32"

float temp;
float tempF;
float hum;

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 30000;

bool deviceConnected = false;

// UUIDs for BLE Service and Characteristics
#define SERVICE_UUID "91bad492-b950-4226-aa2b-4ede9fa42f59"
#define CHARACTERISTIC_UUID_TEMP "cba1d466-344c-4be3-ab3f-189f80dd7518"
#define CHARACTERISTIC_UUID_HUM "ca73b3ba-39f6-4ab3-91ae-186dc9577d99"

BLECharacteristic dhtTemperatureCharacteristics(CHARACTERISTIC_UUID_TEMP, BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor dhtTemperatureDescriptor(BLEUUID((uint16_t)0x2902));

BLECharacteristic dhtHumidityCharacteristics(CHARACTERISTIC_UUID_HUM, BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor dhtHumidityDescriptor(BLEUUID((uint16_t)0x2903));

// Setup callbacks onConnect and onDisconnect
class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
  };
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
  }
};

void setup() {
  // Start serial communication 
  Serial.begin(115200);

  // Init DHT Sensor
  dht.begin();

  // Create the BLE Device
  BLEDevice::init(bleServerName);

  // Create the BLE Server
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *dhtService = pServer->createService(SERVICE_UUID);

  // Create BLE Characteristics and Descriptors
  dhtService->addCharacteristic(&dhtTemperatureCharacteristics);
  dhtTemperatureDescriptor.setValue("DHT temperature Celsius");
  dhtTemperatureCharacteristics.addDescriptor(&dhtTemperatureDescriptor);

  dhtService->addCharacteristic(&dhtHumidityCharacteristics);
  dhtHumidityDescriptor.setValue("DHT humidity");
  dhtHumidityCharacteristics.addDescriptor(new BLE2902());
  
  // Start the service
  dhtService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pServer->getAdvertising()->start();
  Serial.println("Waiting for a client connection to notify...");
}

void loop() {
  if (deviceConnected) {
    if ((millis() - lastTime) > timerDelay) {
      // Read temperature as Celsius
      temp = dht.readTemperature();
      // Read humidity
      hum = dht.readHumidity();
  
      // Check if readings failed and exit early to try again
      if (isnan(temp) || isnan(hum)) {
        Serial.println("Failed to read from DHT sensor!");
        return;
      }

      // Fahrenheit conversion
      tempF = 1.8 * temp + 32;

      // Notify temperature reading
      static char temperatureTemp[6];
      dtostrf(temp, 6, 2, temperatureTemp);
      dhtTemperatureCharacteristics.setValue(temperatureTemp);
      dhtTemperatureCharacteristics.notify();
      
      Serial.print("Temperature Celsius: ");
      Serial.print(temp);
      Serial.print(" ºC");
      
      // Notify humidity reading
      static char humidityTemp[6];
      dtostrf(hum, 6, 2, humidityTemp);
      dhtHumidityCharacteristics.setValue(humidityTemp);
      dhtHumidityCharacteristics.notify();   
      
      Serial.print(" - Humidity: ");
      Serial.print(hum);
      Serial.println(" %");
      
      lastTime = millis();
    }
  }
}