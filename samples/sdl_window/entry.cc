#include <SDL3/SDL.h>
#include <wrl.h>
#include <d3d11_4.h>
#include "Shader.hh"
#include "Shaders.hh"
#include "Window.hh"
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

    ComPtr<ID3D11Device> m_Device;
    ComPtr<ID3D11DeviceContext> m_DeviceContext;
    ComPtr<IDXGISwapChain> m_SwapChain;
    ComPtr<ID3D11RenderTargetView> m_RenderTargetView;


    // Setup swap chain
    // This is a basic setup. Optimally could use e.g. DXGI_SWAP_EFFECT_FLIP_DISCARD and handle fullscreen mode differently. See #8979 for suggestions.
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    UINT createDeviceFlags = 0;
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[3] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 3, D3D11_SDK_VERSION, &sd, m_SwapChain.GetAddressOf(), m_Device.GetAddressOf(), &featureLevel, m_DeviceContext.GetAddressOf());
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 3, D3D11_SDK_VERSION, &sd, m_SwapChain.GetAddressOf(), m_Device.GetAddressOf(), &featureLevel, m_DeviceContext.GetAddressOf());
    if (res != S_OK)
        return 0x41;

	CreateRTV(m_Device.Get(), m_SwapChain.Get(), m_RenderTargetView.GetAddressOf());

	Lupin::Shader::CompileShader(TextShaders::FullShader, "TextShader");

    Lupin::Shader shader(m_Device.Get(), "TextShader.vs.cso", "TextShader.ps.cso");
    ComPtr<ID3D11InputLayout> m_InputLayout;

    D3D11_INPUT_ELEMENT_DESC* ied = new D3D11_INPUT_ELEMENT_DESC[2];

    ied[0] = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
    ied[1] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 };

    //m_Device->CreateInputLayout(ied, 2, TextShaders::VertexShader, strlen(TextShaders::VertexShader), m_InputLayout.GetAddressOf());

    shader.CreateInputLayout(m_Device.Get(), ied, 2, m_InputLayout.GetAddressOf());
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

	D3D11_VIEWPORT viewport = {};
	viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = (FLOAT)lupinWindow.GetWidth();
	viewport.Height = (FLOAT)lupinWindow.GetHeight();

    ComPtr<ID3D11RasterizerState> m_RasterizerState;
    m_Device->CreateRasterizerState(&rasterizerDesc, m_RasterizerState.GetAddressOf());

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
    m_Device->CreateBlendState(&blendDesc, m_BlendState.GetAddressOf());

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

	m_Device->CreateBuffer(&bd, &initData, m_VertexBuffer.GetAddressOf());

    while (lupinWindow.IsRunning()) {
        lupinWindow.Update();
        if(lupinWindow.WasResized())
        {
            lupinWindow.ConsumeResized();
            DestroyRTV(&m_RenderTargetView);
            m_SwapChain->ResizeBuffers(0, lupinWindow.GetWidth(), lupinWindow.GetHeight(), DXGI_FORMAT_R8G8B8A8_UNORM, 0);
            CreateRTV(m_Device.Get(), m_SwapChain.Get(), m_RenderTargetView.GetAddressOf());
            viewport.Width = (FLOAT)lupinWindow.GetWidth();
            viewport.Height = (FLOAT)lupinWindow.GetHeight();
        }

        // Aqui você pode adicionar sua lógica de renderização
        const float clear_color_with_alpha[4] = { 0.2f, 0.3f, 0.3f, 1.0f };
        m_DeviceContext->ClearRenderTargetView(m_RenderTargetView.Get(), clear_color_with_alpha);
        m_DeviceContext->OMSetRenderTargets(1, m_RenderTargetView.GetAddressOf(), nullptr);
        m_DeviceContext->RSSetState(m_RasterizerState.Get());
        m_DeviceContext->OMSetBlendState(m_BlendState.Get(), nullptr, 0xFFFFFFFF);
        m_DeviceContext->RSSetViewports(1, &viewport);
        shader.Bind(m_DeviceContext.Get());
		m_DeviceContext->IASetInputLayout(m_InputLayout.Get());
		m_DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		m_DeviceContext->IASetVertexBuffers(0, 1, m_VertexBuffer.GetAddressOf(), new UINT[1]{ sizeof(float) * 4 }, new UINT[1]{ 0 });
		m_DeviceContext->Draw(6, 0);
		m_SwapChain->Present(1, 0); // V-Sync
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
