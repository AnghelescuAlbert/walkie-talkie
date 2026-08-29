#include "platform/platform_init.h"

#include "config/board_bindings.h"
#include "fsl_clock.h"
#include "fsl_inputmux.h"
#include "fsl_reset.h"
#include "fsl_lpspi.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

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

#include "fsl_debug_console.h"

project_status_t Platform_InitRadioRouting(void)
{
    PRINTF("  -> [INIT] Enabling LPSPI1 clock and reset...\r\n");
    // Enable clocks and release reset for LPSPI1
    CLOCK_EnableClock(kCLOCK_GateLPSPI1);
    RESET_ReleasePeripheralReset(kLPSPI1_RST_SHIFT_RSTn);
    
    PRINTF("  -> [INIT] Enabling GPIO2 clock and reset...\r\n");
    // Enable GPIO2 clock for CSN (P2_6)
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);

    PRINTF("  -> [INIT] Calling LPSPI_MasterGetDefaultConfig...\r\n");
    // The clock source for LPSPI1 is configured by generated code (FRO_HF_DIV, 48MHz).
    // We just need to initialize the LPSPI1 master.
    
    lpspi_master_config_t spiConfig;
    LPSPI_MasterGetDefaultConfig(&spiConfig);
    
    spiConfig.baudRate = BOARD_NRF24_SPI_BAUDRATE;
    
    PRINTF("  -> [INIT] Calling LPSPI_MasterInit...\r\n");
    LPSPI_MasterInit(BOARD_NRF24_SPI, &spiConfig, BOARD_NRF24_SPI_CLOCK_HZ);
    
    PRINTF("  -> [INIT] Initializing CSN, CE and IRQ GPIO pins...\r\n");
    
    // Override pin_mux.c which set P2_6 as LPSPI1_PCS1. We need it as GPIO for manual control.
    CLOCK_EnableClock(kCLOCK_GatePORT2);
    PORT_SetPinMux(PORT2, 6U, kPORT_MuxAlt0);
    
    // Enable PORT3 and GPIO3 for CE and IRQ
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    
    // Initialize CE and IRQ pins
    gpio_pin_config_t ceConfig = {
        .pinDirection = kGPIO_DigitalOutput,
        .outputLogic = 0U
    };
    GPIO_PinInit(BOARD_NRF24_CE_GPIO, BOARD_NRF24_CE_PIN, &ceConfig);
    
    gpio_pin_config_t irqConfig = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic = 0U
    };
    GPIO_PinInit(BOARD_NRF24_IRQ_GPIO, BOARD_NRF24_IRQ_PIN, &irqConfig);

    PRINTF("  -> [INIT] Platform_InitRadioRouting done.\r\n");
    return kProjectStatus_Ok;
}
