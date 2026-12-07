#include "Shader.hh"
#include <d3dcompiler.h>
#include <fstream>
#include <sstream>

Lupin::Shader::Shader(ID3D11Device* device, std::string vertex_file, std::string pixel_file, std::string geometry_file)
{
	std::wstring vertex_file_wstr(vertex_file.begin(), vertex_file.end());
	std::wstring pixel_file_wstr(pixel_file.begin(), pixel_file.end());
	

	HRESULT hr = D3DReadFileToBlob(vertex_file_wstr.c_str(), m_VertexBlob.GetAddressOf());
	hr = D3DReadFileToBlob(pixel_file_wstr.c_str(), m_PixelBlob.GetAddressOf());

	if(geometry_file != "")
	{
		std::wstring geometry_file_wstr(geometry_file.begin(), geometry_file.end());
		hr = D3DReadFileToBlob(geometry_file_wstr.c_str(), m_GeometryBlob.GetAddressOf());
	}

	hr = device->CreateVertexShader(m_VertexBlob->GetBufferPointer(), m_VertexBlob->GetBufferSize(), nullptr, m_VertexShader.GetAddressOf());
	hr = device->CreatePixelShader(m_PixelBlob->GetBufferPointer(), m_PixelBlob->GetBufferSize(), nullptr, m_PixelShader.GetAddressOf());
	if(m_GeometryBlob)
	{
		hr = device->CreateGeometryShader(m_GeometryBlob->GetBufferPointer(), m_GeometryBlob->GetBufferSize(), nullptr, m_GeometryShader.GetAddressOf());
	}
}

void Lupin::Shader::CompileShader(const char* shaderCode, const char* filePrefix)
{
	// Compile the shader code
	ID3DBlob* vertexShaderBlob = nullptr;
	ID3DBlob* pixelShaderBlob = nullptr;
	ID3DBlob* errorBlob = nullptr;
	HRESULT hr = D3DCompile(shaderCode, strlen(shaderCode), nullptr, nullptr, nullptr, "vs_main", "vs_5_0", 0, 0, &vertexShaderBlob, &errorBlob);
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

void Lupin::Shader::CreateInputLayout(ID3D11Device* device, D3D11_INPUT_ELEMENT_DESC* ied, UINT numElements, ID3D11InputLayout** inputLayout)
{
	HRESULT hr = device->CreateInputLayout(ied, numElements, m_VertexBlob->GetBufferPointer(), m_VertexBlob->GetBufferSize(), inputLayout);
	if(FAILED(hr))
	{
		std::stringstream ss;
		ss << "Failed to create input layout. HRESULT: " << std::hex << hr;
		OutputDebugStringA(ss.str().c_str());
	}
}

void Lupin::Shader::PushCBV(ID3D11DeviceContext* deviceContext, ID3D11Buffer* constantBuffer, UINT slot)
{}

void Lupin::Shader::PushSRV(ID3D11DeviceContext* deviceContext, ID3D11ShaderResourceView * shaderResourceView, UINT slot)
{}

void Lupin::Shader::PushSampler(ID3D11DeviceContext* deviceContext, ID3D11SamplerState * samplerState, UINT slot)
{}

void Lupin::Shader::Bind(ID3D11DeviceContext* deviceContext)
{
	deviceContext->VSSetShader(m_VertexShader.Get(), nullptr, 0);
	deviceContext->PSSetShader(m_PixelShader.Get(), nullptr, 0);
	if(m_GeometryShader)
	{
		deviceContext->GSSetShader(m_GeometryShader.Get(), nullptr, 0);
	}
}
