#include <SDL3/SDL.h>
#include <wrl.h>
#include <d3d11_4.h>
#include "Shader.hh"
#include "Shaders.hh"
#include "Window.hh"
#include "GraphicsContext.hh"
#include <png.h>
#include <map>
#include <glm/glm.hpp>
#include <freetype/freetype.h>

using Microsoft::WRL::ComPtr;

void CreateRTV(ID3D11Device* device, IDXGISwapChain* swapChain, ID3D11RenderTargetView** renderTargetView);
void DestroyRTV(ComPtr<ID3D11RenderTargetView>* renderTargetView);
bool SaveAtlasPNG(
    const char* filename,
    const std::vector<unsigned char>& pixels,
    unsigned int width,
    unsigned int height);

struct Character
{
    glm::ivec2 Size;
    glm::ivec2 Bearing;
    unsigned int Advance;

    glm::vec2 UVMin;
    glm::vec2 UVMax;
};

int main(int argc, char** argv)
{
    
    Lupin::Window lupinWindow(800, 600, "Minha Janela SDL3");

    HWND hwnd = lupinWindow.GetWin32Handle();

	Lupin::GraphicsContext graphicsContext(hwnd, lupinWindow.GetWidth(), lupinWindow.GetHeight());
	auto device = graphicsContext.GetDevice();

	Lupin::Shader::CompileShader(TextShaders::FullShader, "TextShader");

    Lupin::Shader shader(device, "TextShader.vs.cso", "TextShader.ps.cso");
    ComPtr<ID3D11InputLayout> m_InputLayout;

    D3D11_INPUT_ELEMENT_DESC* ied = new D3D11_INPUT_ELEMENT_DESC[2];

    ied[0] = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
    ied[1] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 };

    //m_Device->CreateInputLayout(ied, 2, TextShaders::VertexShader, strlen(TextShaders::VertexShader), m_InputLayout.GetAddressOf());

    shader.CreateInputLayout(device, ied, 2, m_InputLayout.GetAddressOf());
    delete[] ied;
	
    constexpr unsigned int ATLAS_COLS = 16;
    constexpr unsigned int ATLAS_ROWS = 8;
    constexpr unsigned int CELL_WIDTH = 64;
    constexpr unsigned int CELL_HEIGHT = 64;

    constexpr unsigned int ATLAS_WIDTH = ATLAS_COLS * CELL_WIDTH;
    constexpr unsigned int ATLAS_HEIGHT = ATLAS_ROWS * CELL_HEIGHT;

    std::vector<unsigned char> atlasPixels(
        ATLAS_WIDTH * ATLAS_HEIGHT,
        0
    );

    std::map<char, Character> Characters;

    // FreeType
    // --------
    FT_Library ft;
    // All functions return a value different than 0 whenever an error occurred
    if (FT_Init_FreeType(&ft))
    {
        OutputDebugStringA("ERROR::FREETYPE: Could not init FreeType Library");
        return -1;
    }

    // find path to font
    std::string font_name = argv[1];
    if (font_name.empty())
    {
        OutputDebugStringA("ERROR::FREETYPE: Failed to load font_name");
        return -1;
    }

    // Load font as face
    FT_Face face;

    if (FT_New_Face(ft, font_name.c_str(), 0, &face))
    {
        OutputDebugStringA("ERROR::FREETYPE: Failed to load font");
        return -1;
    }

    FT_Set_Pixel_Sizes(face, 0, 48);

    for (unsigned char c = 0; c < 128; c++)
    {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            OutputDebugStringA("ERROR::FREETYPE: Failed to load Glyph");
            continue;
        }

        const FT_Bitmap& bitmap = face->glyph->bitmap;

        unsigned int cellX = (c % ATLAS_COLS) * CELL_WIDTH;
        unsigned int cellY = (c / ATLAS_COLS) * CELL_HEIGHT;

        // Center glyph inside its cell
        unsigned int offsetX = cellX + (CELL_WIDTH - bitmap.width) / 2;
        unsigned int offsetY = cellY + (CELL_HEIGHT - bitmap.rows) / 2;

        // Copy glyph bitmap into atlas
        for (unsigned int y = 0; y < bitmap.rows; y++)
        {
            memcpy(
                atlasPixels.data() + (offsetY + y) * ATLAS_WIDTH + offsetX,
                bitmap.buffer + y * bitmap.pitch,
                bitmap.width
            );
        }

        Character character =
        {
            glm::ivec2(bitmap.width, bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            static_cast<unsigned int>(face->glyph->advance.x),

            glm::vec2(
                static_cast<float>(offsetX) / ATLAS_WIDTH,
                static_cast<float>(offsetY) / ATLAS_HEIGHT
            ),

            glm::vec2(
                static_cast<float>(offsetX + bitmap.width) / ATLAS_WIDTH,
                static_cast<float>(offsetY + bitmap.rows) / ATLAS_HEIGHT
            )
        };

        Characters.insert(std::pair<char, Character>(c, character));
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    SaveAtlasPNG(
        "font_atlas.png",
        atlasPixels,
        ATLAS_WIDTH,
        ATLAS_HEIGHT
    );

	D3D11_RASTERIZER_DESC rasterizerDesc = {};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;

    ComPtr<ID3D11RasterizerState> m_RasterizerState;
    device->CreateRasterizerState(&rasterizerDesc, m_RasterizerState.GetAddressOf());

    ComPtr<ID3D11BlendState> m_BlendState;
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device->CreateBlendState(&blendDesc, m_BlendState.GetAddressOf());

	ComPtr<ID3D11Buffer> m_VertexBuffer;
    D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(float) * 6 * 4;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	float vertices[6*4] = {
		 0.0f, 1.0f, 0.0f, 0.0f,
		 0.0f, 0.0f, 0.0f, 1.0f,
		 1.0f, 0.0f, 1.0f, 1.0f,

		 1.0f, 1.0f, 1.0f, 0.0f,
		 0.0f, 1.0f, 0.0f, 0.0f,
		 1.0f, 0.0f, 1.0f, 1.0f
	};

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = vertices;
	initData.SysMemPitch = 0;
	initData.SysMemSlicePitch = 0;

	device->CreateBuffer(&bd, &initData, m_VertexBuffer.GetAddressOf());
    graphicsContext.SetClearColor(0.2f, 0.3f, 0.3f, 1.0f);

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
        deviceContext->RSSetState(m_RasterizerState.Get());
        deviceContext->OMSetBlendState(m_BlendState.Get(), nullptr, 0xFFFFFFFF);
        shader.Bind(deviceContext);
		deviceContext->IASetInputLayout(m_InputLayout.Get());
		deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		UINT stride = sizeof(float) * 4;
		UINT offset = 0;
		deviceContext->IASetVertexBuffers(0, 1, m_VertexBuffer.GetAddressOf(), &stride, &offset);
		deviceContext->Draw(6, 0);
        graphicsContext.DispatchCommands();
        graphicsContext.Present();
    }
	return 0;
}

void CreateRTV(ID3D11Device* device, IDXGISwapChain* swapChain, ID3D11RenderTargetView** renderTargetView)
{
    ID3D11Texture2D* pBackBuffer;
    swapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    HRESULT res = device->CreateRenderTargetView(pBackBuffer, nullptr, renderTargetView);
    pBackBuffer->Release();
}

void DestroyRTV(ComPtr<ID3D11RenderTargetView>* renderTargetView)
{
	if(!renderTargetView || !(*renderTargetView))
		return;
    (*renderTargetView)->Release();
}

bool SaveAtlasPNG(
    const char* filename,
    const std::vector<unsigned char>& pixels,
    unsigned int width,
    unsigned int height)
{
    FILE* fp = fopen(filename, "wb");

    if (!fp)
        return false;

    png_structp png = png_create_write_struct(
        PNG_LIBPNG_VER_STRING,
        nullptr,
        nullptr,
        nullptr
    );

    if (!png)
    {
        fclose(fp);
        return false;
    }

    png_infop info = png_create_info_struct(png);

    if (!info)
    {
        png_destroy_write_struct(&png, nullptr);
        fclose(fp);
        return false;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        png_destroy_write_struct(&png, &info);
        fclose(fp);
        return false;
    }

    png_init_io(png, fp);

    png_set_IHDR(
        png,
        info,
        width,
        height,
        8,
        PNG_COLOR_TYPE_GRAY,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT,
        PNG_FILTER_TYPE_DEFAULT
    );

    png_write_info(png, info);

    std::vector<png_bytep> rows(height);

    for (unsigned int y = 0; y < height; y++)
        rows[y] = const_cast<png_bytep>(
            pixels.data() + y * width
            );

    png_write_image(png, rows.data());
    png_write_end(png, nullptr);

    png_destroy_write_struct(&png, &info);
    fclose(fp);

    return true;
}
