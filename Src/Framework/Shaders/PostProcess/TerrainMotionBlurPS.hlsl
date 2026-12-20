// Terrain-only directional motion blur (HDR).
Texture2D sceneTexture : register(t0);
Texture2D motionTexture : register(t1);
SamplerState pointSampler : register(s0);

// Matches Game.cpp::TerrainMotionBlurConstants (16 bytes).
cbuffer TerrainMotionBlurConstants : register(b0)
{
    float strength;
    float maxBlurPixels;
    float minBlurPixels;
    float motionScale;
};

struct PS_INPUT
{
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    const float2 uv = input.uv;
    const float4 sceneColor = sceneTexture.SampleLevel(pointSampler, uv, 0.0f);
    const float4 motionData = motionTexture.SampleLevel(pointSampler, uv, 0.0f);

    if (motionData.b < 0.5f || strength <= 0.0f ||
        motionScale <= 0.0f || maxBlurPixels <= 0.0f)
    {
        return sceneColor;
    }

    uint width, height;
    sceneTexture.GetDimensions(width, height);
    const float2 screenSize = float2(width, height);
    const float2 motionToPixels = screenSize * (strength * motionScale);
    const float2 velocity = motionData.rg * motionToPixels;
    const float blurLength = length(velocity);
    const float threshold = max(minBlurPixels, 0.0f);

    if (blurLength <= max(threshold, 0.0001f))
    {
        return sceneColor;
    }

    // Fade in smoothly instead of blurring every moving pixel equally.
    const float fullBlendPixels = max(6.0f, threshold + 0.1f);
    const float blendAmount = 0.80f * smoothstep(threshold, fullBlendPixels, blurLength);
    const float2 blurUV = (velocity / screenSize)
        * min(1.0f, maxBlurPixels / blurLength);

    const float centerWeight = 2.2f;

    float3 accumulatedColor =
    sceneColor.rgb * centerWeight;

    float totalWeight = centerWeight;

    static const int SampleRadius = 8;

    [unroll]
    for (int i = -SampleRadius; i <= SampleRadius; ++i)
    {
        if (i == 0) continue;

        const float t = (float) i / (float) SampleRadius;
        const float2 sampleUV = uv + blurUV * t;
        if (any(sampleUV < 0.0f) || any(sampleUV >= 1.0f)) continue;

        const float4 sampleMotion = motionTexture.SampleLevel(pointSampler, sampleUV, 0.0f);
        if (sampleMotion.b < 0.5f) continue;

        // Suppress mixing between terrain with very different screen velocities.
        // This is a velocity-based heuristic, not a depth test.
        const float2 sampleVelocity = sampleMotion.rg * motionToPixels;
        const float difference = length(sampleVelocity - velocity);
        const float tolerance = max(1.5f, blurLength * 0.35f);
        const float continuity = 1.0f - smoothstep(tolerance, tolerance * 2.0f, difference);
        const float weight = (1.0f - abs(t) * 0.8f) * continuity;

        accumulatedColor += sceneTexture.SampleLevel(pointSampler, sampleUV, 0.0f).rgb * weight;
        totalWeight += weight;
    }

    const float3 blurredColor = accumulatedColor / totalWeight;
    return float4(lerp(sceneColor.rgb, blurredColor, blendAmount), sceneColor.a);
}
