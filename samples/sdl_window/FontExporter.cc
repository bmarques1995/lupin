#include "FontExporter.hh"
#include <filesystem>
#include "PNGIO.hh"
#include <fstream>

namespace fs = std::filesystem;

using namespace msdf_atlas;

bool Lupin::FontExporter::ExportFont(std::string_view path, std::initializer_list<GlyphRange> ranges, GlyphExportFormat exportFormat)
{
    msdfgen::FreetypeHandle* ft = msdfgen::initializeFreetype();

    if (!ft)
        return false;

    const std::string filename(path);

    msdfgen::FontHandle* font =
        msdfgen::loadFont(ft, filename.c_str());

    if (!font) {
        msdfgen::deinitializeFreetype(ft);
        return false;
    }

    bool success = false;

    {
        std::vector<GlyphGeometry> glyphs;
        FontGeometry fontGeometry(&glyphs);

        Charset charset;

        for (const GlyphRange& range : ranges) {
            for (uint32_t code = range.MinCode;
                code <= range.MaxCode;
                ++code) {

                charset.add(code);

                if (code == UINT32_MAX)
                    break;
            }
        }

        fontGeometry.loadCharset(font, 1.0, charset);

        if (!glyphs.empty()) {
            constexpr double maxCornerAngle = 3.0;

            for (GlyphGeometry& glyph : glyphs) {
                glyph.edgeColoring(
                    &msdfgen::edgeColoringInkTrap,
                    maxCornerAngle,
                    0
                );
            }

            TightAtlasPacker packer;

            packer.setDimensionsConstraint(
                DimensionsConstraint::SQUARE
            );

            packer.setMinimumScale(24.0);
            packer.setPixelRange(2.0);
            packer.setMiterLimit(1.0);

            if (packer.pack(glyphs.data(), glyphs.size()) >= 0) {
                int width = 0;
                int height = 0;

                packer.getDimensions(width, height);

                if (width > 0 && height > 0) {
                    ImmediateAtlasGenerator<
                        float,
                        4,
                        mtsdfGenerator,
                        BitmapAtlasStorage<byte, 4>
                    > generator(width, height);

                    GeneratorAttributes attributes;

                    generator.setAttributes(attributes);
                    generator.setThreadCount(4);

                    generator.generate(glyphs.data(), glyphs.size());

                    fs::path parentDir = fs::path(path).parent_path();
                    std::string baseName = fs::path(path).stem().string();

                    switch (exportFormat) {
                    case GlyphExportFormat::ARTERY:
                        {
                            auto exportPath = parentDir / (baseName + ".arfont");
                            success = ExportArtery(
                                exportPath.string(),
                                fontGeometry,
                                packer,
                                generator.atlasStorage()
                            );
                        }
                        break;

                    case GlyphExportFormat::JSON:
                        {
                            auto pngPath = parentDir / (baseName + ".png");
                            success = ExportAtlasPNG(pngPath.string(), generator.atlasStorage(), width, height);
                            auto jsonPath = parentDir / (baseName + ".json");
                            success = ExportJson(jsonPath.string(), fontGeometry, packer, width, height);
                        }
                        break;

                    case GlyphExportFormat::CSV:
                        success = ExportCsv(path, fontGeometry);
                        break;
                    }
                }
            }
        }
    }

    msdfgen::destroyFont(font);
    msdfgen::deinitializeFreetype(ft);

    return success;
}

bool Lupin::FontExporter::ExportArtery(std::string_view path, const msdf_atlas::FontGeometry& fontGeometry, const msdf_atlas::TightAtlasPacker& packer, const msdfgen::BitmapConstRef<msdfgen::byte, 4>& atlas)
{
    const std::string filename(path);

    msdf_atlas::ArteryFontExportProperties properties = {};
    properties.fontSize = packer.getScale();
    properties.pxRange = packer.getPixelRange();
    properties.imageType = msdf_atlas::ImageType::MTSDF;
    properties.imageFormat = msdf_atlas::ImageFormat::PNG;

    auto img = msdfgen::BitmapConstSection<msdfgen::byte, 4>(atlas);
    img.reorient(msdfgen::YAxisOrientation::Y_DOWNWARD);

    return msdf_atlas::exportArteryFont<float>(
        &fontGeometry,
        1,
        img,
        filename.c_str(),
        properties
    );
}

bool Lupin::FontExporter::ExportJson(std::string_view path, const msdf_atlas::FontGeometry& fontGeometry, const msdf_atlas::TightAtlasPacker& packer, int width, int height)
{
    msdf_atlas::JsonAtlasMetrics metrics;

    metrics.distanceRange = packer.getPixelRange();
    metrics.size = packer.getScale();
    metrics.width = width;
    metrics.height = height;
    metrics.yDirection = msdfgen::YAxisOrientation::Y_DOWNWARD;
    metrics.grid = nullptr;

    return msdf_atlas::exportJSON(
        &fontGeometry,
        1,
        msdf_atlas::ImageType::MTSDF,
        metrics,
        std::string(path).c_str(),
        true
    );
}

bool Lupin::FontExporter::ExportCsv(std::string_view path, const msdf_atlas::FontGeometry& fontGeometry)
{
    return false;
}

bool Lupin::FontExporter::ExportAtlasPNG(
    const std::string& filename,
    const msdf_atlas::BitmapAtlasStorage<msdf_atlas::byte, 4>& atlas,
    uint32_t width,
    uint32_t height)
{
    RawBuffer pngBuffer;

    const msdfgen::BitmapConstRef<byte, 4> bitmap = atlas;
    const byte* pixels = bitmap.pixels;

    if (!pixels)
        return false;

    if (!PNGIO::WritePNGToMemory(
        &pngBuffer,
        reinterpret_cast<const uint8_t*>(pixels),
        width,
        height,
        4))
        return false;

    std::ofstream file(
        filename,
        std::ios::binary | std::ios::trunc
    );

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(pngBuffer.GetConstBuffer()),
        static_cast<std::streamsize>(pngBuffer.GetBufferSize())
    );

    return file.good();
}