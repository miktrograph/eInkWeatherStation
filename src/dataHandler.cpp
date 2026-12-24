#include "dataHandler.hpp"
#include "Preferences.h"

void DataHandler::setup()
{
    loadStatisticsData();
    //loadWifiCredentials();
}

/*******************************************************************************
* permanent statistics data - public functions
*******************************************************************************/
void DataHandler::addWakeCycleToStatistics()
{
    // updateStatisticsValue(Statistics::numberOfWakeCycles);
    ++permStats.numberOfWakeCycles;
}

void DataHandler::addSuccessfulUpdatToStatistics()
{
    // updateStatisticsValue(Statistics::numberOfSuccessfulDataUpdates);
    ++permStats.numberOfSuccessfulDataUpdates;
}

void DataHandler::addBrownoutToStatistics()
{
    // updateStatisticsValue(Statistics::numberOfBrownouts);
    ++permStats.numberOfBrownouts;
}

PermanentStatistics DataHandler::getStatisticsData()
{
    storeStatisticsData();
    return permStats;
}

void DataHandler::resetStatisticsData()
{
    permStats.numberOfWakeCycles = 0;
    permStats.numberOfSuccessfulDataUpdates = 0;
    permStats.numberOfBrownouts = 0;
}

/*******************************************************************************
* runtime statistics data - public functions
*******************************************************************************/
void DataHandler::setWifiSignalQuality(uint8_t value)
{
    runtimeStats.wifiSignal = value;
}

uint8_t DataHandler::getWifiSignalQuality()
{
    return runtimeStats.wifiSignal;
}

void DataHandler::setIpAddress(String value)
{
    runtimeStats.ipAddress = value;
}

String DataHandler::getIpAddress()
{
    return runtimeStats.ipAddress;
}

RuntimeStatistics DataHandler::getRuntimeStatisticsData()
{
    return runtimeStats;
}

/*******************************************************************************
* wifi credentials - public functions
*******************************************************************************/
void DataHandler::storeWifiCredentials(WifiCredentials creds)
{
    Preferences preferences;

    if (!preferences.begin("wifi", false))
        return;

    preferences.putBytes("creds", &creds, sizeof(creds));

    preferences.end();
}

WifiCredentials DataHandler::getWifiCredentials()
{
    return credentials;
}

/*******************************************************************************
* user settings - public functions
*******************************************************************************/
String DataHandler::getApiKey()
{
    return userSettings.apiKey;
}

String DataHandler::getOwmServer()
{
    return userSettings.owmServer;
}

String DataHandler::getLatitude()
{
    return userSettings.latitude;
}

String DataHandler::getLongitude()
{
    return userSettings.longitude;
}

String DataHandler::getLanguage()
{
    return userSettings.language;
}

String DataHandler::getHemisphere()
{
    return userSettings.hemisphere;
}

String DataHandler::getUnits()
{
    return userSettings.units;
}

String DataHandler::getTimeZone()
{
    return userSettings.timeZone;
}

String DataHandler::getNtpServer()
{
    return userSettings.ntpServer;
}

/*******************************************************************************
* weather data - public functions
*******************************************************************************/
bool DataHandler::loadWeatherData(WeatherData& data)
{
    Preferences preferences;

    if (!preferences.begin("weather", true))
        return false;

    bool success = false;

    if (preferences.getBytesLength("data") == sizeof(data))
    {
        success = preferences.getBytes("data", &data, sizeof(data)) == sizeof(data);

        if (success)
            success = data.version == 1;
    }

    preferences.end();

    return success;
}

bool DataHandler::storeWeatherData(const WeatherData& data)
{
    Preferences preferences;

    if (!preferences.begin("weather", false))
        return false;

    bool success = preferences.putBytes("data", &data, sizeof(data)) == sizeof(data);

    preferences.end();

    return success;
}

void DataHandler::setOwmWeatherdata(const OwmWeatherData& data)
{
    owmWeatherData = data;
}

void DataHandler::setOwmForecastData(
    const OwmForecastData* data, size_t count)
{
    if (data == nullptr)
        return;

    if (count > OWM_FORECAST_COUNT)
        count = OWM_FORECAST_COUNT;

    for (size_t i = 0; i < count; i++)
    {
        owmForecastData[i] = data[i];
    }

    owmForecastCount = count;
}

const OwmForecastData& DataHandler::getOwmForecastData(
    size_t index) const
{
    static const OwmForecastData empty{};

    if (index >= owmForecastCount)
        return empty;

    return owmForecastData[index];
}

size_t DataHandler::getOwmForecastCount() const
{
    return owmForecastCount;
}

/*******************************************************************************
* statistics data - private functions
*******************************************************************************/
void DataHandler::loadStatisticsData()
{
    Preferences preferences;

    if (!preferences.begin("statistics", true) )
        return;

    preferences.getBytes("statisticsData", &permStats, sizeof(permStats));

    preferences.end();
}

void DataHandler::storeStatisticsData()
{
    Preferences preferences;

    if (!preferences.begin("statistics", false) )
        return;

    preferences.putBytes("statisticsData", &permStats, sizeof(permStats));

    preferences.end();
}

/*******************************************************************************
* wifi credentials - private functions
*******************************************************************************/
void DataHandler::loadWifiCredentials()
{
    Preferences preferences;

    if (!preferences.begin("wifi", true) )
        return;

    preferences.getBytes("creds", &credentials, sizeof(credentials));

    preferences.end();
}

/*******************************************************************************
* user settings - private functions
*******************************************************************************/
void DataHandler::loadUserSettings()
{
    Preferences preferences;

    if (!preferences.begin("userSetting", true) )
        return;

    preferences.getBytes("settings", &userSettings, sizeof(userSettings));

    preferences.end();
}

void DataHandler::storeUserSettings()
{
    Preferences preferences;

    if (!preferences.begin("userSetting", false) )
        return;

    preferences.putBytes("userSetting", &permStats, sizeof(userSettings));

    preferences.end();
}