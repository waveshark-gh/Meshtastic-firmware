#pragma once

#include "configuration.h"

#if !MESHTASTIC_EXCLUDE_I2C && defined(HAS_MCP342X) && __has_include(<MCP342x.h>)

#include "VoltageSensor.h"

#include <MCP342x.h>

class MCP342xSensor : public VoltageSensor
{
  public:
    bool begin();

    bool isInitialized() const { return initialized; }

    // Battery voltage is the voltage source exposed through VoltageSensor
    uint16_t getBusVoltageMv() override;

    bool getBatteryVoltageMv(uint16_t &voltageMv);
    bool getSolarVoltageMv(uint16_t &voltageMv);

  private:
    bool readVoltageMv(uint8_t channel, float multiplier, uint16_t &voltageMv);

    MCP342x adc{MCP342X_ADDR};
    bool initialized = false;
};

extern MCP342xSensor mcp342xSensor;

#endif
