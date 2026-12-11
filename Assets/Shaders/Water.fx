// Water Effect
// Step 1: flat see-through water grid.
// Step 2: Gerstner waves move the grid in the VS, and give us the normal.
// Next steps add: lighting, refraction, foam, object ripples.

static const float PI = 3.14159265f;
static const int MaxWaves = 4;

cbuffer TransformBuffer : register(b0)
{
    matrix world;
    matrix viewProj;
}

cbuffer WaterBuffer : register(b1)
{
    float4 waterColor;          // a = opacity
    float4 waves[MaxWaves];     // xy = direction, z = steepness (0-1), w = wavelength
    float4 waveSpeeds;          // speed of each wave
    float time;
    int waveCount;
    int showNormals;            // debug view: normal as a color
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
    float2 texCoord : TEXCOORD2;
};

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

    float k = 2.0f * PI / wavelength;           // how many waves fit in 1 unit
    float a = steepness / k;                    // height of the wave
    float f = k * (dot(d, p.xz) - speed * time); // where on the wave this point is

    float sinF = sin(f);
    float cosF = cos(f);

    // slope of the surface (the derivative of the movement below)
    tangent += float3(-d.x * d.x * steepness * sinF, d.x * steepness * cosF, -d.x * d.y * steepness * sinF);
    binormal += float3(-d.x * d.y * steepness * sinF, d.y * steepness * cosF, -d.y * d.y * steepness * sinF);

    // sideways (xz) toward the crest, and up/down (y)
    return float3(d.x * a * cosF, a * sinF, d.y * a * cosF);
}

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
    float3 normal = normalize(cross(binormal, tangent));

    VS_OUTPUT output;
    output.position = mul(float4(worldPosition, 1.0f), viewProj);
    output.worldPosition = worldPosition;
    output.worldNormal = normal;
    output.texCoord = input.texCoord;
    return output;
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    float3 n = normalize(input.worldNormal);

    if (showNormals != 0)
    {
        return float4(n * 0.5f + 0.5f, 1.0f);
    }

    // TEMPORARY simple light so the waves are visible. Step 3 replaces this with real lighting.
    float3 lightDirection = normalize(float3(1.0f, -1.0f, 1.0f));
    float diffuse = saturate(dot(n, -lightDirection));
    float3 color = waterColor.rgb * (0.4f + 0.6f * diffuse);
    return float4(color, waterColor.a);
}
