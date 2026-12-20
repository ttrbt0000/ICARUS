#ifndef SKY_VIEW_MAPPING_HLSLI
#define SKY_VIEW_MAPPING_HLSLI

// ==========================
// Horizon Radial Cosine
// ==========================

float SkyMappingHorizonCosine(
    float altitudeKm,
    float bottomRadiusKm
)
{
    const float altitude =
        max(altitudeKm, 0.0f);

    const float radius =
        bottomRadiusKm + altitude;

    const float groundDelta =
        altitude *
        (2.0f * bottomRadiusKm + altitude);

    return
        -sqrt(max(groundDelta, 0.0f))
        / radius;
}

// ==========================
// Sky Background Minimum Y
// ==========================

float SkyMappingMinY(
    float altitudeKm,
    float bottomRadiusKm
)
{
    const float horizonCosine =
        SkyMappingHorizonCosine(
            altitudeKm,
            bottomRadiusKm
        );

    const float horizonEpsilon =
        0.0001f;

    return min(
        horizonCosine + horizonEpsilon,
        0.0f
    );
}

// ==========================
// Safe Sky Direction
// ==========================

float3 SkyMappingSafeDirection(
    float3 viewDirection,
    float altitudeKm,
    float bottomRadiusKm
)
{
    const float minDirectionY =
        SkyMappingMinY(
            altitudeKm,
            bottomRadiusKm
        );

    if (viewDirection.y >= minDirectionY)
    {
        return viewDirection;
    }

    float2 horizontalDirection =
        viewDirection.xz;

    const float horizontalLengthSq =
        dot(
            horizontalDirection,
            horizontalDirection
        );

    if (horizontalLengthSq > 0.00000001f)
    {
        horizontalDirection *=
            rsqrt(horizontalLengthSq);
    }
    else
    {
        horizontalDirection =
            float2(1.0f, 0.0f);
    }

    const float horizontalScale =
        sqrt(
            max(
                1.0f -
                minDirectionY * minDirectionY,
                0.0f
            )
        );

    return float3(
        horizontalDirection.x * horizontalScale,
        minDirectionY,
        horizontalDirection.y * horizontalScale
    );
}

// ==========================
// Sun-relative Basis
// ==========================

void SkyMappingBasis(
    float3 sunDirection,
    out float2 sunForward,
    out float2 sunSide
)
{
    sunForward = sunDirection.xz;

    const float lengthSq =
        dot(
            sunForward,
            sunForward
        );

    if (lengthSq > 0.000000000001f)
    {
        sunForward *=
            rsqrt(lengthSq);
    }
    else
    {
        sunForward =
            float2(1.0f, 0.0f);
    }

    sunSide = float2(
        -sunForward.y,
        sunForward.x
    );
}

// ==========================
// Texel Center Correction
// ==========================

float SkyMappingUnitToTexelUV(
    float value,
    float textureSize
)
{
    return
        (
            0.5f +
            saturate(value) *
            (textureSize - 1.0f)
        )
        / textureSize;
}

// ==========================
// Encode Sky View LUT UV
// ==========================

float2 SkyMappingEncodeUV(
    float3 viewDirection,
    float altitudeKm,
    float bottomRadiusKm,
    float3 sunDirection,
    float2 lutSize
)
{
    const float PI =
        3.14159265359f;

    const float HALF_PI =
        PI * 0.5f;

    // ==========================
    // Safe Sky Direction
    // ==========================

    const float3 skyDirection =
        SkyMappingSafeDirection(
            viewDirection,
            altitudeKm,
            bottomRadiusKm
        );

    // ==========================
    // Sun-relative Basis
    // ==========================

    float2 sunForward;
    float2 sunSide;

    SkyMappingBasis(
        sunDirection,
        sunForward,
        sunSide
    );

    // ==========================
    // Horizontal Direction
    // ==========================

    const float2 horizontalDirection =
        skyDirection.xz;

    const float horizontalLengthSq =
        dot(
            horizontalDirection,
            horizontalDirection
        );

    // ==========================
    // Azimuth
    // ==========================

    float azimuth = 0.0f;

    if (horizontalLengthSq >
        0.000000000001f)
    {
        const float forwardComponent =
            dot(
                horizontalDirection,
                sunForward
            );

        const float sideComponent =
            dot(
                horizontalDirection,
                sunSide
            );

        azimuth = atan2(
            abs(sideComponent),
            forwardComponent
        );
    }

    const float u =
        saturate(azimuth / PI);

    // ==========================
    // View Elevation
    // ==========================

    const float elevation =
        atan2(
            skyDirection.y,
            sqrt(horizontalLengthSq)
        );

    // ==========================
    // Horizon Elevation
    // ==========================

    const float horizonY =
        SkyMappingMinY(
            altitudeKm,
            bottomRadiusKm
        );

    const float horizonElevation =
        asin(
            clamp(
                horizonY,
                -1.0f,
                1.0f
            )
        );

    // ==========================
    // Inverse Nonlinear Mapping
    // ==========================

    const float normalizedElevation =
        saturate(
            (elevation - horizonElevation)
            /
            max(
                HALF_PI - horizonElevation,
                0.000001f
            )
        );

    const float v =
        1.0f -
        sqrt(normalizedElevation);

    // ==========================
    // Unit Coordinates -> Texel UV
    // ==========================

    return float2(
        SkyMappingUnitToTexelUV(
            u,
            lutSize.x
        ),

        SkyMappingUnitToTexelUV(
            v,
            lutSize.y
        )
    );
}

#endif