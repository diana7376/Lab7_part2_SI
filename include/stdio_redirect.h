/**
 * @file  stdio_redirect.h
 * @brief MCAL — Redirects stdout/stderr/stdin to HardwareSerial so that
 *        printf() / scanf() work transparently on AVR targets.
 *
 * Call stdio_init(baud) once from setup(), before vTaskStartScheduler().
 * After that, use safe_printf() (defined in main.cpp) from FreeRTOS tasks
 * to avoid concurrent access to HardwareSerial.
 *
 * Layer: MCAL
 */
#pragma once

#include <stdint.h>

void stdio_init(uint32_t baud);
