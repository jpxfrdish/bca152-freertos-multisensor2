#pragma once

#include <stdint.h>

enum class SystemState {
    ACTIVE,
    INACTIVE
};

// Inactivity timeout (short value for laboratory testing).
constexpr uint32_t INACTIVITY_TIMEOUT_MS = 15000;

// Pure state-machine logic (no hardware, no RTOS) -> unit-testable.
//  - Motion always leads to ACTIVE.
//  - ACTIVE becomes INACTIVE after timeoutMs without motion.
//  - Otherwise the state is unchanged.
SystemState evaluateSystemState(SystemState current, bool motionDetected,
                                uint32_t msSinceLastMotion, uint32_t timeoutMs);

const char *systemStateName(SystemState state);