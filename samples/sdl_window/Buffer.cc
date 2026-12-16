#include "Buffer.hh"

Lupin::VertexBuffer::VertexBuffer(ID3D11Device* device, const void* vertexData, uint32_t stride, uint32_t vertexCount) :
	m_Stride(stride),
	m_VertexCount(vertexCount)	
{
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = m_VertexCount * m_Stride;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = vertexData;
	initData.SysMemPitch = 0;
	initData.SysMemSlicePitch = 0;

	device->CreateBuffer(&bd, &initData, m_VertexBuffer.GetAddressOf());
}

Lupin::VertexBuffer::~VertexBuffer()
{}

void Lupin::VertexBuffer::Bind(ID3D11DeviceContext * deviceContext)
{
	UINT offset = 0;
	deviceContext->IASetVertexBuffers(0, 1, m_VertexBuffer.GetAddressOf(), &m_Stride, &offset);
}

uint32_t Lupin::VertexBuffer::GetStride() const
{
	return m_Stride;
}

uint32_t Lupin::VertexBuffer::GetVertexCount() const
{
	return m_VertexCount;
}

Lupin::ConstantBuffer::ConstantBuffer(ID3D11Device* device, const void* bufferData, size_t bufferSize)
{
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = bufferSize;
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = bufferData;
	initData.SysMemPitch = 0;
	initData.SysMemSlicePitch = 0;

	device->CreateBuffer(&bd, &initData, m_CBuffer.GetAddressOf());
}

Lupin::ConstantBuffer::~ConstantBuffer()
{}

ID3D11Buffer* const* Lupin::ConstantBuffer::Get() const
{
	return m_CBuffer.GetAddressOf();
}

void Lupin::ConstantBuffer::Update(ID3D11DeviceContext* context, const void* bufferData, size_t bufferSize)
{
	D3D11_MAPPED_SUBRESOURCE mapped = {};

	HRESULT hr = context->Map(
		m_CBuffer.Get(),
		0,
		D3D11_MAP_WRITE_DISCARD,
		0,
		&mapped
	);

	if (FAILED(hr))
		return;

	memcpy(mapped.pData, bufferData, bufferSize);
	context->Unmap(m_CBuffer.Get(), 0);
}
