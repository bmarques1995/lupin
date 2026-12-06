#include <SDL3/SDL.h>
#include <wrl.h>
#include <d3d11_4.h>
#include "Shader.hh"
#include "Shaders.hh"

using Microsoft::WRL::ComPtr;

void CreateRTV(ID3D11Device* device, IDXGISwapChain* swapChain, ID3D11RenderTargetView** renderTargetView);
void DestroyRTV(ComPtr<ID3D11RenderTargetView>* renderTargetView);

int main(int argc, char** argv)
{
    // Inicializa a SDL
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        SDL_Log("Erro ao inicializar SDL: %s", SDL_GetError());
        return 1;
    }

    // Cria uma janela
    SDL_Window* window = SDL_CreateWindow(
        "Minha Janela SDL3",
        800,
        600,
        SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        SDL_Log("Erro ao criar janela: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    HWND hwnd = (HWND)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);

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
    const D3D_FEATURE_LEVEL featureLevelArray[3] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, m_SwapChain.GetAddressOf(), m_Device.GetAddressOf(), &featureLevel, m_DeviceContext.GetAddressOf());
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, m_SwapChain.GetAddressOf(), m_Device.GetAddressOf(), &featureLevel, m_DeviceContext.GetAddressOf());
    if (res != S_OK)
        return 0x41;

	CreateRTV(m_Device.Get(), m_SwapChain.Get(), m_RenderTargetView.GetAddressOf());

	Shader::CompileShader(TextShaders::FullShader, "TextShader");

	Shader shader(m_Device.Get(), "TextShader.vs.cso", "TextShader.ps.cso");
    ComPtr<ID3D11InputLayout> m_InputLayout;

    D3D11_INPUT_ELEMENT_DESC* ied = new D3D11_INPUT_ELEMENT_DESC[2];

    ied[0] = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
    ied[1] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 };

    //m_Device->CreateInputLayout(ied, 2, TextShaders::VertexShader, strlen(TextShaders::VertexShader), m_InputLayout.GetAddressOf());

    shader.CreateInputLayout(m_Device.Get(), ied, 2, m_InputLayout.GetAddressOf());
    delete[] ied;
	
	D3D11_RASTERIZER_DESC rasterizerDesc = {};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;

	D3D11_VIEWPORT viewport = {};
	viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = (FLOAT)800;
	viewport.Height = (FLOAT)600;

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

    while (running) {
        while (SDL_PollEvent(&event)) {

            switch (event.type)
            {
            case SDL_EVENT_WINDOW_RESIZED:
				DestroyRTV(&m_RenderTargetView);
                m_SwapChain->ResizeBuffers(0, event.window.data1, event.window.data2, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
				CreateRTV(m_Device.Get(), m_SwapChain.Get(), m_RenderTargetView.GetAddressOf());
				viewport.Width = (FLOAT)event.window.data1;
				viewport.Height = (FLOAT)event.window.data2;
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                /* fallthrough */
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_KEY_DOWN:
                if (event.key.key == SDLK_ESCAPE)
                {
                    running = false;
                }
                break;
            default:
                break;
            }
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

    // Libera os recursos
    SDL_DestroyWindow(window);
    SDL_Quit();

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
