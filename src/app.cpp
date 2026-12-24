#include "app.hpp"
#include "dataHandler.hpp"
#include "epd_display.hpp"
#include "internalSensorDriver.hpp"
#include "wifiHandler.hpp"
#include <HardwareSerial.h>

#define TEST_MODE
#define INT 15

RTC_DATA_ATTR WakeUpReason_t lastWakeUpReason = Button_none;

void App::setup()
{
    // Serial.begin(115200);
    // Serial.println("-------------------------------------------------------------");
    // Serial.println("Starting Application ...");

    // pinMode(INT, INPUT_PULLUP);
    // esp_sleep_enable_ext0_wakeup(GPIO_NUM_15, 0);
}

void App::setItsDataHandler(DataHandler *dataHandler)
{
    itsDataHandler = dataHandler;
}

void App::setItsEdpDisplay(EpdDisplay *display)
{
    itsEpdDisplay = display;
}

void App::setItsInternalSensorDriver(InternalSensorDriver *driver)
{
    sensorDriver = driver;
}

void App::setItsWiFiHandler(WiFiHandler *wifi)
{
    itsWifiHandler = wifi;
}

void App::run(E_OperationMode_t operationMode, WakeUpReason_t pressedButton)
{
    Serial.println("Run App...");

    shtData shtData;
    bmeData bmeData;
    uint16_t sgpData;

    stamps.tp5 = millis();

    sensorDriver->measureSht4x(shtData);
    sensorDriver->measureBme280(bmeData);
    sensorDriver->measureSgp40(sgpData, shtData.humidity, shtData.temperature);

    // store data
    WeatherData data = {};
    data.shtTemperature = shtData.temperature;
    data.shtHumidity = shtData.humidity;
    data.bmeTemperature = bmeData.temperature;
    data.bmeHumidity = bmeData.humidity;
    data.bmePressure = bmeData.pressure;
    data.vocIndex = sgpData;

    DataHandler::storeWeatherData(data);

    itsWifiHandler->requestWeatherData(false);

    stamps.tp6 = millis();

    Serial.println("Measured sensors...");

    #ifdef TEST_MODE
        itsEpdDisplay->testPeripheralPage(pressedButton, shtData, bmeData, sgpData, stamps);
    #else
    
    switch (pressedButton)
    {
    case Button_none:
        break;
    case Button_S1:
        break;
    case Button_S2:
        break;
    case Button_S3:
        break;
    case Button_S4:
        break;
    case Button_S5:
        break;
    
    default:
        itsEpdDisplay->drawHomePage();
        break;
    }

    #endif

    // Serial.println("Measured Value: ");
    //Serial.println(value);
    sleep();
}

void App::run_updateDisplay(WakeUpReason_t pressedButton)
{
    if (itsDataHandler == nullptr)
    {
        Serial.println("ERROR: DataHandler not assigned!");
        return;
    }
    
    if (itsEpdDisplay == nullptr)
    {
        Serial.println("ERROR: EpdDisplay not assigned!");
        return;
    }

    if (sensorDriver == nullptr)
    {
        Serial.println("ERROR: SensorDriver not assigned!");
        return;
    }
    
    if (itsWifiHandler == nullptr)
    {
        Serial.println("ERROR: WiFiHandler not assigned!");
        return;
    }

    #ifdef TEST_MODE
        itsWifiHandler->requestWeatherData(false);

        WeatherData data{};

        if (!DataHandler::loadWeatherData(data))
        {
            data = WeatherData{};
        }
        
        shtData shtData = {data.shtTemperature, data.shtHumidity};
        bmeData bmeData = {data.bmeTemperature, data.bmePressure, data.bmeHumidity};
        uint16_t sgpData = data.vocIndex;

        itsEpdDisplay->testPeripheralPage(pressedButton, shtData, bmeData, sgpData, stamps);
    #else

    // if the button press could not determed, reload the last page
    if (pressedButton == Button_none)
        pressedButton = lastWakeUpReason;

    switch (pressedButton)
    {
    case Button_S1:
        itsEpdDisplay->drawHomePage();
        break;
    case Button_S2:
        itsEpdDisplay->drawOutdoorPage();
        break;
    case Button_S3:
        itsEpdDisplay->drawForecastPage();
        break;
    case Button_S4:
        itsEpdDisplay->drawGraphics();
        break;
    case Button_S5:
        itsEpdDisplay->drawSettingsPage();
        break;
    
    default:
        itsEpdDisplay->drawHomePage();
        break;
    }

    lastWakeUpReason = pressedButton;

    #endif

    sleep();
}

void App::run_fullUpdate()
{

}

void App::sleep()
{
    itsWifiHandler->stopWiFi();

    Serial.println("Powering off epd...");
    // epd_poweroff_all();

    Serial.println("Updating local time...");
    // UpdateLocalTime();

    Serial.println("Calculating sleep period...");
    // SleepTimer = (SleepDuration * 60 - ((CurrentMin % SleepDuration) * 60 + CurrentSec)) + Delta; //Some ESP32 have a RTC that is too fast to maintain accurate time, so add an offset
    int SleepTimer = 60; // sleep duration in seconds

    // esp_sleep_enable_timer_wakeup(SleepTimer * 1000000LL);                                        // in Secs, 1000000LL converts to Secs as unit = 1uSec
    esp_sleep_enable_timer_wakeup(SleepTimer * 1000000LL);    
     //Serial.println("Awake for : " + String((millis() - StartTime) / 1000.0, 3) + "-secs");
     Serial.println("Entering " + String(SleepTimer) + " (secs) of sleep time");
     Serial.println("Starting deep-sleep period...");

    // activate pin 15 as interrupt
    pinMode(INT, INPUT_PULLUP);
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_15, 0);

    itsEpdDisplay->powerDown(); // Switch off all power to EPD
    esp_deep_sleep_start(); // Sleep for e.g. 30 minutes
}