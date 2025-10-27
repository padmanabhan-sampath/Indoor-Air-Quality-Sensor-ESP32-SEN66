#include "display_manager.h"

// Include FreeFonts
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSans24pt7b.h>

DisplayManager::DisplayManager() {
    tft = new Adafruit_GC9A01A(TFT_CS, TFT_DC, TFT_SDA, TFT_SCL, TFT_RST, -1);
}

void DisplayManager::init() {
    Serial.println("Initializing GC9A01A display...");

    // Initialize backlight pin
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH); // Turn on backlight

    // Initialize display
    tft->begin();
    tft->setRotation(0); // Portrait orientation
    
    // Clear screen to black
    tft->fillScreen(GC9A01A_BLACK);

    Serial.println("✓ Display initialized");
}

uint16_t DisplayManager::getAirQualityColor(float value, float goodThreshold, float moderateThreshold) {
    if (value < goodThreshold) {
        return GC9A01A_GREEN;
    } else if (value < moderateThreshold) {
        return GC9A01A_YELLOW;
    } else {
        return GC9A01A_RED;
    }
}

void DisplayManager::showInitProgress(int step, const char* statusMessage) {
    static int lastStep = -1; // Track last drawn step
    static String lastStatus = ""; // Track last status message
    
    // Clear screen and draw static elements only on first call
    if (lastStep == -1) {
        tft->fillScreen(GC9A01A_BLACK);
        
        // Title - smaller font (drawn once)
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(GC9A01A_WHITE);
        int16_t x1, y1; uint16_t w, h;
        String title = "Initializing";
        tft->getTextBounds(title, 0, 0, &x1, &y1, &w, &h);
        tft->setCursor((240 - w) / 2 - x1, 40);
        tft->print(title);
        
        // Draw all item labels (static text, drawn once)
        const char* items[] = {"Display", "Sensors", "WiFi", "MQTT"};
        int yPos = 70;
        int lineHeight = 28;
        
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(0x7BEF); // Light gray for all items initially
        
        for (int i = 0; i < 4; i++) {
            // Draw initial dash indicator
            tft->setTextColor(0x4208); // Dark gray
            tft->setCursor(40, yPos);
            tft->print("-");
            
            // Draw item label
            tft->setTextColor(0x7BEF); // Light gray
            tft->setCursor(70, yPos);
            tft->print(items[i]);
            yPos += lineHeight;
        }
        
        lastStep = -1; // Will be updated below
    }
    
    // Only update indicators and text colors that changed
    const char* items[] = {"Display", "Sensors", "WiFi", "MQTT"};
    int lineHeight = 28;
    
    tft->setFont(&FreeSans9pt7b);
    
    // Update the previous step's indicator if it changed
    if (lastStep >= 0 && lastStep < 4 && lastStep != step) {
        int itemY = 70 + (lastStep * lineHeight);
        
        // Clear previous indicator area
        tft->fillRect(38, itemY - 15, 25, 20, GC9A01A_BLACK);
        
        // Draw completed tick
        tft->setTextColor(GC9A01A_GREEN);
        tft->setCursor(40, itemY);
        tft->print((char)0x1A); // ✓
        
        // Update text color to green
        tft->fillRect(68, itemY - 15, 150, 20, GC9A01A_BLACK);
        tft->setTextColor(GC9A01A_GREEN);
        tft->setCursor(70, itemY);
        tft->print(items[lastStep]);
    }
    
    // Update current step's indicator
    if (step >= 0 && step < 4) {
        int itemY = 70 + (step * lineHeight);
        
        // Clear indicator area
        tft->fillRect(38, itemY - 15, 25, 20, GC9A01A_BLACK);
        
        // Draw in-progress indicator
        tft->setTextColor(GC9A01A_YELLOW);
        tft->setCursor(40, itemY);
        tft->print(">");
        
        // Update text color to yellow
        tft->fillRect(68, itemY - 15, 150, 20, GC9A01A_BLACK);
        tft->setTextColor(GC9A01A_YELLOW);
        tft->setCursor(70, itemY);
        tft->print(items[step]);
    }
    
    lastStep = step;
    
    // Update status message only if changed
    String currentStatus = (statusMessage != nullptr) ? String(statusMessage) : "";
    if (currentStatus != lastStatus) {
        // Clear status area
        tft->fillRect(0, 195, 240, 45, GC9A01A_BLACK);
        
        // Draw new status message
        if (currentStatus.length() > 0) {
            tft->setFont(); // Use default small font
            tft->setTextColor(GC9A01A_CYAN);
            
            int16_t x1, y1; uint16_t w, h;
            int msgY = 210;
            
            tft->getTextBounds(currentStatus, 0, 0, &x1, &y1, &w, &h);
            if (w < 220) {
                tft->setCursor((240 - w) / 2, msgY);
                tft->print(currentStatus);
            } else {
                // Left-align if too wide
                tft->setCursor(10, msgY);
                tft->print(currentStatus);
            }
        }
        
        lastStatus = currentStatus;
    }
}

void DisplayManager::showSensorDataCompact(const SensorDisplayData& data) {
    static bool firstDraw = true;
    static SensorDisplayData lastData = {0};
    static unsigned long lastFullRefresh = 0;
    
    const int centerX = 120;
    const uint16_t LABEL_COLOR = 0x07FF;  // Light cyan for labels (GC9A01A_CYAN)
    const uint16_t UNIT_COLOR = 0x4208;   // Darker gray for units
    const unsigned long FULL_REFRESH_INTERVAL = 300000; // 5 minutes in milliseconds
    
    // Force full refresh every 5 minutes to prevent display artifacts
    unsigned long currentMillis = millis();
    bool forceRefresh = (currentMillis - lastFullRefresh >= FULL_REFRESH_INTERVAL);
    
    // Clear screen on first draw or periodic refresh
    if (firstDraw || forceRefresh) {
        tft->fillScreen(GC9A01A_BLACK);
        firstDraw = false;
        lastFullRefresh = currentMillis;
        // Reset lastData to force redraw of all values
        lastData = {0};
    }
    
    tft->setFont(&FreeSans9pt7b);
    
    // Helper to print label+value+unit with partial update and extra clear space
    auto printMetric = [&](int y, const String& label, float value, const String& unit, 
                           uint16_t valueColor, float lastValue, int decimals = 1) {
        int16_t x1, y1; uint16_t w, h;
        
        // Only redraw if value changed or forced refresh
        if (value != lastValue || forceRefresh) {
            // Calculate positions for label, value, unit
            String valueStr = String(value, decimals);
            
            // Measure all parts
            tft->setFont(&FreeSans9pt7b);
            tft->getTextBounds(label, 0, 0, &x1, &y1, &w, &h);
            int labelW = w;
            tft->getTextBounds(valueStr, 0, 0, &x1, &y1, &w, &h);
            int valueW = w;
            tft->setFont(&FreeSans9pt7b);
            tft->getTextBounds(unit, 0, 0, &x1, &y1, &w, &h);
            int unitW = w;
            
            int totalW = labelW + 4 + valueW + 4 + unitW;
            int startX = centerX - totalW/2;
            
            // Clear wider region (add 20 extra pixels) to prevent trailing digits
            tft->fillRect(startX - 10, y - 14, totalW + 30, 18, GC9A01A_BLACK);
            
            // Draw label
            tft->setFont(&FreeSans9pt7b);
            tft->setTextColor(LABEL_COLOR);
            tft->setCursor(startX, y);
            tft->print(label);
            startX += labelW + 4;
            
            // Draw value (color-coded)
            tft->setTextColor(valueColor);
            tft->setCursor(startX, y);
            tft->print(valueStr);
            startX += valueW + 4;
            
            // Draw unit
            tft->setFont(&FreeSans9pt7b);
            tft->setTextColor(UNIT_COLOR);
            tft->setCursor(startX, y);
            tft->print(unit);
        }
    };
    
    // NEW DISPLAY ORDER WITH COMPACT VERTICAL SPACING:
    // 1. TOP: CO2 (most important air quality metric)
    uint16_t co2Color = getAirQualityColor((float)data.co2, 1000.0f, 2000.0f);
    printMetric(38, "CO2:", (float)data.co2, "ppm", co2Color, (float)lastData.co2, 0);
    
    // 2. LEFT & RIGHT: Temperature and Humidity (same row, compact spacing)
    int16_t tbx, tby; uint16_t tbw, tbh;
    String tempLabel = "T:";
    String tempVal = String(data.temperature, 1);
    String tempUnit = "C";
    
    if (data.temperature != lastData.temperature || forceRefresh) {
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(tempLabel, 0, 0, &tbx, &tby, &tbw, &tbh);
        int labelW = tbw;
        tft->getTextBounds(tempVal, 0, 0, &tbx, &tby, &tbw, &tbh);
        int valW = tbw;
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(tempUnit, 0, 0, &tbx, &tby, &tbw, &tbh);
        int unitW = tbw;
        
        int tempTotalW = labelW + 2 + valW + 2 + unitW;
        int tempX = 30;
        
        // Clear temp region with extra space to prevent trailing digits
        tft->fillRect(tempX - 5, 63, tempTotalW + 15, 18, GC9A01A_BLACK);
        
        // Draw temp
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(LABEL_COLOR);
        tft->setCursor(tempX, 75);
        tft->print(tempLabel);
        tempX += labelW + 2;
        tft->setTextColor(GC9A01A_WHITE);
        tft->setCursor(tempX, 75);
        tft->print(tempVal);
        tempX += valW + 2;
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(UNIT_COLOR);
        tft->setCursor(tempX, 75);
        tft->print(tempUnit);
    }
    
    // Humidity
    String humLabel = "RH:";
    String humVal = String(data.humidity, 0);
    String humUnit = "%";
    
    if (data.humidity != lastData.humidity || forceRefresh) {
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(humLabel, 0, 0, &tbx, &tby, &tbw, &tbh);
        int labelW = tbw;
        tft->getTextBounds(humVal, 0, 0, &tbx, &tby, &tbw, &tbh);
        int valW = tbw;
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(humUnit, 0, 0, &tbx, &tby, &tbw, &tbh);
        int unitW = tbw;
        
        int humTotalW = labelW + 2 + valW + 2 + unitW;
        int humX = 210 - humTotalW;
        
        // Clear hum region with extra space to prevent trailing digits
        tft->fillRect(humX - 5, 63, humTotalW + 15, 18, GC9A01A_BLACK);
        
        // Draw humidity
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(LABEL_COLOR);
        tft->setCursor(humX, 75);
        tft->print(humLabel);
        humX += labelW + 2;
        tft->setTextColor(GC9A01A_WHITE);
        tft->setCursor(humX, 75);
        tft->print(humVal);
        humX += valW + 2;
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(UNIT_COLOR);
        tft->setCursor(humX, 75);
        tft->print(humUnit);
    }
    
    // 3. MID ROW: VOC & NOx (same row) - MOVED UP to reduce gap
    uint16_t vocColor = getAirQualityColor(data.vocIndex, 100.0, 200.0);
    uint16_t noxColor = getAirQualityColor(data.noxIndex, 100.0, 200.0);
    
    // VOC left side
    if (data.vocIndex != lastData.vocIndex || forceRefresh) {
        String vocLabel = "VOC:";
        String vocVal = String(data.vocIndex, 0);
        
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(vocLabel, 0, 0, &tbx, &tby, &tbw, &tbh);
        int labelW = tbw;
        tft->getTextBounds(vocVal, 0, 0, &tbx, &tby, &tbw, &tbh);
        int valW = tbw;
        
        int vocX = 40;
        // Wider clear area to prevent trailing digits
        tft->fillRect(vocX - 5, 98, labelW + valW + 20, 18, GC9A01A_BLACK);
        
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(LABEL_COLOR);
        tft->setCursor(vocX, 110);
        tft->print(vocLabel);
        tft->setTextColor(vocColor);
        tft->setCursor(vocX + labelW + 2, 110);
        tft->print(vocVal);
    }
    
    // NOx right side
    if (data.noxIndex != lastData.noxIndex || forceRefresh) {
        String noxLabel = "NOx:";
        String noxVal = String(data.noxIndex, 0);
        
        tft->setFont(&FreeSans9pt7b);
        tft->getTextBounds(noxLabel, 0, 0, &tbx, &tby, &tbw, &tbh);
        int labelW = tbw;
        tft->getTextBounds(noxVal, 0, 0, &tbx, &tby, &tbw, &tbh);
        int valW = tbw;
        
        int noxX = 200 - labelW - valW - 2;
        // Wider clear area to prevent trailing digits
        tft->fillRect(noxX - 5, 98, labelW + valW + 20, 18, GC9A01A_BLACK);
        
        tft->setFont(&FreeSans9pt7b);
        tft->setTextColor(LABEL_COLOR);
        tft->setCursor(noxX, 110);
        tft->print(noxLabel);
        tft->setTextColor(noxColor);
        tft->setCursor(noxX + labelW + 2, 110);
        tft->print(noxVal);
    }
    
    // 4. PM2.5 (important particulate matter) - MOVED UP
    uint16_t pm25Color = getAirQualityColor(data.pm2p5, 12.0, 35.0);
    printMetric(145, "PM2.5:", data.pm2p5, "ug/m3", pm25Color, lastData.pm2p5, 1);
    
    // 5. BOTTOM: PM10 - MOVED UP
    uint16_t pm10Color = getAirQualityColor(data.pm10p0, 50.0, 150.0);
    printMetric(180, "PM10:", data.pm10p0, "ug/m3", pm10Color, lastData.pm10p0, 1);
    
    // Status indicators at bottom (WiFi left, MQTT right) - MOVED UP and use smaller font
    // Clear status message area first (between PM10 and WiFi/MQTT)
    tft->setFont();  // Use default small font
    if (data.wifiConnected != lastData.wifiConnected || forceRefresh) {
        tft->fillRect(58, 200, 35, 12, GC9A01A_BLACK);  // Clear area for WiFi text
        tft->setTextColor(data.wifiConnected ? GC9A01A_GREEN : GC9A01A_RED);
        tft->setCursor(60, 208);
        tft->print("WiFi");
    }
    
    if (data.mqttConnected != lastData.mqttConnected || forceRefresh) {
        tft->fillRect(148, 200, 35, 12, GC9A01A_BLACK);  // Clear area for MQTT text
        tft->setTextColor(data.mqttConnected ? GC9A01A_GREEN : GC9A01A_RED);
        tft->setCursor(150, 208);
        tft->print("MQTT");
    }
    
    // Save last data for comparison
    lastData = data;
}

void DisplayManager::setBacklight(bool on) {
    digitalWrite(TFT_BL, on ? HIGH : LOW);
}

void DisplayManager::showStatusMessage(const char* message, uint16_t color) {
    // Clear the entire status message area (between PM10 at y=180 and WiFi/MQTT at y=208)
    // Use full width to ensure complete clearing of any previous messages
    tft->fillRect(5, 182, 230, 20, GC9A01A_BLACK);
    
    // If message is empty or null, just clear and return
    if (message == nullptr || message[0] == '\0') {
        return;
    }
    
    // Use default small font for status messages
    tft->setFont();
    tft->setTextColor(color);
    
    // Center the message
    int16_t x1, y1;
    uint16_t w, h;
    String msg = String(message);
    tft->getTextBounds(msg, 0, 0, &x1, &y1, &w, &h);
    
    int centerX = 120;
    int msgY = 195;  // Position between PM10 (y=180) and WiFi/MQTT (y=208)
    
    // If message fits, center it; otherwise left-align
    if (w < 220) {
        tft->setCursor(centerX - w/2, msgY);
    } else {
        tft->setCursor(10, msgY);
    }
    tft->print(message);
}
