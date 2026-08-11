#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

#define PROJECT_AUDIO_SAMPLE_RATE_HZ       (8000U)
#define PROJECT_AUDIO_BLOCK_SAMPLES        (64U)
#define PROJECT_AUDIO_DMA_BLOCK_COUNT      (4U)
#define PROJECT_AUDIO_UART_BAUD_RATE        (230400U)
#define PROJECT_PTT_DEBOUNCE_MS             (20U)
#define PROJECT_SYSTICK_HZ                  (1000U)
#define PROJECT_AUDIO_STREAM_MAX_FRAME_SIZE (160U)
#define PROJECT_AUDIO_PWM_PERIOD_TICKS      (128U)

#if ((16000U % PROJECT_AUDIO_SAMPLE_RATE_HZ) != 0U)
#error "The selected sample rate must divide the 16 kHz LPTMR source clock."
#endif

#if (PROJECT_AUDIO_UART_BAUD_RATE < (PROJECT_AUDIO_SAMPLE_RATE_HZ * 20U))
#error "UART is too slow for 16-bit PCM plus framing."
#endif

#endif /* PROJECT_CONFIG_H */
