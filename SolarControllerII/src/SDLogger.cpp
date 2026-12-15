#include "SDLogger.h"
#include <time.h>

SDLogger* SDLogger::GetInstance() {
    static SDLogger instance;
    return &instance;
}

SDLogger::SDLogger() : spi(VSPI) {
    xMutex = xSemaphoreCreateMutex();
}

void SDLogger::Begin() {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        spi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
        if (SD.begin(SD_CS_PIN, spi)) {
            isInitialized = true;
            Serial.println("[SD] SD Card initialized successfully.");
        } else {
            isInitialized = false;
            Serial.println("[SD] SD Card mount failed or card not present.");
        }
        xSemaphoreGive(xMutex);
    }
}

bool SDLogger::IsAvailable() {
    return isInitialized;
}

String SDLogger::GetTimestamp() {
    time_t now = time(nullptr);
    struct tm timeinfo;
    if (now > 1600000000 && localtime_r(&now, &timeinfo)) {
        char buf[30];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
        return String(buf);
    }
    // Fallback if NTP not yet synced
    return String("Uptime: ") + String(millis() / 1000) + "s";
}

void SDLogger::Log(const char* level, const char* msg) {
    String formatted = "[" + GetTimestamp() + "] [" + String(level) + "] " + String(msg);
    Serial.println(formatted);

    if (!isInitialized) return;

    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        File file = SD.open(logFilePath, FILE_APPEND);
        if (file) {
            file.println(formatted);
            file.close();
        } else {
            Serial.println("[SD] Failed to open log file for appending.");
        }
        xSemaphoreGive(xMutex);
    } else {
        Serial.println("[SD] Log entry skipped after waiting 500 ms for the SD card.");
    }
}

void SDLogger::LogInfo(const char* msg) {
    Log("INFO", msg);
}

void SDLogger::LogError(const char* msg) {
    Log("ERROR", msg);
}

static String ReadLogTail(File& file, int linesRemaining) {
    constexpr size_t BlockSize = 512;
    uint8_t block[BlockSize + 1];
    const size_t end = file.size();
    size_t start = end;

    while (start > 0 && linesRemaining > 0) {
        const size_t count = start < BlockSize ? start : BlockSize;
        start -= count;
        if (!file.seek(start) || file.read(block, count) != count) return "Unable to read SD log.";

        for (size_t i = count; i > 0; --i) {
            // A final newline terminates the last line without adding an empty line.
            if (block[i - 1] == '\n' && start + i != end && --linesRemaining == 0) {
                start += i;
                break;
            }
        }
    }

    String result;
    if (start == end) return result;
    if (!result.reserve(end - start) || !file.seek(start)) return "Unable to read SD log.";

    for (size_t remaining = end - start; remaining > 0;) {
        const size_t count = remaining < BlockSize ? remaining : BlockSize;
        if (file.read(block, count) != count) return "Unable to read SD log.";
        block[count] = '\0';
        result += reinterpret_cast<const char*>(block);
        remaining -= count;
    }
    return result;
}

String SDLogger::GetRecentLogs(int maxLines) {
    if (!isInitialized) return "SD card not available or not mounted.";
    if (maxLines <= 0) return "";
    if (maxLines > 50) maxLines = 50;

    const uint32_t requestedAt = micros();
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(1000)) != pdTRUE) return "SD card busy. Try again.";

    const uint32_t lockedAt = micros();
    File file = SD.open(logFilePath, FILE_READ);
    const size_t fileSize = file ? file.size() : 0;
    String result = file ? ReadLogTail(file, maxLines) : String("No logs found.");
    file.close();
    const uint32_t lockDuration = micros() - lockedAt;
    xSemaphoreGive(xMutex);

    Serial.printf("[SD] Log tail: file=%lu bytes, wait=%lu us, SD lock=%lu us\n",
                  static_cast<unsigned long>(fileSize), static_cast<unsigned long>(lockedAt - requestedAt),
                  static_cast<unsigned long>(lockDuration));
    return result;
}
