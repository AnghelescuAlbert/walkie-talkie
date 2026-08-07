#include "app.h"
#include "app/audio_uart_demo.h"

int main(void)
{
    BOARD_InitHardware();

    if (AudioUartDemo_Init() != kProjectStatus_Ok)
    {
        for (;;)
        {
            __WFI();
        }
    }

    for (;;)
    {
        AudioUartDemo_RunOnce();
    }
}
