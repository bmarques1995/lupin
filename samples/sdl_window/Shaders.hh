#pragma once

namespace TextShaders
{
    constexpr const char* FullShader = R"(
struct VSInput
{
    float2 position : POSITION;
    float2 texcoord : TEXCOORD;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD;
};

/*
ConstantBuffer<cbuffer> : register(b0)
{
    float4x4 projection;
};*/
Texture2D ShaderTexture : register(t0);
SamplerState SampleType : register(s0);

PSInput vs_main(VSInput input)
{
    PSInput output;
    output.position = float4(input.position, 0.0, 1.0);
    output.texcoord = input.texcoord;
    return output;
}

float4 ps_main(PSInput input) : SV_TARGET0
{
    
    /*float4 sampled = float4(1.0f, 1.0f, 1.0f, 0.0f);
    sampled.w = ShaderTexture.SampleLevel(SampleType, input.texcoord, 0.0).x;
    float4 textColor = float4(1.0, 1.0, 1.0, 1.0);
    return textColor * sampled;*/
    return float4(input.texcoord.xy, 0.0, 1.0);
}
    )";
}