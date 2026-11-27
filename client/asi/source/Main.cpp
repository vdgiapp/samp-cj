#include <plugin.h>
#include <CMessages.h>

using namespace plugin;

struct Main
{
    size_t m_frame = 0;

    Main()
    {
        Events::gameProcessEvent += [this]
        {
            OnGameProcess();
        };
    }

    void OnGameProcess()
    {
        m_frame++;

        static char msg[255];
        sprintf_s(msg, "Hello from '%s' plugin! Frame %zu", TARGET_NAME, m_frame);

        CMessages::AddMessageJumpQ(msg, 500, 0);
    }
} gInstance;