#include "drivers/audio_pwm.h"
#include "app/app_events.h"
#include "fsl_clock.h"
#include <string.h>

static audio_pwm_t *s_pwm_instance;

static void AudioPwm_ArmNextBlock(audio_pwm_t *self)
{
    edma_transfer_config_t transfer_config;
    void *source = (void *)&self->duty_buffer[self->play_index][0];
    void *destination = (void *)&self->config.pwm_ctimer->MSR[self->config.match_channel];

    EDMA_DisableChannelRequest(self->config.dma_base, self->config.dma_channel);
    EDMA_ClearChannelStatusFlags(self->config.dma_base,
                                 self->config.dma_channel,
                                 (uint32_t)kEDMA_InterruptFlag | (uint32_t)kEDMA_DoneFlag | (uint32_t)kEDMA_ErrorFlag);

    EDMA_PrepareTransfer(&transfer_config,
                         source,
                         sizeof(uint32_t),
                         destination,
                         sizeof(uint32_t),
                         sizeof(uint32_t),
                         sizeof(self->duty_buffer[0]),
                         kEDMA_MemoryToPeripheral);

    EDMA_SetTransferConfig(self->config.dma_base, self->config.dma_channel, &transfer_config, NULL);
    EDMA_EnableChannelRequest(self->config.dma_base, self->config.dma_channel);
}

project_status_t AudioPwm_Init(audio_pwm_t *self, const audio_pwm_config_t *config)
{
    if ((self == NULL) || (config == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }
    
    memset(self, 0, sizeof(*self));
    self->config = *config;
    s_pwm_instance = self;
    
    // Configure EDMA
    edma_config_t dma_config;
    EDMA_GetDefaultConfig(&dma_config);
    EDMA_Init(self->config.dma_base, &dma_config);

    edma_channel_config_t channel_config;
    memset(&channel_config, 0, sizeof(channel_config));
    channel_config.channelRequestSource = self->config.dma_request_source;
    channel_config.channelPreemptionConfig.enableChannelPreemption = false;
    channel_config.channelPreemptionConfig.enablePreemptAbility = true;
    channel_config.protectionLevel = kEDMA_ChannelProtectionLevelUser;
    EDMA_InitChannel(self->config.dma_base, self->config.dma_channel, &channel_config);
    
    // Configure PWM CTimer
    ctimer_config_t ctimer_config;
    CTIMER_GetDefaultConfig(&ctimer_config);
    CTIMER_Init(self->config.pwm_ctimer, &ctimer_config);
    CTIMER_SetupPwmPeriod(self->config.pwm_ctimer, 
                          self->config.period_channel, 
                          self->config.match_channel, 
                          self->config.pwm_period_ticks, 
                          self->config.pwm_period_ticks / 2, 
                          false);

#if defined(FSL_FEATURE_CTIMER_HAS_MSR) && FSL_FEATURE_CTIMER_HAS_MSR
    // MUST enable reload so that the MSR shadow register actually updates the MR register!
    CTIMER_EnableMatchChannelReload(self->config.pwm_ctimer, self->config.match_channel, true);
#endif

    // Configure Pacing CTimer
    CTIMER_GetDefaultConfig(&ctimer_config);
    CTIMER_Init(self->config.pacing_ctimer, &ctimer_config);
    
    ctimer_match_config_t match_config;
    match_config.enableCounterReset = true;
    match_config.enableCounterStop  = false;
    match_config.outControl         = kCTIMER_Output_NoAction;
    match_config.outPinInitState    = false;
    match_config.enableInterrupt    = false; 
    
    // Use pacing_clock_hz from configuration to compute pacing match value
    uint32_t pacing_period = self->config.pacing_clock_hz / self->config.sample_rate_hz;
    match_config.matchValue = pacing_period - 1;
    CTIMER_SetupMatch(self->config.pacing_ctimer, self->config.pacing_match_channel, &match_config);
    
    EnableIRQ(self->config.dma_irq);

    self->initialized = true;
    return kProjectStatus_Ok;
}

project_status_t AudioPwm_Start(audio_pwm_t *self)
{
    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }
    if (self->running)
    {
        return kProjectStatus_Busy;
    }

    uint32_t irq_state = DisableGlobalIRQ();
    self->running = true;
    self->ready_count = 0;
    self->play_index = 0;
    self->write_index = 0;
    self->underrun_count = 0;
    self->blocks_played = 0;

    // Output midscale initially
    self->config.pwm_ctimer->MSR[self->config.match_channel] = self->config.pwm_period_ticks / 2;
    
    CTIMER_StartTimer(self->config.pwm_ctimer);
    CTIMER_StartTimer(self->config.pacing_ctimer);
    
    EnableGlobalIRQ(irq_state);
    
    // Publish so app knows it can submit
    AppEvents_Publish(kAppEvent_AudioPlaybackNeeded);
    return kProjectStatus_Ok;
}

project_status_t AudioPwm_Stop(audio_pwm_t *self)
{
    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }

    uint32_t irq_state = DisableGlobalIRQ();
    self->running = false;
    
    CTIMER_StopTimer(self->config.pacing_ctimer);
    CTIMER_StopTimer(self->config.pwm_ctimer);
    EDMA_DisableChannelRequest(self->config.dma_base, self->config.dma_channel);
    
    self->config.pwm_ctimer->MSR[self->config.match_channel] = self->config.pwm_period_ticks / 2;
    
    EnableGlobalIRQ(irq_state);
    return kProjectStatus_Ok;
}

project_status_t AudioPwm_SubmitBlock(audio_pwm_t *self, const int16_t *samples, uint32_t count)
{
    if ((self == NULL) || (samples == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }
    if (count != PROJECT_AUDIO_BLOCK_SAMPLES)
    {
        return kProjectStatus_InvalidArgument;
    }
    if (self->ready_count >= 2)
    {
        return kProjectStatus_Busy;
    }

    uint32_t *dest = self->duty_buffer[self->write_index];
    uint32_t period = self->config.pwm_period_ticks;

    // Convert signed 16-bit PCM to duty cycle ticks
    for (uint32_t i = 0; i < count; i++)
    {
        int32_t sample = (int32_t)samples[i] + 32768;
        dest[i] = (uint32_t)((sample * period) / 65536);
    }

    uint32_t irq_state = DisableGlobalIRQ();
    self->ready_count++;
    
    // If DMA was starving (ready_count just transitioned from 0 to 1), kick it off
    if ((self->ready_count == 1) && self->running)
    {
        self->play_index = self->write_index;
        AudioPwm_ArmNextBlock(self);
    }
    
    self->write_index = (self->write_index + 1) % 2;
    EnableGlobalIRQ(irq_state);
    
    // If we still have room for another block, publish event again
    if (self->ready_count < 2)
    {
        AppEvents_Publish(kAppEvent_AudioPlaybackNeeded);
    }
    
    return kProjectStatus_Ok;
}

bool AudioPwm_IsBlockConsumed(const audio_pwm_t *self)
{
    if (self == NULL) return true;
    return (self->ready_count < 2);
}

uint32_t AudioPwm_GetUnderrunCount(const audio_pwm_t *self)
{
    return (self == NULL) ? 0 : self->underrun_count;
}

uint32_t AudioPwm_GetBlocksPlayed(const audio_pwm_t *self)
{
    return (self == NULL) ? 0 : self->blocks_played;
}

void DMA_CH1_IRQHandler(void)
{
    audio_pwm_t *self = s_pwm_instance;
    uint32_t flags;

    if (self == NULL)
    {
        return;
    }

    flags = EDMA_GetChannelStatusFlags(self->config.dma_base, self->config.dma_channel);
    if ((flags & (uint32_t)kEDMA_InterruptFlag) == 0U)
    {
        return;
    }

    EDMA_ClearChannelStatusFlags(self->config.dma_base, self->config.dma_channel, (uint32_t)kEDMA_InterruptFlag);
    EDMA_DisableChannelRequest(self->config.dma_base, self->config.dma_channel);

    if (!self->running)
    {
        return;
    }

    self->blocks_played++;
    self->ready_count--;
    self->needs_block = true;

    if (self->ready_count > 0)
    {
        self->play_index = (self->play_index + 1) % 2;
        AudioPwm_ArmNextBlock(self);
    }
    else
    {
        self->underrun_count++;
        // Reset output to midscale immediately to avoid DC bias on underrun
        self->config.pwm_ctimer->MSR[self->config.match_channel] = self->config.pwm_period_ticks / 2;
    }

    AppEvents_PublishFromIsr(kAppEvent_AudioPlaybackNeeded);
}
