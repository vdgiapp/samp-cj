
#pragma once

#include <Windows.h>
#include <cstdint>
#include <limits>

namespace samp_cj::client
{
    enum class SampVersion : std::uint8_t
    {
        Unknown = 0,
        V037R1,
        V037R3_1,
        V037R5_1,
        V03DL_1,
        V037R3
    };

    struct SampVersionInfo
    {
        DWORD timeDateStamp = 0;
        DWORD sizeOfImage = 0;
        SampVersion version = SampVersion::Unknown;

        bool IsSupported() const
        {
            return version != SampVersion::Unknown;
        }
    };

    class SampVersionDetector
    {
    public:
        static SampVersion Detect()
        {
            return Detect(GetModuleHandleA("samp.dll"));
        }

        static SampVersion Detect(HMODULE module)
        {
            return DetectInfo(module).version;
        }

        static SampVersionInfo DetectInfo()
        {
            return DetectInfo(GetModuleHandleA("samp.dll"));
        }

        static SampVersionInfo DetectInfo(HMODULE module)
        {
            SampVersionInfo result{};

            if (module == nullptr)
                return result;

            const auto *base =
                reinterpret_cast<const std::uint8_t *>(module);

            const auto *dosHeader =
                reinterpret_cast<const IMAGE_DOS_HEADER *>(base);

            if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
                return result;

            if (dosHeader->e_lfanew <= 0)
                return result;

            const DWORD ntOffset =
                static_cast<DWORD>(dosHeader->e_lfanew);

            constexpr DWORD kNtHeaderMinimumSize =
                sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER);

            if (ntOffset >
                (std::numeric_limits<DWORD>::max)() -
                    kNtHeaderMinimumSize)
            {
                return result;
            }

            const auto *ntHeaders =
                reinterpret_cast<const IMAGE_NT_HEADERS32 *>(
                    base + ntOffset);

            if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
                return result;

            const auto &fileHeader = ntHeaders->FileHeader;

            if (fileHeader.Machine != IMAGE_FILE_MACHINE_I386)
                return result;

            if (fileHeader.SizeOfOptionalHeader <
                sizeof(IMAGE_OPTIONAL_HEADER32))
            {
                return result;
            }

            const auto &optionalHeader =
                ntHeaders->OptionalHeader;

            if (optionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
                return result;

            result.timeDateStamp = fileHeader.TimeDateStamp;
            result.sizeOfImage = optionalHeader.SizeOfImage;

            result.version = Match(
                result.timeDateStamp,
                result.sizeOfImage);

            return result;
        }

        static const char *GetVersionName(SampVersion version)
        {
            switch (version)
            {
            case SampVersion::V037R1:
                return "SA-MP 0.3.7-R1";

            case SampVersion::V037R3:
                return "SA-MP 0.3.7-R3";

            case SampVersion::V037R3_1:
                return "SA-MP 0.3.7-R3-1";

            case SampVersion::V037R5_1:
                return "SA-MP 0.3.7-R5";

            case SampVersion::V03DL_1:
                return "SA-MP 0.3.DL-1";

            default:
                return "Unknown";
            }
        }

    private:
        static SampVersion Match(DWORD timestamp, DWORD imageSize)
        {
            // SA-MP 0.3.7-R1
            if (timestamp == 0x5542F47A &&
                imageSize == 0x00330000)
            {
                return SampVersion::V037R1;
            }

            // SA-MP 0.3.7-R3
            if (timestamp == 0x5C08E5BC &&
                imageSize == 0x0027E000)
            {
                return SampVersion::V037R3;
            }

            // SA-MP 0.3.7-R3-1
            if (timestamp == 0x5C0B4243 &&
                imageSize == 0x0027E000)
            {
                return SampVersion::V037R3_1;
            }

            // SA-MP 0.3.7-R5
            if (timestamp == 0x6372C39E &&
                imageSize == 0x0027E000)
            {
                return SampVersion::V037R5_1;
            }

            // SA-MP 0.3.DL-1
            if (timestamp == 0x5A6A3130 &&
                imageSize == 0x002BE000)
            {
                return SampVersion::V03DL_1;
            }

            return SampVersion::Unknown;
        }
    };
}
