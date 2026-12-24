#ifndef WIFI_HANDLER_HPP
#define WIFI_HANDLER_HPP

#include "globalDefs.h"

class DataHandler;
class WiFiClient;

class WiFiHandler
{
public:
    void setup();
    uint8_t startWiFi();
    bool requestWeatherData(bool requestIsForecast);
    void stopWiFi();

    void setItsDataHandler(DataHandler *dataHandler);
    
private:
    DataHandler *itsDataHandler = nullptr;

    bool decodeWeather(WiFiClient &json);
    bool decodeForecast(WiFiClient &json);

    int8_t max_readings = 24; // Limited to 3-days here, but could go to 5-days = 40

};

#endif // WIFI_HANDLER_HPP