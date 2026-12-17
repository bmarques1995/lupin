#include "Shader.hh"
#include "Window.hh"
#include "Buffer.hh"
#include "RawBuffer.hh"
#include "GraphicsContext.hh"
#include <stdexcept>
#include "FontExporter.hh"
#include "Texture.hh"
#include <Eigen/Eigen>
#include <artery-font/std-artery-font.h>
#include <artery-font/stdio-serialization.h>
#include "PNGIO.hh"
#include "FileHandler.hh"
#include "EigenMatrices.hh"
#include <unordered_map>
#include "Glyph.hh"

namespace fs = std::filesystem;

template<typename T>
using ArteryList = std::vector<T>;

using ArteryBytes = std::vector<uint8_t>;

using ArteryFontData = artery_font::ArteryFont<
    float,
    ArteryList,
    ArteryBytes,
    std::string
>;

struct MSDFInfo
{
    Eigen::Vector4f fontColor;
    Eigen::Vector4f outlineColor;
    //0 - Outline, 1 - PxRange
    Eigen::Vector4f OutlineAndPxRange;
};

struct GlyphInstance
{
    Eigen::Vector2f position;
    Eigen::Vector2f planeMin;
    Eigen::Vector2f planeMax;
    Eigen::Vector2f uvMin;
    Eigen::Vector2f uvMax;
};

void ReadArtery(artery_font::StdArteryFont<float>* arfont, std::string_view font_name);
int program_1(int argc, char** argv);
int program_2(int argc, char** argv);

int main(int argc, char** argv)
{
    return program_2(argc, argv);
}

void ReadArtery(artery_font::StdArteryFont<float>* arfont, std::string_view font_name)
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

int program_1(int argc, char** argv)
{
    if (argc != 2)
    {
        throw std::runtime_error("missing font file");
    }

    std::unordered_map<uint32_t, Lupin::Glyph> glyphs;

    Lupin::Window lupinWindow(800, 600, "Minha Janela SDL3");

    HWND hwnd = lupinWindow.GetWin32Handle();

    Lupin::GraphicsContext graphicsContext(hwnd, lupinWindow.GetWidth(), lupinWindow.GetHeight());
    graphicsContext.SetClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    auto device = graphicsContext.GetDevice();

    std::string shaders;
    fs::path execPath(argv[0]);
    execPath = execPath.parent_path();
    fs::path shaderPath = "sdl_sample_shaders/sample.hlsl";
    Lupin::FileHandler::ReadTextFile(execPath / shaderPath, &shaders);

    Lupin::Shader::CompileShader(shaders.c_str(), "TextShader");

    Lupin::Shader shader(device,
        {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 }
        }
    , "TextShader.vs.cso", "TextShader.ps.cso");

    std::string font_name = argv[1];
    bool casted = Lupin::FontExporter::ExportFont(font_name,
        {
            { 32, 128 }
        }, Lupin::GlyphExportFormat::ARTERY);

    artery_font::StdArteryFont<float> arfont;

    if (casted)
    {
        ReadArtery(&arfont, font_name);
    }

    else
    {
        return 0;
    }

    for (size_t i = 0; i < arfont.variants.length(); ++i)
    {
        const auto& variant = arfont.variants[i];
        for (size_t j = 0; j < variant.glyphs.length(); ++j)
        {
            const auto& glyph = variant.glyphs[j];
            const auto& image = arfont.images[glyph.image];
            Lupin::Glyph nativeGlyph(glyph, image);
            glyphs.insert_or_assign(glyph.codepoint, nativeGlyph);
        }
        break;
    }

    Lupin::RawBuffer pngInBuffer((uint8_t*)arfont.images[0].data, arfont.images[0].data.length());
    Lupin::RawBuffer pngBuffer;

    uint32_t width, height;
    Lupin::PNGIO::ReadPNGFromMemory(&pngBuffer, &width, &height, &pngInBuffer, 4);

    Lupin::Texture texture(device, pngBuffer, width, height);
    Lupin::Sampler sampler(device);


    float vertices[6 * 4] = {
         0.0f, 250.0f, 0.0f, 0.0f,
         0.0f, 0.0f, 0.0f, 1.0f,
         250.0f, 0.0f, 1.0f, 1.0f,

         0.0f, 250.0f, 0.0f, 0.0f,
         250.0f, 0.0f, 1.0f, 1.0f,
         250.0f, 250.0f, 1.0f, 0.0f
    };

    Lupin::VertexBuffer vertexBuffer(device, vertices, sizeof(float) * 4, 6);
    MSDFInfo msdfInfo;
    msdfInfo.fontColor = Eigen::Vector4f(1.0f, 1.0f, 1.0f, 1.0f);
    msdfInfo.outlineColor = Eigen::Vector4f(0.0f, 0.0f, 0.0f, 1.0f);
    msdfInfo.OutlineAndPxRange = Eigen::Vector4f(0.2f, 8.0f, 0.0f, 1.0f);
    Lupin::ConstantBuffer cBuffer(device, &msdfInfo, sizeof(MSDFInfo));
    auto ortho = Lupin::EigenMatrices::Ortho(
        0.0f, lupinWindow.GetWidth() * 1.0f,
        0.0f, lupinWindow.GetHeight() * 1.0f);
    Lupin::ConstantBuffer orthoCBuffer(device, ortho.data(), sizeof(ortho));

    while (lupinWindow.IsRunning())
    {
        auto deviceContext = graphicsContext.GetDeviceContext();
        lupinWindow.Update();
        if (lupinWindow.WasResized())
        {
            lupinWindow.ConsumeResized();
            graphicsContext.Resize(lupinWindow.GetWidth(), lupinWindow.GetHeight());
            ortho = Lupin::EigenMatrices::Ortho(
                0.0f, lupinWindow.GetWidth() * 1.0f,
                0.0f, lupinWindow.GetHeight() * 1.0f);
            orthoCBuffer.Update(deviceContext, ortho.data(), sizeof(ortho));
        }

        graphicsContext.ReceiveCommands();

        shader.Bind(deviceContext);
        shader.PushCBV(deviceContext, orthoCBuffer.Get(), 1);
        shader.PushCBV(deviceContext, cBuffer.Get(), 2);
        shader.PushSRV(deviceContext, texture.GetSRV(), 0);
        shader.PushSampler(deviceContext, sampler.GetSampler(), 0);
        vertexBuffer.Bind(deviceContext);
        deviceContext->Draw(vertexBuffer.GetVertexCount(), 0);
        graphicsContext.DispatchCommands();
        graphicsContext.Present();
    }
    return 0;
}

int program_2(int argc, char** argv)
{
    if (argc != 2)
    {
        throw std::runtime_error("missing font file");
    }

    std::unordered_map<uint32_t, Lupin::Glyph> glyphs;

    Lupin::Window lupinWindow(800, 600, "Minha Janela SDL3");

    HWND hwnd = lupinWindow.GetWin32Handle();

    Lupin::GraphicsContext graphicsContext(hwnd, lupinWindow.GetWidth(), lupinWindow.GetHeight());
    graphicsContext.SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    auto device = graphicsContext.GetDevice();
    auto deviceContext = graphicsContext.GetDeviceContext();

    std::string font_name = argv[1];
    bool casted = Lupin::FontExporter::ExportFont(font_name,
        {
            { 32, 128 }
        }, Lupin::GlyphExportFormat::ARTERY);

    artery_font::StdArteryFont<float> arfont;

    if (casted)
    {
        ReadArtery(&arfont, font_name);
    }

    else
    {
        return 0;
    }

    for (size_t i = 0; i < arfont.variants.length(); ++i)
    {
        const auto& variant = arfont.variants[i];
        for (size_t j = 0; j < variant.glyphs.length(); ++j)
        {
            const auto& glyph = variant.glyphs[j];
            const auto& image = arfont.images[glyph.image];
            Lupin::Glyph nativeGlyph(glyph, image);
            glyphs.insert_or_assign(glyph.codepoint, nativeGlyph);
        }
        break;
    }

    std::string shaders;
    fs::path execPath(argv[0]);
    execPath = execPath.parent_path();
    fs::path shaderPath = "sdl_sample_shaders/tstrip.hlsl";
    Lupin::FileHandler::ReadTextFile(execPath / shaderPath, &shaders);

    Lupin::Shader::CompileShader(shaders.c_str(), "TstripShader");

    Lupin::Shader shader(device,
        {
        }
    , "TstripShader.vs.cso", "TstripShader.ps.cso", "", D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    fs::path shaderPath2 = "sdl_sample_shaders/background.hlsl";
    Lupin::FileHandler::ReadTextFile(execPath / shaderPath2, &shaders);

    Lupin::Shader::CompileShader(shaders.c_str(), "Background");

    Lupin::Shader backgroundShader(device,
        {
        }
    , "Background.vs.cso", "Background.ps.cso", "", D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    auto ortho = Lupin::EigenMatrices::Ortho(
        0.0f, lupinWindow.GetWidth() * 1.0f,
        0.0f, lupinWindow.GetHeight() * 1.0f);
    Lupin::ConstantBuffer orthoCBuffer(device, ortho.data(), sizeof(ortho));

    Lupin::RawBuffer pngInBuffer((uint8_t*)arfont.images[0].data, arfont.images[0].data.length());
    Lupin::RawBuffer pngBuffer;

    uint32_t width, height;
    Lupin::PNGIO::ReadPNGFromMemory(&pngBuffer, &width, &height, &pngInBuffer, 4);

    Lupin::PNGIO::WritePNGFile("debug.png", &pngBuffer, width, height);

    Lupin::Texture texture(device, pngBuffer, width, height);
    Lupin::Sampler sampler(device);
    MSDFInfo msdfInfo;
    msdfInfo.fontColor = Eigen::Vector4f(1.0f, 1.0f, 1.0f, 1.0f);
    msdfInfo.outlineColor = Eigen::Vector4f(1.0f, 1.0f, 1.0f, 1.0f);
    msdfInfo.OutlineAndPxRange = Eigen::Vector4f(0.0f, 8.0f, 0.0f, 1.0f);
    Lupin::ConstantBuffer cBuffer(device, &msdfInfo, sizeof(MSDFInfo));
    Lupin::StructuredBuffer sBuffer(device, nullptr, 10000, sizeof(GlyphInstance));

    uint32_t instanceCount = 0;
    std::u8string text = u8"I'm drawing text\nin D3D11";
    std::vector<GlyphInstance> glyphStructuredBuffer;

    float fontSize = 36.0f;

    Eigen::Vector2f padding = { 2.0f, 3.0f };
    Eigen::Vector2f startPos = { padding(0), static_cast<float>(lupinWindow.GetHeight()) - fontSize - padding(1)};
    for (auto it = text.begin(); it != text.end(); it++)
    {
        uint32_t code = *it;
        if (code == 10)
        {
            startPos(0) = padding(0);
            startPos(1) -= fontSize;
        }
        else
        {
            GlyphInstance gInstance;
            auto glyphIt = glyphs.find(code);
            if (glyphIt == glyphs.end())
            {
                glyphIt = glyphs.find('?');
            }
            gInstance.position = startPos;
            gInstance.uvMin = glyphIt->second.GetUVMin();
            gInstance.uvMax = glyphIt->second.GetUVMax();
            gInstance.planeMin = fontSize * glyphIt->second.GetPlaneMin();
            gInstance.planeMax = fontSize * glyphIt->second.GetPlaneMax();
            startPos(0) += glyphIt->second.GetHAdvance() * fontSize;
            glyphStructuredBuffer.push_back(gInstance);
            instanceCount++;
        }
    }

    sBuffer.Update(deviceContext, glyphStructuredBuffer.data(), sizeof(GlyphInstance) * glyphStructuredBuffer.size());

    while (lupinWindow.IsRunning())
    {
        lupinWindow.Update();
        if (lupinWindow.WasResized())
        {
            lupinWindow.ConsumeResized();
            graphicsContext.Resize(lupinWindow.GetWidth(), lupinWindow.GetHeight());
            ortho = Lupin::EigenMatrices::Ortho(
                0.0f, lupinWindow.GetWidth() * 1.0f,
                0.0f, lupinWindow.GetHeight() * 1.0f);
            orthoCBuffer.Update(deviceContext, ortho.data(), sizeof(ortho));
        }

        graphicsContext.ReceiveCommands();
        //backgroundShader.Bind(deviceContext);
        //deviceContext->DrawInstanced(4, 1, 0, 0);
        shader.Bind(deviceContext);
        shader.PushSRV(deviceContext, sBuffer.Get(), 0);
        shader.PushSRV(deviceContext, texture.GetSRV(), 1);
        shader.PushSampler(deviceContext, sampler.GetSampler(), 0);
        shader.PushCBV(deviceContext, orthoCBuffer.Get(), 1);
        shader.PushCBV(deviceContext, cBuffer.Get(), 2);
        deviceContext->DrawInstanced(4, instanceCount, 0, 0);
        graphicsContext.DispatchCommands();
        graphicsContext.Present();
    }

    return 0;
}
