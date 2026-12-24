#include "epd_display.hpp"
#include "dataHandler.hpp"
#include "opensans8b.h"
#include "opensans10b.h"
#include "opensans12b.h"
#include "opensans18b.h"
#include "opensans24b.h"
// #include "internalSensorDriver.hpp"

void EpdDisplay::init()
{
    Serial.println("EpdDisplay init");

    delay(500);
    epd_init();
    delay(500);
    mFrameBuffer = (uint8_t *)ps_calloc(sizeof(uint8_t), EPD_WIDTH * EPD_HEIGHT / 2);
    if (!mFrameBuffer)
        Serial.println("Memory alloc failed!");
    memset(mFrameBuffer, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);

    // epd_poweron();      // Switch on EPD display

}

void EpdDisplay::setItsDataHandler(DataHandler *dataHandler)
{
    itsDataHandler = dataHandler;
}

void EpdDisplay::drawHomePage()
{
    drawLocationIcon(12, 2);


    //epd_poweron();      // Switch on EPD display
    //epd_clear();        // Clear the screen
    //getInternalData();  // Read the Temperature/Humidity sensor
    //DisplayWeather();   // Display the weather data
    edp_update();       // Update the display to show the information
    //epd_poweroff_all(); // Switch off all power to EPD
}

void EpdDisplay::drawOutdoorPage()
{

}

void EpdDisplay::drawForecastPage()
{

}

void EpdDisplay::drawGraphicsPage()
{

}

void EpdDisplay::drawSettingsPage()
{

}



void EpdDisplay::powerDown()
{
    epd_poweroff_all(); // Switch off all power to EPD
}

void EpdDisplay::drawLocationIcon(int x, int y)
{
    int32_t radius = 5;
    int32_t radiusSmall = 2;

    epd_fill_circle(x, (y + 10)/2, radius, Color::Black, mFrameBuffer);
    epd_fill_triangle(x - radius, (y + 10)/2, x + radius, (y + 10)/2, x , y + 15, Black, mFrameBuffer);
    epd_fill_circle(x, (y + 10)/2, radiusSmall, White, mFrameBuffer);
    epd_draw_oval(x, y + 15, 5, 2, Black, mFrameBuffer);

}

void EpdDisplay::edp_update()
{
    // delay(1000);
    epd_poweron();      // Switch on EPD display
    epd_clear();        // Clear the screen
    epd_draw_grayscale_image(epd_full_screen(), mFrameBuffer); // Update the screen
}

void EpdDisplay::testPeripheralPage(int pressedButton, shtData shtData, bmeData bmeData, uint16_t sgpData, timeStamps stamps)
{
    Serial.println("Printing stuff...");
    char buffer[64];
    setFont(OpenSans18B);

    PermanentStatistics stats = itsDataHandler->getStatisticsData();
    RuntimeStatistics runtimeStats = itsDataHandler->getRuntimeStatisticsData();
   
    if (pressedButton == 0)
    {
        drawString(0, 0, String("No Button pressed")); 
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "Button %i has been pressed", pressedButton);
        drawString(0, 0, buffer);
    }
    
    snprintf(buffer, sizeof(buffer), "SHT45 data: %.2f°C, %.2f%%", shtData.temperature, shtData.humidity);
    drawString(0, 40, buffer);
    snprintf(buffer, sizeof(buffer), "BME280 data: %.2fPa, %.2f°C, %.2f%%", bmeData.pressure, bmeData.temperature, bmeData.humidity);
    drawString(0, 80, buffer);
    snprintf(buffer, sizeof(buffer), "SGP40 data: %d", sgpData);
    drawString(0, 120, buffer);

    snprintf(buffer, sizeof(buffer), "TP1: %i, TP2: %i, TP3: %i, TP4: %i, TP5: %i", stamps.tp1, stamps.tp2, stamps.tp3, stamps.tp4, stamps.tp5);
    drawString(0, 160, buffer);
    snprintf(buffer, sizeof(buffer), "TP6: %i, TP7: %i, TP8: %i, TP9: %i", stamps.tp6, stamps.tp7, stamps.tp8, stamps.tp9);
    drawString(0, 200, buffer);

    snprintf(buffer, sizeof(buffer), "Wake Cycles: %i", stats.numberOfWakeCycles);
    drawString(0, 240, buffer);
    snprintf(buffer, sizeof(buffer), "Successful Updates: %i", stats.numberOfSuccessfulDataUpdates);
    drawString(0, 280, buffer);
    snprintf(buffer, sizeof(buffer), "Brownout detected: %i", stats.numberOfBrownouts);
    drawString(0, 320, buffer);

    snprintf(buffer, sizeof(buffer), "Wifi signal strength: %i", runtimeStats.wifiSignal);
    drawString(0, 360, buffer);
    snprintf(buffer, sizeof(buffer), "IP address: %s", runtimeStats.ipAddress);
    drawString(0, 400, buffer);

    edp_update();

}

void EpdDisplay::drawString(int x, int y, String text)
{
    char *data = const_cast<char *>(text.c_str());
    int x1, y1; //the bounds of x,y and w and h of the variable 'text' in pixels.
    int w, h;
    int xx = x, yy = y;
    get_text_bounds(&mCurrentFont, data, &xx, &yy, &x1, &y1, &w, &h, NULL);
    // if (align == RIGHT)
    //     x = x - w;
    // if (align == CENTER)
    //     x = x - w / 2;
    int cursor_y = y + h;
    write_string(&mCurrentFont, data, &x, &cursor_y, mFrameBuffer);
}

void EpdDisplay::setFont(GFXfont const &font)
{
    mCurrentFont = font;
}
