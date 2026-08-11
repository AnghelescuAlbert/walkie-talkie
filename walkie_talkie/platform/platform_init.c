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

project_status_t Platform_InitAudioPlaybackRouting(void)
{
    // Ensure CTimers are clocked from the high-frequency FRO (SystemCoreClock, 48MHz)
    CLOCK_AttachClk(kFRO_HF_to_CTIMER1);
    CLOCK_AttachClk(kFRO_HF_to_CTIMER2);

    CLOCK_EnableClock(BOARD_AUDIO_PWM_CLOCK_GATE);
    RESET_ReleasePeripheralReset(BOARD_AUDIO_PWM_RESET);

    CLOCK_EnableClock(BOARD_AUDIO_PACING_CLOCK_GATE);
    RESET_ReleasePeripheralReset(BOARD_AUDIO_PACING_RESET);

    return kProjectStatus_Ok;
}
