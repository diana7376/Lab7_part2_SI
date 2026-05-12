/**
 * @file  traffic_led.h
 * @brief ECAL driver for a single traffic-light LED.
 *
 * Wraps GPIO on/off into a named object. Supports active-HIGH wiring
 * (common cathode to GND, HIGH = illuminated).
 *
 * Layer: ECAL
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

class TrafficLed
{
public:
    explicit TrafficLed(uint8_t pin);

    void init();                ///< Configure pin as OUTPUT, ensure LED is off.
    void on();                  ///< Illuminate the LED.
    void off();                 ///< Extinguish the LED.
    bool isOn() const;          ///< Query current logical state.

private:
    uint8_t _pin;
    bool    _state;
};
