struct CameraBuffer 
{
    float4x4 viewProj;
};

struct VSInput 
{
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
    float3 normal : NORMAL;
};

struct VSOutput 
{
    float4 position : SV_Position;
    float3 fragPosition : TEXCOORD0;
    float2 fragUv : TEXCOORD1;
    float3 fragNormal : TEXCOORD2;
};

[shader("vertex")]
VSOutput vertexMain(VSInput input, uniform float4x4 model, ConstantBuffer<CameraBuffer> camera)
{
    VSOutput output;
    output.position = mul(camera.viewProj, mul(model, float4(input.position, 1.0)));
    output.fragPosition = input.position;
    output.fragUv = input.uv;
    output.fragNormal = mul(camera.viewProj, mul(model, float4(input.normal, 0.0))).xyz;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input, Texture2D tex, SamplerState sampler) : SV_Target 
{
    return float4(1.0);
}