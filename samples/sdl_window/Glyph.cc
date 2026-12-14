#include "Glyph.hh"
#include <stdexcept>

Lupin::GlyphRange::GlyphRange(uint32_t minCode, uint32_t maxCode) :
	MinCode(minCode),
	MaxCode(maxCode)
{
	if (MinCode >= MaxCode)
		throw std::runtime_error("min code must be less than max code");
}
