#include "RenogyInfo.h"
#include <ArduinoJson.h>

String RenogyInfo::toJSON() {
    JsonDocument doc;
    doc["MaxV"] = maxSupportedVltage;
    doc["ChgA"] = chargingCurrentRating;
    doc["DiscA"] = dischargingCurrentRating;
    doc["Type"] = productType;
    doc["Model"] = productModel;
    doc["SoftV"] = softwareVersion;
    doc["HardV"] = hardwareVersion;
    doc["Serial"] = serialNumber;
    doc["Addr"] = modbusAddress;
    
    String output;
    serializeJson(doc, output);
    return output;
}
