#pragma once

#include "../../Config/FlightTuning.h"

#include <SimpleMath.h>
#include <cmath>
#include <algorithm>

namespace AtmosphereLighting
{
    namespace A = FlightTuning::Atmosphere;

    using DirectX::SimpleMath::Vector3;
    using DirectX::XMFLOAT3;

    inline constexpr bool Enabled = true;

    // Representative altitude for scene lighting
    inline constexpr double ReferenceAltitudeKm = 0.3;

    inline constexpr int SampleCount = 128;

    // ==========================
    // Sun Direction
    // ==========================

    inline Vector3 GetSunDirection()
    {
        Vector3 direction(
            A::SunDirectionX,
            A::SunDirectionY,
            A::SunDirectionZ
        );

        direction.Normalize();

        return direction;
    }

    // ==========================
    // Directional Light
    // ==========================

    inline Vector3 GetLightDirection()
    {
        return -GetSunDirection();
    }

    // ==========================
    // Sun Transmittance
    // ==========================

    inline XMFLOAT3 ComputeSunTransmittance()
    {
        if (!Enabled || !A::Enabled)
        {
            return XMFLOAT3(1.0f, 1.0f, 1.0f);
        }

        const Vector3 sun = GetSunDirection();

        const double mu = sun.y;

        // Daytime / sunset only
        if (mu < 0.0)
        {
            return XMFLOAT3(0.0f, 0.0f, 0.0f);
        }

        const double bottomRadius =
            A::BottomRadiusKm;

        const double topRadius =
            A::TopRadiusKm;

        const double radius =
            bottomRadius + ReferenceAltitudeKm;

        // ==========================
        // Distance to Atmosphere Top
        // ==========================

        const double b = radius * mu;

        const double topDelta =
            topRadius * topRadius -
            radius * radius;

        const double rayLength =
            -b + std::sqrt(b * b + topDelta);

        const double stepLength =
            rayLength / SampleCount;

        // ==========================
        // Integrated Density
        // ==========================

        double rayleigh = 0.0;
        double mie = 0.0;
        double ozone = 0.0;

        for (int i = 0; i < SampleCount; ++i)
        {
            const double distance =
                (i + 0.5) * stepLength;

            const double sampleRadius =
                std::sqrt(
                    radius * radius +
                    2.0 * radius * mu * distance +
                    distance * distance
                );

            const double altitude =
                sampleRadius - bottomRadius;

            const double rayleighDensity =
                std::exp(
                    -altitude /
                    A::RayleighScaleHeightKm
                );

            const double mieDensity =
                std::exp(
                    -altitude /
                    A::MieScaleHeightKm
                );

            const double ozoneDensity =
                std::clamp(
                    1.0 -
                    std::abs(
                        altitude -
                        A::OzoneCenterHeightKm
                    ) /
                    A::OzoneHalfWidthKm,
                    0.0,
                    1.0
                );

            rayleigh += rayleighDensity * stepLength;
            mie += mieDensity * stepLength;
            ozone += ozoneDensity * stepLength;
        }

        // ==========================
        // Optical Depth
        // ==========================

        const double mieDepth =
            mie * A::MieExtinction;

        const double ozoneDepth =
            ozone * A::OzoneStrength;

        const double opticalDepthR =
            rayleigh * A::RayleighScatteringR +
            mieDepth +
            ozoneDepth * A::OzoneAbsorptionR;

        const double opticalDepthG =
            rayleigh * A::RayleighScatteringG +
            mieDepth +
            ozoneDepth * A::OzoneAbsorptionG;

        const double opticalDepthB =
            rayleigh * A::RayleighScatteringB +
            mieDepth +
            ozoneDepth * A::OzoneAbsorptionB;

        // ==========================
        // Beer-Lambert Law
        // ==========================

        return XMFLOAT3(
            static_cast<float>(
                std::exp(-opticalDepthR)
                ),
            static_cast<float>(
                std::exp(-opticalDepthG)
                ),
            static_cast<float>(
                std::exp(-opticalDepthB)
                )
        );
    }

    // ==========================
    // Cached Sun Light Color
    // ==========================

    inline XMFLOAT3 GetSunLightColor()
    {
        const auto direction = GetSunDirection();

        static auto previousDirection = direction;

        static XMFLOAT3 color =
            ComputeSunTransmittance();

        if (direction != previousDirection)
        {
            color = ComputeSunTransmittance();

            previousDirection = direction;
        }

        return color;
    }
}