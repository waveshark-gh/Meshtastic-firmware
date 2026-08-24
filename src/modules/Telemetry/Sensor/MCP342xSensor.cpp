#include "MCP342xSensor.h"

#if !MESHTASTIC_EXCLUDE_I2C && defined(HAS_MCP342X) && __has_include(<MCP342x.h>)

#include <Wire.h>
#include <math.h>

static constexpr unsigned long MCP342X_READ_TIMEOUT_US = 1000000;
static constexpr float MCP342X_16BIT_GAIN1_MV_PER_COUNT = 0.0625f;

MCP342xSensor mcp342xSensor;

static bool probeMCP342xConfig(uint8_t config)
{
    LOG_DEBUG("[probeMCP342xConfig()]");

    Wire.beginTransmission(MCP342X_ADDR);
    Wire.write(config);

    if (Wire.endTransmission() != 0)
    {
        // A failure here is not necessarily an error since this is only used by WaveShark Radio (waveshark-radio) devices
        // right now and the Communicator won't have an MCP342X
        LOG_INFO("[probeMCP342xConfig()] Call to Wire.endTransmission() failed");
        return false;
    }

    // 12-, 14-, and 16-bit modes return two data bytes followed by
    // the configuration byte.
    if (Wire.requestFrom((uint8_t)MCP342X_ADDR, (uint8_t)3) != 3) return false;

    Wire.read();
    Wire.read();
    uint8_t returnedConfig = Wire.read();

    LOG_DEBUG("[probeMCP342xConfig()] Done calling Wire.read()");

    // RDY (bit 7) can change independently of the configuration.
    return (returnedConfig & 0x7F) == (config & 0x7F);
}

bool MCP342xSensor::begin()
{
    LOG_DEBUG("[MCP342xSensor::begin()]");

    // The MCP342x has no device ID register, so identify it behaviorally by writing two substantially different configurations and reading them back
    static constexpr uint8_t config1 = 0x10; // CH1, continuous, 12-bit, gain 1
    static constexpr uint8_t config2 = 0x3B; // CH2, continuous, 16-bit, gain 8

    if (!probeMCP342xConfig(config1) || !probeMCP342xConfig(config2)) {
        LOG_INFO("[MCP342xSensor::begin()] This is not an MCP342x");
        initialized = false;
        return false;
    }

    LOG_INFO("[MCP342xSensor::begin()] This is an MCP342x");
    initialized = true;
    return true;
}

uint16_t MCP342xSensor::getBusVoltageMv()
{
    LOG_DEBUG("[MCP342xSensor::getBusVoltageMv()]");

    uint16_t voltageMv = 0;
    return getBatteryVoltageMv(voltageMv) ? voltageMv : 0;
}

bool MCP342xSensor::getBatteryVoltageMv(uint16_t &voltageMv)
{
    LOG_DEBUG("[MCP342xSensor::getBatteryVoltageMv()]");

    return readVoltageMv(MCP342X_BATTERY_CHANNEL, MCP342X_BATTERY_MULTIPLIER, voltageMv);
}

bool MCP342xSensor::getSolarVoltageMv(uint16_t &voltageMv)
{
    LOG_DEBUG("[MCP342xSensor::getSolarVoltageMv()]");
    return readVoltageMv(MCP342X_SOLAR_CHANNEL, MCP342X_SOLAR_MULTIPLIER, voltageMv);
}

bool MCP342xSensor::readVoltageMv(uint8_t channel, float multiplier, uint16_t &voltageMv)
{
    LOG_DEBUG("[MCP342xSensor::readVoltageMv()]");

    if (!initialized)
    {
        LOG_ERROR("[MCP342xSensor::readVoltageMv()] Not initialized");
        return false;
    }

    long raw = 0;
    MCP342x::Config status;
    MCP342x::error_t error;

    switch (channel) {
    case 1:
        LOG_DEBUG("[MCP342xSensor::readVoltageMv()] Reading channel 1");
        error = adc.convertAndRead(MCP342x::channel1, MCP342x::oneShot, MCP342x::resolution16, MCP342x::gain1, MCP342X_READ_TIMEOUT_US, raw, status);
        break;

    case 2:
        LOG_DEBUG("[MCP342xSensor::readVoltageMv()] Reading channel 2");
        error = adc.convertAndRead(MCP342x::channel2, MCP342x::oneShot, MCP342x::resolution16, MCP342x::gain1, MCP342X_READ_TIMEOUT_US, raw, status);
        break;

    default:
        LOG_ERROR("[MCP342xSensor::readVoltageMv()] Fell through to unexpected case");
        return false;
    }

    if (error != MCP342x::errorNone || raw < 0)
    {
        LOG_ERROR("[MCP342xSensor::readVoltageMv()] Read failed (1)");
        return false;
    }

    float sourceVoltageMv = raw * MCP342X_16BIT_GAIN1_MV_PER_COUNT * multiplier;

    if (sourceVoltageMv > UINT16_MAX)
    {
        LOG_ERROR("[MCP342xSensor::readVoltageMv()] Read failed (2)");
        return false;
    }

    voltageMv = (uint16_t)lroundf(sourceVoltageMv);
    LOG_DEBUG("[MCP342xSensor::readVoltageMv()] Done [voltageMv: %d]", voltageMv);
    return true;
}

#endif
