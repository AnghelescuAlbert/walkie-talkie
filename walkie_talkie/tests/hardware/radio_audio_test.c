#include "tests/hardware/radio_audio_test.h"
#include "app/app_events.h"
#include "app/app_state_machine.h"
#include "drivers/microphone_adc.h"
#include "drivers/audio_pwm.h"
#include "drivers/ptt_button.h"
#include "services/radio_link.h"
#include "services/audio_stream_protocol.h"
#include "platform/platform_time.h"
#include "fsl_debug_console.h"

#include "config/board_bindings.h"
#include "config/project_config.h"
#include "platform/platform_init.h"
#include <string.h>

// State objects for drivers
static ptt_button_t s_ptt;
static microphone_adc_t s_mic;
static microphone_adc_dma_storage_t s_dma_storage;
static audio_pwm_t s_pwm;

// Streaming Audio Buffer
#define STREAM_BUFFER_SIZE 2048
static int16_t s_stream_buffer[STREAM_BUFFER_SIZE];
static uint32_t s_stream_head = 0;
static uint32_t s_stream_tail = 0;
static uint32_t s_stream_count = 0;

static void PushToStreamBuffer(int16_t sample)
{
    if (s_stream_count < STREAM_BUFFER_SIZE)
    {
        s_stream_buffer[s_stream_head] = sample;
        s_stream_head = (s_stream_head + 1) % STREAM_BUFFER_SIZE;
        s_stream_count++;
    }
}

static int16_t PopFromStreamBuffer(void)
{
    if (s_stream_count > 0)
    {
        int16_t sample = s_stream_buffer[s_stream_tail];
        s_stream_tail = (s_stream_tail + 1) % STREAM_BUFFER_SIZE;
        s_stream_count--;
        return sample;
    }
    return 0; // Silence on underrun
}

project_status_t RadioAudioTest_Run(void)
{
    PRINTF("--- Walkie-Talkie Real-Time Streaming Test ---\r\n");

    if (PlatformTime_Init() != kProjectStatus_Ok) return kProjectStatus_HardwareError;

    Platform_InitAudioCaptureRouting();
    Platform_InitAudioPlaybackRouting();

    uint32_t now = PlatformTime_GetMilliseconds();

    ptt_button_config_t ptt_config = {
        .gpio = BOARD_PTT_GPIO,
        .pin = BOARD_PTT_GPIO_PIN,
        .debounce_ms = PROJECT_PTT_DEBOUNCE_MS,
        .active_low = BOARD_PTT_ACTIVE_LOW != 0U
    };
    if (PttButton_Init(&s_ptt, &ptt_config, now) != kProjectStatus_Ok) return kProjectStatus_HardwareError;

    microphone_adc_config_t mic_config = {
        .adc = BOARD_MIC_ADC,
        .timer = BOARD_MIC_TIMER,
        .dma = BOARD_MIC_DMA,
        .dma_channel = BOARD_MIC_DMA_CHANNEL,
        .dma_irq = BOARD_MIC_DMA_IRQ,
        .dma_request = BOARD_MIC_DMA_REQUEST,
        .adc_channel = BOARD_MIC_ADC_CHANNEL,
        .adc_command_id = BOARD_MIC_ADC_COMMAND_ID,
        .adc_trigger_id = BOARD_MIC_ADC_TRIGGER_ID,
        .timer_clock_hz = BOARD_MIC_TIMER_CLOCK_HZ,
        .sample_rate_hz = PROJECT_AUDIO_SAMPLE_RATE_HZ,
        .storage = &s_dma_storage,
        .block_ready_callback = NULL,
        .callback_user_data = NULL
    };
    if (MicrophoneAdc_Init(&s_mic, &mic_config) != kProjectStatus_Ok) return kProjectStatus_HardwareError;

    audio_pwm_config_t pwm_config = {
        .pwm_ctimer = BOARD_AUDIO_PWM_CTIMER,
        .pwm_clock_gate = BOARD_AUDIO_PWM_CLOCK_GATE,
        .pwm_reset = BOARD_AUDIO_PWM_RESET,
        .period_channel = BOARD_AUDIO_PWM_PERIOD_CHANNEL,
        .match_channel = BOARD_AUDIO_PWM_MATCH_CHANNEL,
        .pacing_ctimer = BOARD_AUDIO_PACING_CTIMER,
        .pacing_clock_gate = BOARD_AUDIO_PACING_CLOCK_GATE,
        .pacing_reset = BOARD_AUDIO_PACING_RESET,
        .pacing_match_channel = BOARD_AUDIO_PACING_MATCH_CHANNEL,
        .dma_base = BOARD_AUDIO_PWM_DMA,
        .dma_channel = BOARD_AUDIO_PWM_DMA_CHANNEL,
        .dma_irq = BOARD_AUDIO_PWM_DMA_IRQ,
        .dma_request_source = BOARD_AUDIO_PWM_DMA_REQUEST,
        .pwm_period_ticks = PROJECT_AUDIO_PWM_PERIOD_TICKS,
        .sample_rate_hz = PROJECT_AUDIO_SAMPLE_RATE_HZ,
        .pacing_clock_hz = BOARD_AUDIO_PACING_CLOCK_HZ
    };
    if (AudioPwm_Init(&s_pwm, &pwm_config) != kProjectStatus_Ok) return kProjectStatus_HardwareError;

    if (RadioLink_Init() != kProjectStatus_Ok) return kProjectStatus_HardwareError;

    app_state_machine_t sm;
    AppStateMachine_Init(&sm);
    AppStateMachine_Transition(&sm, kAppState_Idle);
    
    PRINTF("[TEST] Initialization complete. Streaming mode active.\r\n");
    PRINTF("[TEST] Press SW2 to Transmit. Release to Listen.\r\n");

    int16_t audio_buf[VOICE_PACKET_MAX_AUDIO]; 
    bool playback_started = false;

    // Start with receiver active
    RadioLink_StartReceive();
    AudioPwm_Start(&s_pwm);

    for (;;)
    {
        uint32_t current_time = PlatformTime_GetMilliseconds();
        PttButton_Update(&s_ptt, current_time);
        bool ptt_pressed = PttButton_IsPressed(&s_ptt);
        app_state_t current_state = AppStateMachine_Get(&sm);

        if (ptt_pressed)
        {
            if (current_state != kAppState_Transmit)
            {
                PRINTF("[STATE] -> TRANSMIT\r\n");
                AppStateMachine_Transition(&sm, kAppState_Transmit);
                
                RadioLink_StopReceive();
                AudioPwm_Stop(&s_pwm);
                
                RadioLink_StartTransmit();
                MicrophoneAdc_Start(&s_mic);
            }
        }
        else
        {
            if (current_state == kAppState_Transmit)
            {
                PRINTF("[STATE] -> IDLE / RECEIVE\r\n");
                AppStateMachine_Transition(&sm, kAppState_Idle);
                
                MicrophoneAdc_Stop(&s_mic);
                RadioLink_StopTransmit();
                
                RadioLink_StartReceive();
                
                // Clear buffers on transition to receive
                s_stream_head = 0;
                s_stream_tail = 0;
                s_stream_count = 0;
                playback_started = false;
                
                AudioPwm_Start(&s_pwm);
            }
        }

        current_state = AppStateMachine_Get(&sm);

        if (current_state == kAppState_Transmit)
        {
            const uint32_t *raw_samples;
            size_t samples_read = 0;
            project_status_t status = MicrophoneAdc_TryAcquireBlock(&s_mic, &raw_samples, &samples_read);
            
            if (status == kProjectStatus_Ok && samples_read > 0)
            {
                // DC Blocking Filter variables
                static int32_t prev_x = 0;
                static int32_t prev_y = 0;
                
                for (size_t chunk_start = 0; chunk_start < samples_read; chunk_start += VOICE_PACKET_MAX_AUDIO)
                {
                    size_t chunk_size = samples_read - chunk_start;
                    if (chunk_size > VOICE_PACKET_MAX_AUDIO) chunk_size = VOICE_PACKET_MAX_AUDIO;
                    
                    for (size_t i = 0; i < chunk_size; i++)
                    {
                        int32_t x = MicrophoneAdc_RawToPcm16(raw_samples[chunk_start + i]);
                        
                        // High-Pass Filter (DC Blocker): y[n] = x[n] - x[n-1] + R * y[n-1]
                        // R = 63/64 = 0.984
                        int32_t y = x - prev_x + prev_y - (prev_y / 64);
                        
                        prev_x = x;
                        prev_y = y;
                        
                        // Apply a mild volume reduction (e.g. 70%) to prevent PAM8403 clipping
                        // and clamp to 16-bit range.
                        int32_t out_val = (y * 7) / 10;
                        if (out_val > 32767) out_val = 32767;
                        if (out_val < -32768) out_val = -32768;
                        
                        audio_buf[i] = (int16_t)out_val;
                    }
                    RadioLink_TransmitAudio(audio_buf, (uint8_t)chunk_size);
                }
                MicrophoneAdc_ReleaseBlock(&s_mic);
            }
        }
        else // Idle / Receive
        {
            uint8_t samples_rx = 0;
            project_status_t status;
            static uint8_t last_seq = 0;
            static uint8_t last_session = 0xFF;
            
            while ((status = RadioLink_ProcessReceive(audio_buf, &samples_rx)) == kProjectStatus_Ok && samples_rx > 0)
            {
                radio_link_state_t rstate;
                RadioLink_GetState(&rstate);
                
                // Detect new session (transmitter re-keyed) and reset tracker
                if (rstate.current_session_id != last_session)
                {
                    last_session = rstate.current_session_id;
                    last_seq = (uint8_t)rstate.last_rx_sequence;
                }
                
                // Sequence-based silence padding.
                // CRITICAL: sequence is uint8_t on the wire (wraps 255->0).
                uint8_t expected = (uint8_t)(last_seq + 1U);
                uint8_t got = (uint8_t)rstate.last_rx_sequence;
                if (got != expected)
                {
                    uint8_t dropped = (uint8_t)(got - expected); // correct on wrap
                    if (dropped > 20) dropped = 20; // Cap to prevent buffer floods (~11ms)
                    
                    for (uint8_t p = 0; p < dropped; p++)
                    {
                        for (uint8_t i = 0; i < VOICE_PACKET_MAX_AUDIO; i++)
                        {
                            PushToStreamBuffer(0); // Insert silence
                        }
                    }
                }
                last_seq = (uint8_t)rstate.last_rx_sequence;
                
                // Push decoded audio to stream buffer
                for (uint8_t i = 0; i < samples_rx; i++)
                {
                    PushToStreamBuffer(audio_buf[i]);
                }
            }
            
            // Playback pacing
            // Wait until we have enough buffer to start playing smoothly (anti-jitter buffer)
            if (!playback_started && s_stream_count >= PROJECT_AUDIO_BLOCK_SAMPLES * 2)
            {
                playback_started = true;
            }
            
            if (playback_started && AudioPwm_IsBlockConsumed(&s_pwm))
            {
                int16_t play_block[PROJECT_AUDIO_BLOCK_SAMPLES];
                
                for (size_t i = 0; i < PROJECT_AUDIO_BLOCK_SAMPLES; i++)
                {
                    play_block[i] = PopFromStreamBuffer();
                }
                
                AudioPwm_SubmitBlock(&s_pwm, play_block, PROJECT_AUDIO_BLOCK_SAMPLES);
                
                // If we ran out of audio completely, pause playback to let the buffer fill again
                if (s_stream_count == 0)
                {
                    playback_started = false;
                }
            }
        }
        
        // Discard Application events (e.g. from ISRs) to prevent memory leak
        (void)AppEvents_TakeAll();
    }
}
