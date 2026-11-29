#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace samp_cj::server::legacy
{
#pragma pack(push, 1)
    struct PlayerID
    {
        std::uint32_t binaryAddress;
        std::uint16_t port;
    };
#pragma pack(pop)

    constexpr PlayerID kUnassignedPlayerId{0xFFFFFFFFu, 0xFFFFu};

    class BitStream
    {
    public:
        BitStream()
            : m_numberOfBitsAllocated(kStackAllocationSize * 8),
              m_data(m_stackData)
        {
        }

        ~BitStream()
        {
            if (m_data != m_stackData)
                std::free(m_data);
        }

        BitStream(const BitStream&) = delete;
        BitStream& operator=(const BitStream&) = delete;

        bool Write(const std::uint8_t* data, std::size_t size)
        {
            if (!data || size == 0 || size > static_cast<std::size_t>(0x0FFFFFFF)) return false;

            const int bits = static_cast<int>(size * 8);
            if (!EnsureCapacity(bits)) return false;

            std::memcpy(m_data + (m_numberOfBitsUsed / 8), data, size);
            m_numberOfBitsUsed += bits;
            return true;
        }

    private:
        static constexpr int kStackAllocationSize = 256;

        bool EnsureCapacity(int additionalBits)
        {
            const int requiredBits = m_numberOfBitsUsed + additionalBits;
            if (requiredBits <= m_numberOfBitsAllocated) return true;

            const int requiredBytes = (requiredBits + 7) / 8;
            const int allocatedBytes = requiredBytes * 2;
            void* memory = nullptr;

            if (m_data == m_stackData)
            {
                memory = std::malloc(static_cast<std::size_t>(allocatedBytes));
                if (!memory) return false;
                std::memcpy(memory, m_stackData, static_cast<std::size_t>((m_numberOfBitsUsed + 7) / 8));
            }
            else
            {
                memory = std::realloc(m_data, static_cast<std::size_t>(allocatedBytes));
                if (!memory) return false;
            }

            m_data = static_cast<std::uint8_t*>(memory);
            m_numberOfBitsAllocated = allocatedBytes * 8;
            return true;
        }

        int m_numberOfBitsUsed = 0;
        int m_numberOfBitsAllocated = 0;
        int m_readOffset = 0;
        std::uint8_t* m_data = nullptr;
        bool m_copyData = true;
        std::uint8_t m_stackData[kStackAllocationSize]{};
    };

#if defined(_WIN32)
    constexpr std::size_t kRpcVtableIndex = 32;
    constexpr std::size_t kGetPlayerIdVtableIndex = 58;
    using RpcFn = bool(__thiscall*)(void*, std::uint8_t*, BitStream*, int, int, char, PlayerID, bool, bool);
    using GetPlayerIdFn = PlayerID(__thiscall*)(void*, int);
#else
    constexpr std::size_t kRpcVtableIndex = 35;
    constexpr std::size_t kGetPlayerIdVtableIndex = 59;
    using RpcFn = bool(*)(void*, std::uint8_t*, BitStream*, int, int, char, PlayerID, bool, bool);
    using GetPlayerIdFn = PlayerID(*)(void*, int);
#endif

    inline PlayerID GetPlayerId(void* rakServer, int playerIndex)
    {
        auto** vtable = *reinterpret_cast<void***>(rakServer);
        auto function = reinterpret_cast<GetPlayerIdFn>(vtable[kGetPlayerIdVtableIndex]);
        return function(rakServer, playerIndex);
    }

    enum class PacketPriority : int
    {
        High = 1
    };

    enum class PacketReliability : int
    {
        ReliableOrdered = 9
    };

    inline bool SendRpc(
        void* rakServer,
        std::uint8_t rpcId,
        std::uint16_t targetPlayerId,
        const std::uint8_t* data,
        std::size_t size)
    {
        if (!rakServer) return false;

        BitStream stream;
        if (!stream.Write(data, size)) return false;

        const bool broadcast = targetPlayerId == 0xFFFF;
        const PlayerID destination = broadcast
            ? kUnassignedPlayerId
            : GetPlayerId(rakServer, static_cast<int>(targetPlayerId));

        auto** vtable = *reinterpret_cast<void***>(rakServer);
        auto function = reinterpret_cast<RpcFn>(vtable[kRpcVtableIndex]);
        return function(
            rakServer,
            &rpcId,
            &stream,
            static_cast<int>(PacketPriority::High),
            static_cast<int>(PacketReliability::ReliableOrdered),
            0,
            destination,
            broadcast,
            false);
    }
}
