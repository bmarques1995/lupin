#pragma once

#include <string>
#include "RawBuffer.hh"
#include <cstdint>
#include "Buffer.hh"
#include "Glyph.hh"
#include <unordered_map>

namespace Lupin
{
	struct GlyphInstance
	{
		Eigen::Vector2f position;
		Eigen::Vector2f planeMin;
		Eigen::Vector2f planeMax;
		Eigen::Vector2f uvMin;
		Eigen::Vector2f uvMax;
	};

	class TextRenderer
	{
	public:
		TextRenderer(std::string_view fontName, std::initializer_list<GlyphRange> ranges,
			uint32_t screenWidth, uint32_t screenHeight);
		~TextRenderer();

		void ExportTexture(RawBuffer* buffer, uint32_t* width, uint32_t* height);
		uint32_t PushTextToSBuffer(std::vector<Lupin::GlyphInstance>* buffer, std::u8string_view text, const Eigen::Vector2f& padding);

		void SetFontSize(float size);
		void SetScreenDimensions(uint32_t width, uint32_t height);
	private:

		void ReadArtery(artery_font::StdArteryFont<float>* arfont, std::string_view font_name);
		uint32_t GetCodeFromMultiChar(std::u8string_view::const_iterator* element, std::u8string_view::const_iterator end);

		float m_FontSize;
		std::unordered_map<uint32_t, Lupin::Glyph> m_Glyphs;
		uint32_t m_TextureWidth;
		uint32_t m_TextureHeight;
		uint32_t m_ScreenWidth;
		uint32_t m_ScreenHeight;
		RawBuffer m_Texture;
	};
}