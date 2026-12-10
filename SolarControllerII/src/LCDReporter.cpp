#include "LCDReporter.h"

LCDReporter* LCDReporter::GetInstance() {
	static LCDReporter theInstance;
    return &theInstance;
}

LCDReporter::LCDReporter() : lcd(LCD_ADDR, LCD_COLS, LCD_ROWS) {
    xMutex = xSemaphoreCreateMutex();
}

void LCDReporter::Begin() {
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Solar Controller");
    lcd.setCursor(0, 1);
    lcd.print("Initializing...");
}

void LCDReporter::ShowStatus(const char* line1, const char* line2) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(line1);
        if (line2) {
            lcd.setCursor(0, 1);
            lcd.print(line2);
        }
        xSemaphoreGive(xMutex);
    }
}

void LCDReporter::ShowData(float voltage, float current) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        char buf[17];
        lcd.setCursor(0, 0);
        snprintf(buf, sizeof(buf), "Bat: %5.2fV     ", voltage);
        lcd.print(buf);
        lcd.setCursor(0, 1);
        snprintf(buf, sizeof(buf), "Chg: %5.2fA     ", current);
        lcd.print(buf);
        xSemaphoreGive(xMutex);
    }
}

void LCDReporter::ShowError(const char* error) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("ERROR:");
        lcd.setCursor(0, 1);
        lcd.print(error);
        xSemaphoreGive(xMutex);
    }
}
