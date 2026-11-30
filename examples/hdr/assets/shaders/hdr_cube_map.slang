static const float2 INV_ATAN = float2(0.15915494309, 0.31830988618); // 1/(2*PI), 1/PI

float3 GetCubemapDirection(uint face, float2 uv)
{
    switch (face)
    {
    case 0:
        return normalize(float3(1.0, -uv.y, -uv.x)); // +X (Right)
    case 1:
        return normalize(float3(-1.0, -uv.y, uv.x)); // -X (Left)
    case 2:
        return normalize(float3(uv.x, 1.0, uv.y)); // +Y (Top)
    case 3:
        return normalize(float3(uv.x, -1.0, -uv.y)); // -Y (Bottom)
    case 4:
        return normalize(float3(uv.x, -uv.y, 1.0)); // +Z (Front)
    case 5:
        return normalize(float3(-uv.x, -uv.y, -1.0)); // -Z (Back)
    default:
        return float3(0.0);
    }
}

float2 DirectionToEquirectUV(float3 dir)
{
    float2 uv = float2(atan2(dir.z, dir.x), asin(clamp(dir.y, -1.0, 1.0)));
    uv *= INV_ATAN;
    uv += 0.5;
    uv.y = 1.0 - uv.y;
    return uv;
}

[shader("compute")]
[numthreads(16, 16, 1)]
void computeMain(uint3 dispatchThreadID: SV_DispatchThreadID, Texture2D hdr, SamplerState sampler,
                 RWTexture2DArray<float4> cubeMap)
{
    uint width, height, layers;
    cubeMap.GetDimensions(width, height, layers);

    if (dispatchThreadID.x >= width || dispatchThreadID.y >= height)
    {
        return;
    }

    // Convert pixel coord [0..size-1] to normalized [-1..1]
    float2 uv = (float2(dispatchThreadID.xy) + 0.5) / float2(width, height) * 2.0 - 1.0;

    float3 dir = GetCubemapDirection(dispatchThreadID.z, uv);
    float2 equirectUV = DirectionToEquirectUV(dir);

    // SampleLevel is required in compute shaders since implicit derivatives don't exist
    float4 color = hdr.SampleLevel(sampler, equirectUV, 0.0);
    cubeMap[dispatchThreadID] = color;
}
