#ifndef BOARD_BINDINGS_H
#define BOARD_BINDINGS_H

#include "board.h"
#include "clock_config.h"
#include "fsl_edma.h"
#include "fsl_inputmux_connections.h"
#include "fsl_lpadc.h"
#include "fsl_lptmr.h"
#include "pin_mux.h"

#define BOARD_PTT_GPIO       BOARD_INITPINS_SW2_GPIO
#define BOARD_PTT_GPIO_PIN   BOARD_INITPINS_SW2_GPIO_PIN
#define BOARD_PTT_ACTIVE_LOW (1U)

#define BOARD_MIC_ADC                ADC0
#define BOARD_MIC_ADC_CHANNEL        (13U)
#define BOARD_MIC_ADC_COMMAND_ID     (1U)
#define BOARD_MIC_ADC_TRIGGER_ID     (0U)
#define BOARD_MIC_ADC_TRIGGER_SIGNAL kINPUTMUX_Lptmr0ToAdc0Trigger

#define BOARD_MIC_TIMER              LPTMR0
#define BOARD_MIC_TIMER_CLOCK_HZ     (16000U)

#define BOARD_MIC_DMA                 DMA0
#define BOARD_MIC_DMA_CHANNEL         (0U)
#define BOARD_MIC_DMA_IRQ             DMA_CH0_IRQn
#define BOARD_MIC_DMA_REQUEST         kDma0RequestMuxAdc0FifoRequest

#define BOARD_AUDIO_UART              LPUART0
#define BOARD_AUDIO_UART_CLOCK_HZ     BOARD_BOOTCLOCKFRO12M_LPUART0_CLOCK

#endif /* BOARD_BINDINGS_H */
