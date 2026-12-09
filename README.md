# ESP32 Wi-Fi GPIO Web Controller

An ESP-IDF learning project that connects an ESP32 to a Wi-Fi network in station mode and serves a simple browser interface for toggling an LED and buzzer.

## Architecture

Wi-Fi and IP event callbacks handle connection attempts and retries. An embedded HTTP server handles browser requests and updates GPIO state.

| Endpoint | Method | Function |
|---|---|---|
| / | GET | Control page |
| /toggle | POST | Toggle GPIO2 LED |
| /buzzer | POST | Toggle GPIO4 buzzer output |

## Setup

Configure the local test network using the placeholder SSID and password in `main/wifi_project.c`. Never commit real credentials. Use a suitable buzzer driver if the load exceeds GPIO ratings.

## Build and run

With the ESP-IDF environment activated, from the repository root:

```sh
idf.py set-target esp32
idf.py build
idf.py -p <PORT> flash monitor
```

Replace `<PORT>` with your serial port. Check the target and ESP-IDF component compatibility for your board. These are intended build steps; no fresh build or hardware validation is recorded here.

Find the IP address in the serial log and open it in a browser connected to the same test network.

## Limitations

This is an unauthenticated HTTP prototype for a trusted local network only. Do not expose it to the internet. Future improvements include local-only credential configuration, connection-aware server startup, error handling and automated tests.
