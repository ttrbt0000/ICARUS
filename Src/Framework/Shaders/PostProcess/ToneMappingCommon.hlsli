#ifndef TONE_MAPPING_COMMON_HLSLI
#define TONE_MAPPING_COMMON_HLSLI

// =========================
// Exposure
// =========================

static const float EXPOSURE =
    0.7f;


// =========================
// ACES Tone Mapping
// =========================

float3 ToneMapACES(
    float3 hdrColor
)
{
    const float a = 2.51f;
    const float b = 0.03f;
    const float c = 2.43f;
    const float d = 0.59f;
    const float e = 0.14f;

    return saturate(
        (hdrColor * (a * hdrColor + b))
        /
        (hdrColor * (c * hdrColor + d) + e)
    );
}

#endif