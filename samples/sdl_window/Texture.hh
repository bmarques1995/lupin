#pragma once

#include <d3d11_4.h>
#include <wrl.h>
#include "RawBuffer.hh"

using Microsoft::WRL::ComPtr;

namespace Lupin
{
	class Texture
	{
	public:
		Texture(ID3D11Device5* device, const RawBuffer& texture, uint32_t width, uint32_t height);
		~Texture();

		void Bind(ID3D11DeviceContext* deviceContext, uint32_t slot);
		ID3D11ShaderResourceView* const* GetSRV() const;

		uint32_t GetWidth() const;
		uint32_t GetHeight() const;

	private:
		ComPtr<ID3D11Texture2D> m_Texture;
		ComPtr<ID3D11ShaderResourceView> m_SRV;
		uint32_t m_Width;
		uint32_t m_Height;
	};

	class Sampler
	{
	public:
		Sampler(ID3D11Device5* device);
		~Sampler();

		ID3D11SamplerState* const* GetSampler();

	private:
		ComPtr<ID3D11SamplerState> m_Sampler;
	};
}