// Impact frame shader: anime style hit frame made from 3 fullscreen passes
// mode 1 Ink:       scene -> 2 or 3 flat tones (+ ink edge lines), character mask stored in alpha
// mode 2 Burst:     adds lines (radial, speed, aura or contours), ink splash and blobs
// mode 3 Composite: color palette, invert, accent lines, outline, white flash, shake

cbuffer ImpactFrameBuffer : register(b0)
{
    int mode;
    float time;
    float aspect;
    int lineStyle;          // 0 radial, 1 speed, 2 aura, 3 contours

    float2 hitPoint;
    float lineCount;
    float lineStrength;

    float splashSize;
    float blobAmount;
    float outlineSize;
    float shake;

    float flash;
    float invert;
    float2 texelSize;

    float thresholdDark;    // below this = shadow tone
    float thresholdLight;   // above this = paper tone, in between = mid tone
    float edgeThreshold;
    float lineAngle;        // direction of speed lines (radians)

    float auraSize;
    float ringCount;
    float usePosterize;     // layer switches: 1 = on, 0 = off
    float useEdgeLines;

    float useLines;
    float useSplash;
    float useBlobs;
    float useOutline;

    float useAccentLines;
    float usePalette;
    float padding0;
    float padding1;

    float4 shadowColor;
    float4 midColor;
    float4 paperColor;
    float4 accentColor;
};

Texture2D textureMap0 : register(t0);
Texture2D textureMap1 : register(t1);
Texture2D textureMap2 : register(t2);
Texture2D textureMap3 : register(t3);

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

// ---------- helpers ----------

// random number 0-1 from one number
float Hash11(float p)
{
    p = frac(p * 0.1031f);
    p *= p + 33.33f;
    p *= p + p;
    return frac(p);
}

// random number 0-1 from two numbers
float Hash21(float2 p)
{
    float3 p3 = frac(float3(p.xyx) * 0.1031f);
    p3 += dot(p3, p3.yzx + 33.33f);
    return frac((p3.x + p3.y) * p3.z);
}

// smooth random (value noise) in 2D
float Noise2D(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0f - 2.0f * f);
    float a = Hash21(i);
    float b = Hash21(i + float2(1.0f, 0.0f));
    float c = Hash21(i + float2(0.0f, 1.0f));
    float d = Hash21(i + float2(1.0f, 1.0f));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// smooth random around a circle, repeats every "period" so there is no seam
float NoiseLoop(float x, float period, float seed)
{
    float i = floor(x);
    float f = frac(x);
    float u = f * f * (3.0f - 2.0f * f);
    float a = Hash11(fmod(i, period) + seed);
    float b = Hash11(fmod(i + 1.0f, period) + seed);
    return lerp(a, b, u);
}

float Luminance(float3 color)
{
    return dot(color, float3(0.299f, 0.587f, 0.114f));
}

// tone 0 = shadow, 0.5 = mid, 1 = paper (blends in between when posterize is off)
float3 PaletteColor(float tone)
{
    if (tone < 0.5f)
    {
        return lerp(shadowColor.rgb, midColor.rgb, tone * 2.0f);
    }
    return lerp(midColor.rgb, paperColor.rgb, tone * 2.0f - 1.0f);
}

// ---------- shaders ----------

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
    float4 finalColor = 0.0f;

    if (mode == 0) // none
    {
        finalColor = textureMap0.Sample(textureSampler, uv);
    }
    else if (mode == 1) // ink
    {
        float4 sceneColor = textureMap0.Sample(textureSampler, uv);
        float4 maskColor = textureMap1.Sample(textureSampler, uv);

        // the mask target is cleared to alpha 0, characters write alpha 1
        float mask = step(0.5f, maskColor.a);

        // posterize: 3 flat tones (shadow, mid, paper)
        float lum = Luminance(sceneColor.rgb);
        float tone = lum;
        if (usePosterize > 0.5f)
        {
            tone = (lum < thresholdDark) ? 0.0f : ((lum < thresholdLight) ? 0.5f : 1.0f);
        }

        // edge lines: big brightness change between neighbours = draw an ink line
        if (useEdgeLines > 0.5f)
        {
            float lumRight = Luminance(textureMap0.Sample(textureSampler, uv + float2(texelSize.x, 0.0f)).rgb);
            float lumLeft = Luminance(textureMap0.Sample(textureSampler, uv - float2(texelSize.x, 0.0f)).rgb);
            float lumUp = Luminance(textureMap0.Sample(textureSampler, uv - float2(0.0f, texelSize.y)).rgb);
            float lumDown = Luminance(textureMap0.Sample(textureSampler, uv + float2(0.0f, texelSize.y)).rgb);
            float edge = abs(lumRight - lumLeft) + abs(lumUp - lumDown);
            if (edge > edgeThreshold)
            {
                tone = 0.0f;
            }
        }
        finalColor = float4(tone, tone, tone, mask);
    }
    else if (mode == 2) // burst
    {
        float4 inkColor = textureMap0.Sample(textureSampler, uv);
        float mask = inkColor.a;
        float background = inkColor.r;

        // polar coordinates around the hit point
        float2 p = uv - hitPoint;
        p.x *= aspect;
        float dist = length(p);
        float angle01 = atan2(p.y, p.x) / 6.283185f + 0.5f;

        // ink splash: a circle with a noisy, spiky edge
        float jag = NoiseLoop(angle01 * 64.0f, 64.0f, floor(time * 12.0f));
        float splashRadius = splashSize * (0.4f + 0.9f * jag * jag);
        float splash = (1.0f - step(splashRadius, dist)) * useSplash;

        // ink blobs: noise stretched along the radius, so they look like they fly outwards
        float blobNoise = Noise2D(float2(angle01 * 24.0f, dist * 5.0f - time * 3.0f));
        float blobs = step(1.0f - blobAmount, blobNoise) * step(splashRadius, dist) * useBlobs;

        background *= 1.0f - max(splash, blobs);

        float lines = 0.0f;
        float lineId = 0.0f;
        if (useLines > 0.5f)
        {
            if (lineStyle == 0) // radial: slices of a circle around the hit point
            {
                float slice = angle01 * lineCount;
                lineId = floor(slice);
                float lineWidth = 0.1f + 0.35f * Hash11(lineId * 1.9f);
                float lineStart = 0.08f + Hash11(lineId * 3.7f + time) * 0.35f;
                lines = step(1.0f - lineStrength, Hash11(lineId + time * 7.13f));
                lines *= step(lineStart, dist);
                lines *= step(abs(frac(slice) - 0.5f), lineWidth);
            }
            else if (lineStyle == 1) // speed: parallel dashes in one direction
            {
                float2 dir = float2(cos(lineAngle), sin(lineAngle));
                float along = dot(p, dir);
                float across = dot(p, float2(-dir.y, dir.x));
                float slice = across * lineCount * 0.5f + 1000.0f;
                lineId = floor(slice);
                float lineWidth = 0.1f + 0.35f * Hash11(lineId * 1.9f);
                float dash = frac(along * 1.5f + Hash11(lineId * 5.3f) + time * 4.0f);
                lines = step(1.0f - lineStrength, Hash11(lineId + time * 7.13f));
                lines *= step(dash, 0.6f);
                lines *= step(abs(frac(slice) - 0.5f), lineWidth);
            }
            else // aura or contours: shapes that follow the characters
            {
                // walk from this pixel toward the hit point until we touch a character
                // objectDist: 0 = right next to the character, 1 = too far / no character
                float2 stepDir = normalize(hitPoint - uv + 0.0001f);
                float objectDist = 1.0f;
                [loop]
                for (int i = 1; i <= 24; ++i)
                {
                    float2 sampleUV = uv + stepDir * (auraSize * i / 24.0f);
                    if (textureMap0.SampleLevel(textureSampler, sampleUV, 0.0f).a > 0.5f)
                    {
                        objectDist = i / 24.0f;
                        break;
                    }
                }
                float nearObject = 1.0f - step(0.999f, objectDist);

                if (lineStyle == 2) // aura: spiky dark flames coming off the silhouette
                {
                    float flame = 0.3f + 0.7f * NoiseLoop(angle01 * 32.0f, 32.0f, floor(time * 12.0f));
                    float inFlame = step(objectDist, flame) * nearObject;
                    float flameTip = step(flame * 0.6f, objectDist);   // outer part of the flame
                    float flameTone = flameTip * 0.5f;                // dark core, mid color tips
                    background = lerp(background, flameTone, inFlame);
                }
                else // contours: wavy rings that copy the character's shape
                {
                    float wobble = Noise2D(float2(angle01 * 20.0f, time)) * 0.3f;
                    float ring = step(0.5f, frac(objectDist * ringCount - time * 2.0f + wobble));
                    lines = ring * nearObject;
                }
            }
        }

        // lines flip the color under them (black on white, white on black)
        background = (lines > 0.5f) ? 1.0f - background : background;

        // character keeps its own ink on top
        float result = lerp(background, inkColor.r, mask);

        // some lines get the accent color later (stored in green)
        float accentLine = lines * step(0.8f, Hash11(lineId * 7.1f + 0.5f)) * (1.0f - mask);
        finalColor = float4(result, accentLine, 0.0f, mask);
    }
    else if (mode == 3) // composite
    {
        // tiny screen shake
        float2 shakeOffset = (float2(Hash11(time * 13.1f), Hash11(time * 27.7f)) - 0.5f) * shake;
        float2 shakeUV = uv + shakeOffset;
        float4 burstColor = textureMap0.Sample(textureSampler, shakeUV);

        float tone = burstColor.r;
        if (invert > 0.5f)
        {
            tone = 1.0f - tone;
        }

        // tone -> color
        float3 color = tone;
        if (usePalette > 0.5f)
        {
            color = PaletteColor(tone);
        }

        // accent colored lines
        color = lerp(color, accentColor.rgb, burstColor.g * useAccentLines);

        // outline: if a nearby pixel is character but this one is not, we are on the rim
        if (useOutline > 0.5f)
        {
            float2 offset = texelSize * outlineSize;
            float nearMask = 0.0f;
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV + float2(offset.x, 0.0f)).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV - float2(offset.x, 0.0f)).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV + float2(0.0f, offset.y)).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV - float2(0.0f, offset.y)).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV + offset * 0.7f).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV - offset * 0.7f).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV + float2(offset.x, -offset.y) * 0.7f).a);
            nearMask = max(nearMask, textureMap0.Sample(textureSampler, shakeUV + float2(-offset.x, offset.y) * 0.7f).a);
            float rim = saturate(nearMask - burstColor.a);
            color = lerp(color, accentColor.rgb, rim);
        }

        // white flash on the first frames
        color = lerp(color, 1.0f, flash);
        finalColor = float4(color, 1.0f);
    }
    return finalColor;
}
