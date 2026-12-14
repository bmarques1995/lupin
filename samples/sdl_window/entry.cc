#include "Shader.hh"
#include "Window.hh"
#include "Buffer.hh"
#include "RawBuffer.hh"
#include "GraphicsContext.hh"
#include <png.h>
#include <map>
#include <glm/glm.hpp>
#include <freetype/freetype.h>
#include <stdexcept>
#include "FontExporter.hh"
#include <filesystem>
#include <fstream>
#include <artery-font/std-artery-font.h>
#include <artery-font/stdio-serialization.h>
#include "PNGIO.hh"
#include "FileHandler.hh"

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

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        throw std::runtime_error("missing font file");
    }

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
        ,"TextShader.vs.cso", "TextShader.ps.cso");

    // find path to font
    std::string font_name = argv[1];
    std::string artery_font_name = "";
    bool casted = Lupin::FontExporter::ExportFont(font_name,
        {
            {32, 127}
        }, Lupin::GlyphExportFormat::ARTERY);

    artery_font::StdArteryFont<float> arfont;

    if (casted)
    {
        fs::path name = fs::path(font_name).parent_path() / (fs::path(font_name).stem().string() + ".arfont");
        artery_font_name = name.string();
        FILE* arteryFile;

#ifdef LUPIN_MSVC
        fopen_s(&arteryFile, artery_font_name.c_str(), "rb");
#else
        arteryFile = fopen(artery_font_name.c_str(), "rb");
#endif

        
        bool ok = artery_font::read(arfont, arteryFile);

        if (!ok)
        {
            OutputDebugStringA("Error reading font");
            std::exit(65);
        }

        OutputDebugStringA("Font loaded successfully\n");
    }

    else
    {
        return 0;
    }

    Lupin::RawBuffer pngInBuffer((uint8_t*)arfont.images[0].data, arfont.images[0].data.length());
    Lupin::RawBuffer pngBuffer;

    uint32_t width, height;
    Lupin::PNGIO::ReadPNGFromMemory(&pngBuffer, &width, &height, &pngInBuffer, 4);

    HRESULT hr;

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = pngBuffer.GetConstBuffer();
    initData.SysMemPitch = width * 4;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    hr = device->CreateTexture2D(&desc, &initData, &texture);

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    hr = device->CreateShaderResourceView(texture.Get(), nullptr, &srv);

    D3D11_SAMPLER_DESC samplerDesc = {};

    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;

    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler = nullptr;

    device->CreateSamplerState(
        &samplerDesc,
        sampler.GetAddressOf()
    );

	float vertices[6*4] = {
		 0.0f, 1.0f, 0.0f, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f,
		 1.0f, 0.0f, 1.0f, 1.0f,

		 1.0f, 1.0f, 1.0f, 0.0f,
		 0.0f, 1.0f, 0.0f, 0.0f,
		 1.0f, 0.0f, 1.0f, 1.0f
	};

	Lupin::VertexBuffer vertexBuffer(device, vertices, sizeof(float) * 4, 6);

    while (lupinWindow.IsRunning())
    {
        lupinWindow.Update();
        if(lupinWindow.WasResized())
        {
            lupinWindow.ConsumeResized();
			graphicsContext.Resize(lupinWindow.GetWidth(), lupinWindow.GetHeight());
        }
        
        graphicsContext.ReceiveCommands();
		auto deviceContext = graphicsContext.GetDeviceContext();
        shader.Bind(deviceContext);
        shader.PushSRV(deviceContext, srv.GetAddressOf(), 0);
        shader.PushSampler(deviceContext, sampler.GetAddressOf(), 0);
		vertexBuffer.Bind(deviceContext);
		deviceContext->Draw(vertexBuffer.GetVertexCount(), 0);
        graphicsContext.DispatchCommands();
        graphicsContext.Present();
    }
	return 0;
}
