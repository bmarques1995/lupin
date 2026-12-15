#include "Texture.hh"

Lupin::Texture::Texture(ID3D11Device5* device, const RawBuffer& texture, uint32_t width, uint32_t height) :
    m_Width(width),
    m_Height(height)
{
    HRESULT hr;

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = m_Width;
    desc.Height = m_Height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = texture.GetConstBuffer();
    initData.SysMemPitch = m_Width * 4;

    hr = device->CreateTexture2D(&desc, &initData, m_Texture.GetAddressOf());

    hr = device->CreateShaderResourceView(m_Texture.Get(), nullptr, m_SRV.GetAddressOf());
}

Lupin::Texture::~Texture()
{

}

void Lupin::Texture::Bind(ID3D11DeviceContext* deviceContext, uint32_t slot)
{
    deviceContext->PSSetShaderResources(slot, 1, m_SRV.GetAddressOf());
}

ID3D11ShaderResourceView* const* Lupin::Texture::GetSRV() const
{
    return m_SRV.GetAddressOf();
}

uint32_t Lupin::Texture::GetWidth() const
{
	return m_Width;
}

uint32_t Lupin::Texture::GetHeight() const
{
	return m_Height;
}

Lupin::Sampler::Sampler(ID3D11Device5* device)
{
    D3D11_SAMPLER_DESC samplerDesc = {};

    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;

    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    device->CreateSamplerState(
        &samplerDesc,
        m_Sampler.GetAddressOf()
    );
}

Lupin::Sampler::~Sampler()
{}

ID3D11SamplerState* const* Lupin::Sampler::GetSampler()
{
    return m_Sampler.GetAddressOf();
}
