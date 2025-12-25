# LilyGo T5 S3 E-Paper Photo Frame

Firmware for the LilyGo T5 4.7-inch E-Paper (ESP32-S3 version) that displays images from a local network server.

## Overview
The device wakes up from deep sleep at fixed intervals, connects to WiFi, and fetches a 960x540 JPEG image from a specified local URL. It then renders the image in grayscale and returns to deep sleep to save battery.

## Requirements
- LilyGo T5 4.7" E-Paper (ESP32-S3)
- Arduino IDE or PlatformIO
- PSRAM must be enabled in the build settings

## Dependencies
- LilyGo-EPD47 library
- TJpg_Decoder library

## Configuration
Before flashing, update the following variables in the code:
- `ssid`: Your WiFi network name.
- `password`: Your WiFi password.
- `server_url`: The IP address and port of your image server.

## Error Handling
The screen displays the following status messages if an update fails:
- `NO WIFI :(`: Failed to connect to the wireless network.
- `NO PHOTOS :(`: Server unreachable or no image found at the URL.

## Deep Sleep
The default sleep timer is set to 30 minutes (1800 seconds). This can be adjusted via the `TIME_TO_SLEEP` define.