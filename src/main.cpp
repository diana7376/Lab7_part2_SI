/**
 * @file  main.cpp
 * @brief APP layer -- Lab 7 Part 2: Intelligent Traffic Light Moore FSM.
 *
 * Architecture (MCAL / ECAL / SRV / APP):
 *   APP  (this file)        -- FreeRTOS task creation, lifecycle, safe_printf
 *   SRV  traffic_fsm.cpp    -- Moore FSM state table and output logic
 *   ECAL traffic_light.cpp  -- 3-colour traffic-light group driver
 *   ECAL traffic_led.cpp    -- single LED GPIO driver
 *   ECAL button.cpp         -- debounce driver
 *   MCAL stdio_redirect.h   -- printf -> Serial bridge
 *
 * FreeRTOS tasks:
 *   vTaskButton      (prio 2)  -- polls button every 10 ms, gives semaphore on press
 *   vTaskTrafficFSM  (prio 1)  -- Moore FSM loop; blocks on semaphore or vTaskDelay
 *
 * Wiring:
 *   Button (NS request)  --> D2  (INPUT_PULLUP, active-LOW)
 *   EW Green LED         --> D4  via 220 Ohm to GND
 *   EW Yellow LED        --> D5  via 220 Ohm to GND
 *   EW Red LED           --> D6  via 220 Ohm to GND
 *   NS Green LED         --> D7  via 220 Ohm to GND
 *   NS Yellow LED        --> D8  via 220 Ohm to GND
 *   NS Red LED           --> D9  via 220 Ohm to GND
 *
 * Author: FAF-233
 */

#include <Arduino.h>
#include <stdio.h>
#include <stdarg.h>
#include <Arduino_FreeRTOS.h>
#include <semphr.h>

#include "stdio_redirect.h"
#include "button.h"
#include "traffic_led.h"
#include "traffic_light.h"
#include "traffic_fsm.h"

/* ================================================================== */
/*  Pin map                                                            */
/* ================================================================== */

static constexpr uint8_t BTN_PIN       = 2;   ///< NS request button (INPUT_PULLUP)

static constexpr uint8_t EW_GREEN_PIN  = 4;
static constexpr uint8_t EW_YELLOW_PIN = 5;
static constexpr uint8_t EW_RED_PIN    = 6;

static constexpr uint8_t NS_GREEN_PIN  = 7;
static constexpr uint8_t NS_YELLOW_PIN = 8;
static constexpr uint8_t NS_RED_PIN    = 9;

/* ================================================================== */
/*  FreeRTOS task parameters                                          */
/* ================================================================== */

static constexpr uint16_t STACK_BTN = 192;   ///< bytes (AVR StackType_t = uint8_t)
static constexpr uint16_t STACK_FSM = 512;   ///< bytes -- vprintf on AVR needs ~200+ bytes alone

static constexpr UBaseType_t PRIO_BTN = 2;   ///< Higher: keeps button responsive
static constexpr UBaseType_t PRIO_FSM = 1;

static constexpr TickType_t BTN_TICK_MS = 10; ///< Button poll interval

/* ================================================================== */
/*  Shared FreeRTOS handles                                           */
/* ================================================================== */

static SemaphoreHandle_t xNsRequestSem = nullptr; ///< Signal: NS button was pressed
static SemaphoreHandle_t xPrintMutex   = nullptr; ///< Guard concurrent printf calls

/* ================================================================== */
/*  ECAL / SRV object instantiation                                   */
/* ================================================================== */

static Button       nsButton(BTN_PIN, /*activeLow=*/true, /*debounceMs=*/50);

static TrafficLight ewLight(EW_GREEN_PIN, EW_YELLOW_PIN, EW_RED_PIN);
static TrafficLight nsLight(NS_GREEN_PIN, NS_YELLOW_PIN, NS_RED_PIN);

static TrafficFSM   trafficFSM(ewLight, nsLight);

/* ================================================================== */
/*  safe_printf -- mutex-protected printf for use inside tasks        */
/* ================================================================== */

static void safe_printf(const char* fmt, ...)
{
    if (!xPrintMutex) return;
    if (xSemaphoreTake(xPrintMutex, pdMS_TO_TICKS(50)) == pdTRUE)
    {
        va_list args;
        va_start(args, fmt);
        vprintf(fmt, args);
        va_end(args);
        xSemaphoreGive(xPrintMutex);
    }
}

/* ================================================================== */
/*  Task: vTaskButton                                                  */
/*  Polls button every BTN_TICK_MS. On confirmed press, gives         */
/*  xNsRequestSem to wake the FSM task.                               */
/* ================================================================== */

static void vTaskButton(void* pvParams)
{
    (void)pvParams;

    TickType_t xLastWake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&xLastWake, pdMS_TO_TICKS(BTN_TICK_MS));

        nsButton.update();

        if (nsButton.wasPressed())
        {
            /* Give semaphore; don't block if FSM hasn't consumed yet. */
            xSemaphoreGive(xNsRequestSem);
            safe_printf("[BTN] NS request detected -- semaphore given.\r\n");
        }
    }
}

/* ================================================================== */
/*  Task: vTaskTrafficFSM                                              */
/*  Main FSM loop:                                                     */
/*    1. Apply Moore output for current state.                         */
/*    2. Log the new state via safe_printf.                            */
/*    3. Block: either on semaphore (EW_GREEN) or vTaskDelay (others). */
/*    4. Advance to next state.                                        */
/* ================================================================== */

static void vTaskTrafficFSM(void* pvParams)
{
    (void)pvParams;

    /* Initialise FSM and drive initial outputs (EW=GREEN, NS=RED). */
    trafficFSM.init();

    safe_printf("[FSM] Starting. Initial state: %s | EW:%s NS:%s\r\n",
                trafficFSM.getStateName(),
                ewLight.getColorName(),
                nsLight.getColorName());

    for (;;)
    {
        /* ---- Step 1 & 2: Apply Moore outputs + log ---- */
        trafficFSM.applyOutputs();

        safe_printf("[FSM] State: %-10s | EW: %-6s | NS: %-6s\r\n",
                    trafficFSM.getStateName(),
                    ewLight.getColorName(),
                    nsLight.getColorName());

        /* ---- Step 3: Block until dwell condition satisfied ---- */
        if (trafficFSM.getDwellMs() == 0)
        {
            /* SYS_EW_GREEN: wait indefinitely for NS request button. */
            xSemaphoreTake(xNsRequestSem, portMAX_DELAY);
            safe_printf("[FSM] NS request received -- starting transition.\r\n");
        }
        else
        {
            /* Timed states: EW_YELLOW, NS_GREEN, NS_YELLOW. */
            vTaskDelay(pdMS_TO_TICKS(trafficFSM.getDwellMs()));
        }

        /* ---- Step 4: Advance to next state (linear cycle) ---- */
        trafficFSM.advance();
    }
}

/* ================================================================== */
/*  setup                                                              */
/* ================================================================== */

void setup()
{
    /* MCAL: printf bridge must be first. */
    stdio_init(115200);
    delay(300);

    printf("\r\n");
    printf("============================================\r\n");
    printf("  Lab 7 Part 2 -- Intelligent Traffic Light \r\n");
    printf("  Moore FSM | FAF-233 | Arduino Mega 2560   \r\n");
    printf("============================================\r\n");
    printf("EW: G=D%d Y=D%d R=D%d\r\n", EW_GREEN_PIN, EW_YELLOW_PIN, EW_RED_PIN);
    printf("NS: G=D%d Y=D%d R=D%d  BTN=D%d\r\n",
           NS_GREEN_PIN, NS_YELLOW_PIN, NS_RED_PIN, BTN_PIN);
    printf("--------------------------------------------\r\n");

    /* ECAL: initialise hardware drivers before scheduler. */
    nsButton.init();
    ewLight.init();
    nsLight.init();

    /* Ensure NS is RED on boot (safe state). */
    nsLight.setColor(LIGHT_RED);

    /* FreeRTOS primitives. */
    xNsRequestSem = xSemaphoreCreateBinary();
    xPrintMutex   = xSemaphoreCreateMutex();

    if (!xNsRequestSem || !xPrintMutex)
    {
        printf("[ERROR] FreeRTOS primitive creation failed!\r\n");
        while (true) {}
    }

    /* Create tasks. */
    xTaskCreate(vTaskButton,
                "BTN",
                STACK_BTN,
                nullptr,
                PRIO_BTN,
                nullptr);

    xTaskCreate(vTaskTrafficFSM,
                "FSM",
                STACK_FSM,
                nullptr,
                PRIO_FSM,
                nullptr);

    printf("[APP] Tasks created. Starting scheduler...\r\n\r\n");

    /* Hand control to FreeRTOS (does not return). */
    vTaskStartScheduler();

    /* Should never reach here. */
    printf("[ERROR] Scheduler returned -- halting.\r\n");
    while (true) {}
}

/* ================================================================== */
/*  loop -- never called; FreeRTOS owns the CPU after setup()         */
/* ================================================================== */

void loop() { /* intentionally empty */ }
