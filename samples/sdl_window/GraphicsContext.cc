#ifdef LUPIN_WIN32

#include "GraphicsContext.hh"

Lupin::GraphicsContext::GraphicsContext(HWND hwnd, uint32_t width, uint32_t height) :
	m_VSyncEnabled(true)
{
	SetupViewport(width, height);
	CreateFactory();
	CreateAdapter();
	CreateDeviceAndContext();
	CreateSwapChain(hwnd, width, height);
	CreateRTV();
}

Lupin::GraphicsContext::~GraphicsContext()
{}

void Lupin::GraphicsContext::Resize(uint32_t width, uint32_t height)
{
	SetupViewport(width, height);
	DestroyRTV();
	m_SwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
	CreateRTV();
}

void Lupin::GraphicsContext::Present()
{
	m_SwapChain->Present(m_VSyncEnabled ? 1 : 0, 0); // V-Sync
}

void Lupin::GraphicsContext::SetClearColor(float r, float g, float b, float a)
{
	m_ClearColor[0] = r;
	m_ClearColor[1] = g;
	m_ClearColor[2] = b;
	m_ClearColor[3] = a;
}

void Lupin::GraphicsContext::SetVSyncEnabled(bool enabled)
{
	m_VSyncEnabled = enabled;
}

void Lupin::GraphicsContext::ReceiveCommands()
{
	m_DeviceContext->ClearRenderTargetView(m_RenderTargetView.Get(), m_ClearColor);
	m_DeviceContext->OMSetRenderTargets(1, (ID3D11RenderTargetView* const*)m_RenderTargetView.GetAddressOf(), nullptr);
	m_DeviceContext->RSSetViewports(1, &m_Viewport);
}

void Lupin::GraphicsContext::DispatchCommands()
{
}

ID3D11Device5* Lupin::GraphicsContext::GetDevice() const
{
	return m_Device.Get();
}

ID3D11DeviceContext4* Lupin::GraphicsContext::GetDeviceContext() const
{
	return m_DeviceContext.Get();
}

void Lupin::GraphicsContext::CreateRTV()
{
	ID3D11Texture2D* pBackBuffer;
	m_SwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
	HRESULT res = m_Device->CreateRenderTargetView1(pBackBuffer, nullptr, m_RenderTargetView.GetAddressOf());
	pBackBuffer->Release();
}

void Lupin::GraphicsContext::DestroyRTV()
{
	if (!m_RenderTargetView)
		return;
	m_RenderTargetView->Release();
}

void Lupin::GraphicsContext::CreateFactory()
{
	auto hr = CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&m_Factory));
}

void Lupin::GraphicsContext::CreateAdapter()
{
	IDXGIAdapter1* adapter1;
	auto hr = m_Factory->EnumAdapters1(0, &adapter1);
	adapter1->QueryInterface(IID_PPV_ARGS(&m_Adapter));
	adapter1->Release();
}

void Lupin::GraphicsContext::CreateSwapChain(HWND hwnd, uint32_t width, uint32_t height)
{
	IDXGISwapChain* swapChain;
	DXGI_SWAP_CHAIN_DESC sd;
	ZeroMemory(&sd, sizeof(sd));
	sd.BufferCount = 2;
	sd.BufferDesc.Width = width;
	sd.BufferDesc.Height = height;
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
	auto hr = m_Factory->CreateSwapChain(m_Device.Get(), &sd, &swapChain);
	swapChain->QueryInterface(IID_PPV_ARGS(&m_SwapChain));
	swapChain->Release();
}

void Lupin::GraphicsContext::CreateDeviceAndContext()
{
	ID3D11Device* device;
	ID3D11DeviceContext* deviceContext;
	UINT creationFlags = 0;
	creationFlags |= D3D11_CREATE_DEVICE_DEBUG;
	D3D_FEATURE_LEVEL featureLevelArray[3] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
	D3D11CreateDevice(m_Adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, creationFlags, featureLevelArray, 3, D3D11_SDK_VERSION, &device, nullptr, &deviceContext);
	device->QueryInterface(IID_PPV_ARGS(&m_Device));
	deviceContext->QueryInterface(IID_PPV_ARGS(&m_DeviceContext));
	device->Release();
	deviceContext->Release();
}

void Lupin::GraphicsContext::SetupViewport(uint32_t width, uint32_t height)
{
	m_Viewport.Width = static_cast<FLOAT>(width);
	m_Viewport.Height = static_cast<FLOAT>(height);
	m_Viewport.TopLeftX = 0.0f;
	m_Viewport.TopLeftY = 0.0f;
	m_Viewport.MinDepth = 0.0f;
	m_Viewport.MaxDepth = 1.0f;
}

#endif // LUPIN_WIN32
