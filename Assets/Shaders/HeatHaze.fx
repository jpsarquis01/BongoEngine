// Heat Haze Effect (fullscreen pass after the lava)
// 1. Glow: adds the blurred lava glow on top of the scene (bloom)
// 2. Haze: where it's hot, the screen UVs wobble with scrolling noise
//    so the air above the lava shimmers. The lava itself is NOT see-through.

#include "Noise.fxh"

cbuffer HeatHazeBuffer : register(b0)
{
    float time;
    float hazeStrength;     // how far the UVs get pushed
    float hazeScale;        // size of the wobble
    float hazeSpeed;        // how fast the hot air rises

    float glowIntensity;    // how strong the bloom is
    float hazeLift;         // read the heat a bit below, so the haze sits above the lava
    int viewLayer;          // 0 final, 1 scene, 2 glow, 3 blurred glow, 4 heat mask
    float padding;
}

Texture2D sceneMap : register(t0);      // scene with the lava
Texture2D blurredGlowMap : register(t1);// glow after the GaussianBlur
Texture2D glowMap : register(t2);       // glow before the blur

SamplerState textureSampler : register(s0);

struct VS_INPUT
{
    float3 position : POSITION;
    float2 texCoord : TEXCOORD;
};

struct VS_OUTPUT
{
    float4 position : SV_Position;
    float2 texCoord : TEXCOORD;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = float4(input.position, 1.0f);
    output.texCoord = input.texCoord;
    return output;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    float2 uv = input.texCoord;

    // heat mask = how bright the blurred glow is just below this pixel
    float3 heatGlow = blurredGlowMap.Sample(textureSampler, uv + float2(0.0f, hazeLift)).rgb;
    float heat = saturate(dot(heatGlow, float3(0.3f, 0.6f, 0.1f)) * 2.0f);

    // noise moving up the screen (hot air rises) -> push the UVs left/right and up/down
    float2 noiseUV = uv * hazeScale + float2(0.0f, time * hazeSpeed);
    float2 wobble = float2(ValueNoise(noiseUV), ValueNoise(noiseUV + 17.3f)) - 0.5f;
    float2 hazeUV = uv + wobble * hazeStrength * heat;

    float3 scene = sceneMap.Sample(textureSampler, hazeUV).rgb;
    float3 blurredGlow = blurredGlowMap.Sample(textureSampler, uv).rgb;
    float3 color = scene + blurredGlow * glowIntensity; // add = light spilling out

    if (viewLayer == 1) return float4(sceneMap.Sample(textureSampler, uv).rgb, 1.0f);
    if (viewLayer == 2) return float4(glowMap.Sample(textureSampler, uv).rgb, 1.0f);
    if (viewLayer == 3) return float4(blurredGlow, 1.0f);
    if (viewLayer == 4) return float4(heat.xxx, 1.0f);

    return float4(color, 1.0f);
}
