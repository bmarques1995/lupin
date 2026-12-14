
#pragma once

#include "RawBuffer.hh"

#include <cstdint>
#include <string>
#include <string_view>

namespace Lupin
{
    class PNGIO
    {
    public:

        static bool WritePNGFile(
            std::string_view filename,
            const RawBuffer* pixels,
            uint32_t width,
            uint32_t height,
            int channels = 4);

        static bool ReadPNGFile(
            RawBuffer* output,
            uint32_t* width,
            uint32_t* height,
            std::string_view filename,
            int channels = 4);

        static bool WritePNGToMemory(
            RawBuffer* output,
            const uint8_t* pixels,
            uint32_t width,
            uint32_t height,
            int channels = 4);

        static bool ReadPNGFromMemory(
            RawBuffer* output,
            uint32_t* width,
            uint32_t* height,
            const RawBuffer* input,
            int channels = 4);
    };
}
