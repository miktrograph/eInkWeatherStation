#ifndef APP_HPP
#define APP_HPP

#include "globalDefs.h"

class DataHandler;
class EpdDisplay;
class InternalSensorDriver;
class WiFiHandler;

typedef enum  {
    Button_none,
    Button_S1,
    Button_S2,
    Button_S3,
    Button_S4,
    Button_S5
} WakeUpReason_t;

class App
{
public:
    void setup();
    void setItsDataHandler(DataHandler *dataHandler);
    void setItsEdpDisplay(EpdDisplay *display);
    void setItsInternalSensorDriver(InternalSensorDriver *driver);
    void setItsWiFiHandler(WiFiHandler *wifiHandler);

    void run(E_OperationMode_t operationMode, WakeUpReason_t pressedButton);
    void run_updateDisplay(WakeUpReason_t pressedButton);
    
    // final run functions
    void run_fullUpdate();

    timeStamps stamps;

private:
    void sleep();

    DataHandler *itsDataHandler = nullptr;
    EpdDisplay *itsEpdDisplay = nullptr;
    InternalSensorDriver *sensorDriver = nullptr;
    WiFiHandler* itsWifiHandler = nullptr;
    


};

#endif // APP_HPP