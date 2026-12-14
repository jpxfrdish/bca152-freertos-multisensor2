#include "display_mode.h"

DisplayMode nextDisplayMode(DisplayMode mode)
{
    switch (mode) {
    case DisplayMode::TEMPERATURE:
        return DisplayMode::HUMIDITY;
    case DisplayMode::HUMIDITY:
        return DisplayMode::LIGHT;
    case DisplayMode::LIGHT:
        return DisplayMode::MOTION;
    case DisplayMode::MOTION:
    default:
        return DisplayMode::TEMPERATURE;   // wraparound
    }
}

DisplayMode previousDisplayMode(DisplayMode mode)
{
    switch (mode) {
    case DisplayMode::HUMIDITY:
        return DisplayMode::TEMPERATURE;
    case DisplayMode::LIGHT:
        return DisplayMode::HUMIDITY;
    case DisplayMode::MOTION:
        return DisplayMode::LIGHT;
    case DisplayMode::TEMPERATURE:
    default:
        return DisplayMode::MOTION;        // wraparound
    }
}

const char *displayModeName(DisplayMode mode)
{
    switch (mode) {
    case DisplayMode::TEMPERATURE:
        return "Temperature";
    case DisplayMode::HUMIDITY:
        return "Humidity";
    case DisplayMode::LIGHT:
        return "Light level";
    case DisplayMode::MOTION:
        return "Motion";
    default:
        return "?";
    }
}