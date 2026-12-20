#include "AtmosphereCommon.hlsli"

// ==========================
// Pixel Shader Input
// ==========================

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

// ==========================
// Pixel Shader Output
// ==========================

struct PSOutput
{
    float4 inScattering : SV_TARGET0;
    float4 transmittance : SV_TARGET1;
};

// ==========================
// Aerial Perspective LUT
// ==========================

PSOutput main(PSInput input)
{
    PSOutput output;

    // ==========================
    // Reconstruct View Direction
    // ==========================

    const float3 viewDirection =
        GetViewDirection(input.uv);

    // ==========================
    // Slice Distance
    // ==========================

    const float distanceKm =
        GetAerialPerspectiveSliceDistanceKm(
            (int) AP_SLICE_INDEX
        );

    // ==========================
    // Sampling Settings
    // ==========================

    const int viewSampleCount =
        max((int) AP_SAMPLE_COUNT, 1);

    const int sunSampleCount = 8;

    // ==========================
    // Compute Aerial Perspective
    // ==========================

    const AerialPerspectiveResult atmosphere =
        ComputeAerialPerspective(
            viewDirection,
            distanceKm,
            viewSampleCount,
            sunSampleCount
        );

    // ==========================
    // Validate Results
    // ==========================

    const bool valid =
        all(isfinite(viewDirection)) &&
        all(isfinite(atmosphere.inScattering)) &&
        all(isfinite(atmosphere.transmittance)) &&
        all(atmosphere.inScattering >= 0.0f) &&
        all(atmosphere.transmittance >= 0.0f) &&
        all(atmosphere.transmittance <= 1.0f) &&
        all(atmosphere.inScattering <= 65504.0f);

    if (!valid)
    {
        output.inScattering =
            float4(0.0f, 0.0f, 0.0f, 0.0f);

        output.transmittance =
            float4(1.0f, 1.0f, 1.0f, 0.0f);

        return output;
    }

    // ==========================
    // MRT Output
    // ==========================

    output.inScattering =
        float4(
            atmosphere.inScattering,
            1.0f
        );

    output.transmittance =
        float4(
            atmosphere.transmittance,
            1.0f
        );

    return output;
}