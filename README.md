# BLE - Wi-Fi Bridge & REST API Client on ESP32 (Arduino / C++)

Embedded project built in Arduino IDE (C/C++) for ESP32, implementing a Bluetooth Low Energy (BLE) server capable of receiving JSON commands from a mobile/web client, scanning and connecting the board to Wi-Fi networks, querying an external REST API (Breaking Bad API) via HTTP GET, and returning the parsed data through BLE notifications.

## Main Features

- Wi-Fi network scanning (`getNetworks`) and sending the list (SSID, RSSI, encryption type) via BLE.
- Dynamic Wi-Fi connection (`connect`) based on credentials received through the BLE characteristic.
- Querying the character list (`getData`) and individual details (`getDetails`) via HTTP GET requests and JSON serialization/deserialization (`ArduinoJson`).

## Repository Structure

- `v1_Basic/BreakingBadAPI.ino` — Basic version of the BLE server and HTTP REST API client.
- `v2_Extended/BrBadAPI2.ino` — Extended version of the application.

## Technologies Used

- Hardware / Platform: ESP32 (Arduino Framework)
- Protocols: Bluetooth Low Energy (BLE Server, GATT Services & Characteristics, Notify), Wi-Fi, HTTP Client (REST API)
- Libraries: BLEDevice, WiFi, HTTPClient, ArduinoJson
