#include "Shader.hh"
#include "Shaders.hh"
#include "Window.hh"
#include "Buffer.hh"
#include "GraphicsContext.hh"
#include <png.h>
#include <map>
#include <glm/glm.hpp>
#include <freetype/freetype.h>
#include <stdexcept>
#include "FontExporter.hh"
#include <filesystem>
#include <fstream>
#include <artery-font/artery-font.h>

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

bool loadBuffer(uint8_t** buffer, size_t* bufferSize, std::string filename);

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

	Lupin::Shader::CompileShader(TextShaders::FullShader, "TextShader");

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
        }, Lupin::GlyphExportFormat::JSON);

    if (casted)
    {
        fs::path name = fs::path(font_name).parent_path() / (fs::path(font_name).stem().string() + ".arfont");
        artery_font_name = name.string();
        uint8_t* fontBuffer = nullptr;
        size_t fontBufferSize = 0;

        bool ok = loadBuffer(&fontBuffer, &fontBufferSize, artery_font_name);

        if (!ok)
        {
            OutputDebugStringA("Error reading font");
            std::exit(65);
        }

        OutputDebugStringA("Font loaded successfully\n");
    }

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
		vertexBuffer.Bind(deviceContext);
		deviceContext->Draw(vertexBuffer.GetVertexCount(), 0);
        graphicsContext.DispatchCommands();
        graphicsContext.Present();
    }
	return 0;
}

bool loadBuffer(uint8_t** buffer, size_t* bufferSize, std::string filename)
{
    *buffer = nullptr;
    *bufferSize = 0;

    std::ifstream fileObj(filename, std::ios::binary);

    if (!fileObj.is_open())
        return false;

    fileObj.seekg(0, std::ios::end);

    std::streampos fileSize = fileObj.tellg();

    if (fileSize <= 0)
        return false;

    *bufferSize = static_cast<size_t>(fileSize);

    fileObj.seekg(0, std::ios::beg);

    *buffer = new uint8_t[*bufferSize];

    if (!fileObj.read(reinterpret_cast<char*>(*buffer), *bufferSize))
    {
        delete[] * buffer;
        *buffer = nullptr;
        *bufferSize = 0;
        return false;
    }

    return true;
}
