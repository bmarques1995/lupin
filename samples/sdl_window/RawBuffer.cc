#include "RawBuffer.hh"
#include <cstring>

Lupin::RawBuffer::RawBuffer() :
	m_Buffer(nullptr),
	m_BufferSize(0)
{
}

Lupin::RawBuffer::RawBuffer(const uint8_t* buffer, size_t bufferSize) :
	m_Buffer(nullptr),
	m_BufferSize(0)
{
	ResetBuffer(buffer, bufferSize);
}

Lupin::RawBuffer::~RawBuffer()
{
	if (m_Buffer)
	{
		delete[] m_Buffer;
		m_Buffer = nullptr;
	}
}

void Lupin::RawBuffer::ResetBuffer(const uint8_t* buffer, size_t bufferSize)
{
	uint8_t* newBuffer = nullptr;

	if (buffer && bufferSize > 0)
	{
		newBuffer = new uint8_t[bufferSize];
		memcpy(newBuffer, buffer, bufferSize);
	}

	delete[] m_Buffer;

	m_Buffer = newBuffer;
	m_BufferSize = newBuffer ? bufferSize : 0;
}

uint8_t* Lupin::RawBuffer::GetBuffer()
{
	return m_Buffer;
}

const uint8_t* Lupin::RawBuffer::GetConstBuffer() const
{
	return m_Buffer;
}

size_t Lupin::RawBuffer::GetBufferSize() const
{
	return m_BufferSize;
}
