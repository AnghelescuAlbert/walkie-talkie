#ifndef BOARD_BINDINGS_H
#define BOARD_BINDINGS_H

#include "board.h"
#include "clock_config.h"
#include "fsl_edma.h"
#include "fsl_inputmux_connections.h"
#include "fsl_lpadc.h"
#include "fsl_lptmr.h"
#include "fsl_ctimer.h"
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

#define BOARD_AUDIO_PWM_CTIMER          CTIMER1
#define BOARD_AUDIO_PWM_CLOCK_GATE      kCLOCK_GateCTIMER1
#define BOARD_AUDIO_PWM_RESET           kCTIMER1_RST_SHIFT_RSTn
#define BOARD_AUDIO_PWM_PERIOD_CHANNEL  kCTIMER_Match_3
#define BOARD_AUDIO_PWM_MATCH_CHANNEL   kCTIMER_Match_1

#define BOARD_AUDIO_PACING_CTIMER       CTIMER2
#define BOARD_AUDIO_PACING_CLOCK_GATE   kCLOCK_GateCTIMER2
#define BOARD_AUDIO_PACING_RESET        kCTIMER2_RST_SHIFT_RSTn
#define BOARD_AUDIO_PACING_MATCH_CHANNEL kCTIMER_Match_0
#define BOARD_AUDIO_PACING_CLOCK_HZ     (48000000U)

#define BOARD_AUDIO_PWM_DMA             DMA0
#define BOARD_AUDIO_PWM_DMA_CHANNEL     (1U)
#define BOARD_AUDIO_PWM_DMA_IRQ         DMA_CH1_IRQn
#define BOARD_AUDIO_PWM_DMA_REQUEST     kDma0RequestMuxCtimer2M0

#define BOARD_NRF24_SPI                 LPSPI1
#define BOARD_NRF24_SPI_CLOCK_HZ        BOARD_BOOTCLOCKFRO12M_LPSPI1_CLOCK
#define BOARD_NRF24_SPI_BAUDRATE        500000U // 500 kHz for stable breadboard wires

#define BOARD_NRF24_CE_GPIO             BOARD_INITPINS_NRF_CE_GPIO
#define BOARD_NRF24_CE_PIN              BOARD_INITPINS_NRF_CE_GPIO_PIN

#define BOARD_NRF24_IRQ_GPIO            BOARD_INITPINS_NRF_IRQ_GPIO
#define BOARD_NRF24_IRQ_PIN             BOARD_INITPINS_NRF_IRQ_GPIO_PIN

#endif /* BOARD_BINDINGS_H */
