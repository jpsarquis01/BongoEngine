// Water Effect
// Step 1: flat see-through water grid.
// Next steps add: Gerstner waves (VS), lighting, refraction, foam, object ripples.

cbuffer TransformBuffer : register(b0)
{
    matrix wvp;
    matrix world;
}

cbuffer WaterBuffer : register(b1)
{
    float4 waterColor;  // a = opacity
    float time;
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
    float3 worldPosition : TEXCOORD0;
    float2 texCoord : TEXCOORD1;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = mul(float4(input.position, 1.0f), wvp);
    output.worldPosition = mul(float4(input.position, 1.0f), world).xyz;
    output.texCoord = input.texCoord;
    return output;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    return waterColor;
}
