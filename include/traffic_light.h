/**
 * @file  traffic_light.h
 * @brief ECAL driver for a complete 3-colour traffic light (Red/Yellow/Green).
 *
 * Owns three TrafficLed instances and guarantees that only one colour is
 * illuminated at a time. The FSM (SRV layer) calls setColor() with a
 * LightColor enum value; the driver translates that to the correct GPIO state.
 *
 * Layer: ECAL
 */
#pragma once

#include "traffic_led.h"

/* Colour values used by the FSM state table. */
enum LightColor : uint8_t
{
    LIGHT_OFF    = 0,
    LIGHT_RED    = 1,
    LIGHT_YELLOW = 2,
    LIGHT_GREEN  = 3
};

class TrafficLight
{
public:
    /**
     * @param greenPin   Pin wired to the green LED.
     * @param yellowPin  Pin wired to the yellow LED.
     * @param redPin     Pin wired to the red LED.
     */
    TrafficLight(uint8_t greenPin, uint8_t yellowPin, uint8_t redPin);

    void        init();                       ///< Initialise all three LEDs (off).
    void        setColor(LightColor color);   ///< Illuminate exactly one colour.
    LightColor  getColor() const;             ///< Query current active colour.
    const char* getColorName() const;         ///< Human-readable colour name.

private:
    TrafficLed  _green;
    TrafficLed  _yellow;
    TrafficLed  _red;
    LightColor  _active;
};
