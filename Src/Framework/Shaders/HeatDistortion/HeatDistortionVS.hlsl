cbuffer MatrixBuffer : register(b0)
{
    matrix world;
    matrix view;
    matrix projection;
};


struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
};


struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 clipPosition : TEXCOORD1;
};


VSOutput main(
    VSInput input
)
{
    VSOutput output;

    float4 pos =
        float4(
            input.position,
            1.0f
        );

    pos =
        mul(
            pos,
            world
        );

    pos =
        mul(
            pos,
            view
        );

    pos =
        mul(
            pos,
            projection
        );


    output.position =
        pos;

    output.clipPosition =
        pos;

    output.uv =
        input.uv;

    return output;
}