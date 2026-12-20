Texture2D sceneTexture :
    register(t0);

Texture2D noiseTexture :
    register(t1);

SamplerState samplerState :
    register(s0);


cbuffer DistortionBuffer :
    register(b0)
{
    float time;
    float strength;
    float2 screenSize;
};


struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 clipPosition : TEXCOORD1;
};


float4 main(
    PSInput input
) : SV_TARGET
{
    // =========================
    // Screen UV
    // =========================

    // 現在のシーンテクスチャの解像度を取得
    uint width, height;

    sceneTexture.GetDimensions(
        width,
        height
    );

    const float2 actualScreenSize =
    float2(width, height);

    // 実際の解像度を使用してUVを計算
    const float2 screenUV =
    input.position.xy / actualScreenSize;

    // =========================
    // Large Flow Noise
    // =========================

    float2 largeUV =
        input.uv * float2(1.0f, 1.6f);

    largeUV.y -= time * 0.45f;

    largeUV.x +=
        sin(time * 0.75f + input.uv.y * 6.0f)
        * 0.04f;

    float2 largeNoise =
        noiseTexture.Sample(
            samplerState,
            largeUV
        ).rg * 2.0f - 1.0f;


    // =========================
    // Fine Turbulence Noise
    // =========================

    float2 fineUV =
        input.uv * float2(3.4f, 5.2f);

    fineUV.y -= time * 1.65f;
    fineUV.x += time * 0.12f;

    float2 fineNoise =
        noiseTexture.Sample(
            samplerState,
            fineUV
        ).rg * 2.0f - 1.0f;


    // =========================
    // Combined Noise
    // =========================

    float2 noise =
        largeNoise * 0.70f
        + fineNoise * 0.30f;



    // =========================
    // Edge Fade
    // =========================

    float2 center =
        input.uv
        - float2(
            0.5f,
            0.5f
        );

    float edge =
        saturate(
            1.0f
            - length(
                center * 2.0f
            )
        );


    edge =
        edge * edge;


    // =========================
    // Distortion
    // =========================

    float2 distortion =
        noise
        * strength
        * edge;


    float2 distortedUV =
        screenUV
        + distortion;

    float4 color =
        sceneTexture.Sample(
            samplerState,
            distortedUV
        );

    // HDRカラーをそのまま返す
    // ToneMappingはGame.cpp側で実行する
    return float4(color.rgb, 1.0f);
}