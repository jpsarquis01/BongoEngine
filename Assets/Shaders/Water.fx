// Water Effect
// Step 1: water grid drawn on top of the scene
// Step 2: Gerstner waves move the grid in the VS and give the normal
// Step 3: lighting: two scrolling normal maps, specular, Fresnel
// Step 4: refraction (wobbly scene behind the water) + deep water color
// Step 5: foam where things touch the water, on wave crests, broken up by noise
// Step 6: ripple rings around the objects standing in the water

static const float PI = 3.14159265f;
static const int MaxWaves = 4;
static const int MaxObjects = 4;

cbuffer TransformBuffer : register(b0)
{
    matrix world;
    matrix view;        // to get the water's distance from the camera
    matrix viewProj;
}

cbuffer WaterBuffer : register(b1)
{
    float4 shallowColor;        // tint of the water you see through
    float4 deepColor;           // color of deep water
    float4 skyColor;            // what the water reflects at low angles (Fresnel)
    float4 foamColor;
    float4 waves[MaxWaves];     // xy = direction, z = steepness (0-1), w = wavelength
    float4 waveSpeeds;          // speed of each wave
    float4 objects[MaxObjects]; // xyz = position, w = radius

    float time;
    int waveCount;
    int objectCount;
    int viewMode;               // 0 final, 1 normals, 2 water depth, 3 foam, 4 refraction only

    float normalMapScale;       // how big the normal map tiles are
    float normalMapStrength;
    float normalScrollSpeed;
    float shininess;

    float fresnelPower;
    float refractionStrength;
    float depthRange;           // meters of water until it is fully deepColor
    float maxDepth;             // same value the DepthEffect used to squeeze depth into 0-1

    float foamDepth;            // contact foam: how close (meters) something has to be
    float crestFoamHeight;      // crest foam: wave height where foam starts
    float foamNoiseScale;
    float foamAmount;

    float rippleStrength;
    float rippleFrequency;
    float rippleSpeed;
    float rippleFadeDistance;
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

Texture2D normalMap : register(t0);     // water_normal.jpg
Texture2D sceneMap : register(t1);      // scene color without the water
Texture2D depthMap : register(t2);      // scene depth from the DepthEffect

SamplerState wrapSampler : register(s0);    // for tiling textures
SamplerState clampSampler : register(s1);   // for screen textures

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
    float3 worldTangent : TEXCOORD2;
    float3 worldBinormal : TEXCOORD3;
    float4 clipPosition : TEXCOORD4;    // to find this pixel on the screen textures
    float viewDepth : TEXCOORD5;        // water's distance from the camera
    float waveHeight : TEXCOORD6;       // how high the waves pushed this point
    float rippleHeight : TEXCOORD7;     // how high the ripples pushed this point
};

// ---------------------------------------------------------------- helpers

// random number from a 2D point (always the same for the same point)
float Hash(float2 p)
{
    return frac(sin(dot(p, float2(127.1f, 311.7f))) * 43758.5453f);
}

// smooth random values between grid points
float ValueNoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0f - 2.0f * f);
    float a = Hash(i);
    float b = Hash(i + float2(1.0f, 0.0f));
    float c = Hash(i + float2(0.0f, 1.0f));
    float d = Hash(i + float2(1.0f, 1.0f));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// 3 layers of noise, each smaller and weaker (fbm)
float Fbm(float2 p)
{
    float value = 0.0f;
    float amplitude = 0.5f;
    for (int i = 0; i < 3; ++i)
    {
        value += ValueNoise(p) * amplitude;
        p *= 2.0f;
        amplitude *= 0.5f;
    }
    return value;
}

// ---------------------------------------------------------------- step 2: Gerstner waves

// One Gerstner wave (GPU Gems ch.1, amplitude = steepness / k like Catlike Coding).
// A sine wave only moves points up and down. Gerstner also moves them sideways
// toward the crest, so the tops get sharp and the valleys get wide.
// Returns how much this wave moves the point, and adds its slope to tangent/binormal.
float3 GerstnerWave(float4 wave, float speed, float3 p, inout float3 tangent, inout float3 binormal)
{
    float2 d = wave.xy;
    if (dot(d, d) < 0.0001f)
    {
        d = float2(1.0f, 0.0f);   // direction (0, 0) has no direction, use x so normalize doesn't break
    }
    d = normalize(d);
    float steepness = wave.z;
    float wavelength = wave.w;

    float k = 2.0f * PI / wavelength;               // how many waves fit in 1 unit
    float a = steepness / k;                        // height of the wave
    float f = k * (dot(d, p.xz) - speed * time);    // where on the wave this point is

    float sinF = sin(f);
    float cosF = cos(f);

    // slope of the surface (the derivative of the movement below)
    tangent += float3(-d.x * d.x * steepness * sinF, d.x * steepness * cosF, -d.x * d.y * steepness * sinF);
    binormal += float3(-d.x * d.y * steepness * sinF, d.y * steepness * cosF, -d.y * d.y * steepness * sinF);

    // sideways (xz) toward the crest, and up/down (y)
    return float3(d.x * a * cosF, a * sinF, d.y * a * cosF);
}

// ---------------------------------------------------------------- step 6: ripples

// Rings going out from an object: sin(distance * frequency - time * speed), fading with distance.
// Returns the height and adds the slope to tangent/binormal.
float Ripple(float4 object, float3 p, inout float3 tangent, inout float3 binormal)
{
    float2 toPoint = p.xz - object.xz;
    float dist = length(toPoint);
    float radius = object.w;
    if (dist < 0.001f)
    {
        return 0.0f;
    }

    // starts at the object's edge, gone at rippleFadeDistance
    float fade = saturate(1.0f - (dist - radius) / rippleFadeDistance) * step(radius, dist);
    float phase = dist * rippleFrequency - time * rippleSpeed;
    float height = sin(phase) * rippleStrength * fade;

    // slope: derivative of sin is cos, pointing away from the object
    float slope = cos(phase) * rippleFrequency * rippleStrength * fade;
    float2 dir = toPoint / dist;
    tangent.y += slope * dir.x;
    binormal.y += slope * dir.y;
    return height;
}

// ---------------------------------------------------------------- vertex shader

VS_OUTPUT VS(VS_INPUT input)
{
    // waves are done in world space so the grid can be moved around
    float3 worldPosition = mul(float4(input.position, 1.0f), world).xyz;
    float3 gridPoint = worldPosition;

    float3 tangent = float3(1.0f, 0.0f, 0.0f);  // flat water: x direction
    float3 binormal = float3(0.0f, 0.0f, 1.0f); // flat water: z direction

    [unroll]
    for (int i = 0; i < MaxWaves; ++i)
    {
        if (i < waveCount)
        {
            worldPosition += GerstnerWave(waves[i], waveSpeeds[i], gridPoint, tangent, binormal);
        }
    }

    float rippleHeight = 0.0f;
    [unroll]
    for (int j = 0; j < MaxObjects; ++j)
    {
        if (j < objectCount)
        {
            rippleHeight += Ripple(objects[j], gridPoint, tangent, binormal);
        }
    }
    worldPosition.y += rippleHeight;

    float3 normal = normalize(cross(binormal, tangent));

    VS_OUTPUT output;
    output.position = mul(float4(worldPosition, 1.0f), viewProj);
    output.worldPosition = worldPosition;
    output.worldNormal = normal;
    output.worldTangent = normalize(tangent);
    output.worldBinormal = normalize(binormal);
    output.clipPosition = output.position;
    output.viewDepth = mul(float4(worldPosition, 1.0f), view).z;
    output.waveHeight = worldPosition.y - gridPoint.y;
    output.rippleHeight = rippleHeight;
    return output;
}

// ---------------------------------------------------------------- pixel shader

float4 PS(VS_OUTPUT input) : SV_Target
{
    // ---- step 3: normal = wave normal + two normal maps scrolling different ways
    float3 waveNormal = normalize(input.worldNormal);
    float2 uv = input.worldPosition.xz * normalMapScale;
    float2 scroll = float2(time, time * 0.7f) * normalScrollSpeed;
    float3 n1 = normalMap.Sample(wrapSampler, uv + scroll).xyz * 2.0f - 1.0f;
    float3 n2 = normalMap.Sample(wrapSampler, uv * 1.7f - scroll * 1.3f).xyz * 2.0f - 1.0f;
    float3 detail = normalize(float3(n1.xy + n2.xy, n1.z * n2.z)); // blend the two
    detail.xy *= normalMapStrength;
    // tangent space -> world: x along the tangent, y along the binormal, z along the wave normal
    float3 t = normalize(input.worldTangent);
    float3 b = normalize(input.worldBinormal);
    float3 n = normalize(t * detail.x + b * detail.y + waveNormal * detail.z);

    // ---- step 4: refraction
    // where this pixel is on the screen textures (0-1)
    float2 screenUV = input.clipPosition.xy / input.clipPosition.w;
    screenUV = screenUV * float2(0.5f, -0.5f) + 0.5f;

    // push the UV around with the normal = wobbly
    float2 refractUV = screenUV + n.xz * refractionStrength;

    // if the pushed UV lands on something IN FRONT of the water, don't use it (no leaking)
    float refractSceneDepth = depthMap.Sample(clampSampler, refractUV).r * maxDepth;
    if (refractSceneDepth < input.viewDepth)
    {
        refractUV = screenUV;
    }
    float3 refracted = sceneMap.Sample(clampSampler, refractUV).rgb;

    // how much water is between the surface and the thing behind it
    float sceneDepth = depthMap.Sample(clampSampler, refractUV).r * maxDepth;
    float waterDepth = max(sceneDepth - input.viewDepth, 0.0f);
    float deep = saturate(waterDepth / depthRange);

    // shallow: see the scene with a tint. deep: just the deep color
    float3 underwater = lerp(refracted * shallowColor.rgb, deepColor.rgb, deep);

    // ---- step 3: light it
    float3 light = -normalize(lightDirection);
    float3 viewDir = normalize(cameraPosition - input.worldPosition);
    float diffuse = saturate(dot(n, light));
    float3 halfVector = normalize(light + viewDir);
    float specular = pow(saturate(dot(n, halfVector)), shininess);
    // Fresnel: looking straight down = see into the water, looking across = see the sky
    float fresnel = pow(1.0f - saturate(dot(n, viewDir)), fresnelPower);

    float3 color = lerp(underwater, skyColor.rgb, fresnel);
    color *= (lightAmbient.rgb + lightDiffuse.rgb * diffuse) * 0.5f + 0.5f;
    color += specular * lightSpecular.rgb;

    // ---- step 5: foam
    // contact: the thing behind the water is very close = shore or an object touching the water
    float sceneDepthStraight = depthMap.Sample(clampSampler, screenUV).r * maxDepth;
    float contactFoam = 1.0f - saturate((sceneDepthStraight - input.viewDepth) / foamDepth);
    // crest: high wave tops
    float crestFoam = saturate((input.waveHeight - crestFoamHeight) * 10.0f);
    // ripple rings: the tops of each ring get a thin line of foam so the rings are easy to see
    float rippleFoam = saturate((input.rippleHeight / max(rippleStrength, 0.0001f) - 0.6f) * 2.5f);
    float foamTarget = saturate(contactFoam + crestFoam + rippleFoam) * foamAmount;
    // noise breaks it into bubbly patches: more foam = lower cutoff
    float noise = Fbm(input.worldPosition.xz * foamNoiseScale + float2(time * 0.3f, time * 0.2f));
    float foam = smoothstep(1.0f - foamTarget - 0.05f, 1.0f - foamTarget + 0.05f, noise) * step(0.01f, foamTarget);
    color = lerp(color, foamColor.rgb * (diffuse * 0.5f + 0.5f), foam);

    // ---- debug views (View Layer in ImGui)
    if (viewMode == 1) return float4(n * 0.5f + 0.5f, 1.0f);
    if (viewMode == 2) return float4(deep.xxx, 1.0f);
    if (viewMode == 3) return float4(foam.xxx, 1.0f);
    if (viewMode == 4) return float4(refracted, 1.0f);

    // fully opaque: the refraction already shows what is behind the water
    return float4(color, 1.0f);
}
