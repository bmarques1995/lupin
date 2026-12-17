struct PSInput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD;
};

struct VSInput
{
    uint vertexID : SV_VertexID;
    uint instanceID : SV_InstanceID;
};

cbuffer Dimensions : register(b0)
{
    float2 m_ImageDimensions;
    float2 m_ScreenDimensions;
};

PSInput vs_main(VSInput input)
{
    PSInput output;

    //GlyphInstance glyph = GlyphBuffer[input.instanceID];

    float2 corners[4] =
    {
        float2(-1.0f, -1.0f),
        float2(-1.0f, 1.0f),
        float2(1.0f, -1.0f),
        float2(1.0f, 1.0f),
    };

    float2 outTexcoords[4] =
    {
        float2(0.0f, 1.0f),
        float2(0.0f, 0.0f),
        float2(1.0f, 1.0f),
        float2(1.0f, 0.0f),
    };

    float2 corner = corners[input.vertexID];

    /*float2 position = lerp(
        glyph.planeMin,
        glyph.planeMax,
        corner
    );

    position += glyph.position;

    float2 uv = lerp(
        glyph.uvMin,
        glyph.uvMax,
        corner
    );*/

    output.position = float4(corner, 0.0f, 1.0f);
    //output.texcoord = uv;
    output.texcoord = outTexcoords[input.vertexID];

    return output;
}

float4 ps_main(PSInput input) : SV_TARGET0
{
    return float4(input.texcoord, 0.0f, 1.0f);
}
