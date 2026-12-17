#include "Shader.hh"
#include <d3dcompiler.h>
#include <fstream>
#include <sstream>

Lupin::Shader::Shader(ID3D11Device* device, std::initializer_list<D3D11_INPUT_ELEMENT_DESC> ied, std::string vertex_file, std::string pixel_file, std::string geometry_file, D3D_PRIMITIVE_TOPOLOGY topology) :
	m_Topology(topology)
{
	std::wstring vertex_file_wstr(vertex_file.begin(), vertex_file.end());
	std::wstring pixel_file_wstr(pixel_file.begin(), pixel_file.end());


	HRESULT hr = D3DReadFileToBlob(vertex_file_wstr.c_str(), m_VertexBlob.GetAddressOf());
	hr = D3DReadFileToBlob(pixel_file_wstr.c_str(), m_PixelBlob.GetAddressOf());

	if (geometry_file != "")
	{
		std::wstring geometry_file_wstr(geometry_file.begin(), geometry_file.end());
		hr = D3DReadFileToBlob(geometry_file_wstr.c_str(), m_GeometryBlob.GetAddressOf());
	}

	hr = device->CreateVertexShader(m_VertexBlob->GetBufferPointer(), m_VertexBlob->GetBufferSize(), nullptr, m_VertexShader.GetAddressOf());
	hr = device->CreatePixelShader(m_PixelBlob->GetBufferPointer(), m_PixelBlob->GetBufferSize(), nullptr, m_PixelShader.GetAddressOf());
	if (m_GeometryBlob)
	{
		hr = device->CreateGeometryShader(m_GeometryBlob->GetBufferPointer(), m_GeometryBlob->GetBufferSize(), nullptr, m_GeometryShader.GetAddressOf());
	}

	if(ied.size() > 0)
		hr = device->CreateInputLayout(ied.data(), ied.size(), m_VertexBlob->GetBufferPointer(), m_VertexBlob->GetBufferSize(), m_InputLayout.GetAddressOf());

	if (FAILED(hr))
	{
		std::stringstream ss;
		ss << "Failed to create input layout. HRESULT: " << std::hex << hr;
		OutputDebugStringA(ss.str().c_str());
	}

	D3D11_RASTERIZER_DESC rasterizerDesc = {};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;

	hr = device->CreateRasterizerState(&rasterizerDesc, m_RasterizerState.GetAddressOf());

	D3D11_BLEND_DESC blendDesc = {};
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	hr = device->CreateBlendState(&blendDesc, m_BlendState.GetAddressOf());
}

void Lupin::Shader::CompileShader(const char* shaderCode, const char* filePrefix)
{
	// Compile the shader code
	ID3DBlob* vertexShaderBlob = nullptr;
	ID3DBlob* pixelShaderBlob = nullptr;
	ID3DBlob* errorBlob = nullptr;
	UINT compilationFlags = D3DCOMPILE_PACK_MATRIX_ROW_MAJOR;
#ifdef _DEBUG
	compilationFlags |= D3DCOMPILE_DEBUG;
#endif
	HRESULT hr = D3DCompile(shaderCode, strlen(shaderCode), nullptr, nullptr, nullptr, "vs_main", "vs_5_0", compilationFlags, 0, &vertexShaderBlob, &errorBlob);
	if (FAILED(hr))
	{
		if (errorBlob)
		{
			OutputDebugStringA((char*)errorBlob->GetBufferPointer());
			errorBlob->Release();
		}
		return;
	}
	std::string vertexShaderFileName = std::string(filePrefix) + ".vs.cso";
	std::ofstream vertexShaderFile(vertexShaderFileName, std::ios::binary);
	vertexShaderFile.write((const char*)vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize());
	vertexShaderFile.close();
	hr = D3DCompile(shaderCode, strlen(shaderCode), nullptr, nullptr, nullptr, "ps_main", "ps_5_0", 0, 0, &pixelShaderBlob, &errorBlob);
	if (FAILED(hr))
	{
		if (errorBlob)
		{
			OutputDebugStringA((char*)errorBlob->GetBufferPointer());
			errorBlob->Release();
		}
		vertexShaderBlob->Release();
		return;
	}
	std::string pixelShaderFileName = std::string(filePrefix) + ".ps.cso";
	std::ofstream pixelShaderFile(pixelShaderFileName, std::ios::binary);
	pixelShaderFile.write((const char*)pixelShaderBlob->GetBufferPointer(), pixelShaderBlob->GetBufferSize());
	pixelShaderFile.close();
}

void Lupin::Shader::PushCBV(ID3D11DeviceContext* deviceContext, ID3D11Buffer* const* constantBuffer, UINT slot)
{
	deviceContext->VSSetConstantBuffers(slot, 1, constantBuffer);
	deviceContext->PSSetConstantBuffers(slot, 1, constantBuffer);
	if (m_GeometryShader)
		deviceContext->GSSetConstantBuffers(slot, 1, constantBuffer);
}

void Lupin::Shader::PushSRV(ID3D11DeviceContext* deviceContext, ID3D11ShaderResourceView*const* shaderResourceView, UINT slot)
{
	deviceContext->VSSetShaderResources(slot, 1, shaderResourceView);
	deviceContext->PSSetShaderResources(slot, 1, shaderResourceView);
}

void Lupin::Shader::PushSampler(ID3D11DeviceContext* deviceContext, ID3D11SamplerState* const* samplerState, UINT slot)
{
	deviceContext->PSSetSamplers(slot, 1, samplerState);
}

void Lupin::Shader::Bind(ID3D11DeviceContext* deviceContext)
{
	if(m_InputLayout)
		deviceContext->IASetInputLayout(m_InputLayout.Get());
	deviceContext->IASetPrimitiveTopology(m_Topology);
	deviceContext->RSSetState(m_RasterizerState.Get());
	deviceContext->OMSetBlendState(m_BlendState.Get(), nullptr, 0xFFFFFFFF);
	deviceContext->VSSetShader(m_VertexShader.Get(), nullptr, 0);
	deviceContext->PSSetShader(m_PixelShader.Get(), nullptr, 0);
	if(m_GeometryShader)
	{
		deviceContext->GSSetShader(m_GeometryShader.Get(), nullptr, 0);
	}
}
