#include <HTTPClient.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>
#include "WiFi.h"

//-------------------- Setări generale -----------------------
#define bleServerName         "A06"
#define PROJECT_API_NAME      "breaking-bad"
#define PROJECT_LIST          "/characters"
#define PROJECT_SINGLE        "/character?char_id="

#define SERVICE_UUID          "124e531d-9c35-4bfa-96b1-b6e4018db152"
#define CHARACTERISTIC_UUID   "a3d1611a-7872-4ef6-9f1e-42d6b4b9ba1a"

bool deviceConnected = false;

//-------------------- BLE - Configurare ---------------------
BLECharacteristic characteristic(
  CHARACTERISTIC_UUID,
  BLECharacteristic::PROPERTY_READ |
  BLECharacteristic::PROPERTY_WRITE |
  BLECharacteristic::PROPERTY_NOTIFY
);

// Adăugăm un descriptor pentru ca aplicațiile BLE să știe că pot primi notificări
BLEDescriptor *characteristicDescriptor = new BLEDescriptor(BLEUUID((uint16_t)0x2902));

//------------------ Callback-uri server BLE -----------------
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
  }

  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
  }
};

//---------------- Callback pentru datele primite ------------
class CharacteristicsCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String rawInput = characteristic->getValue();

    // Interpretăm ce am primit ca JSON
    DynamicJsonDocument jsonDoc(3072);
    DeserializationError error = deserializeJson(jsonDoc, rawInput.c_str());
    if (error) return;

    JsonObject data = jsonDoc.as<JsonObject>();
    String action = data["action"].as<String>();

    //------------------ Scanare rețele WiFi ------------------
    if (action == "getNetworks") {
      String teamId = data["teamId"].as<String>();
      WiFi.mode(WIFI_STA);
      int n = WiFi.scanNetworks();

      for (int i = 0; i < n; ++i) {
        DynamicJsonDocument response(3072);
        response["ssid"]       = WiFi.SSID(i);
        response["strength"]   = WiFi.RSSI(i);
        response["encryption"] = WiFi.encryptionType(i);
        response["teamId"]     = teamId;

        String output;
        serializeJson(response, output);
        characteristic->setValue(output);
        characteristic->notify();
        delay(200); // mic delay ca să nu se aglomereze notificările
      }

    //------------------ Conectare la WiFi ------------------
    } else if (action == "connect") {
      String ssid     = data["ssid"].as<String>();
      String password = data["password"].as<String>();

      WiFi.begin(ssid.c_str(), password.c_str());
      Serial.printf("Încerc să mă conectez la '%s' (parola are %d caractere).\nProgress: ", ssid.c_str(), strlen(password.c_str()));

      while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
      }

      Serial.println("\nConectat!");

      DynamicJsonDocument response(3072);
      response["ssid"]     = ssid;
      response["connected"] = (WiFi.status() == WL_CONNECTED);
      response["teamId"]    = bleServerName;

      String output;
      serializeJson(response, output);
      characteristic->setValue(output);
      characteristic->notify();

    //------------------ Obținere listă personaje ------------
    } else if (action == "getData") {
      HTTPClient http;
      http.begin("http://proiectia.bogdanflorea.ro/api/" PROJECT_API_NAME PROJECT_LIST);
      int httpCode = http.GET();

      if (httpCode > 0) {
        String body = http.getString();
        DynamicJsonDocument jsonResponse(3072);
        DeserializationError err = deserializeJson(jsonResponse, body.c_str());

        if (!err) {
          JsonArray characters = jsonResponse.as<JsonArray>();

          for (JsonVariant item : characters) {
            JsonObject characterData = item.as<JsonObject>();
            DynamicJsonDocument response(3072);

            response["id"]     = characterData["id"];
            response["name"]   = characterData["name"];
            response["image"]  = characterData["thumbnail_url"];
            response["teamId"] = bleServerName;

            String output;
            serializeJson(response, output);
            characteristic->setValue(output);
            characteristic->notify();
          }
        } else {
          Serial.println(err.c_str());
        }
      }

    //------------------ Detalii personaj ---------------------
    } else if (action == "getDetails") {
      String id = data["id"].as<String>();

      HTTPClient http;
      http.begin("http://proiectia.bogdanflorea.ro/api/" PROJECT_API_NAME PROJECT_SINGLE + id);
      int httpCode = http.GET();

      if (httpCode > 0) {
        String body = http.getString();
        DynamicJsonDocument jsonResponse(3072);
        deserializeJson(jsonResponse, body.c_str());

        String name        = jsonResponse["name"].as<String>();
        int season         = jsonResponse["season"].as<int>();
        int episode        = jsonResponse["episode"].as<int>();
        String airDate     = jsonResponse["air_date"].as<String>();
        String wikiUrl     = jsonResponse["wiki_url"].as<String>();
        String thumbnail   = jsonResponse["thumbnail_url"].as<String>();
        String description = jsonResponse["description"].as<String>();

        String formattedDescription =
          "Name: " + name + "\n" +
          "Season: " + String(season) + "\n" +
          "Episode: " + String(episode) + "\n" +
          "Air Date: " + airDate + "\n" +
          "Wiki URL: " + wikiUrl + "\n" +
          "Thumbnail URL: " + thumbnail + "\n" +
          "Description: " + description;

        DynamicJsonDocument response(3072);
        response["id"]          = id;
        response["name"]        = name;
        response["image"]       = thumbnail;
        response["description"] = formattedDescription;
        response["teamId"]      = bleServerName;

        String output;
        serializeJson(response, output);
        characteristic->setValue(output);
        characteristic->notify();
      }
    }
  }
};

//-------------------- Setup inițial --------------------------
void setup() {
  Serial.begin(115200);

  // Pornim BLE-ul și dăm un nume dispozitivului
  BLEDevice::init(bleServerName);

  // Creăm un server BLE
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Cream serviciul nostru BLE și caracteristica asociată
  BLEService *service = pServer->createService(SERVICE_UUID);
  service->addCharacteristic(&characteristic);
  characteristic.addDescriptor(characteristicDescriptor);
  characteristic.setCallbacks(new CharacteristicsCallbacks());

  service->start();

  // Începem publicarea BLE-ului pentru a putea fi găsiți
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->start();

  Serial.println(F("Aștept conexiune de la un client BLE..."));
}

//-------------------- Loop principal -------------------------
void loop() {
  // Nu e nevoie să facem nimic aici, totul se întâmplă prin callback-uri
}
