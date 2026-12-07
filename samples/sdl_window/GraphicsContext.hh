#ifdef LUPIN_WIN32

#pragma once

#include <windows.h>
#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <cstdint>

using Microsoft::WRL::ComPtr;

namespace Lupin
{
	class GraphicsContext
	{
	public:
		GraphicsContext(HWND hwnd, uint32_t width, uint32_t height);
		~GraphicsContext();

		void Resize(uint32_t width, uint32_t height);
		void Present();

		void SetClearColor(float r, float g, float b, float a);
		void SetVSyncEnabled(bool enabled);

		void ReceiveCommands();
		void DispatchCommands();

		ID3D11Device5* GetDevice() const;
		ID3D11DeviceContext4* GetDeviceContext() const;

	private:
		void CreateRTV();
		void DestroyRTV();

		void CreateFactory();
		void CreateAdapter();
		void CreateSwapChain(HWND hwnd, uint32_t width, uint32_t height);
		void CreateDeviceAndContext();
		void SetupViewport(uint32_t width, uint32_t height);

		ComPtr<ID3D11Device5> m_Device;
		ComPtr<ID3D11DeviceContext4> m_DeviceContext;
		ComPtr<IDXGISwapChain4> m_SwapChain;
		ComPtr<ID3D11RenderTargetView1> m_RenderTargetView;
		ComPtr<IDXGIAdapter3> m_Adapter;
		ComPtr<IDXGIFactory4> m_Factory;
		D3D11_VIEWPORT m_Viewport;
		float m_ClearColor[4];
		bool m_VSyncEnabled;
	};
}

#endif // LUPIN_WIN32
