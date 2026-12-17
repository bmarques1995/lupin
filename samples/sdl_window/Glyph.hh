#pragma once

#include <cstdint>
#include <Eigen/Eigen>
#include <artery-font/std-artery-font.h>

namespace Lupin
{
	struct GlyphRange
	{
		const uint32_t MinCode;
		const uint32_t MaxCode;

		GlyphRange(uint32_t minCode, uint32_t maxCode);
	};

	class Glyph
	{
	public:
		Glyph
		(
			const artery_font::Glyph<float>& glyph,
			const artery_font::FontImage<artery_font::StdByteArray, artery_font::StdString>& texture
		);
		~Glyph();

		const Eigen::Vector2f& GetUVMin() const ;
		const Eigen::Vector2f& GetUVMax() const;
		const Eigen::Vector2f& GetPlaneMin() const;
		const Eigen::Vector2f& GetPlaneMax() const;
		const float GetHAdvance() const;

	private:
		Eigen::Vector2f m_UVMin;
		Eigen::Vector2f m_UVMax;

		Eigen::Vector2f m_PlaneMin;
		Eigen::Vector2f m_PlaneMax;

		float m_HAdvance;
	};
}