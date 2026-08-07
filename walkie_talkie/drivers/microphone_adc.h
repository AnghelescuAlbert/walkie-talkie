#ifndef MICROPHONE_ADC_H
#define MICROPHONE_ADC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common/project_status.h"
#include "config/project_config.h"
#include "fsl_edma.h"
#include "fsl_lpadc.h"
#include "fsl_lptmr.h"

typedef struct
{
    uint32_t samples[PROJECT_AUDIO_BLOCK_SAMPLES];
} microphone_adc_dma_block_t;

typedef struct
{
    microphone_adc_dma_block_t blocks[PROJECT_AUDIO_DMA_BLOCK_COUNT];
} microphone_adc_dma_storage_t;

typedef void (*microphone_adc_block_ready_callback_t)(void *user_data);

typedef struct
{
    ADC_Type *adc;
    LPTMR_Type *timer;
    EDMA_Type *dma;
    uint32_t dma_channel;
    IRQn_Type dma_irq;
    uint32_t dma_request;
    uint32_t adc_channel;
    uint32_t adc_command_id;
    uint32_t adc_trigger_id;
    uint32_t timer_clock_hz;
    uint32_t sample_rate_hz;
    microphone_adc_dma_storage_t *storage;
    microphone_adc_block_ready_callback_t block_ready_callback;
    void *callback_user_data;
} microphone_adc_config_t;

typedef struct
{
    microphone_adc_config_t config;
    volatile uint8_t write_index;
    volatile uint8_t read_index;
    volatile uint8_t ready_count;
    volatile bool block_acquired;
    volatile bool running;
    volatile bool stalled;
    volatile uint32_t capture_stall_count;
    bool initialized;
} microphone_adc_t;

project_status_t MicrophoneAdc_Init(microphone_adc_t *self, const microphone_adc_config_t *config);
project_status_t MicrophoneAdc_Start(microphone_adc_t *self);
project_status_t MicrophoneAdc_Stop(microphone_adc_t *self);
project_status_t MicrophoneAdc_TryAcquireBlock(microphone_adc_t *self, const uint32_t **samples, size_t *count);
project_status_t MicrophoneAdc_ReleaseBlock(microphone_adc_t *self);
uint32_t MicrophoneAdc_GetCaptureStallCount(const microphone_adc_t *self);
int16_t MicrophoneAdc_RawToPcm16(uint32_t raw_result);

#endif /* MICROPHONE_ADC_H */
