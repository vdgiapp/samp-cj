
#include <plugin.h>

#include "Character/ClientCharacterState.h"

struct Main
{
    samp_cj::client::ClientCharacterState m_localState{};

    Main()
    {
        // Client initialization.
    }
};
Main gInstance;