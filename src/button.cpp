/**
 * @file  button.cpp
 * @brief ECAL button driver implementation (debounce, edge detection).
 *
 * Layer: ECAL
 */
#include "button.h"
#include <Arduino.h>

Button::Button(uint8_t pin, bool activeLow, uint16_t debounceMs)
    : _pin(pin), _activeLow(activeLow), _debounceMs(debounceMs),
      _rawPrev(false), _stableState(false), _pressEvent(false),
      _lastChangeMs(0)
{}

void Button::init()
{
    pinMode(_pin, _activeLow ? INPUT_PULLUP : INPUT);
    bool rawBoot  = (digitalRead(_pin) == HIGH);
    _rawPrev      = rawBoot;
    _stableState  = _activeLow ? !rawBoot : rawBoot;
    _lastChangeMs = millis();
}

void Button::update()
{
    bool rawNow   = (digitalRead(_pin) == HIGH);

    if (rawNow != _rawPrev)
    {
        _lastChangeMs = millis();
        _rawPrev      = rawNow;
    }

    if ((millis() - _lastChangeMs) >= _debounceMs)
    {
        bool logicalNow = _activeLow ? !rawNow : rawNow;
        if (logicalNow && !_stableState)
            _pressEvent = true;
        _stableState = logicalNow;
    }
}

bool Button::wasPressed()
{
    bool ev     = _pressEvent;
    _pressEvent = false;
    return ev;
}

bool Button::isPressed() const { return _stableState; }
