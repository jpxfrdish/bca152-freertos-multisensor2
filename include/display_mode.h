#pragma once

// Page currently shown on the OLED. The order defines the navigation order.
enum class DisplayMode {
    TEMPERATURE,
    HUMIDITY,
    LIGHT,
    MOTION
};

// Pure navigation logic (no hardware) -> unit-testable.
DisplayMode nextDisplayMode(DisplayMode mode);       // clockwise, wraps MOTION -> TEMPERATURE
DisplayMode previousDisplayMode(DisplayMode mode);   // counterclockwise, wraps TEMPERATURE -> MOTION
const char *displayModeName(DisplayMode mode);