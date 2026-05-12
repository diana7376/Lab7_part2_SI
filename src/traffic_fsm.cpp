/**
 * @file  traffic_fsm.cpp
 * @brief SRV Moore FSM implementation for intelligent traffic light control.
 *
 * Layer: SRV
 */
#include "traffic_fsm.h"
#include "traffic_light.h"

/* ------------------------------------------------------------------ */
/*  Static Moore state table                                           */
/*                                                                     *
 *  dwellMs == 0  → FSM task blocks on xNsRequestSem (event-driven)   *
 *  dwellMs >  0  → FSM task calls vTaskDelay(pdMS_TO_TICKS(dwellMs)) *
 * ------------------------------------------------------------------ */
const TrafficStateDesc TrafficFSM::TABLE[SYS_STATE_COUNT] =
{
    /* SYS_EW_GREEN  */ { "EW_GREEN",  LIGHT_GREEN,  LIGHT_RED,    0            },
    /* SYS_EW_YELLOW */ { "EW_YELLOW", LIGHT_YELLOW, LIGHT_RED,    EW_YELLOW_MS },
    /* SYS_NS_GREEN  */ { "NS_GREEN",  LIGHT_RED,    LIGHT_GREEN,  NS_GREEN_MS  },
    /* SYS_NS_YELLOW */ { "NS_YELLOW", LIGHT_RED,    LIGHT_YELLOW, NS_YELLOW_MS },
};

/* ------------------------------------------------------------------ */
/*  Constructor                                                        */
/* ------------------------------------------------------------------ */
TrafficFSM::TrafficFSM(TrafficLight& ewLight, TrafficLight& nsLight)
    : _ew(ewLight), _ns(nsLight), _state(SYS_EW_GREEN)
{}

/* ------------------------------------------------------------------ */
/*  init                                                               */
/* ------------------------------------------------------------------ */
void TrafficFSM::init()
{
    _state = SYS_EW_GREEN;
    applyOutputs();
}

/* ------------------------------------------------------------------ */
/*  applyOutputs -- Moore model: output = f(currentState)             */
/* ------------------------------------------------------------------ */
void TrafficFSM::applyOutputs()
{
    _ew.setColor(TABLE[_state].ewColor);
    _ns.setColor(TABLE[_state].nsColor);
}

/* ------------------------------------------------------------------ */
/*  advance -- linear state cycle                                      */
/* ------------------------------------------------------------------ */
void TrafficFSM::advance()
{
    _state = static_cast<SysState>((_state + 1) % SYS_STATE_COUNT);
}

/* ------------------------------------------------------------------ */
/*  Getters                                                            */
/* ------------------------------------------------------------------ */
SysState    TrafficFSM::getState()     const { return _state; }
const char* TrafficFSM::getStateName() const { return TABLE[_state].name; }
uint32_t    TrafficFSM::getDwellMs()   const { return TABLE[_state].dwellMs; }
