
#define FILTERSCRIPT

#include <open.mp>
#include "samp-cj.inc"

public OnPlayerText(playerid, text[])
{
    if (!strcmp(text, "/cjtest", true))
    {
        new Float:fat;
        new Float:muscle;
        new texture[65];
        new model[65];
        new message[160];

        CJ_GetBody(playerid, fat, muscle);
        CJ_GetComponent(playerid, CJ_COMPONENT_TORSO, texture, sizeof texture, model, sizeof model);
        format(message, sizeof message, "CJ revision %d, fat %.2f, muscle %.2f, torso %s/%s", CJ_GetRevision(playerid), fat, muscle, texture, model);
        SendClientMessage(playerid, 0xFFFFFFFF, message);
        return 0;
    }

    if (!strcmp(text, "/cjbody", true))
    {
        CJ_SetBody(playerid, 800.0, 200.0);
        SendClientMessage(playerid, 0xFFFFFFFF, "CJ body updated.");
        return 0;
    }

    if (!strcmp(text, "/cjclear", true))
    {
        CJ_ResetCharacter(playerid);
        SendClientMessage(playerid, 0xFFFFFFFF, "CJ state reset.");
        return 0;
    }

    if (!strcmp(text, "/cjrefresh", true))
    {
        CJ_RefreshPlayer(playerid);
        SendClientMessage(playerid, 0xFFFFFFFF, "CJ snapshot refreshed.");
        return 0;
    }

    return 1;
}

public OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot)
{
    return 1;
}

public OnCJBodyChanged(playerid, Float:fat, Float:muscle)
{
    return 1;
}

public OnCJCharacterReset(playerid)
{
    return 1;
}
