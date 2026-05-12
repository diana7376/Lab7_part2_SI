/**
 * @file  traffic_fsm.h
 * @brief SRV layer -- Moore FSM coordinating the East-West / North-South
 *        intelligent traffic light intersection.
 *
 * System behaviour (Moore model -- outputs depend only on current state):
 *
 *  State         | EW colour | NS colour | Dwell          | Next trigger
 *  --------------|-----------|-----------|----------------|------------------
 *  SYS_EW_GREEN  | GREEN     | RED       | until NS req.  | semaphore (button)
 *  SYS_EW_YELLOW | YELLOW    | RED       | EW_YELLOW_MS   | timer
 *  SYS_NS_GREEN  | RED       | GREEN     | NS_GREEN_MS    | timer
 *  SYS_NS_YELLOW | RED       | YELLOW    | NS_YELLOW_MS   | timer
 *
 * After SYS_NS_YELLOW the automaton cycles back to SYS_EW_GREEN.
 * All timing uses vTaskDelay / xSemaphoreTake from a FreeRTOS task.
 *
 * Layer: SRV
 */
#pragma once

#include <stdint.h>
#include "traffic_light.h"

/* ------------------------------------------------------------------ */
/*  Timing constants (milliseconds)                                    */
/* ------------------------------------------------------------------ */
static constexpr uint32_t EW_YELLOW_MS  = 2000;  ///< EW yellow phase
static constexpr uint32_t NS_GREEN_MS   = 5000;  ///< NS green (pedestrian) phase
static constexpr uint32_t NS_YELLOW_MS  = 2000;  ///< NS yellow phase

/* ------------------------------------------------------------------ */
/*  State identifiers                                                   */
/* ------------------------------------------------------------------ */
enum SysState : uint8_t
{
    SYS_EW_GREEN  = 0,   ///< EW=GREEN  NS=RED    (waits for NS request)
    SYS_EW_YELLOW = 1,   ///< EW=YELLOW NS=RED    (timed)
    SYS_NS_GREEN  = 2,   ///< EW=RED    NS=GREEN  (timed)
    SYS_NS_YELLOW = 3,   ///< EW=RED    NS=YELLOW (timed)
    SYS_STATE_COUNT
};

/* ------------------------------------------------------------------ */
/*  Moore state descriptor (one row of the state table)               */
/* ------------------------------------------------------------------ */
struct TrafficStateDesc
{
    const char* name;        ///< Human-readable label
    LightColor  ewColor;     ///< East-West output
    LightColor  nsColor;     ///< North-South output
    uint32_t    dwellMs;     ///< 0 = block on semaphore; >0 = vTaskDelay
};

/* ------------------------------------------------------------------ */
/*  FSM class                                                           */
/* ------------------------------------------------------------------ */
class TrafficFSM
{
public:
    /**
     * @param ewLight  Reference to the East-West TrafficLight ECAL driver.
     * @param nsLight  Reference to the North-South TrafficLight ECAL driver.
     */
    TrafficFSM(TrafficLight& ewLight, TrafficLight& nsLight);

    /** @brief Reset to initial state and apply first output. */
    void init();

    /**
     * @brief Apply Moore output for the current state.
     *        Call this before blocking (delay/semaphore).
     */
    void applyOutputs();

    /**
     * @brief Advance to the next state (linear cycle).
     *        Call this after the dwell condition is satisfied.
     */
    void advance();

    SysState    getState()     const;
    const char* getStateName() const;
    uint32_t    getDwellMs()   const;   ///< 0 = event-driven state

    /** @brief Full state table (public for logging in the task). */
    static const TrafficStateDesc TABLE[SYS_STATE_COUNT];

private:
    TrafficLight& _ew;
    TrafficLight& _ns;
    SysState      _state;
};
