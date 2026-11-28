
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "Protocol.h"
#include "samp_cj/character/PlayerCJState.h"

namespace samp_cj::protocol
{
    constexpr std::uint8_t kMaxTextureNameLength = 64;
    constexpr std::uint8_t kMaxModelNameLength = 64;

    constexpr std::size_t kPlayerCJStateMaxPayloadSize =
        2 + 4 + 4 + 4 + 1 +
        character::kComponentCount *
            (1 + kMaxTextureNameLength + 1 + kMaxModelNameLength);

    // ---------------------------------------------------------
    // Validation
    // ---------------------------------------------------------

    inline bool IsValidAsciiName(const std::string &value, std::size_t maxLength)
    {
        if (value.empty() || value.size() > maxLength)
            return false;

        for (unsigned char c : value)
        {
            // Printable ASCII, excluding whitespace and control chars.
            if (c < 0x21 || c > 0x7E)
                return false;
        }

        return true;
    }

    inline bool IsValidComponent(const character::ComponentItem &component)
    {
        const bool textureEmpty = component.textureName.empty();
        const bool modelEmpty = component.modelName.empty();

        // Both empty means an unused slot.
        if (textureEmpty && modelEmpty)
            return true;

        // A component must have both names.
        if (textureEmpty || modelEmpty)
            return false;

        return IsValidAsciiName(component.textureName, kMaxTextureNameLength) &&
            IsValidAsciiName(component.modelName, kMaxModelNameLength);
    }

    inline bool IsValidPlayerCJState(const character::PlayerCJState &state)
    {
        if (!state.IsValid())
            return false;

        for (const auto &component : state.appearance.components)
        {
            if (!IsValidComponent(component))
                return false;
        }

        return true;
    }

    // ---------------------------------------------------------
    // Binary Writer
    // ---------------------------------------------------------

    class BinaryWriter
    {
    public:
        void WriteU8(std::uint8_t value)
        {
            _data.push_back(value);
        }

        void WriteU16(std::uint16_t value)
        {
            _data.push_back(static_cast<std::uint8_t>(value & 0xFF));

            _data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
        }

        void WriteU32(std::uint32_t value)
        {
            _data.push_back(static_cast<std::uint8_t>(value & 0xFF));
            _data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
            _data.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
            _data.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
        }

        void WriteFloat(float value)
        {
            std::uint32_t bits = 0;
            static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
            std::memcpy(&bits, &value, sizeof(bits));
            WriteU32(bits);
        }

        bool WriteString(const std::string &value, std::size_t maxLength)
        {
            if (value.size() > maxLength || value.size() > 255)
                return false;

            WriteU8(static_cast<std::uint8_t>(value.size()));

            for (unsigned char c : value)
                WriteU8(c);

            return true;
        }

        const std::vector<std::uint8_t> &GetData() const
        {
            return _data;
        }

    private:
        std::vector<std::uint8_t> _data;
    };

    // ---------------------------------------------------------
    // Binary Reader
    // ---------------------------------------------------------

    class BinaryReader
    {
    public:
        explicit BinaryReader(const std::vector<std::uint8_t> &data) : _data(data), _offset(0)
        {
        }

        bool ReadU8(std::uint8_t &value)
        {
            if (Remaining() < 1)
                return false;

            value = _data[_offset++];
            return true;
        }

        bool ReadU16(std::uint16_t &value)
        {
            if (Remaining() < 2)
                return false;

            value =
                static_cast<std::uint16_t>(_data[_offset]) |
                (static_cast<std::uint16_t>(_data[_offset + 1]) << 8);

            _offset += 2;
            return true;
        }

        bool ReadU32(std::uint32_t &value)
        {
            if (Remaining() < 4)
                return false;

            value =
                static_cast<std::uint32_t>(_data[_offset]) |
                (static_cast<std::uint32_t>(_data[_offset + 1]) << 8) |
                (static_cast<std::uint32_t>(_data[_offset + 2]) << 16) |
                (static_cast<std::uint32_t>(_data[_offset + 3]) << 24);

            _offset += 4;
            return true;
        }

        bool ReadFloat(float &value)
        {
            std::uint32_t bits = 0;
            if (!ReadU32(bits)) return false;
            static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
            std::memcpy(&value, &bits, sizeof(value));
            return true;
        }

        bool ReadString(std::string &value, std::size_t maxLength)
        {
            std::uint8_t length = 0;

            if (!ReadU8(length))
                return false;

            if (length > maxLength || Remaining() < length)
                return false;

            value.clear();
            value.reserve(length);

            for (std::uint8_t i = 0; i < length; ++i)
            {
                const std::uint8_t c = _data[_offset++];

                if (c < 0x21 || c > 0x7E)
                    return false;

                value.push_back(static_cast<char>(c));
            }

            return true;
        }

        std::size_t Remaining() const
        {
            return _data.size() - _offset;
        }

    private:
        const std::vector<std::uint8_t> &_data;
        std::size_t _offset;
    };

    // ---------------------------------------------------------
    // PlayerCJState Serialization
    // ---------------------------------------------------------

    inline bool SerializePlayerCJState(const character::PlayerCJState &state, std::vector<std::uint8_t> &output)
    {
        output.clear();

        if (!IsValidPlayerCJState(state))
            return false;

        BinaryWriter writer;

        writer.WriteU16(kProtocolVersion);
        writer.WriteU32(state.revision);

        writer.WriteFloat(state.body.fat);
        writer.WriteFloat(state.body.muscle);

        writer.WriteU8(static_cast<std::uint8_t>(character::kComponentCount));

        for (const auto &component : state.appearance.components)
        {
            if (!writer.WriteString(component.textureName, kMaxTextureNameLength))
                return false;

            if (!writer.WriteString(component.modelName, kMaxModelNameLength))
                return false;
        }

        output = writer.GetData();
        return true;
    }

    // ---------------------------------------------------------
    // PlayerCJState Deserialization
    // ---------------------------------------------------------

    inline bool DeserializePlayerCJState(const std::vector<std::uint8_t> &input, character::PlayerCJState &output)
    {
        if (input.empty() || input.size() > kPlayerCJStateMaxPayloadSize)
            return false;

        BinaryReader reader(input);

        character::PlayerCJState temporary{};

        std::uint16_t version = 0;
        std::uint8_t componentCount = 0;

        if (!reader.ReadU16(version) ||
            !reader.ReadU32(temporary.revision) ||
            !reader.ReadFloat(temporary.body.fat) ||
            !reader.ReadFloat(temporary.body.muscle) ||
            !reader.ReadU8(componentCount))
        {
            return false;
        }

        if (version != kProtocolVersion)
            return false;

        if (componentCount != character::kComponentCount)
            return false;

        for (auto &component : temporary.appearance.components)
        {
            if (!reader.ReadString(component.textureName, kMaxTextureNameLength))
                return false;

            if (!reader.ReadString(component.modelName, kMaxModelNameLength))
                return false;

            if (!IsValidComponent(component))
                return false;
        }

        // Reject truncated data and unexpected trailing bytes.
        if (reader.Remaining() != 0)
            return false;

        if (!temporary.IsValid())
            return false;

        // Commit only after the entire payload is valid.
        output = std::move(temporary);
        return true;
    }
}
