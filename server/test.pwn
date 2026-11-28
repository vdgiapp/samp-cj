
#define FILTERSCRIPT

#include <open.mp>
#include <samp-cj.inc>

public OnFilterScriptInit()
{
    print("[samp-cj-test] filterscript loaded");
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/cjtest", true))
    {
        new Float:fat;
        new Float:muscle;
        new texture[65];
        new model[65];
        new message[160];
        CJ_GetBody(playerid, fat, muscle);
        CJ_GetComponent(playerid, CJ_COMPONENT_TORSO, texture, sizeof(texture), model, sizeof(model));
        format(message, sizeof message, "CJ revision %d, fat %.2f, muscle %.2f, torso %s/%s", CJ_GetRevision(playerid), fat, muscle, texture, model);
        SendClientMessage(playerid, 0xFFFFFFFF, message);
        return 1;
    }
    if (!strcmp(cmdtext, "/cjclothes", true))
    {
        new torso = CJ_SetComponent(playerid, CJ_COMPONENT_TORSO, "bbjersey", "sleevt");
        new legs = CJ_SetComponent(playerid, CJ_COMPONENT_LEGS, "tracktrblue", "tracktr");
        new message[80];
        format(message, sizeof message, "CJ_SetComponent returned torso=%d legs=%d", torso, legs);
        SendClientMessage(playerid, 0xFFFFFFFF, message);
        return 1;
    }
    if (!strcmp(cmdtext, "/cjbody", true))
    {
        new result = CJ_SetBody(playerid, 800.0, 200.0);
        new message[64];
        format(message, sizeof message, "CJ_SetBody returned %d", result);
        SendClientMessage(playerid, 0xFFFFFFFF, message);
        return 1;
    }
    if (!strcmp(cmdtext, "/cjclear", true))
    {
        CJ_ResetCharacter(playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/cjrefresh", true))
    {
        CJ_RefreshPlayer(playerid);
        SendClientMessage(playerid, 0xFFFFFFFF, "CJ snapshot refreshed.");
        return 1;
    }
    return 0;
}

public OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot)
{
    new message[96];
    format(message, sizeof message, "OnCJAppearanceChanged: player %d, slot %d", playerid, _:slot);
    SendClientMessageToAll(0xFFD54FFF, message);
    return 1;
}

public OnCJBodyChanged(playerid, Float:fat, Float:muscle)
{
    new message[112];
    format(message, sizeof message, "OnCJBodyChanged: player %d, fat %.2f, muscle %.2f", playerid, fat, muscle);
    SendClientMessageToAll(0xFFD54FFF, message);
    return 1;
}

public OnCJCharacterReset(playerid)
{
    new message[80];
    format(message, sizeof message, "OnCJCharacterReset: player %d", playerid);
    SendClientMessageToAll(0xFFD54FFF, message);
    return 1;
}
