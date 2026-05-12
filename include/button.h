/**
 * @file  button.h
 * @brief ECAL driver for a digital push-button with software debouncing.
 *
 * Designed for use inside a FreeRTOS task that polls update() every tick.
 * wasPressed() returns true exactly once per debounced press event and
 * resets automatically — safe to call from a single polling task.
 *
 * No printf calls inside the driver; logging is the caller's responsibility.
 *
 * Layer: ECAL
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

class Button
{
public:
    /**
     * @param pin        Arduino digital pin.
     * @param activeLow  true  → INPUT_PULLUP, pressed = LOW.
     *                   false → INPUT,        pressed = HIGH.
     * @param debounceMs Minimum stable hold-time in ms before event fires.
     */
    Button(uint8_t pin, bool activeLow = true, uint16_t debounceMs = 50);

    void init();        ///< Configure GPIO (call before scheduler starts).
    void update();      ///< Poll GPIO + advance debounce timer (call each task tick).
    bool wasPressed();  ///< Single-shot: true once per confirmed press.
    bool isPressed() const;

private:
    uint8_t  _pin;
    bool     _activeLow;
    uint16_t _debounceMs;
    bool     _rawPrev;
    bool     _stableState;
    bool     _pressEvent;
    uint32_t _lastChangeMs;
};
