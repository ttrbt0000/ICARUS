
#pragma once

struct AircraftCommand
{
    // Steering
    float steerX = 0.0f;
    float steerY = 0.0f;

    // Throttle
    float throttle = 0.0f;

    // Weapons
    bool fireGun = false;
    bool fireMissile = false;
    bool useFlare = false;
};
