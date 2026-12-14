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
    float4 m_FillColor; // Cor principal do texto (ex: float4(1, 1, 1, 1))
    float4 m_OutlineColor; // Cor do contorno (ex: float4(0, 0, 0, 1))
    float m_OutlineWidth; // Espessura do contorno de 0.0 a 0.5 (ex: 0.25)
    float m_PxRange;
    float2 m_Padding;
};

Texture2D ShaderTexture : register(t0);
SamplerState SampleType : register(s0);

PSInput vs_main(VSInput input)
{
    PSInput output;
    output.position = float4(input.position, 0.0, 1.0);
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

    float4 u_fillColor = float4(1, 1, 1, 1); // Cor principal do texto (ex: float4(1, 1, 1, 1))
    float4 u_outlineColor = float4(0, 0, 0, 1); // Cor do contorno (ex: float4(0, 0, 0, 1))
    float u_outlineWidth = 0.25f; // Espessura do contorno de 0.0 a 0.5 (ex: 0.25)
    float u_pxRange = 2.0f; // Pixel Range usado ao gerar a textura (ex: 4.0 ou 8.0)
        

    // Lê a textura MTSDF (RGB = MSDF cantos vivos, A = True SDF contorno)
    float4 mtsdf = ShaderTexture.SampleLevel(SampleType, input.texcoord, 0.0f);
    
    // 1. Distância com cantos vivos (RGB) para o preenchimento
    float sdFill = median(mtsdf.r, mtsdf.g, mtsdf.b);
    
    // 2. Distância euclidiana real (Alpha) para o contorno externo sem artefatos
    float sdOutline = mtsdf.a;
    
    // Converte as distâncias normalizadas (0..1) para pixels reais na tela
    float pxRange = screenPxRange(input.texcoord, u_pxRange);
    float screenPxDistanceFill = pxRange * (sdFill - 0.5);
    float screenPxDistanceOutline = pxRange * (sdOutline - (0.5 - u_outlineWidth));
    
    // Calcula a opacidade suavizada (anti-aliasing de 1 pixel exato na tela)
    float fillAlpha = saturate(screenPxDistanceFill + 0.5);
    float outlineAlpha = saturate(screenPxDistanceOutline + 0.5);
    
    // Descarta pixels totalmente transparentes
    clip(outlineAlpha - 0.0001);
    
    // Combina a cor do contorno no fundo com a cor do preenchimento por cima
    float4 bg = float4(u_outlineColor.rgb, 0.0);
    float4 color = lerp(bg, u_outlineColor, outlineAlpha);
    color = lerp(color, u_fillColor, fillAlpha);
    
    return color;
}
