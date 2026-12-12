#include <HTTPClient.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>
#include "WiFi.h"

#define bleServerName "A06"

bool deviceConnected = false;

#define SERVICE_UUID "a87d79aa-1ff0-4236-82f9-acd24728efc9"
#define CHARACTERISTIC_UUID "ebbfac4b-783c-495f-a9ed-0428429c3ddf"

BLECharacteristic characteristic(
  CHARACTERISTIC_UUID,
  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor *characteristicDescriptor = new BLEDescriptor(BLEUUID((uint16_t)0x2902));

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) {
    deviceConnected = true;
  };
  void onDisconnect(BLEServer *pServer) {
    deviceConnected = false;
  }
};
class CharacteristicsCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) {
    String data = characteristic->getValue();
    DynamicJsonDocument jsonDoc(3072);
    DeserializationError error = deserializeJson(jsonDoc, data.c_str());
    if (!error) {
      JsonObject data = jsonDoc.as<JsonObject>();
      String action = data["action"].as<String>();
      if (action == "getNetworks") {
        String teamId = data["teamId"].as<String>();
        WiFi.mode(WIFI_STA);
        int n = WiFi.scanNetworks();
        for (int i = 0; i < n; ++i) {
          DynamicJsonDocument productDoc(3072);
          productDoc["ssid"] = WiFi.SSID(i);
          productDoc["strength"] = WiFi.RSSI(i);
          productDoc["encryption"] = WiFi.encryptionType(i);
          productDoc["teamId"] = teamId;
          String output;
          serializeJson(productDoc, output);
          characteristic->setValue(output);
          characteristic->notify();
          delay(200);
        }
      } else if (action == "connect") {
        String ssid = data["ssid"].as<String>();
        String password = data["password"].as<String>();
        WiFi.begin(ssid.c_str(), password.c_str());
        Serial.printf("Connecting to '%s' using a password which has %d characters.\nProgress: ", ssid.c_str(), strlen(password.c_str()));
        while (WiFi.status() != WL_CONNECTED) {
          Serial.print(".");
          delay(500);
          if (WiFi.status() == WL_CONNECTED) {
            Serial.print("\n");
            break;
          }
        }
        DynamicJsonDocument productDoc(3072);
        productDoc["ssid"] = ssid;
        productDoc["connected"] = (WiFi.status() == WL_CONNECTED);
        productDoc["teamId"] = bleServerName;
        String output;
        serializeJson(productDoc, output);
        characteristic->setValue(output);
        characteristic->notify();
      } else if (action == "getData") {
        HTTPClient http;
        http.begin("http://proiectia.bogdanflorea.ro/api/breaking-bad/characters");
        int httpCode = http.GET();
        if (httpCode > 0) {
          String output = http.getString();
          DynamicJsonDocument JSONDocument(3072);
          DeserializationError error = deserializeJson(JSONDocument, output.c_str());
          if (error) {
            Serial.println(error.c_str());
          } else {
            JsonArray list = JSONDocument.as<JsonArray>();
            for (JsonVariant value : list) {
              JsonObject listItem = value.as<JsonObject>();
              DynamicJsonDocument outputDocument(3072);
              outputDocument["id"] = listItem["char_id"];
              outputDocument["name"] = listItem["name"];
              outputDocument["image"] = listItem["img"];
              outputDocument["teamId"] = bleServerName;
              String output;
              serializeJson(outputDocument, output);
              characteristic->setValue(output);
              characteristic->notify();
            }
          }
        }
      } else if (action == "getDetails") {
        int id = data["id"].as<int>();
        HTTPClient http;
        http.begin("http://proiectia.bogdanflorea.ro/api/breaking-bad/character?char_id=" + String(id));
        int httpCODE = http.GET();
        if (httpCODE > 0) {
          String output = http.getString();
          DynamicJsonDocument JSONDocument(3072);
          DeserializationError error = deserializeJson(JSONDocument, output.c_str());
          DynamicJsonDocument productDoc(3072);
          int char_id = JSONDocument["char_id"].as<int>();
          String name = JSONDocument["name"].as<String>();
          String birthday = JSONDocument["birthday"].as<String>();
          JsonArray occupation = JSONDocument["occupation"].as<JsonArray>();
          String occupation_list = "";
          for(JsonVariant value : occupation) {
              if(occupation_list != "") occupation_list += ", ";
              occupation_list += value.as<String>();
          }
          String img = JSONDocument["img"].as<String>();
          String status = JSONDocument["status"].as<String>();
          String nickname = JSONDocument["nickname"].as<String>();
          JsonArray appearance = JSONDocument["appearance"].as<JsonArray>();
          String appearance_list = "";
          for(JsonVariant value : appearance) {
              if(appearance_list != "") appearance_list += ", ";
              appearance_list += String(value.as<int>());
          }

          String portrayed = JSONDocument["portrayed"].as<String>();
          String outputDescription = (
            "Birthday: " + birthday + "\n" + "Occupation: " + occupation_list + "\n" + "Image: " + img + "\n" + "Status: " + status + "\n" + "Nickname: " + nickname + "\n" + "Appearance: " + appearance_list + "\n" 
            + "Portrayed: " + portrayed + "\n"
          );
          productDoc["id"] = id;
          productDoc["name"] = name;
          productDoc["image"] = JSONDocument["img"];
          productDoc["description"] = outputDescription;
          productDoc["teamId"] = bleServerName;
          String jsonOutput;
          serializeJson(productDoc, jsonOutput);
          characteristic->setValue(jsonOutput);
          characteristic->notify();
        }
      }
    }
  }
};

void setup() {
  Serial.begin(115200);

  BLEDevice::init(bleServerName);

  BLEServer *pServer = BLEDevice::createServer();

  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *bleService = pServer->createService(SERVICE_UUID);

  bleService->addCharacteristic(&characteristic);
  characteristic.addDescriptor(characteristicDescriptor);
  characteristic.setCallbacks(new CharacteristicsCallbacks());

  bleService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pServer->getAdvertising()->start();
  Serial.println(F("Waiting a client connection..."));
}

void loop() {
}
