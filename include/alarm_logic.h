#pragma once

// Temperature limits required by the laboratory (degrees Celsius).
// The normal range INCLUDES both limits: 18.0 and 30.0 are NORMAL.
constexpr float LOW_TEMPERATURE_LIMIT = 18.0f;
constexpr float HIGH_TEMPERATURE_LIMIT = 30.0f;

enum class AlarmState {
    NORMAL,
    LOW_TEMPERATURE,
    HIGH_TEMPERATURE
};

// Pure decision logic (no hardware) -> unit-testable.
AlarmState evaluateTemperature(float temperature);

const char *alarmStateName(AlarmState state);