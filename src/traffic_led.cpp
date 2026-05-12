/**
 * @file  traffic_led.cpp
 * @brief ECAL single traffic-light LED driver implementation.
 *
 * Layer: ECAL
 */
#include "traffic_led.h"
#include <Arduino.h>

TrafficLed::TrafficLed(uint8_t pin) : _pin(pin), _state(false) {}

void TrafficLed::init()
{
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
    _state = false;
}

void TrafficLed::on()
{
    _state = true;
    digitalWrite(_pin, HIGH);
}

void TrafficLed::off()
{
    _state = false;
    digitalWrite(_pin, LOW);
}

bool TrafficLed::isOn() const { return _state; }
