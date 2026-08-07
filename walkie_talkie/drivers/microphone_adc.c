#include "drivers/microphone_adc.h"

#include <string.h>

#include "fsl_common.h"

#define MICROPHONE_ADC_RESULT_SHIFT   (3U)
#define MICROPHONE_ADC_12BIT_MIDPOINT (2048)

static microphone_adc_t *s_irq_instance;

static void MicrophoneAdc_ArmNextBlock(microphone_adc_t *self)
{
    edma_transfer_config_t transfer_config;
    void *source      = (void *)(uintptr_t)&self->config.adc->RESFIFO;
    void *destination = self->config.storage->blocks[self->write_index].samples;

    EDMA_DisableChannelRequest(self->config.dma, self->config.dma_channel);
    EDMA_ClearChannelStatusFlags(self->config.dma,
                                 self->config.dma_channel,
                                 (uint32_t)kEDMA_InterruptFlag | (uint32_t)kEDMA_DoneFlag |
                                     (uint32_t)kEDMA_ErrorFlag);
    EDMA_PrepareTransfer(&transfer_config,
                         source,
                         sizeof(uint32_t),
                         destination,
                         sizeof(uint32_t),
                         sizeof(uint32_t),
                         sizeof(self->config.storage->blocks[0].samples),
                         kEDMA_PeripheralToMemory);
    EDMA_SetTransferConfig(self->config.dma, self->config.dma_channel, &transfer_config, NULL);
    EDMA_EnableChannelRequest(self->config.dma, self->config.dma_channel);
}

static project_status_t MicrophoneAdc_ConfigureConverter(microphone_adc_t *self)
{
    lpadc_conv_command_config_t command_config;
    lpadc_conv_trigger_config_t trigger_config;

    LPADC_GetDefaultConvCommandConfig(&command_config);
    command_config.channelNumber = self->config.adc_channel;
    LPADC_SetConvCommandConfig(self->config.adc, self->config.adc_command_id, &command_config);

    LPADC_GetDefaultConvTriggerConfig(&trigger_config);
    trigger_config.targetCommandId       = self->config.adc_command_id;
    trigger_config.enableHardwareTrigger = true;
    LPADC_SetConvTriggerConfig(self->config.adc, self->config.adc_trigger_id, &trigger_config);

    LPADC_DoResetFIFO(self->config.adc);
    LPADC_EnableFIFOWatermarkDMA(self->config.adc, true);
    return kProjectStatus_Ok;
}

static project_status_t MicrophoneAdc_ConfigureTimer(microphone_adc_t *self)
{
    lptmr_config_t timer_config;
    uint32_t period_ticks;

    if ((self->config.timer_clock_hz % self->config.sample_rate_hz) != 0U)
    {
        return kProjectStatus_InvalidArgument;
    }

    period_ticks = self->config.timer_clock_hz / self->config.sample_rate_hz;
    if (period_ticks == 0U)
    {
        return kProjectStatus_InvalidArgument;
    }

    LPTMR_GetDefaultConfig(&timer_config);
    timer_config.prescalerClockSource = kLPTMR_PrescalerClock_1;
    LPTMR_Init(self->config.timer, &timer_config);
    LPTMR_SetTimerPeriod(self->config.timer, period_ticks);
    return kProjectStatus_Ok;
}

static void MicrophoneAdc_ConfigureDma(microphone_adc_t *self)
{
    edma_config_t dma_config;
    edma_channel_config_t channel_config;

    (void)memset(&channel_config, 0, sizeof(channel_config));
    channel_config.channelDataSignExtensionBitPosition             = 0U;
    channel_config.channelPreemptionConfig.enableChannelPreemption = false;
    channel_config.channelPreemptionConfig.enablePreemptAbility    = true;
    channel_config.channelRequestSource                            = self->config.dma_request;
    channel_config.protectionLevel                                 = kEDMA_ChannelProtectionLevelUser;
#if !(defined(FSL_FEATURE_EDMA_HAS_NO_CH_SBR_SEC) && FSL_FEATURE_EDMA_HAS_NO_CH_SBR_SEC)
    channel_config.securityLevel = kEDMA_ChannelSecurityLevelNonSecure;
#endif

    EDMA_GetDefaultConfig(&dma_config);
    EDMA_Init(self->config.dma, &dma_config);
    EDMA_InitChannel(self->config.dma, self->config.dma_channel, &channel_config);
    EnableIRQ(self->config.dma_irq);
}

project_status_t MicrophoneAdc_Init(microphone_adc_t *self, const microphone_adc_config_t *config)
{
    project_status_t status;

    if ((self == NULL) || (config == NULL) || (config->adc == NULL) || (config->timer == NULL) ||
        (config->dma == NULL) || (config->storage == NULL) || (config->sample_rate_hz == 0U))
    {
        return kProjectStatus_InvalidArgument;
    }
    if ((s_irq_instance != NULL) && (s_irq_instance != self))
    {
        return kProjectStatus_Busy;
    }

    (void)memset(self, 0, sizeof(*self));
    self->config = *config;

    status = MicrophoneAdc_ConfigureConverter(self);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }
    status = MicrophoneAdc_ConfigureTimer(self);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    MicrophoneAdc_ConfigureDma(self);
    s_irq_instance    = self;
    self->initialized = true;
    return kProjectStatus_Ok;
}

project_status_t MicrophoneAdc_Start(microphone_adc_t *self)
{
    uint32_t irq_state;

    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }
    if (self->running)
    {
        return kProjectStatus_Busy;
    }

    irq_state            = DisableGlobalIRQ();
    self->write_index    = 0U;
    self->read_index     = 0U;
    self->ready_count    = 0U;
    self->block_acquired = false;
    self->stalled        = false;
    self->running        = true;
    LPADC_DoResetFIFO(self->config.adc);
    MicrophoneAdc_ArmNextBlock(self);
    LPTMR_StartTimer(self->config.timer);
    EnableGlobalIRQ(irq_state);
    return kProjectStatus_Ok;
}

project_status_t MicrophoneAdc_Stop(microphone_adc_t *self)
{
    uint32_t irq_state;

    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }

    irq_state     = DisableGlobalIRQ();
    self->running = false;
    self->stalled = false;
    LPTMR_StopTimer(self->config.timer);
    EDMA_DisableChannelRequest(self->config.dma, self->config.dma_channel);
    EnableGlobalIRQ(irq_state);
    return kProjectStatus_Ok;
}

project_status_t MicrophoneAdc_TryAcquireBlock(microphone_adc_t *self, const uint32_t **samples, size_t *count)
{
    uint32_t irq_state;

    if ((self == NULL) || (samples == NULL) || (count == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }
    if (!self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }

    irq_state = DisableGlobalIRQ();
    if ((self->ready_count == 0U) || self->block_acquired)
    {
        EnableGlobalIRQ(irq_state);
        return kProjectStatus_NoData;
    }

    self->block_acquired = true;
    *samples             = self->config.storage->blocks[self->read_index].samples;
    *count               = PROJECT_AUDIO_BLOCK_SAMPLES;
    EnableGlobalIRQ(irq_state);
    return kProjectStatus_Ok;
}

project_status_t MicrophoneAdc_ReleaseBlock(microphone_adc_t *self)
{
    bool restart_capture = false;
    uint32_t irq_state;

    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }

    irq_state = DisableGlobalIRQ();
    if (!self->block_acquired)
    {
        EnableGlobalIRQ(irq_state);
        return kProjectStatus_InvalidArgument;
    }

    self->read_index = (uint8_t)((self->read_index + 1U) % PROJECT_AUDIO_DMA_BLOCK_COUNT);
    self->ready_count--;
    self->block_acquired = false;
    if (self->running && self->stalled)
    {
        self->stalled  = false;
        restart_capture = true;
    }
    EnableGlobalIRQ(irq_state);

    if (restart_capture)
    {
        MicrophoneAdc_ArmNextBlock(self);
        LPTMR_StartTimer(self->config.timer);
    }

    return kProjectStatus_Ok;
}

uint32_t MicrophoneAdc_GetCaptureStallCount(const microphone_adc_t *self)
{
    return (self == NULL) ? 0U : self->capture_stall_count;
}

int16_t MicrophoneAdc_RawToPcm16(uint32_t raw_result)
{
    int32_t adc_sample = (int32_t)((raw_result & ADC_RESFIFO_D_MASK) >> MICROPHONE_ADC_RESULT_SHIFT);
    int32_t centered   = (adc_sample - MICROPHONE_ADC_12BIT_MIDPOINT) << 4;
    return (int16_t)centered;
}

void DMA_CH0_IRQHandler(void)
{
    microphone_adc_t *self = s_irq_instance;
    uint32_t flags;

    if (self == NULL)
    {
        return;
    }

    flags = EDMA_GetChannelStatusFlags(self->config.dma, self->config.dma_channel);
    if ((flags & (uint32_t)kEDMA_InterruptFlag) == 0U)
    {
        return;
    }

    EDMA_ClearChannelStatusFlags(self->config.dma, self->config.dma_channel, (uint32_t)kEDMA_InterruptFlag);
    EDMA_DisableChannelRequest(self->config.dma, self->config.dma_channel);

    if (!self->running)
    {
        return;
    }

    self->ready_count++;
    self->write_index = (uint8_t)((self->write_index + 1U) % PROJECT_AUDIO_DMA_BLOCK_COUNT);

    if (self->config.block_ready_callback != NULL)
    {
        self->config.block_ready_callback(self->config.callback_user_data);
    }

    if (self->ready_count < PROJECT_AUDIO_DMA_BLOCK_COUNT)
    {
        MicrophoneAdc_ArmNextBlock(self);
    }
    else
    {
        self->capture_stall_count++;
        self->stalled = true;
        LPTMR_StopTimer(self->config.timer);
    }
}
