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
// Transmittance LUT
// ==========================

float4 main(
    PSInput input
) : SV_TARGET0
{
    // ==========================
    // Decode LUT Coordinates
    // ==========================

    float altitudeKm;
    float radialCosine;
    float rayLengthKm;

    DecodeTransmittanceLUTUV(
        input.uv,
        altitudeKm,
        radialCosine,
        rayLengthKm
    );

    // ==========================
    // Integrate Density
    // ==========================

    const int sampleCount =
        max(
            (int) TRANSMITTANCE_LUT_SAMPLE_COUNT,
            1
        );

    const float3 integratedDensity =
        IntegrateAtmosphereDensity(
            altitudeKm,
            radialCosine,
            rayLengthKm,
            sampleCount
        );

    // ==========================
    // Atmospheric Transmittance
    // ==========================

    const float3 transmittance =
        GetTransmittance(
            integratedDensity
        );

    return float4(
        saturate(transmittance),
        1.0f
    );
}