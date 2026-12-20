#pragma once

#include "../Config/FlightTuning.h"

namespace DebugSettings
{
    // =========================
    // Debug Key Settings
    // =========================

    inline constexpr bool EnableDebugKeys = true;

    // =========================
    // Graphics
    // =========================

    namespace Graphics
    {
        inline bool TerrainMotionBlur =
            FlightTuning::MotionBlur::Terrain::Enabled;

        inline bool RadialBlur =
            FlightTuning::MotionBlur::Radial::Enabled;

        inline bool Sunset =
            FlightTuning::Atmosphere::DefaultSunset;

        inline void SetSunset(bool enabled)
        {
            Sunset = enabled;

            namespace A = FlightTuning::Atmosphere;

            A::SunDirectionX = enabled
                ? A::SunsetDirectionX
                : A::DaytimeDirectionX;

            A::SunDirectionY = enabled
                ? A::SunsetDirectionY
                : A::DaytimeDirectionY;

            A::SunDirectionZ = enabled
                ? A::SunsetDirectionZ
                : A::DaytimeDirectionZ;
        }

        inline bool AerialPerspective = true;

        inline bool AtmosphereSky =
            FlightTuning::Atmosphere::Enabled;

        // =========================
        // Shadow Map
        // =========================

        inline bool ShadowMap =
            FlightTuning::Shadow::Enabled;

        inline int ShadowDebugMode =
            FlightTuning::Shadow::DebugMode;

        // =========================
        // Wingtip Vapor
        // =========================

        inline bool WingtipVapor = true;
    }

    // =========================
    // Reset
    // =========================

    inline void Reset()
    {
        Graphics::TerrainMotionBlur =
            FlightTuning::MotionBlur::Terrain::Enabled;

        Graphics::RadialBlur =
            FlightTuning::MotionBlur::Radial::Enabled;

        Graphics::SetSunset(
            FlightTuning::Atmosphere::DefaultSunset
        );

        Graphics::AerialPerspective = true;

        Graphics::AtmosphereSky =
            FlightTuning::Atmosphere::Enabled;

        Graphics::ShadowMap =
            FlightTuning::Shadow::Enabled;

        Graphics::ShadowDebugMode =
            FlightTuning::Shadow::DebugMode;

        Graphics::WingtipVapor = true;
    }
}