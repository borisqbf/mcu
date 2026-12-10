#include "RenogyData.h"
#include <ArduinoJson.h>

String RenogyData::toJSON() {
    JsonDocument doc;
    doc["BatV"] = batteryVoltage;
    doc["BatA"] = batteryChargingCurrent;
    doc["PanelV"] = panelVoltage;
    doc["PanelA"] = panelCurrent;
    doc["PanelP"] = panelPower;
    doc["Soc"] = batteryCapacitySoc;
    doc["ChgState"] = chargingState;
    doc["Faults"] = controllerFaults;
    
    String output;
    serializeJson(doc, output);
    return output;
}
