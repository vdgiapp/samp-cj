
#if defined _SAMP_CJ_INCLUDED
    #endinput
#endif
#define _SAMP_CJ_INCLUDED

// ============================================================
// Component slots
// ============================================================

enum E_CJ_COMPONENT_SLOT
{
    CJ_COMPONENT_TORSO = 0,
    CJ_COMPONENT_HEAD,
    CJ_COMPONENT_LEGS,
    CJ_COMPONENT_SHOES,

    CJ_COMPONENT_TATTOO_4,
    CJ_COMPONENT_TATTOO_5,
    CJ_COMPONENT_TATTOO_6,
    CJ_COMPONENT_TATTOO_7,
    CJ_COMPONENT_TATTOO_8,
    CJ_COMPONENT_TATTOO_9,
    CJ_COMPONENT_TATTOO_10,
    CJ_COMPONENT_TATTOO_11,
    CJ_COMPONENT_TATTOO_12,

    CJ_COMPONENT_NECKLACE,
    CJ_COMPONENT_WATCH,
    CJ_COMPONENT_GLASSES,
    CJ_COMPONENT_HAT,
    CJ_COMPONENT_EXTRA,

    CJ_COMPONENT_COUNT
};

// ============================================================
// Appearance natives
// ============================================================

// Equip a component using GTA SA texture/model names.
native CJ_SetComponent(playerid, E_CJ_COMPONENT_SLOT:slot, const texture[], const model[]);

// Clear one component.
native CJ_ClearComponent(playerid, E_CJ_COMPONENT_SLOT:slot);

// Get the currently stored component.
// Returns 1 if equipped, otherwise 0.
native CJ_GetComponent(playerid, E_CJ_COMPONENT_SLOT:slot, texture[], textureSize, model[], modelSize);

// Check whether a component is equipped.
native CJ_IsComponentEquipped(playerid, E_CJ_COMPONENT_SLOT:slot);

// Restore the default CJ outfit. Returns 1 only when state changes.
native CJ_ResetAppearance(playerid);

// ============================================================
// Body natives
// Fat and muscle values: 0 - 1000
// ============================================================

native CJ_SetBody(playerid, Float:fat, Float:muscle);
native CJ_SetFat(playerid, Float:fat);
native CJ_SetMuscle(playerid, Float:muscle);

native CJ_GetBody(playerid, &Float:fat, &Float:muscle);
native CJ_ResetBody(playerid);

// ============================================================
// Character natives
// ============================================================

// Restore the default CJ outfit and reset body values to 0.0.
native CJ_ResetCharacter(playerid);

// Get current state revision.
native CJ_GetRevision(playerid);

native bool:CJ_IsClientConnected(playerid);
native bool:CJ_IsClientCompatible(playerid);
native CJ_GetClientVersion(playerid, &major, &minor, &patch);
native CJ_GetClientProtocol(playerid);

// Broadcast this player's authoritative full snapshot to all clients.
native CJ_RefreshPlayer(playerid);

// Internal lifecycle natives (auto-hooked below).
native CJ_OnPlayerConnect(playerid);
native CJ_OnPlayerSpawn(playerid);
native CJ_OnPlayerDisconnect(playerid);

// ============================================================
// Callbacks
// ============================================================

// Called after an authoritative component mutation.
// CJ_ResetAppearance invokes it once for each component actually cleared.
forward OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot);

// Called with the final authoritative body values after a body mutation.
forward OnCJBodyChanged(playerid, Float:fat, Float:muscle);

// Called once after CJ_ResetCharacter changes state.
forward OnCJCharacterReset(playerid);

// ============================================================
// Player lifecycle hooks
// ============================================================

public OnPlayerConnect(playerid)
{
    CJ_OnPlayerConnect(playerid);
    #if defined CJ_OnPlayerConnect_Chain
        return CJ_OnPlayerConnect_Chain(playerid);
    #else
        return 1;
    #endif
}
#if defined _ALS_OnPlayerConnect
    #undef OnPlayerConnect
#else
    #define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect CJ_OnPlayerConnect_Chain
#if defined CJ_OnPlayerConnect_Chain
    forward CJ_OnPlayerConnect_Chain(playerid);
#endif

public OnPlayerSpawn(playerid)
{
    CJ_OnPlayerSpawn(playerid);
    #if defined CJ_OnPlayerSpawn_Chain
        return CJ_OnPlayerSpawn_Chain(playerid);
    #else
        return 1;
    #endif
}
#if defined _ALS_OnPlayerSpawn
    #undef OnPlayerSpawn
#else
    #define _ALS_OnPlayerSpawn
#endif
#define OnPlayerSpawn CJ_OnPlayerSpawn_Chain
#if defined CJ_OnPlayerSpawn_Chain
    forward CJ_OnPlayerSpawn_Chain(playerid);
#endif

public OnPlayerDisconnect(playerid, reason)
{
    CJ_OnPlayerDisconnect(playerid);
    #if defined CJ_OnPlayerDisconnect_Chain
        return CJ_OnPlayerDisconnect_Chain(playerid, reason);
    #else
        return 1;
    #endif
}
#if defined _ALS_OnPlayerDisconnect
    #undef OnPlayerDisconnect
#else
    #define _ALS_OnPlayerDisconnect
#endif
#define OnPlayerDisconnect CJ_OnPlayerDisconnect_Chain
#if defined CJ_OnPlayerDisconnect_Chain
    forward CJ_OnPlayerDisconnect_Chain(playerid, reason);
#endif