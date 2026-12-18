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
#include "TextRenderer.hh"

namespace fs = std::filesystem;

struct MSDFInfo
{
    Eigen::Vector4f fontColor;
    Eigen::Vector4f outlineColor;
    //0 - Outline, 1 - PxRange
    Eigen::Vector4f OutlineAndPxRange;
};

int program_2(int argc, char** argv);

int main(int argc, char** argv)
{
    return program_2(argc, argv);
}

int program_2(int argc, char** argv)
{
    if (argc != 2)
    {
        throw std::runtime_error("missing font file");
    }

    std::unordered_map<uint32_t, Lupin::Glyph> m_Glyphs;

    Lupin::Window lupinWindow(800, 600, "Minha Janela SDL3");

    HWND hwnd = lupinWindow.GetWin32Handle();

    Lupin::GraphicsContext graphicsContext(hwnd, lupinWindow.GetWidth(), lupinWindow.GetHeight());
    graphicsContext.SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    auto device = graphicsContext.GetDevice();
    auto deviceContext = graphicsContext.GetDeviceContext();

    std::string font_name = argv[1];

    Lupin::TextRenderer textRenderer(font_name, {
            { 32, 128 }
        }, lupinWindow.GetWidth(), lupinWindow.GetHeight());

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

    Lupin::RawBuffer pngBuffer;
    uint32_t width, height;

    textRenderer.ExportTexture(&pngBuffer, &width, &height);

    Lupin::Texture texture(device, pngBuffer, width, height);
    Lupin::Sampler sampler(device);
    MSDFInfo msdfInfo;
    msdfInfo.fontColor = Eigen::Vector4f(1.0f, 1.0f, 1.0f, 1.0f);
    msdfInfo.outlineColor = Eigen::Vector4f(1.0f, 1.0f, 1.0f, 1.0f);
    msdfInfo.OutlineAndPxRange = Eigen::Vector4f(0.0f, 8.0f, 0.0f, 1.0f);
    Lupin::ConstantBuffer cBuffer(device, &msdfInfo, sizeof(MSDFInfo));
    Lupin::StructuredBuffer sBuffer(device, nullptr, 10000, sizeof(Lupin::GlyphInstance));

    
    std::u8string text = u8"I'm drawing text\nin D3D11\nwith these samples: 'á' and '埪'";
    std::vector<Lupin::GlyphInstance> glyphStructuredBuffer;

    textRenderer.SetFontSize(36.0f);

    Eigen::Vector2f padding = { 2.0f, 3.0f };
    
    uint32_t instanceCount = textRenderer.PushTextToSBuffer(
        &glyphStructuredBuffer,
        text,
        padding
    );
    sBuffer.Update(deviceContext, glyphStructuredBuffer.data(), 
        sizeof(Lupin::GlyphInstance) * glyphStructuredBuffer.size());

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
            textRenderer.SetScreenDimensions(lupinWindow.GetWidth(), lupinWindow.GetHeight());
            uint32_t instanceCount = textRenderer.PushTextToSBuffer(
                &glyphStructuredBuffer,
                text,
                padding
            );
            sBuffer.Update(deviceContext, glyphStructuredBuffer.data(),
                sizeof(Lupin::GlyphInstance) * glyphStructuredBuffer.size());
        }

        graphicsContext.ReceiveCommands();
        backgroundShader.Bind(deviceContext);
        deviceContext->DrawInstanced(4, 1, 0, 0);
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
