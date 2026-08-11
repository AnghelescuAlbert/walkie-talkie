#ifndef AUDIO_PWM_H
#define AUDIO_PWM_H

#include "common/project_status.h"
#include "config/project_config.h"
#include "fsl_ctimer.h"
#include "fsl_edma.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    CTIMER_Type        *pwm_ctimer;
    uint32_t            pwm_clock_gate;
    uint32_t            pwm_reset;
    ctimer_match_t      period_channel;
    ctimer_match_t      match_channel;
    
    CTIMER_Type        *pacing_ctimer;
    uint32_t            pacing_clock_gate;
    uint32_t            pacing_reset;
    ctimer_match_t      pacing_match_channel;

    DMA_Type           *dma_base;
    uint32_t            dma_channel;
    IRQn_Type           dma_irq;
    uint32_t            dma_request_source;

    uint32_t            pwm_period_ticks;
    uint32_t            sample_rate_hz;
    uint32_t            pacing_clock_hz;
} audio_pwm_config_t;

typedef struct
{
    audio_pwm_config_t  config;
    uint32_t            duty_buffer[2][PROJECT_AUDIO_BLOCK_SAMPLES];
    uint8_t             play_index;
    uint8_t             write_index;
    volatile uint8_t    ready_count;
    volatile bool       running;
    volatile bool       needs_block;
    volatile uint32_t   underrun_count;
    volatile uint32_t   blocks_played;
    bool                initialized;
} audio_pwm_t;

project_status_t AudioPwm_Init(audio_pwm_t *self, const audio_pwm_config_t *config);
project_status_t AudioPwm_Start(audio_pwm_t *self);
project_status_t AudioPwm_Stop(audio_pwm_t *self);
project_status_t AudioPwm_SubmitBlock(audio_pwm_t *self, const int16_t *samples, uint32_t count);
bool AudioPwm_IsBlockConsumed(const audio_pwm_t *self);
uint32_t AudioPwm_GetUnderrunCount(const audio_pwm_t *self);
uint32_t AudioPwm_GetBlocksPlayed(const audio_pwm_t *self);

#endif /* AUDIO_PWM_H */
