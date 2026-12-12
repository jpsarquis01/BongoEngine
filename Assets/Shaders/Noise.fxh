// Noise helpers shared by Lava.fx and HeatHaze.fx (#include "Noise.fxh")
// Everything here is procedural: no textures, just math on the position.

// random number 0-1 from a 2D point (always the same for the same point)
float Hash(float2 p)
{
    return frac(sin(dot(p, float2(127.1f, 311.7f))) * 43758.5453f);
}

// random 2D point 0-1 from a 2D point
float2 Hash2(float2 p)
{
    return frac(sin(float2(dot(p, float2(127.1f, 311.7f)), dot(p, float2(269.5f, 183.3f)))) * 43758.5453f);
}

// value noise: random values on a grid, smoothly blended in between
float ValueNoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0f - 2.0f * f);   // smooth curve instead of a straight line
    float a = Hash(i);
    float b = Hash(i + float2(1.0f, 0.0f));
    float c = Hash(i + float2(0.0f, 1.0f));
    float d = Hash(i + float2(1.0f, 1.0f));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// fbm: 4 layers of noise, each twice as small and half as strong = natural, cloudy detail
float Fbm(float2 p)
{
    float value = 0.0f;
    float amplitude = 0.5f;
    for (int i = 0; i < 4; ++i)
    {
        value += ValueNoise(p) * amplitude;
        p *= 2.0f;
        amplitude *= 0.5f;
    }
    return value;
}

// Voronoi: every grid cell has one random point. For pixel p:
//   x = distance to the closest point (center of a "plate")
//   y = distance to the edge between the 2 closest plates (small = on a crack)
//   z = random id of the closest cell (0-1), so each plate can be a bit different
float3 Voronoi(float2 p)
{
    float2 cell = floor(p);
    float2 f = frac(p);

    float closest = 10.0f;
    float secondClosest = 10.0f;
    float id = 0.0f;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            float2 neighbour = float2(x, y);
            float2 point2 = Hash2(cell + neighbour);
            float dist = length(neighbour + point2 - f);
            if (dist < closest)
            {
                secondClosest = closest;
                closest = dist;
                id = Hash(cell + neighbour);
            }
            else if (dist < secondClosest)
            {
                secondClosest = dist;
            }
        }
    }
    return float3(closest, secondClosest - closest, id);
}
