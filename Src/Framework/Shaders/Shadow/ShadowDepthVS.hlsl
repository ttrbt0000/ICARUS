cbuffer MatrixBuffer : register(b0)
{
    matrix world;
    matrix view;
    matrix projection;
};

struct VS_INPUT
{
    float3 position : POSITION;
};

float4 main(VS_INPUT input) : SV_POSITION
{
    float4 worldPos = mul(
        float4(input.position, 1.0f),
        world
    );

    float4 lightViewPos = mul(
        worldPos,
        view
    );

    return mul(
        lightViewPos,
        projection
    );
}