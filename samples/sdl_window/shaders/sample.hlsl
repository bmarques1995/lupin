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

cbuffer m : register(b0)
{
    float4x4 m_Model;
};

cbuffer vp : register(b1)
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

Texture2D ShaderTexture : register(t0);
SamplerState SampleType : register(s0);

PSInput vs_main(VSInput input)
{
    PSInput output;
    float4 tempPos = float4(input.position, 0.0, 1.0);
    output.position = mul(tempPos, m_Projection);
    output.texcoord = input.texcoord;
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
    float4 mtsdf = ShaderTexture.SampleLevel(SampleType, uv, 0.0f);
    
    // 1. Distância com cantos vivos (RGB) para o preenchimento
    float sdFill = median(mtsdf.r, mtsdf.g, mtsdf.b);
    
    // 2. Distância euclidiana real (Alpha) para o contorno externo sem artefatos
    float sdOutline = mtsdf.a;
    
    // Converte as distâncias normalizadas (0..1) para pixels reais na tela
    float pxRange = screenPxRange(input.texcoord, m_PxRange);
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
