#ifndef EPD_DISPLAY_HPP
#define EPD_DISPLAY_HPP

#include "epd_driver.h"
#include "WString.h"
#include "internalSensorDriver.hpp"
#include "globalDefs.h"

class DataHandler;

enum Color
{
    White     = 0xFF,
    LightGrey = 0xBB,
    Grey      = 0x88,
    DarkGrey  = 0x44,
    Black     = 0x00
};

class EpdDisplay
{
public:
    void init();
    void setItsDataHandler(DataHandler *dataHandler);

    GFXfont mCurrentFont;

    void drawHomePage();       // Page 1: mix between indoor and outdoor weather information, small forecast for the next 24h
    void drawOutdoorPage();    // Page 2: Detailed outdoor weather with 24h forecast
    void drawForecastPage();   // Page 3: General Forecast for the next 3-5 days  
    void drawGraphicsPage();   // Page 4: Rain / snow for the next 24h / graphics
    void drawSettingsPage();   // Page 5: settings / parameter overview

    void powerDown();
    void testPeripheralPage(int pressedButton, shtData shtData, bmeData bmeData, uint16_t sgpData, timeStamps stamps);

private:
    DataHandler *itsDataHandler = nullptr;

    uint8_t *mFrameBuffer;

    void drawLocationIcon(int x, int y);
    void edp_update();
    void drawString(int x, int y, String text);
    void setFont(GFXfont const &font);

};

#endif // EPD_DISPLAY_HPP