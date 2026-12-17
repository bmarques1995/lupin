#include "Glyph.hh"
#include <stdexcept>
#include <windows.h>

Lupin::GlyphRange::GlyphRange(uint32_t minCode, uint32_t maxCode) :
	MinCode(minCode),
	MaxCode(maxCode)
{
	if (MinCode >= MaxCode)
		throw std::runtime_error("min code must be less than max code");
}

Lupin::Glyph::Glyph(const artery_font::Glyph<float>& glyph, const artery_font::FontImage<artery_font::StdByteArray, artery_font::StdString>& texture)
{
	//Bottom - Left
	m_PlaneMin = Eigen::Vector2f(glyph.planeBounds.l, glyph.planeBounds.b);
	m_PlaneMax = Eigen::Vector2f(glyph.planeBounds.r, glyph.planeBounds.t);
	m_UVMin = Eigen::Vector2f(glyph.imageBounds.l / texture.width, glyph.imageBounds.b / texture.height);
	m_UVMax = Eigen::Vector2f(glyph.imageBounds.r / texture.width, glyph.imageBounds.t / texture.height);
	m_HAdvance = glyph.advance.h;
}

Lupin::Glyph::~Glyph()
{}

const Eigen::Vector2f& Lupin::Glyph::GetUVMin() const
{
	return m_UVMin;
}

const Eigen::Vector2f& Lupin::Glyph::GetUVMax() const
{
	return m_UVMax;
}

const Eigen::Vector2f& Lupin::Glyph::GetPlaneMin() const
{
	return m_PlaneMin;
}

const Eigen::Vector2f& Lupin::Glyph::GetPlaneMax() const
{
	return m_PlaneMax;
}

const float Lupin::Glyph::GetHAdvance() const
{
	return m_HAdvance;
}
