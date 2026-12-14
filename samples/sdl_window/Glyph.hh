#pragma once

#include <cstdint>

namespace Lupin
{
	struct GlyphRange
	{
		const uint32_t MinCode;
		const uint32_t MaxCode;

		GlyphRange(uint32_t minCode, uint32_t maxCode);
	};
}