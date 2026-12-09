#include "Shader.hh"
#include "Shaders.hh"
#include "Window.hh"
#include "Buffer.hh"
#include "GraphicsContext.hh"
#include <png.h>
#include <map>
#include <glm/glm.hpp>
#include <freetype/freetype.h>

int main(int argc, char** argv)
{
    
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
    ComPtr<ID3D11InputLayout> m_InputLayout;

    // find path to font
    std::string font_name = argv[1];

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
