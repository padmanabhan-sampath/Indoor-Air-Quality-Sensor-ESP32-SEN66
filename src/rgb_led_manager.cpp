#include "rgb_led_manager.h"
#include <Adafruit_NeoPixel.h>

constexpr uint8_t LED_PIN = 8;
constexpr uint8_t NUM_LEDS = 1;
Adafruit_NeoPixel rgbLed(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Status color definitions
constexpr RGB COLOR_OFF      = {0, 0, 0};
constexpr RGB COLOR_GREEN    = {0, 255, 0};    // OK status
constexpr RGB COLOR_ORANGE   = {255, 165, 0};  // Connecting status
constexpr RGB COLOR_RED      = {255, 0, 0};    // Error status

LEDManager ledManager;

LEDManager::LEDManager() : 
    currentStatus(LED_STATUS_OFF),
    brightness(50),
    lastUpdate(0),
    blinkState(false) {
}

void LEDManager::init() {
    // Initialize NeoPixel
    rgbLed.begin();
    rgbLed.show(); // Initialize all pixels to 'off'
}

void LEDManager::update() {
    handleStatusLED();
}

void LEDManager::handleStatusLED() {
    unsigned long currentTime = millis();
    
    switch (currentStatus) {
        case LED_STATUS_OFF:
            setColor(COLOR_OFF, 0);
            break;
            
        case LED_STATUS_OK:
            setColor(COLOR_GREEN, brightness);
            break;
            
        case LED_STATUS_CONNECTING:
            // Blink orange for connecting status
            if (currentTime - lastUpdate >= BLINK_INTERVAL) {
                blinkState = !blinkState;
                lastUpdate = currentTime;
            }
            if (blinkState) {
                setColor(COLOR_ORANGE, brightness);
            } else {
                setColor(COLOR_OFF, 0);
            }
            break;
            
        case LED_STATUS_ERROR:
            setColor(COLOR_RED, brightness);
            break;
    }
}

void LEDManager::setStatus(led_status_t status) {
    currentStatus = status;
}

void LEDManager::setColor(const RGB& color, uint8_t brightness) {
    uint16_t scale = (uint16_t)brightness * 255 / 100;
    uint8_t r = (uint8_t)(((uint16_t)color.r * scale) / 255);
    uint8_t g = (uint8_t)(((uint16_t)color.g * scale) / 255);
    uint8_t b = (uint8_t)(((uint16_t)color.b * scale) / 255);
    rgbLed.setPixelColor(0, rgbLed.Color(r, g, b));
    rgbLed.show();
}

void LEDManager::setBrightness(uint8_t brightness) {
    this->brightness = brightness;
}
