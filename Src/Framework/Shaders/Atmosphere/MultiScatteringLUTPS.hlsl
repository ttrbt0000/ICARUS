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
// Multi Scattering LUT
// ==========================

float4 main(
    PSInput input
) : SV_TARGET0
{
    // ==========================
    // Decode LUT Coordinates
    // ==========================

    float altitudeKm;
    float sunZenithCosine;

    DecodeMultiScatteringLUTUV(
        input.uv,
        altitudeKm,
        sunZenithCosine
    );

    // ==========================
    // Sampling Settings
    // ==========================

    const int directionCount =
        max(
            (int) MULTI_SCATTERING_DIRECTION_COUNT,
            1
        );

    const int sampleCount =
        max(
            (int) MULTI_SCATTERING_SAMPLE_COUNT,
            1
        );

    // ==========================
    // Compute Multiple Scattering
    // ==========================

    const float3 psiMS =
        ComputeMultiScattering(
            altitudeKm,
            sunZenithCosine,
            directionCount,
            sampleCount
        );

    // ==========================
    // Validate Result
    // ==========================

    if (!all(isfinite(psiMS)))
    {
        return float4(
            0.0f,
            0.0f,
            0.0f,
            0.0f
        );
    }

    // ==========================
    // HDR Output
    // ==========================

    return float4(
        max(psiMS, 0.0f),
        1.0f
    );
}