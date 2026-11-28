
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "samp_cj/character/PlayerCJDeltaValidation.h"
#include "samp_cj/protocol/Protocol.h"

namespace samp_cj::protocol
{
    constexpr std::size_t kDeltaHeaderSize = 8;

    constexpr std::size_t kDeltaBodyPayloadSize = 8;

    constexpr std::size_t kDeltaMaxComponentPayloadSize =
        1 + 1 + 64 + 1 + 64;

    constexpr std::size_t kDeltaMaxPayloadSize =
        kDeltaHeaderSize +
        kDeltaBodyPayloadSize +
        1 +
        character::kComponentCount * kDeltaMaxComponentPayloadSize;

    namespace detail
    {
        class DeltaWriter
        {
        public:
            void WriteUInt8(std::uint8_t value)
            {
                m_data.push_back(value);
            }

            void WriteUInt16(std::uint16_t value)
            {
                m_data.push_back(
                    static_cast<std::uint8_t>(value & 0xFF)
                );

                m_data.push_back(
                    static_cast<std::uint8_t>((value >> 8) & 0xFF)
                );
            }

            void WriteUInt32(std::uint32_t value)
            {
                for (int i = 0; i < 4; ++i)
                {
                    m_data.push_back(
                        static_cast<std::uint8_t>(
                            (value >> (i * 8)) & 0xFF
                        )
                    );
                }
            }

            void WriteFloat(float value)
            {
                std::uint32_t bits = 0;
                static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
                std::memcpy(&bits, &value, sizeof(bits));
                WriteUInt32(bits);
            }

            void WriteString(const std::string& value)
            {
                WriteUInt8(static_cast<std::uint8_t>(value.size()));

                for (unsigned char character : value)
                    WriteUInt8(character);
            }

            const std::vector<std::uint8_t>& GetData() const
            {
                return m_data;
            }

        private:
            std::vector<std::uint8_t> m_data;
        };

        class DeltaReader
        {
        public:
            DeltaReader(
                const std::uint8_t* data,
                std::size_t size)
                : m_data(data),
                  m_size(size)
            {
            }

            bool ReadUInt8(std::uint8_t& value)
            {
                if (m_position >= m_size)
                    return false;

                value = m_data[m_position++];
                return true;
            }

            bool ReadUInt16(std::uint16_t& value)
            {
                if (m_size - m_position < 2)
                    return false;

                value =
                    static_cast<std::uint16_t>(m_data[m_position]) |
                    (static_cast<std::uint16_t>(m_data[m_position + 1]) << 8);

                m_position += 2;
                return true;
            }

            bool ReadUInt32(std::uint32_t& value)
            {
                if (m_size - m_position < 4)
                    return false;

                value = 0;

                for (int i = 0; i < 4; ++i)
                {
                    value |=
                        static_cast<std::uint32_t>(m_data[m_position + i])
                        << (i * 8);
                }

                m_position += 4;
                return true;
            }

            bool ReadFloat(float& value)
            {
                std::uint32_t bits = 0;
                if (!ReadUInt32(bits)) return false;
                static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
                std::memcpy(&value, &bits, sizeof(value));
                return true;
            }

            bool ReadString(std::string& value)
            {
                std::uint8_t length = 0;

                if (!ReadUInt8(length))
                    return false;

                if (length > 64)
                    return false;

                if (m_size - m_position < length)
                    return false;

                value.assign(
                    reinterpret_cast<const char*>(m_data + m_position),
                    length
                );

                m_position += length;
                return true;
            }

            bool IsFinished() const
            {
                return m_position == m_size;
            }

        private:
            const std::uint8_t* m_data;
            std::size_t m_size;
            std::size_t m_position = 0;
        };
    }

    inline bool SerializePlayerCJDelta(
        const character::PlayerCJDelta& delta,
        std::vector<std::uint8_t>& output)
    {
        output.clear();

        if (!character::IsValidPlayerCJDelta(delta))
            return false;

        detail::DeltaWriter writer;

        writer.WriteUInt16(kProtocolVersion);
        writer.WriteUInt8(
            static_cast<std::uint8_t>(MessageType::DeltaUpdate)
        );
        writer.WriteUInt32(delta.revision);
        writer.WriteUInt8(delta.flags);

        if (delta.HasBody())
        {
            writer.WriteFloat(delta.body.fat);
            writer.WriteFloat(delta.body.muscle);
        }

        if (delta.HasAppearance())
        {
            const auto count = static_cast<std::uint8_t>(
                delta.GetChangedComponentCount()
            );

            writer.WriteUInt8(count);

            for (std::size_t i = 0;
                 i < character::kComponentCount;
                 ++i)
            {
                if (!delta.changedComponents[i])
                    continue;

                writer.WriteUInt8(static_cast<std::uint8_t>(i));

                const auto& component = delta.components[i];

                writer.WriteString(component.textureName);
                writer.WriteString(component.modelName);
            }
        }

        output = writer.GetData();

        if (output.size() > kDeltaMaxPayloadSize)
        {
            output.clear();
            return false;
        }

        return true;
    }

    inline bool DeserializePlayerCJDelta(
        const std::vector<std::uint8_t>& input,
        character::PlayerCJDelta& output)
    {
        if (input.size() < kDeltaHeaderSize ||
            input.size() > kDeltaMaxPayloadSize)
        {
            return false;
        }

        detail::DeltaReader reader(
            input.data(),
            input.size()
        );

        std::uint16_t version = 0;
        std::uint8_t messageType = 0;

        character::PlayerCJDelta delta{};

        if (!reader.ReadUInt16(version) ||
            !reader.ReadUInt8(messageType) ||
            !reader.ReadUInt32(delta.revision) ||
            !reader.ReadUInt8(delta.flags))
        {
            return false;
        }

        if (version != kProtocolVersion)
            return false;

        if (messageType !=
            static_cast<std::uint8_t>(MessageType::DeltaUpdate))
        {
            return false;
        }

        if (delta.flags == 0 ||
            (delta.flags & ~kValidDeltaFlags) != 0)
        {
            return false;
        }

        if (delta.HasBody())
        {
            if (!reader.ReadFloat(delta.body.fat) ||
                !reader.ReadFloat(delta.body.muscle))
            {
                return false;
            }
        }

        if (delta.HasAppearance())
        {
            std::uint8_t count = 0;

            if (!reader.ReadUInt8(count))
                return false;

            if (count == 0 ||
                count > character::kComponentCount)
            {
                return false;
            }

            for (std::uint8_t i = 0; i < count; ++i)
            {
                std::uint8_t slot = 0;

                if (!reader.ReadUInt8(slot))
                    return false;

                if (slot >= character::kComponentCount)
                    return false;

                if (delta.changedComponents[slot])
                    return false;

                auto& component = delta.components[slot];

                if (!reader.ReadString(component.textureName) ||
                    !reader.ReadString(component.modelName))
                {
                    return false;
                }

                delta.changedComponents[slot] = true;
            }
        }

        if (!reader.IsFinished())
            return false;

        if (!character::IsValidPlayerCJDelta(delta))
            return false;

        output = std::move(delta);
        return true;
    }
}
