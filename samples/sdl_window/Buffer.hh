#ifdef LUPIN_WIN32

#pragma once

#include <wrl.h>
#include <d3d11_4.h>
#include <cstdint>

using Microsoft::WRL::ComPtr;

namespace Lupin
{
	class VertexBuffer
	{
	public:
		VertexBuffer(ID3D11Device* device, const void* vertexData, uint32_t stride, uint32_t vertexCount);
		~VertexBuffer();
		
		void Bind(ID3D11DeviceContext* deviceContext);
		
		uint32_t GetStride() const;
		uint32_t GetVertexCount() const;

	private:
		ComPtr<ID3D11Buffer> m_VertexBuffer;
		uint32_t m_Stride;
		uint32_t m_VertexCount;
	};

	class ConstantBuffer
	{
	public:
		ConstantBuffer(ID3D11Device* device, const void* bufferData, size_t bufferSize);
		~ConstantBuffer();

		ID3D11Buffer* const* Get() const;
		void Update(ID3D11DeviceContext* context, const void* bufferData, size_t bufferSize);

	private:
		ComPtr<ID3D11Buffer> m_CBuffer;
	};

	class StructuredBuffer
	{
	public:
		StructuredBuffer(ID3D11Device* device, const void* bufferData, uint32_t maxInstances, size_t instanceSize);
		~StructuredBuffer();

		void Update(ID3D11DeviceContext* context, const void* bufferData, size_t bufferSize);
		ID3D11ShaderResourceView* const* Get() const;

	private:
		void SetNormalizedBufferSize();

		uint32_t m_MaxInstances;
		size_t m_InstanceSize;
		size_t m_NormalizedBufferSize;

		ComPtr<ID3D11Buffer> m_SBuffer;
		ComPtr<ID3D11ShaderResourceView> m_SRV;
	};
}

#endif