#include "drivers/audio_uart.h"

static void AudioUart_TransferCallback(LPUART_Type *base,
                                       lpuart_handle_t *handle,
                                       status_t status,
                                       void *user_data)
{
    audio_uart_t *self = (audio_uart_t *)user_data;
    (void)base;
    (void)handle;

    if ((self != NULL) && (status == kStatus_LPUART_TxIdle))
    {
        self->tx_busy = false;
        if (self->config.tx_done_callback != NULL)
        {
            self->config.tx_done_callback(self->config.callback_user_data);
        }
    }
}

project_status_t AudioUart_Init(audio_uart_t *self, const audio_uart_config_t *config)
{
    lpuart_config_t uart_config;

    if ((self == NULL) || (config == NULL) || (config->base == NULL) || (config->source_clock_hz == 0U) ||
        (config->baud_rate == 0U))
    {
        return kProjectStatus_InvalidArgument;
    }

    self->config      = *config;
    self->tx_busy     = false;
    self->initialized = false;

    LPUART_GetDefaultConfig(&uart_config);
    uart_config.baudRate_Bps = config->baud_rate;
    uart_config.enableTx     = true;
    uart_config.enableRx     = false;

    if (LPUART_Init(config->base, &uart_config, config->source_clock_hz) != kStatus_Success)
    {
        return kProjectStatus_HardwareError;
    }

    LPUART_TransferCreateHandle(config->base, &self->handle, AudioUart_TransferCallback, self);
    self->initialized = true;
    return kProjectStatus_Ok;
}

project_status_t AudioUart_TrySend(audio_uart_t *self, const uint8_t *data, size_t size)
{
    lpuart_transfer_t transfer;
    status_t status;

    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }
    if ((data == NULL) || (size == 0U))
    {
        return kProjectStatus_InvalidArgument;
    }
    if (self->tx_busy)
    {
        return kProjectStatus_Busy;
    }

    transfer.data     = (uint8_t *)(uintptr_t)data;
    transfer.dataSize = size;
    self->tx_busy     = true;
    status            = LPUART_TransferSendNonBlocking(self->config.base, &self->handle, &transfer);
    if (status != kStatus_Success)
    {
        self->tx_busy = false;
        return (status == kStatus_LPUART_TxBusy) ? kProjectStatus_Busy : kProjectStatus_HardwareError;
    }

    return kProjectStatus_Ok;
}

bool AudioUart_IsBusy(const audio_uart_t *self)
{
    return (self != NULL) && self->tx_busy;
}
