#include "ToneMappingCommon.hlsli"

Texture2D<float4> sceneTexture : register(t0);
SamplerState sceneSampler : register(s0);

float4 main(
    float4 color : COLOR0,
    float2 uv : TEXCOORD0
) : SV_TARGET0
{
    float3 hdrColor =
        sceneTexture.Sample(
            sceneSampler,
            uv
        ).rgb;
    
    float3 hdr =
    hdrColor
    * EXPOSURE;

    float3 mapped =
    ToneMapACES(
        hdr
    );
    
    return float4(
    mapped,
    1.0f
);
}