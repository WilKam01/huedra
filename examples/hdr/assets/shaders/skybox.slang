struct VSOutput
{
    float4 position : SV_Position;
    float3 worldDir : TEXCOORD0;
};

static const float2 QUAD_POS[6] = {
    float2(-1.0, -1.0), // Top-Left
    float2( 1.0, -1.0), // Top-Right
    float2( 1.0,  1.0), // Bottom-Right
    float2(-1.0,  1.0), // Bottom-Left
    float2(-1.0, -1.0), // Top-Left
    float2( 1.0,  1.0), // Bottom-Right
};

struct Camera
{
    float4x4 invView;
    float4x4 invProj;
};

[shader("vertex")]
VSOutput vertexMain(uint vertexID: SV_VertexID, ConstantBuffer<Camera> cam)
{
    VSOutput output;
    float2 uv = float2((vertexID << 1) & 2, vertexID & 2);
    float2 ndc = uv * 2.0 - 1.0;
    output.position = float4(ndc, 1.0, 1.0);

    float4 viewPos4 = mul(cam.invProj, float4(ndc, 1.0, 1.0));
    float3 viewPos = viewPos4.xyz / viewPos4.w;
    output.worldDir = mul(cam.invView, float4(viewPos, 0.0)).xyz;

    return output;
}

float3 ToneMapACES(float3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

[shader("fragment")]
float4 fragmentMain(VSOutput input, TextureCube cubeMap, SamplerState sampler) : SV_Target
{
    float3 hdrColor = cubeMap.Sample(sampler, normalize(input.worldDir)).rgb;

    float3 color = ToneMapACES(hdrColor);
    color = pow(color, 1.0 / 2.2);

    return float4(color, 1.0);
}
