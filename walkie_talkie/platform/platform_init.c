#include "platform/platform_init.h"

#include "config/board_bindings.h"
#include "fsl_clock.h"
#include "fsl_inputmux.h"
#include "fsl_reset.h"

project_status_t Platform_InitAudioCaptureRouting(void)
{
    CLOCK_SetupFRO16KClocking(kCLKE_16K_SYSTEM | kCLKE_16K_COREMAIN);

    CLOCK_EnableClock(kCLOCK_GateINPUTMUX0);
    RESET_ReleasePeripheralReset(kINPUTMUX0_RST_SHIFT_RSTn);
    INPUTMUX_AttachSignal(INPUTMUX0, BOARD_MIC_ADC_TRIGGER_ID, BOARD_MIC_ADC_TRIGGER_SIGNAL);

    return kProjectStatus_Ok;
}
