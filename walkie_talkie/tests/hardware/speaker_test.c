#include "tests/hardware/speaker_test.h"
#include "app/app_events.h"
#include "config/board_bindings.h"
#include "config/project_config.h"
#include "drivers/audio_pwm.h"
#include "drivers/microphone_adc.h"
#include "drivers/ptt_button.h"
#include "fsl_debug_console.h"
#include "platform/platform_init.h"
#include "platform/platform_time.h"
#include "fsl_gpio.h"

typedef enum {
    kState_Idle,
    kState_Recording,
    kState_Delay,
    kState_Playback
} test_state_t;

static ptt_button_t s_ptt;
static microphone_adc_t s_microphone;
static microphone_adc_dma_storage_t s_dma_storage;
static audio_pwm_t s_audio_pwm;

// 4 seconds of audio at 8 kHz sample rate (16-bit PCM)
static int16_t s_recorded_audio[32000];
static volatile uint32_t s_recorded_samples = 0;

static void SpeakerTest_OnAudioBlockReady(void *user_data)
{
    AppEvents_PublishFromIsr(kAppEvent_AudioCaptureReady);
}

project_status_t SpeakerTest_Run(void)
{
    project_status_t status;
    audio_pwm_config_t pwm_config;
    microphone_adc_config_t mic_config;
    ptt_button_config_t ptt_config;

    // Initialize platform timer first so PlatformTime_GetMilliseconds works and we don't hang!
    status = PlatformTime_Init();
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    // Wait for peripherals to settle
    uint32_t boot_time = PlatformTime_GetMilliseconds();
    while ((PlatformTime_GetMilliseconds() - boot_time) < 100) {}

    PRINTF("\r\n--- Mic to Speaker Loopback Test ---\r\n");
    PRINTF("Press SW2 to record 4 seconds of audio, then play it back after 0.5s pause.\r\n");

    Platform_InitAudioCaptureRouting();
    Platform_InitAudioPlaybackRouting();
    AppEvents_Reset();

    // Initialize SW2 Button
    ptt_config.gpio        = BOARD_PTT_GPIO;
    ptt_config.pin         = BOARD_PTT_GPIO_PIN;
    ptt_config.debounce_ms = PROJECT_PTT_DEBOUNCE_MS;
    ptt_config.active_low  = BOARD_PTT_ACTIVE_LOW != 0U;
    status = PttButton_Init(&s_ptt, &ptt_config, PlatformTime_GetMilliseconds());
    if (status != kProjectStatus_Ok)
    {
        PRINTF("[TEST] FAIL: PttButton_Init returned %d\r\n", status);
        return status;
    }

    // Initialize Microphone (Capture)
    mic_config.adc                  = BOARD_MIC_ADC;
    mic_config.timer                = BOARD_MIC_TIMER;
    mic_config.dma                  = BOARD_MIC_DMA;
    mic_config.dma_channel          = BOARD_MIC_DMA_CHANNEL;
    mic_config.dma_irq              = BOARD_MIC_DMA_IRQ;
    mic_config.dma_request          = BOARD_MIC_DMA_REQUEST;
    mic_config.adc_channel          = BOARD_MIC_ADC_CHANNEL;
    mic_config.adc_command_id       = BOARD_MIC_ADC_COMMAND_ID;
    mic_config.adc_trigger_id       = BOARD_MIC_ADC_TRIGGER_ID;
    mic_config.timer_clock_hz       = BOARD_MIC_TIMER_CLOCK_HZ;
    mic_config.sample_rate_hz       = PROJECT_AUDIO_SAMPLE_RATE_HZ;
    mic_config.storage              = &s_dma_storage;
    mic_config.block_ready_callback = SpeakerTest_OnAudioBlockReady;
    mic_config.callback_user_data   = NULL;
    status = MicrophoneAdc_Init(&s_microphone, &mic_config);
    if (status != kProjectStatus_Ok)
    {
        PRINTF("[TEST] FAIL: MicrophoneAdc_Init returned %d\r\n", status);
        return status;
    }

    // Initialize PWM Speaker (Playback)
    pwm_config.pwm_ctimer           = BOARD_AUDIO_PWM_CTIMER;
    pwm_config.pwm_clock_gate       = BOARD_AUDIO_PWM_CLOCK_GATE;
    pwm_config.pwm_reset            = BOARD_AUDIO_PWM_RESET;
    pwm_config.period_channel       = BOARD_AUDIO_PWM_PERIOD_CHANNEL;
    pwm_config.match_channel        = BOARD_AUDIO_PWM_MATCH_CHANNEL;
    pwm_config.pacing_ctimer        = BOARD_AUDIO_PACING_CTIMER;
    pwm_config.pacing_clock_gate    = BOARD_AUDIO_PACING_CLOCK_GATE;
    pwm_config.pacing_reset         = BOARD_AUDIO_PACING_RESET;
    pwm_config.pacing_match_channel = BOARD_AUDIO_PACING_MATCH_CHANNEL;
    pwm_config.dma_base             = BOARD_AUDIO_PWM_DMA;
    pwm_config.dma_channel          = BOARD_AUDIO_PWM_DMA_CHANNEL;
    pwm_config.dma_irq              = BOARD_AUDIO_PWM_DMA_IRQ;
    pwm_config.dma_request_source   = BOARD_AUDIO_PWM_DMA_REQUEST;
    pwm_config.pwm_period_ticks     = PROJECT_AUDIO_PWM_PERIOD_TICKS;
    pwm_config.sample_rate_hz       = PROJECT_AUDIO_SAMPLE_RATE_HZ;
    pwm_config.pacing_clock_hz      = BOARD_AUDIO_PACING_CLOCK_HZ;
    status = AudioPwm_Init(&s_audio_pwm, &pwm_config);
    if (status != kProjectStatus_Ok)
    {
        PRINTF("[TEST] FAIL: AudioPwm_Init returned %d\r\n", status);
        return status;
    }

    test_state_t state = kState_Idle;
    uint32_t delay_start_ms = 0;
    uint32_t play_index = 0;

    while (1)
    {
        uint32_t events = AppEvents_TakeAll();
        uint32_t now = PlatformTime_GetMilliseconds();

        // Run debounce update
        bool button_changed = PttButton_Update(&s_ptt, now);

        if (state == kState_Idle)
        {
            if (button_changed && PttButton_IsPressed(&s_ptt))
            {
                PRINTF("[TEST] Recording started (4 seconds)... \r\n");
                s_recorded_samples = 0;
                state = kState_Recording;
                MicrophoneAdc_Start(&s_microphone);
            }
        }
        else if (state == kState_Recording)
        {
            if ((events & (uint32_t)kAppEvent_AudioCaptureReady) != 0U)
            {
                const uint32_t *raw_samples = NULL;
                size_t count = 0;
                
                while (MicrophoneAdc_TryAcquireBlock(&s_microphone, &raw_samples, &count) == kProjectStatus_Ok)
                {
                    for (size_t i = 0; i < count; i++)
                    {
                        if (s_recorded_samples < 32000)
                        {
                            s_recorded_audio[s_recorded_samples++] = MicrophoneAdc_RawToPcm16(raw_samples[i]);
                        }
                    }
                    MicrophoneAdc_ReleaseBlock(&s_microphone);
                }

                if (s_recorded_samples >= 32000)
                {
                    MicrophoneAdc_Stop(&s_microphone);
                    PRINTF("[TEST] Recording finished. Pausing 0.5s...\r\n");
                    state = kState_Delay;
                    delay_start_ms = now;
                }
            }
        }
        else if (state == kState_Delay)
        {
            if ((now - delay_start_ms) >= 500)
            {
                PRINTF("[TEST] Playback started...\r\n");
                state = kState_Playback;
                play_index = 0;
                AudioPwm_Start(&s_audio_pwm);
            }
        }
        else if (state == kState_Playback)
        {
            if ((events & (uint32_t)kAppEvent_AudioPlaybackNeeded) != 0U)
            {
                while (AudioPwm_IsBlockConsumed(&s_audio_pwm) && (play_index < 32000))
                {
                    uint32_t samples_to_send = 32000 - play_index;
                    if (samples_to_send > PROJECT_AUDIO_BLOCK_SAMPLES)
                    {
                        samples_to_send = PROJECT_AUDIO_BLOCK_SAMPLES;
                    }

                    if (AudioPwm_SubmitBlock(&s_audio_pwm, &s_recorded_audio[play_index], samples_to_send) == kProjectStatus_Ok)
                    {
                        play_index += samples_to_send;
                    }
                    else
                    {
                        break; 
                    }
                }

                if (play_index >= 32000)
                {
                    // Let the last blocks play through
                    uint32_t drain_start = PlatformTime_GetMilliseconds();
                    while ((PlatformTime_GetMilliseconds() - drain_start) < 100) {}

                    AudioPwm_Stop(&s_audio_pwm);
                    PRINTF("[TEST] Playback complete. Standing by. Press SW2 to record again.\r\n\n");
                    state = kState_Idle;
                }
            }
        }
    }
}
