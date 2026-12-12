// Lava Effect
// One "cool" value per pixel (0 = hot liquid, 1 = solid rock) picks the look:
//   1 liquid -> 2 carrying rocks -> 3 hardening -> 4 cracked crust -> 5 almost solid
// Flow: noise scrolled with time and warped by a 2nd noise so it swirls.
// Crust: Voronoi plates, the edges between plates are the glowing cracks.
// Water: lava next to the water is forced solid and turns into shiny black obsidian.
// The same shader also draws the glow texture (passMode 1) used for the bloom.

#include "Noise.fxh"

cbuffer TransformBuffer : register(b0)
{
    matrix world;
    matrix viewProj;
}

cbuffer LavaBuffer : register(b1)
{
    float4 crustColor;      // dark rock
    float4 redColor;        // color ramp: crust -> red -> orange -> yellow
    float4 orangeColor;
    float4 yellowColor;
    float4 obsidianColor;

    float time;
    float cool;             // global ImGui slider, added to the distance cooling
    float coolDistance;     // how far from the source until the lava is fully cool
    float flowSpeed;

    float flowScale;        // size of the flow noise
    float crustScale;       // size of the crust plates
    float crackSize;        // width of the cracks
    float glowStrength;

    float bubbleHeight;     // how much the hot surface bubbles up and down (VS)
    float sourceX;          // where the lava comes out (hottest)
    float sourceZ;
    float waterEdgeX;       // water starts at this x

    float contactSize;      // how wide the obsidian band is
    float shininess;
    int passMode;           // 0 normal, 1 glow texture, 2 blocker (black, hides the glow behind objects)
    int viewMode;           // 0 final, 1 cool, 2 crust mask, 3 glow, 4 flow noise
}

cbuffer LightBuffer : register(b2)
{
    float4 lightAmbient;
    float4 lightDiffuse;
    float4 lightSpecular;
    float3 lightDirection;
    float lightPadding;
    float3 cameraPosition;
    float cameraPadding;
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
    float3 worldNormal : TEXCOORD1;
};

// distance cooling + water contact, used by both the VS and the PS
float GetBaseCool(float2 p, out float nearWater)
{
    float distFromSource = distance(p, float2(sourceX, sourceZ));
    float baseCool = saturate(cool + distFromSource / coolDistance);

    // obsidian: close to the water = solid right away
    float distToWater = waterEdgeX - p.x;
    nearWater = 1.0f - saturate(distToWater / contactSize);
    return max(baseCool, nearWater);
}

// hot lava bubbles, cool lava stays still
float BubbleHeight(float2 p)
{
    float nearWater;
    float hot = 1.0f - GetBaseCool(p, nearWater);
    return (ValueNoise(p * 1.5f + float2(time * 0.4f, time * 0.3f)) - 0.5f) * bubbleHeight * hot;
}

VS_OUTPUT VS(VS_INPUT input)
{
    float3 worldPosition = mul(float4(input.position, 1.0f), world).xyz;
    float3 worldNormal = normalize(mul(input.normal, (float3x3)world));

    // only the lava plane bubbles, blockers (objects) are drawn as they are
    if (passMode != 2)
    {
        // height here and a tiny step in x and z -> slope -> normal
        const float e = 0.05f;
        float2 p = worldPosition.xz;
        float h = BubbleHeight(p);
        float hx = BubbleHeight(p + float2(e, 0.0f));
        float hz = BubbleHeight(p + float2(0.0f, e));
        worldPosition.y += h;
        worldNormal = normalize(float3(h - hx, e, h - hz));
    }

    VS_OUTPUT output;
    output.position = mul(float4(worldPosition, 1.0f), viewProj);
    output.worldPosition = worldPosition;
    output.worldNormal = worldNormal;
    return output;
}

// 0 = crust, 0.33 = red, 0.66 = orange, 1 = yellow
float3 HeatRamp(float heat)
{
    float3 color = lerp(crustColor.rgb, redColor.rgb, saturate(heat * 3.0f));
    color = lerp(color, orangeColor.rgb, saturate(heat * 3.0f - 1.0f));
    color = lerp(color, yellowColor.rgb, saturate(heat * 3.0f - 2.0f));
    return color;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    if (passMode == 2)
    {
        return float4(0.0f, 0.0f, 0.0f, 1.0f);
    }

    float2 p = input.worldPosition.xz;

    // ---- flow: scroll away from the source (+x) and warp with a second noise so it swirls
    float2 flowUV = p * flowScale - float2(time * flowSpeed, 0.0f);
    float2 warp = float2(Fbm(flowUV + float2(0.0f, time * 0.15f)), Fbm(flowUV + float2(5.2f, 1.3f)));
    float flowNoise = Fbm(flowUV + warp * 1.5f);

    // ---- cool value: slider + distance from source + noise, forced to 1 near the water
    float nearWater;
    float c = GetBaseCool(p, nearWater);
    c = saturate(c + (flowNoise - 0.5f) * 0.3f);
    c = max(c, nearWater);

    // ---- liquid heat: hot = bright yellow, cooling = darker red
    float heat = (0.55f + 0.45f * flowNoise) * (1.0f - 0.6f * smoothstep(0.3f, 0.7f, c));

    // ---- state 2: rock chunks floating along with the flow
    float rockNoise = Fbm(flowUV * 1.5f + float2(3.0f, 7.0f));
    float rocks = smoothstep(0.62f, 0.66f, rockNoise) * smoothstep(0.15f, 0.3f, c);

    // ---- states 3-5: crust patches grow until they cover everything
    float crustAmount = smoothstep(0.35f, 0.75f, c);
    float2 crustUV = p * crustScale - float2(time * flowSpeed * 0.2f, 0.0f); // crust moves slower
    float crustNoise = Fbm(crustUV * 0.5f + 11.0f);
    float crust = smoothstep(1.0f - crustAmount - 0.05f, 1.0f - crustAmount + 0.05f, crustNoise);

    // ---- states 4-5: cracks between Voronoi plates. They breathe (lava pushing up)
    // and get thinner as the lava gets solid
    float3 voronoi = Voronoi(crustUV);
    float pulse = 0.8f + 0.2f * sin(time * 2.0f + voronoi.z * 6.28f);
    float crackWidth = crackSize * (1.0f - 0.8f * smoothstep(0.75f, 1.0f, c)) * pulse;
    float crack = 1.0f - smoothstep(crackWidth * 0.5f, crackWidth, voronoi.y);

    float solid = saturate(max(crust * (1.0f - crack), rocks));

    // cracks glow less as the rock cools down
    float crackHeat = heat * (1.0f - 0.6f * smoothstep(0.8f, 1.0f, c));
    float liquidHeat = lerp(heat, crackHeat, crustAmount);
    float3 lavaColor = HeatRamp(liquidHeat);

    // ---- light the solid parts (the liquid makes its own light)
    float3 n = normalize(input.worldNormal);
    float3 light = -normalize(lightDirection);
    float3 viewDir = normalize(cameraPosition - input.worldPosition);
    float diffuse = saturate(dot(n, light));
    float3 rockColor = crustColor.rgb * (0.3f + 0.2f * voronoi.z) * (lightAmbient.rgb + lightDiffuse.rgb * diffuse);

    // ---- obsidian: shiny black glass where lava meets water
    float obsidian = smoothstep(0.4f, 0.7f, nearWater);
    float3 halfVector = normalize(light + viewDir);
    float specular = pow(saturate(dot(n, halfVector)), shininess);
    float3 obsidianLit = obsidianColor.rgb * (lightAmbient.rgb + lightDiffuse.rgb * diffuse) + specular * lightSpecular.rgb;

    float3 color = lerp(lavaColor, rockColor, solid);
    color = lerp(color, obsidianLit, obsidian);

    // what glows: only the liquid / cracks, not crust or obsidian
    float3 glow = lavaColor * (1.0f - solid) * (1.0f - obsidian) * glowStrength;

    if (passMode == 1)
    {
        return float4(glow, 1.0f);
    }

    // ---- debug views (View Layer in ImGui)
    if (viewMode == 1) return float4(c.xxx, 1.0f);
    if (viewMode == 2) return float4(solid.xxx, 1.0f);
    if (viewMode == 3) return float4(glow, 1.0f);
    if (viewMode == 4) return float4(flowNoise.xxx, 1.0f);

    return float4(color, 1.0f);
}
