#include "PNGIO.hh"

#include <png.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

namespace Lupin
{

    namespace PNGInternal
    {
        struct PNGReader
        {
            const uint8_t* data;
            size_t size;
            size_t position;
        };

        struct PNGWriter
        {
            RawBuffer* output;
            size_t capacity;
            size_t position;
        };

        static void PNGReadCallback(
            png_structp png,
            png_bytep destination,
            png_size_t length)
        {
            auto* reader = static_cast<PNGReader*>(
                png_get_io_ptr(png));

            if (reader->position > reader->size ||
                length > reader->size - reader->position)
                png_error(png, "Unexpected end of PNG buffer");

            memcpy(
                destination,
                reader->data + reader->position,
                length);

            reader->position += length;
        }

        static void PNGWriteCallback(
            png_structp png,
            png_bytep data,
            png_size_t length)
        {
            auto* writer = static_cast<PNGWriter*>(
                png_get_io_ptr(png));

            if (writer->position > writer->capacity ||
                length > writer->capacity - writer->position)
                png_error(png, "PNG output buffer overflow");

            memcpy(
                writer->output->GetBuffer() + writer->position,
                data,
                length);

            writer->position += length;
        }

        static void PNGFlushCallback(png_structp)
        {}

        static int GetPNGColorType(int channels)
        {
            switch (channels)
            {
            case 1: return PNG_COLOR_TYPE_GRAY;
            case 3: return PNG_COLOR_TYPE_RGB;
            case 4: return PNG_COLOR_TYPE_RGBA;
            default: return -1;
            }
        }
    }
}

bool Lupin::PNGIO::WritePNGToMemory
(
    RawBuffer* output,
    const uint8_t* pixels,
    uint32_t width,
    uint32_t height,
    int channels
)
{
    if (!pixels || !width || !height)
        return false;

    int colorType = PNGInternal::GetPNGColorType(channels);

    if (colorType < 0)
        return false;

    if (static_cast<size_t>(width) >
        std::numeric_limits<size_t>::max() / channels)
        return false;

    size_t rowBytes = static_cast<size_t>(width) * channels;

    if (static_cast<size_t>(height) >
        std::numeric_limits<size_t>::max() / rowBytes)
        return false;

    size_t rawSize = rowBytes * height;

    // O tamanho máximo de saída é limitado pelo tamanho
    // dos pixels mais uma margem para os dados PNG.
    // Utilizamos uma capacidade conservadora.
    size_t capacity = rawSize + rawSize / 2 + 65536;

    if (capacity < rawSize)
        return false;

    RawBuffer temp;
    temp.ResetBuffer(
        std::vector<uint8_t>(capacity, 0).data(),
        capacity);

    PNGInternal::PNGWriter writer{ &temp, capacity, 0 };

    png_structp png = png_create_write_struct(
        PNG_LIBPNG_VER_STRING,
        nullptr, nullptr, nullptr);

    if (!png)
        return false;

    png_infop info = png_create_info_struct(png);

    if (!info)
    {
        png_destroy_write_struct(&png, nullptr);
        return false;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        png_destroy_write_struct(&png, &info);
        return false;
    }

    png_set_write_fn(
        png,
        &writer,
        PNGInternal::PNGWriteCallback,
        PNGInternal::PNGFlushCallback);

    png_set_IHDR(
        png,
        info,
        width,
        height,
        8,
        colorType,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT,
        PNG_FILTER_TYPE_DEFAULT);

    png_write_info(png, info);

    std::vector<png_bytep> rows(height);

    for (uint32_t y = 0; y < height; ++y)
    {
        rows[y] = const_cast<png_bytep>(
            pixels + static_cast<size_t>(y) * rowBytes);
    }

    png_write_image(png, rows.data());
    png_write_end(png, info);

    png_destroy_write_struct(&png, &info);

    output->ResetBuffer(
        temp.GetConstBuffer(),
        writer.position);

    return true;
}

bool Lupin::PNGIO::ReadPNGFromMemory
(
    RawBuffer* output,
    uint32_t* width,
    uint32_t* height,
    const RawBuffer* input,
    int channels
)
{
    if (!width || !height)
        return false;

    *width = 0;
    *height = 0;

    if (!input->GetConstBuffer() ||
        input->GetBufferSize() == 0 ||
        PNGInternal::GetPNGColorType(channels) < 0)
        return false;

    PNGInternal::PNGReader reader{
        input->GetConstBuffer(),
        input->GetBufferSize(),
        0
    };

    png_structp png = png_create_read_struct(
        PNG_LIBPNG_VER_STRING,
        nullptr, nullptr, nullptr);

    if (!png)
        return false;

    png_infop info = png_create_info_struct(png);

    if (!info)
    {
        png_destroy_read_struct(&png, nullptr, nullptr);
        return false;
    }

    uint8_t* pixels = nullptr;

    if (setjmp(png_jmpbuf(png)))
    {
        delete[] pixels;
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }

    png_set_read_fn(png, &reader, PNGInternal::PNGReadCallback);

    png_read_info(png, info);

    png_uint_32 w = png_get_image_width(png, info);
    png_uint_32 h = png_get_image_height(png, info);

    int colorType = png_get_color_type(png, info);
    int bitDepth = png_get_bit_depth(png, info);

    if (!w || !h)
        png_error(png, "Invalid PNG dimensions");

    if (bitDepth == 16)
        png_set_strip_16(png);

    if (colorType == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);

    if (colorType == PNG_COLOR_TYPE_GRAY && bitDepth < 8)
        png_set_expand_gray_1_2_4_to_8(png);

    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);

    if (channels == 4)
    {
        if (colorType == PNG_COLOR_TYPE_GRAY ||
            colorType == PNG_COLOR_TYPE_GRAY_ALPHA)
            png_set_gray_to_rgb(png);

        if (!(colorType & PNG_COLOR_MASK_ALPHA) &&
            !png_get_valid(png, info, PNG_INFO_tRNS))
            png_set_add_alpha(png, 0xFF, PNG_FILLER_AFTER);
    }
    else if (channels == 3)
    {
        if (colorType == PNG_COLOR_TYPE_GRAY ||
            colorType == PNG_COLOR_TYPE_GRAY_ALPHA)
            png_set_gray_to_rgb(png);

        png_set_strip_alpha(png);
    }
    else
    {
        if (colorType == PNG_COLOR_TYPE_RGB ||
            colorType == PNG_COLOR_TYPE_RGB_ALPHA ||
            colorType == PNG_COLOR_TYPE_PALETTE)
            png_set_rgb_to_gray_fixed(png, 1, -1, -1);

        png_set_strip_alpha(png);
    }

    png_read_update_info(png, info);

    size_t rowBytes = png_get_rowbytes(png, info);

    if (static_cast<size_t>(w) >
        std::numeric_limits<size_t>::max() / channels)
        png_error(png, "Invalid row size");

    size_t expectedRowBytes = static_cast<size_t>(w) * channels;

    if (rowBytes != expectedRowBytes ||
        static_cast<size_t>(h) >
        std::numeric_limits<size_t>::max() / rowBytes)
        png_error(png, "Invalid image size");

    size_t totalSize = rowBytes * h;

    pixels = new uint8_t[totalSize];

    std::vector<png_bytep> rows(h);

    for (png_uint_32 y = 0; y < h; ++y)
        rows[y] = pixels + static_cast<size_t>(y) * rowBytes;

    png_read_image(png, rows.data());
    png_read_end(png, nullptr);

    png_destroy_read_struct(&png, &info, nullptr);

    output->ResetBuffer(pixels, totalSize);

    delete[] pixels;

    *width = w;
    *height = h;

    return true;
}

bool Lupin::PNGIO::WritePNGFile
(
    std::string_view filename,
    const RawBuffer* pixels,
    uint32_t width,
    uint32_t height,
    int channels
)
{
    RawBuffer pngBuffer;

    if (!WritePNGToMemory(
        &pngBuffer,
        pixels->GetConstBuffer(),
        width,
        height,
        channels))
        return false;

    std::ofstream file(
        filename.data(),
        std::ios::binary | std::ios::out | std::ios::trunc);

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(
            pngBuffer.GetConstBuffer()),
        static_cast<std::streamsize>(
            pngBuffer.GetBufferSize()));

    return file.good();
}

bool Lupin::PNGIO::ReadPNGFile
(
    RawBuffer* output,
    uint32_t* width,
    uint32_t* height,
    std::string_view filename,
    int channels
)
{
    std::ifstream file(
        std::string(filename),
        std::ios::binary | std::ios::ate);

    if (!file)
        return false;

    std::streampos fileSize = file.tellg();

    if (fileSize <= 0 ||
        static_cast<uintmax_t>(fileSize) >
        static_cast<uintmax_t>(
            std::numeric_limits<size_t>::max()) ||
        static_cast<uintmax_t>(fileSize) >
        static_cast<uintmax_t>(
            std::numeric_limits<std::streamsize>::max()))
        return false;

    size_t size = static_cast<size_t>(fileSize);

    RawBuffer pngBuffer;

    std::vector<uint8_t> temp(size);

    file.seekg(0, std::ios::beg);

    if (!file.read(
        reinterpret_cast<char*>(temp.data()),
        static_cast<std::streamsize>(size)))
        return false;

    file.close();

    pngBuffer.ResetBuffer(temp.data(), size);

    return ReadPNGFromMemory(
        output,
        width,
        height,
        &pngBuffer,
        channels);
}


