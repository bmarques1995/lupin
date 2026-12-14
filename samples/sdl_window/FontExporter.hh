#pragma once

#include "Glyph.hh"
#include <string>
#include <initializer_list>
#include <msdf-atlas-gen/msdf-atlas-gen.h>
#include <msdfgen/msdfgen.h>

namespace Lupin
{
	enum class GlyphExportFormat
	{
		ARTERY,
		JSON,
		CSV
	};

	class FontExporter
	{
	public:
		static bool ExportFont(std::string_view path, std::initializer_list<GlyphRange> ranges, GlyphExportFormat exportFormat = GlyphExportFormat::ARTERY);

    private:
        static bool ExportArtery(
            std::string_view path,
            const msdf_atlas::FontGeometry& fontGeometry,
            const msdf_atlas::TightAtlasPacker& packer,
            const msdfgen::BitmapConstRef<msdfgen::byte, 4>& atlas
        );

        static bool ExportJson(
            std::string_view path,
            const msdf_atlas::FontGeometry& fontGeometry,
            const msdf_atlas::TightAtlasPacker& packer,
            int width,
            int height);

        static bool ExportCsv(
            std::string_view path,
            const msdf_atlas::FontGeometry& fontGeometry
        );

        static bool ExportAtlasPNG(
            const std::string& filename,
            const msdf_atlas::BitmapAtlasStorage<msdf_atlas::byte, 4>& atlas,
            uint32_t width,
            uint32_t height);
	};
}