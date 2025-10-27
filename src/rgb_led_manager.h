#pragma once
#include <stdint.h>

typedef enum {
    LED_STATUS_OFF,
    LED_STATUS_OK,           // Green - All systems operational
    LED_STATUS_CONNECTING,   // Orange - Connecting to WiFi/MQTT
    LED_STATUS_ERROR         // Red - Connection error
} led_status_t;

struct RGB {
    uint8_t r, g, b;
};

class LEDManager {
public:
    LEDManager();
    
    void init();
    void update();  // Call this regularly from main loop
    void setStatus(led_status_t status);
    void setColor(const RGB& color, uint8_t brightness = 100);
    void setBrightness(uint8_t brightness);
    
private:
    void handleStatusLED();
    
    led_status_t currentStatus;
    uint8_t brightness;
    unsigned long lastUpdate;
    bool blinkState;
    
    static const unsigned long BLINK_INTERVAL = 500; // 500ms blink for connecting status
};

extern LEDManager ledManager;
