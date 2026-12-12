# Bridge BLE - Wi-Fi & Client REST API pe ESP32 (Arduino / C++)

Proiect embedded realizat în Arduino IDE (C/C++) pentru ESP32, care implementează un server Bluetooth Low Energy (BLE) capabil să primească comenzi JSON de la un client mobil/web, să scaneze și să conecteze placa la rețele Wi-Fi, să interogheze un REST API extern (Breaking Bad API) prin HTTP GET și să returneze datele parsate prin notificări BLE.

## Funcționalități Principale

- Scanare rețele Wi-Fi (`getNetworks`) și transmiterea listei (SSID, RSSI, tip criptare) prin BLE.
- Conectare dinamică la Wi-Fi (`connect`) pe baza credențialelor primite prin caracteristica BLE.
- Interogare listă personaje (`getData`) și detalii individuale (`getDetails`) prin cereri HTTP GET și serializare/deserializare JSON (`ArduinoJson`).

## Structura Repository-ului

- v1_Basic/BreakingBadAPI.ino — Versiunea de bază a serverului BLE și a clientului HTTP REST API.
- v2_Extended/BrBadAPI2.ino — Versiunea extinsă a aplicației.

## Tehnologii Utilizate

- Hardware / Platformă: ESP32 (Arduino Framework)
- Protocoale: Bluetooth Low Energy (BLE Server, GATT Services & Characteristics, Notify), Wi-Fi, HTTP Client (REST API)
- Librării: BLEDevice, WiFi, HTTPClient, ArduinoJson
