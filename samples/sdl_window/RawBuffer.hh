#pragma once

#include <cstdlib>
#include <cstdint>

namespace Lupin
{
	class RawBuffer
	{
	public:
		RawBuffer();
		RawBuffer(const uint8_t* buffer, size_t bufferSize);
		~RawBuffer();

		RawBuffer(const RawBuffer&) = delete;
		RawBuffer& operator=(const RawBuffer&) = delete;

		void ResetBuffer(const uint8_t* buffer, size_t bufferSize);

		uint8_t* GetBuffer();
		const uint8_t* GetConstBuffer() const;
		size_t GetBufferSize() const;

	private:
		uint8_t* m_Buffer;
		size_t m_BufferSize;
	};
}
