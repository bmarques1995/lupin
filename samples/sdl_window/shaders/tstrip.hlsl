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

struct GlyphInstance
{
    float2 position;

    float2 planeMin;
    float2 planeMax;

    float2 uvMin;
    float2 uvMax;
};

StructuredBuffer<GlyphInstance> GlyphBuffer : register(t0);
Texture2D ShaderTexture : register(t1);
SamplerState SampleType : register(s0);

cbuffer ProjectionBuffer : register(b1)
{
    float4x4 m_Projection;
};

cbuffer msdf : register(b2)
{
    float4 m_FillColor;
    float4 m_OutlineColor;
    float m_OutlineWidth;
    float m_PxRange;
    float2 m_Padding;
};

PSInput vs_main(VSInput input)
{
    PSInput output;

    GlyphInstance glyph = GlyphBuffer[input.instanceID];

    float2 corners[4] =
    {
        float2(0.0, 0.0),
        float2(0.0, 1.0),
        float2(1.0, 0.0),
        float2(1.0, 1.0),
    };

    float2 corner = corners[input.vertexID];
    //corner.y *= -1.0f;
    
    float2 position = lerp(
        glyph.planeMin,
        glyph.planeMax,
        corner
    );

    position += glyph.position;

    float2 uv = lerp(
        glyph.uvMin,
        glyph.uvMax,
        corner
    );

    output.position = mul(
        float4(position, 0.0, 1.0),
        m_Projection
    );

    output.texcoord = uv;

    return output;
}

// Calcula a mediana dos três canais RGB
float median(float r, float g, float b)
{
    return max(min(r, g), min(max(r, g), b));
}

// Calcula quantos pixels de tela correspondem ao alcance do SDF na textura
float screenPxRange(float2 texCoord, float pxRange)
{
    uint texWidth, texHeight;
    ShaderTexture.GetDimensions(texWidth, texHeight);
    
    float2 unitRange = float2(pxRange, pxRange) / float2(texWidth, texHeight);
    float2 screenTexSize = float2(1.0, 1.0) / fwidth(texCoord);
    return max(0.5 * dot(unitRange, screenTexSize), 1.0);
}

float4 ps_main(PSInput input) : SV_TARGET0
{
    // Lê a textura MTSDF (RGB = MSDF cantos vivos, A = True SDF contorno)
    float2 uv = input.texcoord;
    uv.y = 1.0f - uv.y;
    float4 mtsdf = ShaderTexture.SampleLevel(SampleType, uv, 0.0f);
    
    // 1. Distância com cantos vivos (RGB) para o preenchimento
    float sdFill = median(mtsdf.r, mtsdf.g, mtsdf.b);
    
    // 2. Distância euclidiana real (Alpha) para o contorno externo sem artefatos
    float sdOutline = mtsdf.a;
    
    // Converte as distâncias normalizadas (0..1) para pixels reais na tela
    float pxRange = screenPxRange(uv, m_PxRange);
    float screenPxDistanceFill = pxRange * (sdFill - 0.5);
    float screenPxDistanceOutline = pxRange * (sdOutline - (0.5 - m_OutlineWidth));
    
    // Calcula a opacidade suavizada (anti-aliasing de 1 pixel exato na tela)
    float fillAlpha = saturate(screenPxDistanceFill + 0.5);
    float outlineAlpha = saturate(screenPxDistanceOutline + 0.5);
    
    // Descarta pixels totalmente transparentes
    clip(outlineAlpha - 0.0001);
    
    // Combina a cor do contorno no fundo com a cor do preenchimento por cima
    float4 bg = float4(m_OutlineColor.rgb, 0.0);
    float4 color = lerp(bg, m_OutlineColor, outlineAlpha);
    color = lerp(color, m_FillColor, fillAlpha);
    
    return color;
}
