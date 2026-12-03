// SA-MP Legacy Plugin Entry Point (samp-cj)
//
// This file implements the standard SA-MP server plugin interface.
// It exposes PAWN natives matching server/samp-cj.inc and routes
// them to the shared PlayerStateManager / PlayerStateSynchronizer.
//
// SA-MP plugin SDK types are forward-declared here to avoid a
// mandatory SDK dependency; the ABI is stable across all SA-MP
// server versions we target.

#if defined(_WIN32)
#define EXPORT __declspec(dllexport)
#define PLUGIN_CALL __stdcall
#define AMX_NATIVE_CALL
#else
#define EXPORT __attribute__((visibility("default")))
#define PLUGIN_CALL
#define AMX_NATIVE_CALL
#endif

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "LegacyRakNet.h"
#include "LegacyIncomingRpc.h"
#include "samp_cj/server/ClientCapabilityManager.h"

// -----------------------------------------------------------------
// Minimal SA-MP plugin SDK forward declarations
// (matches sampgdk / SA-MP server plugin SDK ABI)
// -----------------------------------------------------------------

using cell = std::int32_t;
using ucell = std::uint32_t;

struct AMX;
struct AMX_NATIVE_INFO
{
    const char* name;
    cell (AMX_NATIVE_CALL *func)(AMX*, cell*);
};

// -----------------------------------------------------------------
// SA-MP plugin SDK function-pointer table indices
// -----------------------------------------------------------------

enum SupportsFlags : std::uint32_t
{
    SUPPORTS_VERSION = 0x0200,
    SUPPORTS_VERSION_MASK = 0xFFFF00,
    SUPPORTS_AMX_NATIVES = 0x010000
};

// amx_* functions provided by the server
using logprintf_t = void(*)(const char* fmt, ...);
using amx_Register_t = int(*)(AMX*, const AMX_NATIVE_INFO*, int);
using amx_GetString_fn_t = int(*)(char*, const cell*, int, std::size_t);
using amx_GetAddr_t = int(*)(AMX*, cell, cell**);
using amx_Exec_t = int(*)(AMX*, cell*, int);
using amx_FindPublic_t = int(*)(AMX*, const char*, int*);
using amx_Push_t = int(*)(AMX*, cell);
using get_rak_server_t = void*(*)();

static logprintf_t s_logprintf = nullptr;
static amx_Register_t s_amxRegister = nullptr;
static amx_GetString_fn_t s_amxGetString = nullptr;
static amx_GetAddr_t s_amxGetAddr = nullptr;
static amx_Exec_t s_amxExec = nullptr;
static amx_FindPublic_t s_amxFindPublic = nullptr;
static amx_Push_t s_amxPush = nullptr;
static std::vector<AMX*> s_loadedAmxs;

// -----------------------------------------------------------------
// Plugin data table indices (matches SA-MP plugin SDK)
// -----------------------------------------------------------------

static get_rak_server_t s_getRakServer = nullptr;
static void* s_rakServer = nullptr;
static bool s_helloRegistered = false;

// -----------------------------------------------------------------
// Core shared subsystems
// -----------------------------------------------------------------

#include "samp_cj/server/PlayerStateManager.h"
#include "samp_cj/server/PlayerStateSynchronizer.h"
#include "samp_cj/character/CharacterAppearance.h"
#include "samp_cj/character/BodyState.h"
#include "samp_cj/protocol/Serialization.h"
#include "samp_cj/protocol/DeltaSerialization.h"
#include "samp_cj/protocol/Protocol.h"
#include "samp_cj/protocol/Version.h"
#include "samp_cj/server/ServerBroadcaster.h"

static float CellToFloat(cell value)
{
    float result = 0.0f;
    static_assert(sizeof(result) == sizeof(value), "float and cell must be 32-bit");
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

static cell FloatToCell(float value)
{
    cell result = 0;
    static_assert(sizeof(result) == sizeof(value), "float and cell must be 32-bit");
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

static void DispatchCallback(const char* name, const std::vector<cell>& arguments)
{
    if (!s_amxFindPublic || !s_amxPush || !s_amxExec) return;

    const auto scripts = s_loadedAmxs;
    for (AMX* amx : scripts)
    {
        if (!amx) continue;
        int index = 0;
        if (s_amxFindPublic(amx, name, &index) != 0) continue;

        bool pushed = true;
        for (auto it = arguments.rbegin(); it != arguments.rend(); ++it)
        {
            if (s_amxPush(amx, *it) != 0)
            {
                pushed = false;
                break;
            }
        }

        if (!pushed) continue;
        cell retval = 0;
        s_amxExec(amx, &retval, index);
    }
}

static samp_cj::server::PlayerStateManager s_stateManager;
static samp_cj::server::PlayerStateSynchronizer s_synchronizer(s_stateManager);
static samp_cj::server::ClientCapabilityManager s_capabilities;

// ODR definition for the extern declared in ServerBroadcaster.h
samp_cj::server::SendRpcFn samp_cj::server::g_sendRpcFn = nullptr;

// Legacy RPC handlers return void, so this handler cannot stop delivery to
// other plugins. It only acts on packets carrying the samp-cj envelope.
static void OnCJRpc(samp_cj::server::legacy::IncomingRPCParameters* parameters)
{
    if (!parameters || !s_rakServer || (parameters->numberOfBitsOfData % 8) != 0) return;

    samp_cj::protocol::EnvelopeType type{};
    const std::uint8_t* body = nullptr;
    std::size_t bodySize = 0;
    const std::size_t size = parameters->numberOfBitsOfData / 8;
    if (!samp_cj::protocol::ParseEnvelope(parameters->input, size, type, body, bodySize)) return;
    if (type != samp_cj::protocol::EnvelopeType::ClientHello) return;

    const int playerId = samp_cj::server::legacy::GetPlayerIndex(s_rakServer, parameters->sender);
    if (playerId < 0) return;

    s_capabilities.AcceptHello(static_cast<samp_cj::server::PlayerId>(playerId), body, bodySize);
}

static bool EnsureRakServer()
{
    if (!s_rakServer && s_getRakServer) s_rakServer = s_getRakServer();

    if (s_rakServer && !s_helloRegistered)
    {
        samp_cj::server::legacy::RegisterIncomingRpc(s_rakServer, samp_cj::protocol::kRpcCJ, &OnCJRpc);
        s_helloRegistered = true;
    }

    return s_rakServer != nullptr;
}

static void SendRpcImpl(int rpcId, std::uint16_t targetPlayerId, const std::uint8_t* data, std::size_t size)
{
    if (rpcId < 0 || rpcId > 255 || !EnsureRakServer()) return;

    samp_cj::server::legacy::SendRpc(s_rakServer, static_cast<std::uint8_t>(rpcId), targetPlayerId, data, size);
}

// -----------------------------------------------------------------
// Helper: read PAWN string param
// -----------------------------------------------------------------

static bool ReadString(AMX* amx, cell addr, char* buf, std::size_t maxLen)
{
    if (!s_amxGetAddr || !s_amxGetString) return false;
    cell* ptr = nullptr;
    if (s_amxGetAddr(amx, addr, &ptr) != 0) return false;
    s_amxGetString(buf, ptr, 0, maxLen);
    buf[maxLen - 1] = '\0';
    return true;
}

// -----------------------------------------------------------------
// Helper: build and broadcast snapshot for a player
// -----------------------------------------------------------------

static void BroadcastSnapshot(samp_cj::server::PlayerId playerId)
{
    std::vector<std::uint8_t> snapshot;
    if (!s_synchronizer.BuildSnapshot(playerId, snapshot)) return;
    samp_cj::server::ServerBroadcaster::SendSnapshotToAll(playerId, snapshot);
}

static void DispatchBodyChanged(samp_cj::server::PlayerId playerId)
{
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return;
    DispatchCallback
    (
        "OnCJBodyChanged",
        {
            static_cast<cell>(playerId),
            FloatToCell(state->body.fat),
            FloatToCell(state->body.muscle)
        }
    );
}

static void SynchronizeAllPlayers()
{
    std::vector<std::uint8_t> snapshot;
    s_stateManager.ForEachPlayer([&](samp_cj::server::PlayerId playerId, const samp_cj::character::PlayerCJState&)
    {
        if (s_synchronizer.BuildSnapshot(playerId, snapshot))
        {
            samp_cj::server::ServerBroadcaster::SendSnapshotToAll(playerId, snapshot);
        }
    });
}

static void BroadcastDelta(samp_cj::server::PlayerId playerId)
{
    const auto* pending = s_stateManager.FindPendingDelta(playerId);
    if (!pending) return;

    const std::uint32_t revision = pending->revision;
    std::vector<std::uint8_t> delta;
    if (!s_synchronizer.BuildDelta(playerId, delta)) return;

    samp_cj::server::ServerBroadcaster::SendDeltaToAll(playerId, delta);
    s_stateManager.AcknowledgePendingDelta(playerId, revision);
}

// -----------------------------------------------------------------
// PAWN native implementations
// -----------------------------------------------------------------

// CJ_SetComponent(playerid, slot, texture[], model[])
static cell AMX_NATIVE_CALL Native_CJ_SetComponent(AMX* amx, cell* params)
{
    if (params[0] < 4 * sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto slot = static_cast<samp_cj::character::ComponentSlot>(params[2]);

    char texture[65]{};
    char model[65]{};
    if (!ReadString(amx, params[3], texture, sizeof(texture))) return 0;
    if (!ReadString(amx, params[4], model, sizeof(model))) return 0;

    samp_cj::character::ComponentItem item;
    item.textureName = texture;
    item.modelName = model;

    if (!s_stateManager.Has(playerId) || !s_stateManager.UpdateComponent(playerId, slot, item)) return 0;

    BroadcastDelta(playerId);
    DispatchCallback("OnCJAppearanceChanged", {static_cast<cell>(playerId), static_cast<cell>(slot)});
    return 1;
}

// CJ_ClearComponent(playerid, slot)
static cell AMX_NATIVE_CALL Native_CJ_ClearComponent(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < 2 * sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto slot = static_cast<samp_cj::character::ComponentSlot>(params[2]);

    samp_cj::character::ComponentItem empty;
    empty.Clear();

    if (!s_stateManager.UpdateComponent(playerId, slot, empty)) return 0;

    BroadcastDelta(playerId);
    DispatchCallback("OnCJAppearanceChanged", {static_cast<cell>(playerId), static_cast<cell>(slot)});
    return 1;
}

// CJ_GetComponent(playerid, slot, texture[], textureSize, model[], modelSize)
static cell AMX_NATIVE_CALL Native_CJ_GetComponent(AMX* amx, cell* params)
{
    if (params[0] < 6 * sizeof(cell) || !s_amxGetAddr || params[2] < 0 || static_cast<std::size_t>(params[2]) >= samp_cj::character::kComponentCount || params[4] <= 0 || params[6] <= 0) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto slot = static_cast<samp_cj::character::ComponentSlot>(params[2]);

    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    const auto& comp = state->appearance.Get(slot);
    if (!comp.IsEquipped()) return 0;

    // Write back texture
    cell* textureAddr = nullptr;
    if (s_amxGetAddr(amx, params[3], &textureAddr) == 0 && textureAddr)
    {
        const std::size_t textureSize = static_cast<std::size_t>(params[4]);
        // amx_SetString not stored; use amxGetString reverse trick via raw write
        const auto& t = comp.textureName;
        const std::size_t len = std::min(t.size(), textureSize - 1);
        for (std::size_t i = 0; i < len; ++i)
        {
            textureAddr[i] = static_cast<cell>(t[i]);
        }
        textureAddr[len] = 0;
    }

    // Write back model
    cell* modelAddr = nullptr;
    if (s_amxGetAddr(amx, params[5], &modelAddr) == 0 && modelAddr)
    {
        const std::size_t modelSize = static_cast<std::size_t>(params[6]);
        const auto& m = comp.modelName;
        const std::size_t len = std::min(m.size(), modelSize - 1);
        for (std::size_t i = 0; i < len; ++i)
        {
            modelAddr[i] = static_cast<cell>(m[i]);
        }
        modelAddr[len] = 0;
    }

    return 1;
}

// CJ_IsComponentEquipped(playerid, slot)
static cell AMX_NATIVE_CALL Native_CJ_IsComponentEquipped(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < 2 * sizeof(cell) || params[2] < 0 || static_cast<std::size_t>(params[2]) >= samp_cj::character::kComponentCount) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto slot = static_cast<samp_cj::character::ComponentSlot>(params[2]);

    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    return state->appearance.Get(slot).IsEquipped() ? 1 : 0;
}

// CJ_ResetAppearance(playerid)
static cell AMX_NATIVE_CALL Native_CJ_ResetAppearance(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    std::vector<samp_cj::character::ComponentSlot> changedSlots;
    for (std::size_t i = 0; i < samp_cj::character::kComponentCount; ++i)
    {
        const auto slot = static_cast<samp_cj::character::ComponentSlot>(i);
        if (state->appearance.Get(slot).IsEquipped()) changedSlots.push_back(slot);
    }

    if (!s_stateManager.ResetAppearance(playerId)) return 0;

    BroadcastDelta(playerId);
    for (const auto slot : changedSlots)
    {
        DispatchCallback("OnCJAppearanceChanged", {static_cast<cell>(playerId), static_cast<cell>(slot)});
    }
    return 1;
}

// CJ_SetBody(playerid, fat, muscle)
static cell AMX_NATIVE_CALL Native_CJ_SetBody(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < 3 * sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);

    samp_cj::character::BodyState body;
    body.fat = CellToFloat(params[2]);
    body.muscle = CellToFloat(params[3]);

    if (!s_stateManager.Has(playerId) || !s_stateManager.UpdateBody(playerId, body)) return 0;

    BroadcastDelta(playerId);
    DispatchBodyChanged(playerId);
    return 1;
}

// CJ_SetFat(playerid, fat)
static cell AMX_NATIVE_CALL Native_CJ_SetFat(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < 2 * sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    samp_cj::character::BodyState body = state->body;
    body.fat = CellToFloat(params[2]);

    if (!s_stateManager.UpdateBody(playerId, body)) return 0;

    BroadcastDelta(playerId);
    DispatchBodyChanged(playerId);
    return 1;
}

// CJ_SetMuscle(playerid, muscle)
static cell AMX_NATIVE_CALL Native_CJ_SetMuscle(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < 2 * sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    samp_cj::character::BodyState body = state->body;
    body.muscle = CellToFloat(params[2]);

    if (!s_stateManager.UpdateBody(playerId, body)) return 0;

    BroadcastDelta(playerId);
    DispatchBodyChanged(playerId);
    return 1;
}

// CJ_GetBody(playerid, &fat, &muscle)
static cell AMX_NATIVE_CALL Native_CJ_GetBody(AMX* amx, cell* params)
{
    if (params[0] < 3 * sizeof(cell)) return 0;
    if (!s_amxGetAddr) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return 0;

    cell* fatAddr = nullptr;
    cell* muscleAddr = nullptr;

    if (s_amxGetAddr(amx, params[2], &fatAddr) == 0 && fatAddr)
    {
        *fatAddr = FloatToCell(state->body.fat);
    }

    if (s_amxGetAddr(amx, params[3], &muscleAddr) == 0 && muscleAddr)
    {
        *muscleAddr = FloatToCell(state->body.muscle);
    }

    return 1;
}

// CJ_ResetBody(playerid)
static cell AMX_NATIVE_CALL Native_CJ_ResetBody(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    if (!s_stateManager.ResetBody(playerId)) return 0;

    BroadcastDelta(playerId);
    DispatchBodyChanged(playerId);
    return 1;
}

// CJ_ResetCharacter(playerid)
static cell AMX_NATIVE_CALL Native_CJ_ResetCharacter(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    if (!s_stateManager.ResetCharacter(playerId)) return 0;

    BroadcastDelta(playerId);
    DispatchCallback("OnCJCharacterReset", {static_cast<cell>(playerId)});
    return 1;
}

// CJ_GetRevision(playerid)
static cell AMX_NATIVE_CALL Native_CJ_GetRevision(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    const auto* state = s_stateManager.Find(playerId);
    if (!state) return -1;

    return static_cast<cell>(state->revision);
}

// CJ_RefreshPlayer(playerid)
static cell AMX_NATIVE_CALL Native_CJ_RefreshPlayer(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    if (!s_stateManager.Has(playerId)) return 0;

    BroadcastSnapshot(playerId);
    return 1;
}

static cell AMX_NATIVE_CALL Native_CJ_IsClientConnected(AMX*, cell* params)
{
    if (params[0] < sizeof(cell)) return 0;
    const auto* capability = s_capabilities.Find(static_cast<samp_cj::server::PlayerId>(params[1]));
    return capability && capability->connected ? 1 : 0;
}

static cell AMX_NATIVE_CALL Native_CJ_IsClientCompatible(AMX*, cell* params)
{
    if (params[0] < sizeof(cell)) return 0;
    const auto* capability = s_capabilities.Find(static_cast<samp_cj::server::PlayerId>(params[1]));
    return capability && capability->IsCompatible() ? 1 : 0;
}

static cell AMX_NATIVE_CALL Native_CJ_GetClientProtocol(AMX*, cell* params)
{
    if (params[0] < sizeof(cell)) return -1;
    const auto* capability = s_capabilities.Find(static_cast<samp_cj::server::PlayerId>(params[1]));
    return capability && capability->connected ? static_cast<cell>(capability->protocol) : -1;
}

static cell AMX_NATIVE_CALL Native_CJ_GetClientVersion(AMX* amx, cell* params)
{
    if (params[0] < 4 * sizeof(cell) || !s_amxGetAddr) return 0;
    const auto* capability = s_capabilities.Find(static_cast<samp_cj::server::PlayerId>(params[1]));
    if (!capability || !capability->connected) return 0;

    cell* outputs[3]{};
    for (int i = 0; i < 3; ++i)
    {
        if (s_amxGetAddr(amx, params[2 + i], &outputs[i]) != 0 || !outputs[i]) return 0;
    }

    *outputs[0] = capability->major;
    *outputs[1] = capability->minor;
    *outputs[2] = capability->patch;
    return 1;
}

// CJ_OnPlayerConnect(playerid)
static cell AMX_NATIVE_CALL Native_CJ_OnPlayerConnect(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    s_stateManager.Connect(playerId);
    s_capabilities.Connect(playerId);
    samp_cj::server::ServerBroadcaster::SendResetToAll(playerId);
    return 1;
}

// CJ_OnPlayerSpawn(playerid)
static cell AMX_NATIVE_CALL Native_CJ_OnPlayerSpawn(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    if (!s_stateManager.Has(playerId)) return 0;

    SynchronizeAllPlayers();
    return 1;
}

// CJ_OnPlayerDisconnect(playerid)
static cell AMX_NATIVE_CALL Native_CJ_OnPlayerDisconnect(AMX* amx, cell* params)
{
    (void)amx;
    if (params[0] < sizeof(cell)) return 0;

    const auto playerId = static_cast<samp_cj::server::PlayerId>(params[1]);
    s_stateManager.Disconnect(playerId);
    s_capabilities.Disconnect(playerId);
    return 1;
}

// -----------------------------------------------------------------
// Native table
// -----------------------------------------------------------------

static const AMX_NATIVE_INFO kNatives[] =
{
    {"CJ_SetComponent", Native_CJ_SetComponent},
    {"CJ_ClearComponent", Native_CJ_ClearComponent},
    {"CJ_GetComponent", Native_CJ_GetComponent},
    {"CJ_IsComponentEquipped",Native_CJ_IsComponentEquipped},
    {"CJ_ResetAppearance", Native_CJ_ResetAppearance},

    {"CJ_SetBody", Native_CJ_SetBody},
    {"CJ_SetFat", Native_CJ_SetFat},
    {"CJ_SetMuscle", Native_CJ_SetMuscle},
    {"CJ_GetBody", Native_CJ_GetBody},
    {"CJ_ResetBody", Native_CJ_ResetBody},

    {"CJ_ResetCharacter", Native_CJ_ResetCharacter},
    {"CJ_GetRevision", Native_CJ_GetRevision},
    {"CJ_RefreshPlayer", Native_CJ_RefreshPlayer},
    {"CJ_IsClientConnected", Native_CJ_IsClientConnected},
    {"CJ_IsClientCompatible", Native_CJ_IsClientCompatible},
    {"CJ_GetClientVersion", Native_CJ_GetClientVersion},
    {"CJ_GetClientProtocol", Native_CJ_GetClientProtocol},
    {"CJ_OnPlayerConnect", Native_CJ_OnPlayerConnect},
    {"CJ_OnPlayerSpawn", Native_CJ_OnPlayerSpawn},
    {"CJ_OnPlayerDisconnect", Native_CJ_OnPlayerDisconnect},

    {nullptr, nullptr}
};

// -----------------------------------------------------------------
// SA-MP plugin SDK entry points
// -----------------------------------------------------------------

// plugin_data table indices used by SA-MP server (plugincommon.h)
enum PluginDataIndex : std::size_t
{
    PLUGIN_DATA_LOGPRINTF = 0x00,
    PLUGIN_DATA_AMX_EXPORTS = 0x10,
    PLUGIN_DATA_RAKSERVER = 0xE2
};

// AMX exports sub-table indices (amxplugin.h alphabetical order)
enum AmxExportsIndex : std::size_t
{
    AMX_EXPORTS_Exec = 7,
    AMX_EXPORTS_FindPublic = 9,
    AMX_EXPORTS_GetAddr = 13,
    AMX_EXPORTS_GetString = 17,
    AMX_EXPORTS_Push = 29,
    AMX_EXPORTS_Register = 33,
};

extern "C"
{
    EXPORT unsigned int PLUGIN_CALL Supports()
    {
        return SUPPORTS_VERSION | SUPPORTS_AMX_NATIVES;
    }

    EXPORT bool PLUGIN_CALL Load(void** ppData)
    {
        s_logprintf = reinterpret_cast<logprintf_t>(ppData[PLUGIN_DATA_LOGPRINTF]);

        void** amxExports = reinterpret_cast<void**>(ppData[PLUGIN_DATA_AMX_EXPORTS]);
        s_amxExec = reinterpret_cast<amx_Exec_t>(amxExports[AMX_EXPORTS_Exec]);
        s_amxFindPublic = reinterpret_cast<amx_FindPublic_t>(amxExports[AMX_EXPORTS_FindPublic]);
        s_amxGetAddr = reinterpret_cast<amx_GetAddr_t> (amxExports[AMX_EXPORTS_GetAddr]);
        s_amxGetString = reinterpret_cast<amx_GetString_fn_t>(amxExports[AMX_EXPORTS_GetString]);
        s_amxPush = reinterpret_cast<amx_Push_t>(amxExports[AMX_EXPORTS_Push]);
        s_amxRegister = reinterpret_cast<amx_Register_t> (amxExports[AMX_EXPORTS_Register]);

        s_getRakServer = reinterpret_cast<get_rak_server_t>(ppData[PLUGIN_DATA_RAKSERVER]);

        if (s_logprintf)
        {
            s_logprintf("[samp-cj] legacy plugin v%u.%u.%u (protocol %u)",
                static_cast<unsigned>(samp_cj::protocol::kVersionMajor),
                static_cast<unsigned>(samp_cj::protocol::kVersionMinor),
                static_cast<unsigned>(samp_cj::protocol::kVersionPatch),
                static_cast<unsigned>(samp_cj::protocol::kProtocolVersion));
        }
        samp_cj::server::g_sendRpcFn = &SendRpcImpl;

        if (s_logprintf)
        {
            s_logprintf("[samp-cj] Legacy plugin loaded.");
        }

        return true;
    }

    EXPORT void PLUGIN_CALL Unload()
    {
        if (s_rakServer && s_helloRegistered)
        {
            samp_cj::server::legacy::UnregisterIncomingRpc(s_rakServer, samp_cj::protocol::kRpcCJ);
        }
        s_helloRegistered = false;
        samp_cj::server::g_sendRpcFn = nullptr;
        s_loadedAmxs.clear();
        s_rakServer = nullptr;
        s_getRakServer = nullptr;

        if (s_logprintf)
        {
            s_logprintf("[samp-cj] Legacy plugin unloaded.");
        }
    }

    // Called for each AMX script that gets loaded (each GM / FS)
    EXPORT void PLUGIN_CALL AmxLoad(AMX* amx)
    {
        EnsureRakServer();
        if (s_amxRegister)
        {
            s_amxRegister(amx, kNatives, -1);
        }
        if (amx && std::find(s_loadedAmxs.begin(), s_loadedAmxs.end(), amx) == s_loadedAmxs.end())
        {
            s_loadedAmxs.push_back(amx);
        }
    }

    EXPORT void PLUGIN_CALL AmxUnload(AMX* amx)
    {
        s_loadedAmxs.erase(std::remove(s_loadedAmxs.begin(), s_loadedAmxs.end(), amx), s_loadedAmxs.end());
    }
}
