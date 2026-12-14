#include "state_logic.h"

SystemState evaluateSystemState(SystemState current, bool motionDetected,
                                uint32_t msSinceLastMotion, uint32_t timeoutMs)
{
    if (motionDetected) {
        return SystemState::ACTIVE;
    }
    if (current == SystemState::ACTIVE && msSinceLastMotion >= timeoutMs) {
        return SystemState::INACTIVE;
    }
    return current;
}

const char *systemStateName(SystemState state)
{
    return (state == SystemState::ACTIVE) ? "ACTIVE" : "INACTIVE";
}