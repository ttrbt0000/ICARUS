
Texture2D sceneTexture : register(t0);
SamplerState sceneSampler : register(s0);

cbuffer SpeedBlurBuffer : register(b0)
{
    float blurStrength;
    float blurRadius;
    float2 padding;
};

struct PSInput
{
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_TARGET
{
    const float2 uv = input.uv;

    // =========================
    // Radial Direction
    // =========================

    const float2 center = float2(0.5f, 0.5f);

    const float2 direction = uv - center;

    const float distanceFromCenter =
        length(direction);

    // =========================
    // Edge Mask
    // =========================

    // íÜâõÇÕëNñæÇ…ï€Ç¬
    // é¸ï”Ç…å¸Ç©Ç¡ÇƒèôÅXÇ…ã≠Ç≠Ç∑ÇÈ
    const float edgeFade = smoothstep(
        0.20f,
        0.50f,
        distanceFromCenter
    );

    const float amount =
        blurStrength * edgeFade;

    // =========================
    // Blur Offset
    // =========================

    const float2 offset =
        direction * blurRadius * amount;

    // =========================
    // Radial Blur - 7 Samples
    // =========================

    float3 color =
        sceneTexture.Sample(
            sceneSampler, uv
        ).rgb * 0.28f;

    // Near samples
    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv + offset * 0.33f)
    ).rgb * 0.18f;

    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv - offset * 0.33f)
    ).rgb * 0.18f;

    // Middle samples
    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv + offset * 0.66f)
    ).rgb * 0.12f;

    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv - offset * 0.66f)
    ).rgb * 0.12f;

    // Outer samples
    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv + offset)
    ).rgb * 0.06f;

    color += sceneTexture.Sample(
        sceneSampler,
        saturate(uv - offset)
    ).rgb * 0.06f;

    return float4(
        color * input.color.rgb,
        input.color.a
    );
}
