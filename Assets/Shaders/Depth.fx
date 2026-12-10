// Depth Effect
// Writes the distance from the main camera (0 = camera, 1 = maxDepth or farther)

cbuffer TransformBuffer : register(b0)
{
    matrix wvp;
    matrix wv;
    float maxDepth;
}

struct VS_INPUT
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float2 texCoord : TEXCOORD;
};

struct VS_OUTPUT
{
    float4 position : SV_Position;
    float viewDepth : TEXCOORD0;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = mul(float4(input.position, 1.0f), wvp);
    // z in view space = how far in front of the camera this point is
    output.viewDepth = mul(float4(input.position, 1.0f), wv).z;
    return output;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    float depth = saturate(input.viewDepth / maxDepth);
    return float4(depth, depth, depth, 1.0f);
}
