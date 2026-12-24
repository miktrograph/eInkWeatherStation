#ifndef DATA_HANDLER_HPP
#define DATA_HANDLER_HPP

#include "globalDefs.h"

constexpr size_t OWM_FORECAST_COUNT = 40;

/*******************************************************************************
* Data Structs
*******************************************************************************/

// Data struct for storing statistics data
struct PermanentStatistics
{
    uint32_t numberOfWakeCycles = 0;
    uint32_t numberOfSuccessfulDataUpdates = 0;
    uint32_t numberOfBrownouts = 0;
};

// Data struct for collecting data during runtime
struct RuntimeStatistics
{
    uint8_t wifiSignal = 0;
    String ipAddress = "";
};

// Data struct for the VOC algorithm
struct VocParams
{
};

struct WifiCredentials
{
    String ssid = "Hubble";
    String password = "Dpx35=e1"; 
};

struct UserSettings
{
    String apiKey = "b5f9b8a6519456c916384345fa5a4be8"; // Use your own API key by signing up for a free developer account at https://openweathermap.org/
    String owmServer = "api.openweathermap.org";
    String latitude = "47.4615";                      // Latitude of your location
    String longitude = "9.0455";                      // Longitude of your location
    String language = "EN";                           // NOTE: Only the weather description is translated by OWM
    String hemisphere = "north";                      // or "south"
    String units = "metric";                          // Use "metric" or "imperial" 
    String timeZone = "CET-1CEST,M3.5.0,M10.5.0/3";   // Choose your time zone from: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
    String ntpServer  = "0.ch.pool.ntp.org";          // Or, choose a time server close to you, but in most cases it's best to use pool.ntp.org to find an NTP server
    // examples of a data request:
    // http://api.openweathermap.org/data/2.5/weather?q=Melksham,UK&APPID=your_OWM_API_key&mode=json&units=metric&cnt=1
    // http://api.openweathermap.org/data/2.5/forecast?q=Melksham,UK&APPID=your_OWM_API_key&mode=json&units=metric&cnt=40
};

// Data struct for storing weather information, indoor measurements and forecast data
struct WeatherData
{
    uint32_t version = 1;

    float shtTemperature = NAN;
    float shtHumidity = NAN;
    float bmeTemperature = NAN;
    float bmeHumidity = NAN;
    float bmePressure = NAN;
    uint16_t vocIndex = 0;

    // float outdoorTemperature = NAN;
    // float outdoorHumidity = NAN;
    // float pressure = NAN;
};

struct OwmWeatherData
{
    String main;
    String description;
    String icon;
    float temperatureOutdoor = 0;
    float tempOutdoorFeelsLike = 0;
    float tempOutdoorMin = 0;
    float tempOutdoorMax = 0;
    float pressureOutdoor = 0;
    float humidityOutdoor = 0;
    int visibility = 0;
    float windSpeed = 0;
    float windDir = 0;
    float windGust = 0;
    int cloudCover = 0;
    float rainFall = 0;
    float snowFall = 0;
    int64_t sunrise = 0;
    int64_t sunset = 0;
    int timezone = 0;
};

struct OwmForecastData
{
    String main;
    String description;
    String icon;
    float temperatureOutdoor = 0;
    float tempOutdoorFeelsLike = 0;
    float tempOutdoorMin = 0;
    float tempOutdoorMax = 0;
    float pressureOutdoor = 0;
    float humidityOutdoor = 0;
    int visibility = 0;
    float windSpeed = 0;
    float windDir = 0;
    float windGust = 0;
    int cloudCover = 0;
    float rainFall = 0;
    float snowFall = 0;
    float precipitationProbability = 0;
};

class DataHandler
{
public:
    void setup();

    // permanent statistics data functions
    void addWakeCycleToStatistics();
    void addSuccessfulUpdatToStatistics();
    void addBrownoutToStatistics();

    PermanentStatistics getStatisticsData();
    void resetStatisticsData();

    // runtime statistics data functions
    void setWifiSignalQuality(uint8_t value);
    uint8_t getWifiSignalQuality();
    void setIpAddress(String value);
    String getIpAddress();
    RuntimeStatistics getRuntimeStatisticsData();

    // wifi credentials functions
    void storeWifiCredentials(WifiCredentials creds);
    WifiCredentials getWifiCredentials();

    // user settings functions
    String getApiKey();
    String getOwmServer();
    String getLatitude();
    String getLongitude();
    String getLanguage();
    String getHemisphere();
    String getUnits();
    String getTimeZone();
    String getNtpServer();

    // weather data functions
    static bool loadWeatherData(WeatherData& data);
    static bool storeWeatherData(const WeatherData& data);

    void setOwmWeatherdata(const OwmWeatherData& data);
    void setOwmForecastData(const OwmForecastData* data, size_t count);
    const OwmForecastData& getOwmForecastData(size_t index) const;
    size_t getOwmForecastCount() const;
    
private:
    
    // statistics data functions
    void loadStatisticsData();
    void storeStatisticsData();
    
    // user settings functions
    void loadUserSettings();
    void storeUserSettings();

    // wifi credentials functions
    void loadWifiCredentials();

    // weather data functions
    OwmForecastData owmForecastData[OWM_FORECAST_COUNT];
    size_t owmForecastCount = 0;
    
    // private variables
    PermanentStatistics permStats;
    RuntimeStatistics runtimeStats;
    WifiCredentials credentials;
    UserSettings userSettings;
    WeatherData weatherData;
    OwmWeatherData owmWeatherData;

};

#endif // DATA_HANDLER_HPP