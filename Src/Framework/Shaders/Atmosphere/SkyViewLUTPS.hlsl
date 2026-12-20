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
// Fallback Settings
// ==========================

static const int FALLBACK_SUN_SAMPLE_COUNT = 8;

// ==========================
// Sky View LUT
// ==========================

float4 main(
    PSInput input
) : SV_TARGET0
{
    // ==========================
    // Camera Altitude
    // ==========================

    const float cameraAltitude =
        GetCameraAltitudeKm();

    // ==========================
    // Decode View Direction
    // ==========================

    const float3 viewDirection =
        DecodeSkyViewLUTUV(
            input.uv,
            cameraAltitude
        );

    // ==========================
    // Safe Sky Background Direction
    // ==========================

    const float3 skyViewDirection =
        GetSkyBackgroundDirection(
            viewDirection,
            cameraAltitude
        );

    // ==========================
    // Atmosphere Ray Length
    // ==========================

    const float skyRayLength =
        GetAtmosphereTopRayLengthFrom(
            cameraAltitude,
            skyViewDirection.y
        );

    // ==========================
    // Sample Count
    // ==========================

    const int viewSampleCount =
        max(
            (int) SKY_VIEW_LUT_SAMPLE_COUNT,
            1
        );

    // ==========================
    // Atmospheric Scattering
    // ==========================

    const float3 skyRadiance =
        ComputeSkyScattering(
            skyViewDirection,
            skyRayLength,
            viewSampleCount,
            FALLBACK_SUN_SAMPLE_COUNT
        );

    // ==========================
    // HDR Output
    // ==========================

    return float4(
        max(skyRadiance, 0.0f),
        1.0f
    );
}