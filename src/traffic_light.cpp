/**
 * @file  traffic_light.cpp
 * @brief ECAL 3-colour traffic light driver implementation.
 *
 * Layer: ECAL
 */
#include "traffic_light.h"

TrafficLight::TrafficLight(uint8_t greenPin, uint8_t yellowPin, uint8_t redPin)
    : _green(greenPin), _yellow(yellowPin), _red(redPin), _active(LIGHT_OFF)
{}

void TrafficLight::init()
{
    _green.init();
    _yellow.init();
    _red.init();
    _active = LIGHT_OFF;
}

void TrafficLight::setColor(LightColor color)
{
    /* Always extinguish all three before illuminating the target.
     * This ensures no two LEDs are ever on simultaneously.        */
    _green.off();
    _yellow.off();
    _red.off();

    switch (color)
    {
        case LIGHT_GREEN:  _green.on();  break;
        case LIGHT_YELLOW: _yellow.on(); break;
        case LIGHT_RED:    _red.on();    break;
        case LIGHT_OFF:    /* all already off */ break;
    }

    _active = color;
}

LightColor TrafficLight::getColor() const { return _active; }

const char* TrafficLight::getColorName() const
{
    switch (_active)
    {
        case LIGHT_GREEN:  return "GREEN";
        case LIGHT_YELLOW: return "YELLOW";
        case LIGHT_RED:    return "RED";
        default:           return "OFF";
    }
}
