#include "internalSensorDriver.hpp"

#include "BME280.h"
#include "driver/i2c.h"
#include "SensirionI2cSht4x.h"
#include "SensirionI2CSgp40.h"

TwoWire* InternalSensorDriver::i2cSensorBus = nullptr;
static SensirionI2cSht4x sht4x_sensor;
static BME280 bme280_sensor;
static SensirionI2CSgp40 sgp40_sensor;

// required for bme280 opperation
static uint8_t bme280Register = 0;
static bool bme280RegisterPending = false;
static bool bme280I2cError = false;

// ElektorLabs I2C write callback
void i2cWrite(uint8_t address,
              uint8_t *data,
              uint8_t size,
              uint8_t repeated_start)
{
    if (data == nullptr || size == 0) {
        bme280I2cError = true;
        return;
    }

    if (repeated_start) {
        // Register selection before a read.
        // Save it for i2cRead().
        if (size != 1) {
            bme280I2cError = true;
            return;
        }

        bme280Register = data[0];
        bme280RegisterPending = true;
        return;
    }

    bme280RegisterPending = false;

    Wire.beginTransmission(address);

    if (Wire.write(data, size) != size) {
        bme280I2cError = true;
    }

    uint8_t status = Wire.endTransmission(true);

    if (status != 0) {
        bme280I2cError = true;
        Serial.printf(
            "BME280 write error: %u\n", status
        );
    }
}

// ElektorLabs I2C read callback
void i2cRead(uint8_t address,
             uint8_t *data,
             uint8_t size)
{
    if (!bme280RegisterPending ||
        data == nullptr || size == 0) {
        bme280I2cError = true;
        return;
    }

    bme280RegisterPending = false;

    // Select the register.
    Wire.beginTransmission(address);
    Wire.write(bme280Register);

    uint8_t status = Wire.endTransmission(false);

    if (status != 0) {
        bme280I2cError = true;
        memset(data, 0, size);
        return;
    }

    // Read from the selected register.
    uint8_t received =
        Wire.requestFrom(address, size, static_cast<uint8_t>(true));

    if (received != size) {
        bme280I2cError = true;
    }

    for (uint8_t i = 0; i < size; i++) {
        if (Wire.available()) {
            data[i] = Wire.read();
        } else {
            data[i] = 0;
            bme280I2cError = true;
        }
    }

    Serial.printf(
        "[BME280] reg=0x%02X first=0x%02X\n",
        bme280Register,
        data[0]
    );
}

// SPI unused, but required by the library.
void spiWrite(uint8_t *data, uint8_t size)
{
    (void)data;
    (void)size;
}

void spiRead(uint8_t *data, uint8_t size)
{
    (void)data;
    (void)size;
}

void testBME280()
{
    Serial.println("\n--- BME280 Diagnostic ---");

    for (uint8_t addr : {0x76, 0x77}) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission();

        Serial.printf("Address 0x%02X: ", addr);

        if (err != 0) {
            Serial.printf("No response (error %u)\n", err);
            continue;
        }

        Serial.println("Device detected");

        // Read chip ID register 0xD0
        Wire.beginTransmission(addr);
        Wire.write(0xD0);

        err = Wire.endTransmission(false);

        if (err != 0) {
            Serial.printf("Register write failed: %u\n", err);
            continue;
        }

        uint8_t count = Wire.requestFrom(addr, (uint8_t)1);

        if (count == 1 && Wire.available()) {
            uint8_t id = Wire.read();

            Serial.printf("Chip ID: 0x%02X\n", id);

            if (id == 0x60) {
                Serial.println("BME280 confirmed!");
            } else if (id == 0x58) {
                Serial.println("BMP280 detected, not BME280");
            } else {
                Serial.println("Unexpected chip ID");
            }
        } else {
            Serial.println("Chip ID read failed");
        }
    }
}

void testBME280Registers()
{
    const uint8_t addr = 0x76;

    const uint8_t registers[] = {
        0xD0, // Chip ID
        0xF3, // Status
        0xF4, // Control measurement
        0xF5, // Configuration
        0x88, // Calibration
        0x89  // Calibration
    };

    Serial.println("\nBME280 Register Diagnostic");

    for (uint8_t reg : registers) {
        for (int mode = 0; mode < 2; mode++) {
            Wire.beginTransmission(addr);
            Wire.write(reg);

            // Mode 0: repeated START
            // Mode 1: STOP followed by START
            uint8_t status =
                Wire.endTransmission(mode == 1);

            uint8_t count = 0;
            uint8_t value = 0xFF;

            if (status == 0) {
                count = Wire.requestFrom(addr, static_cast<uint8_t>(1), static_cast<uint8_t>(true));

                if (count == 1 && Wire.available()) {
                    value = Wire.read();
                }
            }

            Serial.printf(
                "Reg 0x%02X | %s | "
                "status=%u count=%u value=0x%02X\n",
                reg,
                mode == 0 ? "Repeated START" : "STOP",
                status,
                count,
                value
            );
        }
    }
}

bool InternalSensorDriver::init()
{
    Serial.println("InternalSensorDriver init");

    i2cSensorBus = &Wire;
    if (!i2cSensorBus->begin(45, 48, 100000))
    {
        return false;
    }
    delay(130);

    sht4x = &sht4x_sensor;
    bme280 = &bme280_sensor;
    sgp40 = &sgp40_sensor;

    Serial.println("Biddy Blase");

    sht4x->begin(*i2cSensorBus, SHT45_I2C_ADDR_44);
    Serial.println("1");
    uint8_t result = bme280->begin(BME280_I2C_ADDRESS1);
    Serial.println("2");
    sgp40->begin(*i2cSensorBus);

    Serial.println("Scrib Doone");

    if (result == 0 && !bme280I2cError) 
    {
        Serial.println("BME280 initialized successfully!");

        bme280I2cError = false;

        bme280->writeConfigRegister(
            BME280_STANDBY_1000_MS,
            BME280_FILTER_COEFF_4,
            0
        );

        bme280->writeControlRegisters(
            BME280_OVERSAMPLING_1X,
            BME280_OVERSAMPLING_1X,
            BME280_OVERSAMPLING_1X,
            BME280_MODE_NORMAL
        );

        bme280Ready = !bme280I2cError;

        if (!bme280Ready) 
        {
            Serial.println("BME280 configuration failed!");
        }
    } 
    else 
    {
        Serial.printf("BME280 initialization failed: %u\n", result);
    }

    return true;
}

bool InternalSensorDriver::measureSht4x(shtData &result)
{
    float temperature;
    float humidity;

    shtError = sht4x->measureHighPrecision(temperature, humidity);

    if (shtError != 0) 
    {
        Serial.print("Error trying to measure SHT45");
        return false;
    }
    else
    {
        result.temperature = temperature;
        result.humidity = humidity;
        return true;
    }
}

bool InternalSensorDriver::measureSgp40(uint16_t &returnValue, float rhValue, float tempValue)
{
    uint16_t rh = (uint16_t)(rhValue * 65535.0f / 100.0f);
    uint16_t temp = (uint16_t)((tempValue + 45.0) * 65535.0f / 175.0f);

    Serial.println("setting values: ");
    Serial.println(rh);
    Serial.println(temp);

    sgpError = sgp40->measureRawSignal(rh, temp, returnValue);

    if (sgpError) 
    {
        Serial.print("Error trying to measure SGP40");
        return false;
    } 
    else 
    {
        return true;
    }

}

bool InternalSensorDriver::measureBme280(bmeData &data)
{
    if (bme280Ready) 
    {
        bme280I2cError = false;

        bme280->read();

        if (bme280I2cError) 
        {
            Serial.println("BME280 I2C read failed");
            return false;
        } 
        else 
        {
            data.temperature = bme280->temperature() / 100.0f;
            data.pressure = bme280->pressure() / 100.0f;
            data.humidity = bme280->humidity() / 1024.0f;
            return true;
        }
    }
    else
    {
        return false;
    }
}
