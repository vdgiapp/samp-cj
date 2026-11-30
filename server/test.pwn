#define FILTERSCRIPT

#include <open.mp>
#include <samp-cj.inc>

#define CJ_TEST_COLOR 0xFFD54FFF
#define CJ_INFO_COLOR 0xFFFFFFFF

stock CJTestResult(playerid, const operation[], result)
{
    new message[128];
    format(message, sizeof message, "%s returned %d, revision %d", operation, result, CJ_GetRevision(playerid));
    SendClientMessage(playerid, CJ_INFO_COLOR, message);
    return result;
}

stock CJTestSetComponent(playerid, E_CJ_COMPONENT_SLOT:slot, const texture[], const model[])
{
    new result = CJ_SetComponent(playerid, slot, texture, model);
    new message[160];
    format(message, sizeof message, "slot %d => %s/%s, result %d, revision %d", _:slot, texture, model, result, CJ_GetRevision(playerid));
    SendClientMessage(playerid, CJ_INFO_COLOR, message);
    return result;
}

stock CJTestDumpComponent(playerid, E_CJ_COMPONENT_SLOT:slot)
{
    new texture[65];
    new model[65];
    new message[160];
    CJ_GetComponent(playerid, slot, texture, sizeof texture, model, sizeof model);
    format(message, sizeof message, "slot %d: %s/%s", _:slot, texture, model);
    SendClientMessage(playerid, CJ_INFO_COLOR, message);
    return 1;
}

public OnFilterScriptInit()
{
    print("[samp-cj-test] detailed filterscript loaded");
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/cjclient", true))
    {
        new major;
        new minor;
        new patch;
        new message[128];
        new connected = CJ_IsClientConnected(playerid);
        new compatible = CJ_IsClientCompatible(playerid);
        new protocol = CJ_GetClientProtocol(playerid);
        new hasVersion = CJ_GetClientVersion(playerid, major, minor, patch);
        format(message, sizeof message, "client=%d compatible=%d version=%d.%d.%d version_ok=%d protocol=%d", connected, compatible, major, minor, patch, hasVersion, protocol);
        SendClientMessage(playerid, CJ_INFO_COLOR, message);
        return 1;
    }

    if (!strcmp(cmdtext, "/cjhelp", true))
    {
        SendClientMessage(playerid, CJ_INFO_COLOR, "/cjclient /cjtorso /cjhead /cjlegs /cjshoes /cjtattoo4..12");
        SendClientMessage(playerid, CJ_INFO_COLOR, "/cjnecklace /cjwatch /cjglasses /cjhat /cjextra");
        SendClientMessage(playerid, CJ_INFO_COLOR, "/cjfat /cjmuscle /cjbody /cjlean /cjclear <slot> /cjreset /cjdump /cjrefresh");
        return 1;
    }

    if (!strcmp(cmdtext, "/cjtorso", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TORSO, "bbjersey", "sleevt");
    if (!strcmp(cmdtext, "/cjhead", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_HEAD, "afroblond", "afro");
    if (!strcmp(cmdtext, "/cjlegs", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_LEGS, "tracktrblue", "tracktr");
    if (!strcmp(cmdtext, "/cjshoes", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_SHOES, "bask1prowht", "bask1");

    if (!strcmp(cmdtext, "/cjtattoo4", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_4, "4weed", "4WEED");
    if (!strcmp(cmdtext, "/cjtattoo5", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_5, "5gun", "5GUN");
    if (!strcmp(cmdtext, "/cjtattoo6", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_6, "6aztec", "6AZTEC");
    if (!strcmp(cmdtext, "/cjtattoo7", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_7, "7mary", "7MARY");
    if (!strcmp(cmdtext, "/cjtattoo8", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_8, "8santos", "8SANTOS");
    if (!strcmp(cmdtext, "/cjtattoo9", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_9, "9homeboy", "9HOMBY");
    if (!strcmp(cmdtext, "/cjtattoo10", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_10, "10weed", "10WEED");
    if (!strcmp(cmdtext, "/cjtattoo11", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_11, "11grove", "11GROVE");
    if (!strcmp(cmdtext, "/cjtattoo12", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_TATTOO_12, "12angels", "12ANGEL");

    if (!strcmp(cmdtext, "/cjnecklace", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_NECKLACE, "neckgold", "neck2");
    if (!strcmp(cmdtext, "/cjwatch", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_WATCH, "watchcro", "watch");
    if (!strcmp(cmdtext, "/cjglasses", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_GLASSES, "glasses03dark", "glasses03");
    if (!strcmp(cmdtext, "/cjhat", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_HAT, "cowboy", "cowboy");
    if (!strcmp(cmdtext, "/cjextra", true)) return CJTestSetComponent(playerid, CJ_COMPONENT_EXTRA, "balaclava", "balaclava");

    if (!strcmp(cmdtext, "/cjfat", true)) return CJTestResult(playerid, "CJ_SetBody fat", CJ_SetBody(playerid, 1000.0, 0.0));
    if (!strcmp(cmdtext, "/cjmuscle", true)) return CJTestResult(playerid, "CJ_SetBody muscle", CJ_SetBody(playerid, 0.0, 1000.0));
    if (!strcmp(cmdtext, "/cjbody", true)) return CJTestResult(playerid, "CJ_SetBody", CJ_SetBody(playerid, 800.0, 200.0));
    if (!strcmp(cmdtext, "/cjlean", true)) return CJTestResult(playerid, "CJ_SetBody", CJ_SetBody(playerid, 0.0, 0.0));

    if (!strcmp(cmdtext, "/cjclear torso", true)) return CJTestResult(playerid, "CJ_ClearComponent torso", CJ_ClearComponent(playerid, CJ_COMPONENT_TORSO));
    if (!strcmp(cmdtext, "/cjclear head", true)) return CJTestResult(playerid, "CJ_ClearComponent head", CJ_ClearComponent(playerid, CJ_COMPONENT_HEAD));
    if (!strcmp(cmdtext, "/cjclear legs", true)) return CJTestResult(playerid, "CJ_ClearComponent legs", CJ_ClearComponent(playerid, CJ_COMPONENT_LEGS));
    if (!strcmp(cmdtext, "/cjclear shoes", true)) return CJTestResult(playerid, "CJ_ClearComponent shoes", CJ_ClearComponent(playerid, CJ_COMPONENT_SHOES));
    if (!strcmp(cmdtext, "/cjclear appearance", true)) return CJTestResult(playerid, "CJ_ResetAppearance", CJ_ResetAppearance(playerid));
    if (!strcmp(cmdtext, "/cjclear body", true)) return CJTestResult(playerid, "CJ_ResetBody", CJ_ResetBody(playerid));

    if (!strcmp(cmdtext, "/cjreset", true)) return CJTestResult(playerid, "CJ_ResetCharacter", CJ_ResetCharacter(playerid));
    if (!strcmp(cmdtext, "/cjrefresh", true)) return CJTestResult(playerid, "CJ_RefreshPlayer", CJ_RefreshPlayer(playerid));

    if (!strcmp(cmdtext, "/cjdump", true))
    {
        new Float:fat;
        new Float:muscle;
        new message[128];
        CJ_GetBody(playerid, fat, muscle);
        format(message, sizeof message, "revision %d, fat %.2f, muscle %.2f", CJ_GetRevision(playerid), fat, muscle);
        SendClientMessage(playerid, CJ_INFO_COLOR, message);
        for (new slot = 0; slot < _:CJ_COMPONENT_COUNT; ++slot)
            CJTestDumpComponent(playerid, E_CJ_COMPONENT_SLOT:slot);
        return 1;
    }

    return 0;
}

public OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot)
{
    new message[96];
    format(message, sizeof message, "OnCJAppearanceChanged: player %d, slot %d", playerid, _:slot);
    SendClientMessageToAll(CJ_TEST_COLOR, message);
    return 1;
}

public OnCJBodyChanged(playerid, Float:fat, Float:muscle)
{
    new message[112];
    format(message, sizeof message, "OnCJBodyChanged: player %d, fat %.2f, muscle %.2f", playerid, fat, muscle);
    SendClientMessageToAll(CJ_TEST_COLOR, message);
    return 1;
}

public OnCJCharacterReset(playerid)
{
    new message[80];
    format(message, sizeof message, "OnCJCharacterReset: player %d", playerid);
    SendClientMessageToAll(CJ_TEST_COLOR, message);
    return 1;
}
