Texture2D thrusterTexture :
    register(t0);

SamplerState samplerState :
    register(s0);


cbuffer EffectBuffer : register(b0)
{
    float alpha;

    float3 padding;
};


struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};


float4 main(
    PSInput input
) : SV_TARGET
{
    float4 color =
        thrusterTexture.Sample(
            samplerState,
            input.uv
        );

    color.a *= alpha;

    return color;
}