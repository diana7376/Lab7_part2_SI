/**
 * @file  stdio_redirect.cpp
 * @brief MCAL — AVR stdio-to-Serial bridge implementation.
 *
 * Layer: MCAL
 */
#include "stdio_redirect.h"
#include <Arduino.h>
#include <stdio.h>

static int _uart_putchar(char c, FILE *stream)
{
    (void)stream;
    Serial.write(static_cast<uint8_t>(c));
    return 0;
}

static int _uart_getchar(FILE *stream)
{
    (void)stream;
    while (!Serial.available()) {}
    return Serial.read();
}

static FILE _uart_stream;

void stdio_init(uint32_t baud)
{
    Serial.begin(baud);
    fdev_setup_stream(&_uart_stream,
                      _uart_putchar,
                      _uart_getchar,
                      _FDEV_SETUP_RW);
    stdout = &_uart_stream;
    stdin  = &_uart_stream;
    stderr = &_uart_stream;
}
