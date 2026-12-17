#pragma once

#include <d3d11_4.h>
#include <wrl.h>
#include <string>
#include <list>

using Microsoft::WRL::ComPtr;

namespace Lupin
{
	class Shader
	{
	public:
		Shader(
			ID3D11Device* device,
			std::initializer_list<D3D11_INPUT_ELEMENT_DESC> ied,
			std::string vertex_file,
			std::string pixel_file,
			std::string geometry_file = "",
			D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST
		);

		static void CompileShader(const char* shaderCode, const char* file_prefix);

		//void CreateInputLayout(ID3D11Device* device, D3D11_INPUT_ELEMENT_DESC* ied, UINT numElements, ID3D11InputLayout** inputLayout);
		void PushCBV(ID3D11DeviceContext* deviceContext, ID3D11Buffer* const* constantBuffer, UINT slot);
		void PushSRV(ID3D11DeviceContext* deviceContext, ID3D11ShaderResourceView* const* shaderResourceView, UINT slot);
		void PushSampler(ID3D11DeviceContext* deviceContext, ID3D11SamplerState* const* samplerState, UINT slot);

		void Bind(ID3D11DeviceContext* deviceContext);
	private:
		D3D_PRIMITIVE_TOPOLOGY m_Topology;
		ComPtr<ID3D11VertexShader> m_VertexShader;
		ComPtr<ID3DBlob> m_VertexBlob;
		ComPtr<ID3D11PixelShader> m_PixelShader;
		ComPtr<ID3DBlob> m_PixelBlob;
		ComPtr<ID3D11GeometryShader> m_GeometryShader;
		ComPtr<ID3DBlob> m_GeometryBlob;
		ComPtr<ID3D11RasterizerState> m_RasterizerState;
		ComPtr<ID3D11BlendState> m_BlendState;
		ComPtr<ID3D11InputLayout> m_InputLayout;
	};
}
