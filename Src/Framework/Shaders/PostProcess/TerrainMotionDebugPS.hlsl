Texture2D motionTexture : register(t0);
SamplerState motionSampler : register(s0);

cbuffer TerrainMotionBlurConstants : register(b0)
{
    float strength;
    float maxBlurPixels;
    float minBlurPixels;
    float motionScale;
};

// 1 : Motion Direction
// 2 : Blur Length
static const int DebugMode = 2;

struct PS_INPUT
{
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    const float4 motionData =
        motionTexture.SampleLevel(
            motionSampler,
            input.uv,
            0.0f
        );

    // 地形以外は黒色
    if (motionData.b < 0.5f)
    {
        return float4(0.0f, 0.0f, 0.0f, 1.0f);
    }

    uint width, height;
    motionTexture.GetDimensions(width, height);

    const float2 screenSize =
        float2(width, height);

    // UV単位からピクセル単位へ変換
    const float2 velocity =
        motionData.rg * screenSize;

    const float motionLength =
        length(velocity);

    // =========================
    // Debug 1 : Motion Direction
    // =========================

    if (DebugMode == 1)
    {
        if (motionLength < 0.05f)
        {
            return float4(0.5f, 0.5f, 0.5f, 1.0f);
        }

        const float2 direction =
            velocity / motionLength;

        const float2 directionColor =
            direction * 0.5f + 0.5f;

        return float4(
            directionColor,
            0.5f,
            1.0f
        );
    }

    // =========================
    // Debug 2 : Blur Length
    // =========================

    const float blurLength =
        motionLength * strength * motionScale;

    if (blurLength <= max(minBlurPixels, 0.0001f) ||
        maxBlurPixels <= 0.0f)
    {
        return float4(0.15f, 0.15f, 0.15f, 1.0f);
    }

    const float ratio =
        saturate(blurLength / maxBlurPixels);

    const float3 lowColor =
        float3(0.0f, 0.0f, 1.0f);

    const float3 midColor =
        float3(0.0f, 1.0f, 0.0f);

    const float3 highColor =
        float3(1.0f, 0.0f, 0.0f);

    float3 debugColor;

    if (ratio < 0.5f)
    {
        debugColor = lerp(
            lowColor,
            midColor,
            ratio * 2.0f
        );
    }
    else
    {
        debugColor = lerp(
            midColor,
            highColor,
            (ratio - 0.5f) * 2.0f
        );
    }

    return float4(debugColor, 1.0f);
}