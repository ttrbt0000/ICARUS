cbuffer MatrixBuffer : register(b0)
{
    matrix world;
    matrix view;
    matrix projection;
};

struct VS_INPUT
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;

    float viewZ : TEXCOORD2;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // =========================
    // World Position
    // =========================

    float4 worldPos =
        mul(
            float4(input.position, 1.0f),
            world
        );

    output.worldPosition =
        worldPos.xyz;


    // =========================
    // Screen Position
    // =========================

    float4 viewPos =
        mul(
            worldPos,
            view
        );

    output.viewZ = viewPos.z;
    
    output.position =
        mul(
            viewPos,
            projection
        );


    // =========================
    // World Normal
    // =========================

    output.normal =
        normalize(
            mul(
                float4(input.normal, 0.0f),
                world
            ).xyz
        );


    // =========================
    // UV
    // =========================

    output.uv =
        input.uv;

    return output;
}