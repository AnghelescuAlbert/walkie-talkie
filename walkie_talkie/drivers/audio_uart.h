#ifndef AUDIO_UART_H
#define AUDIO_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common/project_status.h"
#include "fsl_lpuart.h"

typedef void (*audio_uart_tx_done_callback_t)(void *user_data);

typedef struct
{
    LPUART_Type *base;
    uint32_t source_clock_hz;
    uint32_t baud_rate;
    audio_uart_tx_done_callback_t tx_done_callback;
    void *callback_user_data;
} audio_uart_config_t;

typedef struct
{
    audio_uart_config_t config;
    lpuart_handle_t handle;
    volatile bool tx_busy;
    bool initialized;
} audio_uart_t;

project_status_t AudioUart_Init(audio_uart_t *self, const audio_uart_config_t *config);
project_status_t AudioUart_TrySend(audio_uart_t *self, const uint8_t *data, size_t size);
bool AudioUart_IsBusy(const audio_uart_t *self);

#endif /* AUDIO_UART_H */
