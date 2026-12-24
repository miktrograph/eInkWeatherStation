/*******************************************************************************
* Project: eInkWeatherStation
*******************************************************************************/

#ifndef MAIN_HPP
#define MAIN_HPP

/*******************************************************************************
* Includes
*******************************************************************************/
// Includes in header files should be avoided if possible
// -> Aim for a flat dependency structure.

#include <Arduino.h>           // In-built
#include <esp_task_wdt.h>      // In-built
#include <WiFi.h>
#include "freertos/FreeRTOS.h" // In-built
#include "freertos/task.h"     // In-built
#include "epd_driver.h"        // https://github.com/Xinyuan-LilyGO/LilyGo-EPD47
#include "esp_adc_cal.h"       // In-built
#include "app.hpp"
#include "epd_display.hpp"
#include "internalSensorDriver.hpp"
#include "globalDefs.h"
#include "dataHandler.hpp"
#include "wifiHandler.hpp"

App main_app;
DataHandler dataHandler;
EpdDisplay epdDisplay;
InternalSensorDriver sensorDriver;
WiFiHandler wifiHandler;

WakeUpReason_t evaluateButtons(int measuredVoltage);

#endif // MAIN_HPP