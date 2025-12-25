/*
 * Project: LilyGo T5 S3 Photo Frame
 * Description: WiFi-connected E-Paper frame that pulls images from a local Flask server.
 * Features: Deep Sleep, Grayscale rendering, Auto-rotation, and Status Messages.
 * Date: 2025-12-25
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "epd_driver.h"
#include <TJpg_Decoder.h>
#include "firasans.h" // Standard font included in the LilyGo-EPD47 library

// --- Configuration ---
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* server_url = "http://YOUR_IP:PORT/image.jpg";

// Sleep Settings
#define uS_TO_S_FACTOR 1000000ULL  // Conversion factor for micro seconds to seconds
#define TIME_TO_SLEEP  1800         // Sleep for 30 minutes (1800 seconds)

// Global framebuffer for the 4.7" display
uint8_t *framebuffer;

// This function is called by the JPEG decoder to process each image block
bool tjpg_callback(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
    if (y >= EPD_HEIGHT) return false;

    for (int16_t j = 0; j < h; j++) {
        for (int16_t i = 0; i < w; i++) {
            uint16_t pixel = bitmap[i + j * w];
            
            // Convert RGB565 to Grayscale (0-255)
            uint8_t r = (pixel >> 8) & 0xF8;
            uint8_t g = (pixel >> 3) & 0xFC;
            uint8_t b = (pixel << 3) & 0xF8;
            
            // Standard Luminance formula: Y = 0.299R + 0.587G + 0.114B
            uint8_t gray = (r * 30 + g * 59 + b * 11) / 100;

            // Draw the pixel into the grayscale framebuffer
            epd_draw_pixel(x + i, y + j, gray, framebuffer);
        }
    }
    return true;
}

// Shows a simple text message on the screen in case of errors
void display_status_message(const char* message) {
    epd_poweron();
    epd_clear();
    
    int x = 380; // Approximate center X
    int y = 270; // Approximate center Y
    
    // Write text to the buffer using FiraSans font
    writeln((GFXfont *)&FiraSans, message, &x, &y, framebuffer);
    
    epd_draw_grayscale_image(epd_full_screen(), framebuffer);
    epd_poweroff();
}

void setup() {
    Serial.begin(115200);
    
    // 1. Initialize E-Paper hardware
    epd_init();
    
    // Check if PSRAM is available (required for the framebuffer)
    if (!psramInit()) {
        Serial.println("PSRAM Error!");
        esp_deep_sleep_start();
    }

    // Allocate memory for the grayscale display buffer
    framebuffer = (uint8_t *)ps_malloc(EPD_WIDTH * EPD_HEIGHT / 2);
    if (!framebuffer) {
        Serial.println("Memory allocation failed!");
        esp_deep_sleep_start();
    }
    memset(framebuffer, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);

    // 2. Connect to WiFi
    Serial.print("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    
    unsigned long start_attempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start_attempt < 20000) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("\nWiFi Failed.");
        display_status_message("NO WIFI :(");
    } else {
        Serial.println("\nWiFi Connected. Downloading image...");
        
        // Setup the JPEG decoder
        TJpgDec.setJpgScale(1);
        TJpgDec.setCallback(tjpg_callback);

        // 3. Download the processed image from the server
        HTTPClient http;
        http.begin(server_url);
        int httpCode = http.GET();

        if (httpCode == HTTP_CODE_OK) {
            int len = http.getSize();
            uint8_t* jpg_buffer = (uint8_t*)ps_malloc(len);
            
            if (jpg_buffer) {
                WiFiClient* stream = http.getStreamPtr();
                stream->readBytes(jpg_buffer, len);
                
                // Render the image
                epd_poweron();
                epd_clear();
                TJpgDec.drawJpg(0, 0, jpg_buffer, len);
                epd_draw_grayscale_image(epd_full_screen(), framebuffer);
                epd_poweroff();
                
                free(jpg_buffer);
            }
        } else {
            Serial.println("Server Error or No Photos.");
            display_status_message("NO PHOTOS :(");
        }
        http.end();
    }

    // 4. Prepare for Deep Sleep to save battery
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    
    if (framebuffer) free(framebuffer);
    
    Serial.println("Entering Deep Sleep...");
    esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
    Serial.flush();
    esp_deep_sleep_start();
}

void loop() {
    // This is never reached because of Deep Sleep
}