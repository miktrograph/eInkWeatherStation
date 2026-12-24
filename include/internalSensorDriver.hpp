#ifndef INTERNALSENSORDRIVER_HPP
#define INTERNALSENSORDRIVER_HPP

#include "Arduino.h"

class TwoWire;
class SensirionI2cSht4x;
class BME280;
class SensirionI2CSgp40;

struct shtData
{
    float temperature;
    float humidity;
};

struct bmeData
{
    float temperature;
    float pressure;
    float humidity;
};


class InternalSensorDriver
{
public:
    bool init();
    bool measureSht4x(shtData &result);
    bool measureSgp40(uint16_t &returnValue, float rhValue = 50.0f, float tempValue = 25.0f);
    bool measureBme280(bmeData &data);

private:
    static TwoWire *i2cSensorBus;
    SensirionI2cSht4x *sht4x;
    BME280 *bme280;
    SensirionI2CSgp40 *sgp40;

    bool bme280Ready = false;
    uint16_t shtError;
    uint16_t sgpError;
};

#endif // INTERNALSENSORDRIVER_HPP