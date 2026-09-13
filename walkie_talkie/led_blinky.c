#include "app.h"
#include "tests/hardware/radio_audio_test.h"
#include "tests/hardware/speaker_test.h"
#include "board.h"
#include "fsl_debug_console.h"

int main(void)
{
    BOARD_InitHardware();
    BOARD_InitDebugConsole();

    SpeakerTest_Run();

    for (;;)
    {
        __WFI();
    }
}
