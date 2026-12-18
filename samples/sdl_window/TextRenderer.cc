#include "TextRenderer.hh"
#include <artery-font/std-artery-font.h>
#include <artery-font/stdio-serialization.h>
#include "FontExporter.hh"
#include <stdexcept>
#include <filesystem>
#include "PNGIO.hh"

namespace fs = std::filesystem;

Lupin::TextRenderer::TextRenderer(std::string_view fontName, std::initializer_list<GlyphRange> ranges,
    uint32_t screenWidth, uint32_t screenHeight) :
    m_ScreenWidth(screenWidth),
    m_ScreenHeight(screenHeight),
    m_FontSize(12.0f)
{
    bool casted = Lupin::FontExporter::ExportFont(fontName,
        ranges, Lupin::GlyphExportFormat::ARTERY);

    artery_font::StdArteryFont<float> arfont;

    if (casted)
    {
        ReadArtery(&arfont, fontName);
    }

    else
    {
        throw std::runtime_error("Font not casted");
    }

    for (size_t i = 0; i < arfont.variants.length(); ++i)
    {
        const auto& variant = arfont.variants[i];
        for (size_t j = 0; j < variant.glyphs.length(); ++j)
        {
            const auto& glyph = variant.glyphs[j];
            const auto& image = arfont.images[glyph.image];
            Lupin::Glyph nativeGlyph(glyph, image);
            m_Glyphs.insert_or_assign(glyph.codepoint, nativeGlyph);
        }
        break;
    }

    Lupin::RawBuffer pngInBuffer((uint8_t*)arfont.images[0].data, arfont.images[0].data.length());
    Lupin::PNGIO::ReadPNGFromMemory(&m_Texture, &m_TextureWidth, &m_TextureHeight, &pngInBuffer, 4);
}

Lupin::TextRenderer::~TextRenderer()
{}

void Lupin::TextRenderer::ExportTexture(RawBuffer* buffer, uint32_t * width, uint32_t * height)
{
    *width = m_TextureWidth;
    *height = m_TextureHeight;
    buffer->ResetBuffer(m_Texture.GetConstBuffer(), m_Texture.GetBufferSize());
}

uint32_t Lupin::TextRenderer::PushTextToSBuffer(std::vector<Lupin::GlyphInstance>* buffer, std::u8string_view text, const Eigen::Vector2f& padding)
{
    uint32_t instanceCount = 0;
    buffer->clear();
    Eigen::Vector2f startPos = { padding(0), static_cast<float>(m_ScreenHeight) - m_FontSize - padding(1) };
    for (auto it = text.begin(); it != text.end(); it++)
    {

        uint32_t code = GetCodeFromMultiChar(&it, text.end());
        if (code == 10)
        {
            startPos(0) = padding(0);
            startPos(1) -= m_FontSize;
        }
        else
        {
            GlyphInstance gInstance;
            auto glyphIt = m_Glyphs.find(code);
            if (glyphIt == m_Glyphs.end())
            {
                glyphIt = m_Glyphs.find('?');
            }
            gInstance.position = startPos;
            gInstance.uvMin = glyphIt->second.GetUVMin();
            gInstance.uvMax = glyphIt->second.GetUVMax();
            gInstance.planeMin = m_FontSize * glyphIt->second.GetPlaneMin();
            gInstance.planeMax = m_FontSize * glyphIt->second.GetPlaneMax();
            startPos(0) += glyphIt->second.GetHAdvance() * m_FontSize;
            buffer->push_back(gInstance);
            instanceCount++;
        }
    }

    return instanceCount;
}

void Lupin::TextRenderer::SetFontSize(float size)
{
    m_FontSize = size;
}

void Lupin::TextRenderer::SetScreenDimensions(uint32_t width, uint32_t height)
{
    m_ScreenWidth = width;
    m_ScreenHeight = height;
}

void Lupin::TextRenderer::ReadArtery(artery_font::StdArteryFont<float>*arfont, std::string_view font_name)
{
    fs::path name = fs::path(font_name).parent_path() / (fs::path(font_name).stem().string() + ".arfont");
    std::string artery_font_name = name.string();
    FILE* arteryFile;

#ifdef LUPIN_MSVC
    fopen_s(&arteryFile, artery_font_name.c_str(), "rb");
#else
    arteryFile = fopen(artery_font_name.c_str(), "rb");
#endif


    bool ok = artery_font::read(*arfont, arteryFile);

    if (!ok)
    {
        OutputDebugStringA("Error reading font");
        std::exit(65);
    }

    OutputDebugStringA("Font loaded successfully\n");
}

//000 1110 0001
uint32_t Lupin::TextRenderer::GetCodeFromMultiChar(std::u8string_view::const_iterator* element, std::u8string_view::const_iterator end)
{
    uint32_t code = **element;
    if (code >= 128)
    {
        constexpr uint32_t step = 6;
        uint32_t offset = 6;
        uint32_t firstMod = 5;
        //2 bytes
        if (code >= 0xc0 && code < 0xe0)
        {
            offset = 6;
            firstMod = 5;
        }
        //3 bytes
        if (code >= 0xe0 && code < 0xf0)
        {
            offset = 12;
            firstMod = 4;
        }
        //4 bytes
        if (code >= 0xf0)
        {
            offset = 18;
            firstMod = 3;
        }

        code %= (1 << firstMod);
        code <<= offset;

        while (offset > 0)
        {
            if((*element + 1) != end)
                (*element)++;
            uint32_t nextCode = **element;
            nextCode %= (1 << step);
            offset -= step;
            code += nextCode << offset;
            
        }
    }
    return code;
}
