#include "ArduinoJson.h"
#include "dataHandler.hpp"
#include "HTTPClient.h"
#include "wifiHandler.hpp"
#include "WiFi.h"

void WiFiHandler::setup()
{
    Serial.println("Seting up WIFI");
    WiFi.disconnect();
    WiFi.mode(WIFI_STA); // switch off AP
    WiFi.setAutoConnect(true);
    WiFi.setAutoReconnect(true);
}

void WiFiHandler::setItsDataHandler(DataHandler *dataHandler)
{
    itsDataHandler = dataHandler;
}


uint8_t WiFiHandler::startWiFi()
{

    // not used yet
    // IPAddress dns(8, 8, 8, 8); // Use Google DNS

    // get credentials from internal storage
    WifiCredentials creds = itsDataHandler->getWifiCredentials();

    // TODO: check credentials, otherwise return

    WiFi.begin(const_cast<const char *>(creds.ssid.c_str()), const_cast<const char *>(creds.password.c_str()));

    if (WiFi.waitForConnectResult() != WL_CONNECTED)
    {
        Serial.printf("STA: Failed!\n");
        WiFi.disconnect(false);
        delay(500);
        WiFi.begin(const_cast<const char *>(creds.ssid.c_str()), const_cast<const char *>(creds.password.c_str()));
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.printf("STA: Connection successful!\n");
        itsDataHandler->setWifiSignalQuality(WiFi.RSSI());
        itsDataHandler->setIpAddress(WiFi.localIP().toString());


        // uint8_t wifi_signal = WiFi.RSSI(); // Get Wifi Signal strength now, because the WiFi will be turned off to save power!
        // Serial.println("WiFi connected at: " + WiFi.localIP().toString());
        // Serial.print("WiFi strength: ");
        // Serial.println(wifi_signal);
    }
    else
        Serial.println("WiFi connection *** FAILED ***");
    return WiFi.status();
}

void WiFiHandler::stopWiFi()
{
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
    Serial.println("WiFi switched Off");
}

bool WiFiHandler::requestWeatherData(bool requestIsForecast)
{
    Serial.println("Request OWM data");

    // wifi client, managing the connection to the api server
    WiFiClient client; 

    // set what data should be requested
    String requestType = (requestIsForecast ? "forecast" : "weather");

    HTTPClient http;

    String uri = "http://api.openweathermap.org/data/2.5/" + requestType 
                                                           + "?lat=" 
                                                           + itsDataHandler->getLatitude() 
                                                           + "&lon=" 
                                                           + itsDataHandler->getLongitude() 
                                                           + "&appid=" 
                                                           + itsDataHandler->getApiKey() 
                                                           + "&mode=json&units=" 
                                                           + itsDataHandler->getUnits() 
                                                           + "&lang=" 
                                                           + itsDataHandler->getLanguage();
    
    Serial.println(uri);
    
    // set how many forecast data should be requested
    if (requestType == "forecast")
    {
        uri += "&cnt=" + String(max_readings);
    }

    // API request
    http.begin(client, itsDataHandler->getOwmServer(), 80, uri); //http.begin(uri,test_root_ca); //HTTPS example connection
    int httpCode = http.GET();

    Serial.printf("HTTP Code: %s", http.errorToString(httpCode).c_str());

    if (httpCode == HTTP_CODE_OK)
    {
        if (requestType == "weather")
        {
            if (!decodeWeather(http.getStream()))
                return false;
        }
        else
        {
            if (!decodeForecast(http.getStream()))
                return false;

        }

        client.stop();
        http.end();
        return true;
    }
    else
    {
        Serial.printf("connection failed, error: %s", http.errorToString(httpCode).c_str());
        client.stop();
        http.end();
        return false;
    }
}


bool WiFiHandler::decodeWeather(WiFiClient &json)
{
    Serial.println("Decoding Weather data");

    // allocate the JsonDocument
    JsonDocument doc;

    // Deserialize the JSON document
    DeserializationError error = deserializeJson(doc, json); 
    
    if (error)
    { // Test if parsing succeeds.
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.c_str());
        return false;
    }

    if (!doc["main"]["temp"].is<float>())
    {
        Serial.println("Invalid weather data");
        return false;
    }

    OwmWeatherData data{};

    // Weather conditions
    data.main               = doc["weather"][0]["main"] | "";
    data.description        = doc["weather"][0]["description"] | "";
    data.icon               = doc["weather"][0]["icon"] | "";

    // Temperature
    data.temperatureOutdoor = doc["main"]["temp"].as<float>();
    data.tempOutdoorFeelsLike = doc["main"]["feels_like"].as<float>();
    data.tempOutdoorMin     = doc["main"]["temp_min"].as<float>();
    data.tempOutdoorMax     = doc["main"]["temp_max"].as<float>();

    // Pressure and humidity
    data.pressureOutdoor    = doc["main"]["pressure"].as<float>();
    data.humidityOutdoor    = doc["main"]["humidity"].as<float>();

    // Visibility
    data.visibility         = doc["visibility"].as<int>();

    // Wind
    data.windSpeed          = doc["wind"]["speed"].as<float>();
    data.windDir            = doc["wind"]["deg"].as<float>();
    data.windGust           = doc["wind"]["gust"] | 0.0f;

    // Clouds
    data.cloudCover         = doc["clouds"]["all"].as<int>();

    // Precipitation
    data.rainFall           = doc["rain"]["1h"] | 0.0f;
    data.snowFall           = doc["snow"]["1h"] | 0.0f;

    // Sun and timezone
    data.sunrise            = doc["sys"]["sunrise"].as<int64_t>();
    data.sunset             = doc["sys"]["sunset"].as<int64_t>();
    data.timezone           = doc["timezone"].as<int>();

    // Update central data storage
    itsDataHandler->setOwmWeatherdata(data);

    // TESTING BEGIN -------------------------------
    // Print weather data for debugging
    Serial.println(F("----- OpenWeatherMap Data -----"));

    Serial.println("Main: " + data.main);
    Serial.println("Description: " + data.description);
    Serial.println("Icon: " + data.icon);

    Serial.println("Temperature: " + String(data.temperatureOutdoor, 1) + " °C");
    Serial.println("Feels like: " + String(data.tempOutdoorFeelsLike, 1) + " °C");
    Serial.println("Temperature min: " + String(data.tempOutdoorMin, 1) + " °C");
    Serial.println("Temperature max: " + String(data.tempOutdoorMax, 1) + " °C");

    Serial.println("Pressure: " + String(data.pressureOutdoor, 1) + " hPa");
    Serial.println("Humidity: " + String(data.humidityOutdoor, 1) + " %");
    Serial.println("Visibility: " + String(data.visibility) + " m");

    Serial.println("Wind speed: " + String(data.windSpeed, 1) + " m/s");
    Serial.println("Wind direction: " + String(data.windDir, 0) + " °");
    Serial.println("Wind gust: " + String(data.windGust, 1) + " m/s");

    Serial.println("Cloud cover: " + String(data.cloudCover) + " %");
    Serial.println("Rainfall: " + String(data.rainFall, 2) + " mm/h");
    Serial.println("Snowfall: " + String(data.snowFall, 2) + " mm/h");

    Serial.println("Sunrise: " + String(data.sunrise));
    Serial.println("Sunset: " + String(data.sunset));
    Serial.println("Timezone: " + String(data.timezone) + " s");

    Serial.println(F("-------------------------------"));

    // TESTING END -------------------------------

    return true;
}

bool WiFiHandler::decodeForecast(WiFiClient &json)
{
    Serial.println("Decoding Forecast data");

    JsonDocument filter;

    filter["list"][0]["dt"] = true;

    filter["list"][0]["weather"][0]["main"] = true;
    filter["list"][0]["weather"][0]["description"] = true;
    filter["list"][0]["weather"][0]["icon"] = true;

    filter["list"][0]["main"]["temp"] = true;
    filter["list"][0]["main"]["feels_like"] = true;
    filter["list"][0]["main"]["temp_min"] = true;
    filter["list"][0]["main"]["temp_max"] = true;
    filter["list"][0]["main"]["pressure"] = true;
    filter["list"][0]["main"]["humidity"] = true;

    filter["list"][0]["visibility"] = true;

    filter["list"][0]["wind"]["speed"] = true;
    filter["list"][0]["wind"]["deg"] = true;
    filter["list"][0]["wind"]["gust"] = true;

    filter["list"][0]["clouds"]["all"] = true;

    filter["list"][0]["rain"]["3h"] = true;
    filter["list"][0]["snow"]["3h"] = true;
    filter["list"][0]["pop"] = true;

    // allocate the JsonDocument
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, json, DeserializationOption::Filter(filter));

    if (error)
    {
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.c_str());
        return false;
    }

    JsonArrayConst list = doc["list"].as<JsonArrayConst>();

    if (list.isNull() || list.size() == 0)
    {
        Serial.println("Invalid forecast data");
        return false;
    }

    static OwmForecastData data[OWM_FORECAST_COUNT]{};

    size_t count = 0;

    for (JsonObjectConst item : list)
    {
        if (count >= OWM_FORECAST_COUNT)
            break;

        if (!item["dt"].is<int64_t>() ||
            !item["main"]["temp"].is<float>())
        {
            Serial.println("Invalid forecast entry");
            return false;
        }

        OwmForecastData& forecast = data[count];

        // Weather conditions
        forecast.main        = item["weather"][0]["main"] | "";
        forecast.description = item["weather"][0]["description"] | "";
        forecast.icon        = item["weather"][0]["icon"] | "";

        // Temperature
        forecast.temperatureOutdoor = item["main"]["temp"].as<float>();
        forecast.tempOutdoorFeelsLike = item["main"]["feels_like"].as<float>();
        forecast.tempOutdoorMin = item["main"]["temp_min"].as<float>();
        forecast.tempOutdoorMax = item["main"]["temp_max"].as<float>();

        // Pressure and humidity
        forecast.pressureOutdoor = item["main"]["pressure"].as<float>();
        forecast.humidityOutdoor = item["main"]["humidity"].as<float>();

        // Visibility
        forecast.visibility = item["visibility"].as<int>();

        // Wind
        forecast.windSpeed = item["wind"]["speed"].as<float>();
        forecast.windDir   = item["wind"]["deg"].as<float>();
        forecast.windGust  = item["wind"]["gust"] | 0.0f;

        // Clouds
        forecast.cloudCover = item["clouds"]["all"].as<int>();

        // Precipitation
        forecast.rainFall = item["rain"]["3h"] | 0.0f;
        forecast.snowFall = item["snow"]["3h"] | 0.0f;

        forecast.precipitationProbability =
            (item["pop"] | 0.0f) * 100.0f;

        count++;
    }

    if (count == 0)
        return false;

    // Update central data storage
    itsDataHandler->setOwmForecastData(data, count);

    Serial.println("Forecast data successfully updated");
    Serial.println("Forecast entries: " + String(count));

    // TESTING BEGIN -------------------------------
    // Print weather data for debugging
    for (size_t i = 0; i < count; i++)
    {
        const OwmForecastData& forecast = data[i];

        Serial.println();
        Serial.println("----- Forecast " + String(i) + " -----");

        Serial.println("Main: " + forecast.main);
        Serial.println("Description: " + forecast.description);
        Serial.println("Icon: " + forecast.icon);

        Serial.println("Temperature: " + String(forecast.temperatureOutdoor));
        Serial.println("Feels like: " + String(forecast.tempOutdoorFeelsLike));
        Serial.println("Temperature min: " + String(forecast.tempOutdoorMin));
        Serial.println("Temperature max: " + String(forecast.tempOutdoorMax));

        Serial.println("Pressure: " + String(forecast.pressureOutdoor));
        Serial.println("Humidity: " + String(forecast.humidityOutdoor));
        Serial.println("Visibility: " + String(forecast.visibility));

        Serial.println("Wind speed: " + String(forecast.windSpeed));
        Serial.println("Wind direction: " + String(forecast.windDir));
        Serial.println("Wind gust: " + String(forecast.windGust));

        Serial.println("Cloud cover: " + String(forecast.cloudCover));
        Serial.println("Rainfall: " + String(forecast.rainFall));
        Serial.println("Snowfall: " + String(forecast.snowFall));

        Serial.println("Precipitation probability: " +
                    String(forecast.precipitationProbability) + " %");
    }
    // TESTING END -------------------------------

    return true;
}





//     //     if (StartWiFi() == WL_CONNECTED && SetupTime() == true)
//     //     {
//     //         // bool WakeUp = false;
//     //         // if (WakeupHour > SleepHour)
//     //         //     WakeUp = (CurrentHour >= WakeupHour || CurrentHour <= SleepHour);
//     //         // else
//     //         //     WakeUp = (CurrentHour >= WakeupHour && CurrentHour <= SleepHour);
//     //         // if (WakeUp)
//     //         // {
//     //             byte Attempts = 1;
//     //             bool RxWeather = false;
//     //             bool RxForecast = false;
//     //             WiFiClient client; // wifi client object
//     //             while ((RxWeather == false || RxForecast == false) && Attempts <= 2)
//     //             { // Try up-to 2 time for Weather and Forecast data
//     //                 if (RxWeather == false)
//     //                     RxWeather = obtainWeatherData(client, "weather");
//     //                 if (RxForecast == false)
//     //                     RxForecast = obtainWeatherData(client, "forecast");
//     //                 Attempts++;
//     //             }
//     //             Serial.println("Received all weather data...");
//     //             if (RxWeather && RxForecast)
//     //             {                       // Only if received both Weather or Forecast proceed
//     //                 StopWiFi();         // Reduces power consumption
//     //                 epd_poweron();      // Switch on EPD display
//     //                 epd_clear();        // Clear the screen
//     //                 getInternalData();  // Read the Temperature/Humidity sensor
//     //                 DisplayWeather();   // Display the weather data
//     //                 edp_update();       // Update the display to show the information
//     //                 epd_poweroff_all(); // Switch off all power to EPD
//     //             }
//     //         // }
//     //     }



// bool DecodeWeather(WiFiClient &json, String Type)
// {
//     Serial.print(F("\nCreating object...and "));
//     DynamicJsonDocument doc(64 * 1024);                      // allocate the JsonDocument
//     DeserializationError error = deserializeJson(doc, json); // Deserialize the JSON document
//     if (error)
//     { // Test if parsing succeeds.
//         Serial.print(F("deserializeJson() failed: "));
//         Serial.println(error.c_str());
//         return false;
//     }
//     // convert it to a JsonObject
//     JsonObject root = doc.as<JsonObject>();
//     // Serial.println(" Decoding " + Type + " data");
//     if (Type == "weather")
//     {
//         // All Serial.println statements are for diagnostic purposes and some are not required, remove if not needed with //
//         //WxConditions[0].lon         = root["coord"]["lon"].as<float>();              Serial.println(" Lon: " + String(WxConditions[0].lon));
//         //WxConditions[0].lat         = root["coord"]["lat"].as<float>();              Serial.println(" Lat: " + String(WxConditions[0].lat));
//         WxConditions[0].Main0 = root["weather"][0]["main"].as<const char *>();
//         // Serial.println("Main: " + String(WxConditions[0].Main0));
//         WxConditions[0].Forecast0 = root["weather"][0]["description"].as<const char *>();
//         // Serial.println("For0: " + String(WxConditions[0].Forecast0));
//         //WxConditions[0].Forecast1   = root["weather"][1]["description"].as<char*>(); Serial.println("For1: " + String(WxConditions[0].Forecast1));
//         //WxConditions[0].Forecast2   = root["weather"][2]["description"].as<char*>(); Serial.println("For2: " + String(WxConditions[0].Forecast2));
//         WxConditions[0].Icon = root["weather"][0]["icon"].as<const char *>();
//         // Serial.println("Icon: " + String(WxConditions[0].Icon));
//         WxConditions[0].TemperatureOutdoor = root["main"]["temp"].as<float>();
//         // Serial.println("Temp: " + String(WxConditions[0].TemperatureOutdoor));
//         WxConditions[0].Pressure = root["main"]["pressure"].as<float>();
//         // Serial.println("Pres: " + String(WxConditions[0].Pressure));
//         WxConditions[0].HumidityOutdoor = root["main"]["humidity"].as<float>();
//         // Serial.println("Humi: " + String(WxConditions[0].HumidityOutdoor));
//         WxConditions[0].Low = root["main"]["temp_min"].as<float>();
//         // Serial.println("TLow: " + String(WxConditions[0].Low));
//         WxConditions[0].High = root["main"]["temp_max"].as<float>();
//         // Serial.println("THig: " + String(WxConditions[0].High));
//         WxConditions[0].Windspeed = root["wind"]["speed"].as<float>();
//         // Serial.println("WSpd: " + String(WxConditions[0].Windspeed));
//         WxConditions[0].Winddir = root["wind"]["deg"].as<float>();
//         // Serial.println("WDir: " + String(WxConditions[0].Winddir));
//         WxConditions[0].Cloudcover = root["clouds"]["all"].as<int>();
//         // Serial.println("CCov: " + String(WxConditions[0].Cloudcover)); // in % of cloud cover
//         WxConditions[0].Visibility = root["visibility"].as<int>();
//         // Serial.println("Visi: " + String(WxConditions[0].Visibility)); // in metres
//         WxConditions[0].Rainfall = root["rain"]["1h"].as<float>();
//         // Serial.println("Rain: " + String(WxConditions[0].Rainfall));
//         WxConditions[0].Snowfall = root["snow"]["1h"].as<float>();
//         // Serial.println("Snow: " + String(WxConditions[0].Snowfall));
//         //WxConditions[0].Country     = root["sys"]["country"].as<char*>();            Serial.println("Ctry: " + String(WxConditions[0].Country));
//         WxConditions[0].Sunrise = root["sys"]["sunrise"].as<int>();
//         // Serial.println("SRis: " + String(WxConditions[0].Sunrise));
//         WxConditions[0].Sunset = root["sys"]["sunset"].as<int>();
//         // Serial.println("SSet: " + String(WxConditions[0].Sunset));
//         WxConditions[0].Timezone = root["timezone"].as<int>();
//         // Serial.println("TZon: " + String(WxConditions[0].Timezone));
//     }
//     if (Type == "forecast")
//     {
//         //Serial.println(json);
//         Serial.print(F("\nReceiving Forecast period - ")); //------------------------------------------------
//         JsonArray list = root["list"];
//         for (byte r = 0; r < max_readings; r++)
//         {
//             // Serial.println("\nPeriod-" + String(r) + "--------------");
//             WxForecast[r].Dt = list[r]["dt"].as<int>();
//             WxForecast[r].TemperatureOutdoor = list[r]["main"]["temp"].as<float>();
//             // Serial.println("Temp: " + String(WxForecast[r].TemperatureOutdoor));
//             WxForecast[r].Low = list[r]["main"]["temp_min"].as<float>();
//             // Serial.println("TLow: " + String(WxForecast[r].Low));
//             WxForecast[r].High = list[r]["main"]["temp_max"].as<float>();
//             // Serial.println("THig: " + String(WxForecast[r].High));
//             WxForecast[r].Pressure = list[r]["main"]["pressure"].as<float>();
//             // Serial.println("Pres: " + String(WxForecast[r].Pressure));
//             WxForecast[r].HumidityOutdoor = list[r]["main"]["humidity"].as<float>();
//             // Serial.println("Humi: " + String(WxForecast[r].HumidityOutdoor));
//             //WxForecast[r].Forecast0         = list[r]["weather"][0]["main"].as<char*>();        Serial.println("For0: " + String(WxForecast[r].Forecast0));
//             //WxForecast[r].Forecast1         = list[r]["weather"][1]["main"].as<char*>();        Serial.println("For1: " + String(WxForecast[r].Forecast1));
//             //WxForecast[r].Forecast2         = list[r]["weather"][2]["main"].as<char*>();        Serial.println("For2: " + String(WxForecast[r].Forecast2));
//             WxForecast[r].Icon = list[r]["weather"][0]["icon"].as<const char *>();
//             // Serial.println("Icon: " + String(WxForecast[r].Icon));
//             //WxForecast[r].Description       = list[r]["weather"][0]["description"].as<char*>(); Serial.println("Desc: " + String(WxForecast[r].Description));
//             //WxForecast[r].Cloudcover        = list[r]["clouds"]["all"].as<int>();               Serial.println("CCov: " + String(WxForecast[r].Cloudcover)); // in % of cloud cover
//             //WxForecast[r].Windspeed         = list[r]["wind"]["speed"].as<float>();             Serial.println("WSpd: " + String(WxForecast[r].Windspeed));
//             //WxForecast[r].Winddir           = list[r]["wind"]["deg"].as<float>();               Serial.println("WDir: " + String(WxForecast[r].Winddir));
//             WxForecast[r].Rainfall = list[r]["rain"]["3h"].as<float>();
//             // Serial.println("Rain: " + String(WxForecast[r].Rainfall));
//             WxForecast[r].Snowfall = list[r]["snow"]["3h"].as<float>();
//             // Serial.println("Snow: " + String(WxForecast[r].Snowfall));
//             WxForecast[r].Period = list[r]["dt_txt"].as<const char *>();
//             // Serial.println("Peri: " + String(WxForecast[r].Period));
//         }
//         //------------------------------------------
//         float pressure_trend = WxForecast[0].Pressure - WxForecast[2].Pressure; // Measure pressure slope between ~now and later
//         pressure_trend = ((int)(pressure_trend * 10)) / 10.0;                   // Remove any small variations less than 0.1
//         WxConditions[0].Trend = "=";
//         if (pressure_trend > 0)
//             WxConditions[0].Trend = "+";
//         if (pressure_trend < 0)
//             WxConditions[0].Trend = "-";
//         if (pressure_trend == 0)
//             WxConditions[0].Trend = "0";

//         if (Units == "I")
//             Convert_Readings_to_Imperial();
//     }
//     return true;
// }

// bool obtainWeatherData(WiFiClient &client, const String &RequestType)
// {
//     const String units = (Units == "M" ? "metric" : "imperial");
//     client.stop(); // close connection before sending a new request
//     HTTPClient http;

//     String uri = "http://api.openweathermap.org/data/2.5/" + RequestType + "?q=" + City + "," + Country + "&APPID=" + apikey + "&mode=json&units=" + units + "&lang=" + Language;
    
//     // Serial.print(uri);
    
//     //String uri = "http://api.openweathermap.org/data/2.5/weather?q=Wil,CH&APPID=" + apikey + "&units=metric" + "&lang=" + Language;

//     if (RequestType != "weather")
//     {
//         uri += "&cnt=" + String(max_readings);
//     }
//     http.begin(client, server, 80, uri); //http.begin(uri,test_root_ca); //HTTPS example connection
//     int httpCode = http.GET();

//     Serial.printf("HTTP Code: %s", http.errorToString(httpCode).c_str());

//     if (httpCode == HTTP_CODE_OK)
//     {
//         if (!DecodeWeather(http.getStream(), RequestType))
//             return false;
//         client.stop();
//         http.end();
//         return true;
//     }
//     else
//     {
//         Serial.printf("connection failed, error: %s", http.errorToString(httpCode).c_str());
//         client.stop();
//         http.end();
//         return false;
//     }
//     http.end();
//     return true;
// }