#include "app/audio_uart_demo.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app/app_events.h"
#include "app/app_state_machine.h"
#include "config/board_bindings.h"
#include "config/project_config.h"
#include "drivers/audio_uart.h"
#include "drivers/microphone_adc.h"
#include "drivers/ptt_button.h"
#include "fsl_common.h"
#include "platform/platform_init.h"
#include "platform/platform_time.h"
#include "services/audio_stream_protocol.h"

typedef enum
{
    kPendingFrame_None = 0,
    kPendingFrame_Control,
    kPendingFrame_Audio
} pending_frame_t;

static app_state_machine_t s_state_machine;
static ptt_button_t s_ptt;
static audio_uart_t s_uart;
static microphone_adc_t s_microphone;
AT_NONCACHEABLE_SECTION_ALIGN(static microphone_adc_dma_storage_t s_dma_storage, 32U);
static uint8_t s_uart_frame[PROJECT_AUDIO_STREAM_MAX_FRAME_SIZE];
static int16_t s_pcm_block[PROJECT_AUDIO_BLOCK_SAMPLES];
static uint16_t s_sequence;
static pending_frame_t s_pending_frame;
static bool s_stop_frame_sent;
static bool s_audio_work_pending;

static void AudioUartDemo_OnAudioBlockReady(void *user_data)
{
    (void)user_data;
    AppEvents_PublishFromIsr(kAppEvent_AudioCaptureReady);
}

static void AudioUartDemo_OnUartTxDone(void *user_data)
{
    (void)user_data;
    AppEvents_PublishFromIsr(kAppEvent_UartTxDone);
}

static void AudioUartDemo_EnterFault(void)
{
    (void)MicrophoneAdc_Stop(&s_microphone);
    (void)AppStateMachine_Transition(&s_state_machine, kAppState_FaultMuted);
}

static project_status_t AudioUartDemo_SendControl(audio_stream_frame_type_t type)
{
    size_t frame_size;
    project_status_t status = AudioStreamProtocol_EncodeControl(s_uart_frame,
                                                               sizeof(s_uart_frame),
                                                               type,
                                                               s_sequence++,
                                                               PROJECT_AUDIO_SAMPLE_RATE_HZ,
                                                               &frame_size);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    status = AudioUart_TrySend(&s_uart, s_uart_frame, frame_size);
    if (status == kProjectStatus_Ok)
    {
        s_pending_frame = kPendingFrame_Control;
    }
    return status;
}

static project_status_t AudioUartDemo_TrySendAudio(void)
{
    const uint32_t *raw_samples;
    size_t sample_count;
    size_t frame_size;
    size_t index;
    project_status_t status;

    status = MicrophoneAdc_TryAcquireBlock(&s_microphone, &raw_samples, &sample_count);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    for (index = 0U; index < sample_count; index++)
    {
        s_pcm_block[index] = MicrophoneAdc_RawToPcm16(raw_samples[index]);
    }

    status = AudioStreamProtocol_EncodeAudio(s_uart_frame,
                                             sizeof(s_uart_frame),
                                             s_sequence++,
                                             PROJECT_AUDIO_SAMPLE_RATE_HZ,
                                             s_pcm_block,
                                             (uint16_t)sample_count,
                                             &frame_size);
    if (status != kProjectStatus_Ok)
    {
        (void)MicrophoneAdc_ReleaseBlock(&s_microphone);
        return status;
    }

    status = AudioUart_TrySend(&s_uart, s_uart_frame, frame_size);
    if (status == kProjectStatus_Ok)
    {
        s_pending_frame = kPendingFrame_Audio;
        return kProjectStatus_Ok;
    }

    (void)MicrophoneAdc_ReleaseBlock(&s_microphone);
    return status;
}

static void AudioUartDemo_HandleTxDone(void)
{
    if (s_pending_frame == kPendingFrame_Audio)
    {
        if (MicrophoneAdc_ReleaseBlock(&s_microphone) != kProjectStatus_Ok)
        {
            AudioUartDemo_EnterFault();
        }
        s_audio_work_pending = true;
    }
    s_pending_frame = kPendingFrame_None;

    if ((AppStateMachine_Get(&s_state_machine) == kAppState_Draining) && s_stop_frame_sent)
    {
        s_stop_frame_sent = false;
        (void)AppStateMachine_Transition(&s_state_machine, kAppState_Idle);
    }
}

project_status_t AudioUartDemo_Init(void)
{
    ptt_button_config_t ptt_config;
    audio_uart_config_t uart_config;
    microphone_adc_config_t microphone_config;
    project_status_t status;

    AppEvents_Reset();
    AppStateMachine_Init(&s_state_machine);
    s_sequence        = 0U;
    s_pending_frame   = kPendingFrame_None;
    s_stop_frame_sent = false;
    s_audio_work_pending = false;

    status = PlatformTime_Init();
    if (status != kProjectStatus_Ok)
    {
        return status;
    }
    status = Platform_InitAudioCaptureRouting();
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    ptt_config.gpio        = BOARD_PTT_GPIO;
    ptt_config.pin         = BOARD_PTT_GPIO_PIN;
    ptt_config.debounce_ms = PROJECT_PTT_DEBOUNCE_MS;
    ptt_config.active_low  = BOARD_PTT_ACTIVE_LOW != 0U;
    status = PttButton_Init(&s_ptt, &ptt_config, PlatformTime_GetMilliseconds());
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    uart_config.base               = BOARD_AUDIO_UART;
    uart_config.source_clock_hz    = BOARD_AUDIO_UART_CLOCK_HZ;
    uart_config.baud_rate          = PROJECT_AUDIO_UART_BAUD_RATE;
    uart_config.tx_done_callback   = AudioUartDemo_OnUartTxDone;
    uart_config.callback_user_data = NULL;
    status = AudioUart_Init(&s_uart, &uart_config);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    microphone_config.adc                  = BOARD_MIC_ADC;
    microphone_config.timer                = BOARD_MIC_TIMER;
    microphone_config.dma                  = BOARD_MIC_DMA;
    microphone_config.dma_channel          = BOARD_MIC_DMA_CHANNEL;
    microphone_config.dma_irq              = BOARD_MIC_DMA_IRQ;
    microphone_config.dma_request          = BOARD_MIC_DMA_REQUEST;
    microphone_config.adc_channel          = BOARD_MIC_ADC_CHANNEL;
    microphone_config.adc_command_id       = BOARD_MIC_ADC_COMMAND_ID;
    microphone_config.adc_trigger_id       = BOARD_MIC_ADC_TRIGGER_ID;
    microphone_config.timer_clock_hz       = BOARD_MIC_TIMER_CLOCK_HZ;
    microphone_config.sample_rate_hz       = PROJECT_AUDIO_SAMPLE_RATE_HZ;
    microphone_config.storage              = &s_dma_storage;
    microphone_config.block_ready_callback = AudioUartDemo_OnAudioBlockReady;
    microphone_config.callback_user_data   = NULL;
    status = MicrophoneAdc_Init(&s_microphone, &microphone_config);
    if (status != kProjectStatus_Ok)
    {
        return status;
    }

    return AppStateMachine_Transition(&s_state_machine, kAppState_Idle);
}

void AudioUartDemo_RunOnce(void)
{
    uint32_t events = AppEvents_TakeAll();
    app_state_t state;
    bool button_changed;

    if (AppStateMachine_Get(&s_state_machine) == kAppState_FaultMuted)
    {
        return;
    }

    if ((events & (uint32_t)kAppEvent_UartTxDone) != 0U)
    {
        AudioUartDemo_HandleTxDone();
    }
    if ((events & (uint32_t)kAppEvent_AudioCaptureReady) != 0U)
    {
        s_audio_work_pending = true;
    }

    button_changed = PttButton_Update(&s_ptt, PlatformTime_GetMilliseconds());
    state          = AppStateMachine_Get(&s_state_machine);

    if (button_changed && PttButton_IsPressed(&s_ptt) && (state == kAppState_Idle))
    {
        if ((AudioUartDemo_SendControl(kAudioStreamFrame_Start) != kProjectStatus_Ok) ||
            (MicrophoneAdc_Start(&s_microphone) != kProjectStatus_Ok) ||
            (AppStateMachine_Transition(&s_state_machine, kAppState_Transmit) != kProjectStatus_Ok))
        {
            AudioUartDemo_EnterFault();
        }
        s_audio_work_pending = false;
        return;
    }

    if (button_changed && !PttButton_IsPressed(&s_ptt) && (state == kAppState_Transmit))
    {
        (void)MicrophoneAdc_Stop(&s_microphone);
        if (AppStateMachine_Transition(&s_state_machine, kAppState_Draining) != kProjectStatus_Ok)
        {
            AudioUartDemo_EnterFault();
        }
        return;
    }

    state = AppStateMachine_Get(&s_state_machine);
    if (!AudioUart_IsBusy(&s_uart) && (s_pending_frame == kPendingFrame_None) &&
        (s_audio_work_pending || (state == kAppState_Draining)) &&
        ((state == kAppState_Transmit) || (state == kAppState_Draining)))
    {
        project_status_t send_status = AudioUartDemo_TrySendAudio();
        if (send_status == kProjectStatus_Ok)
        {
            s_audio_work_pending = false;
        }
        else if ((send_status == kProjectStatus_NoData) && (state == kAppState_Draining))
        {
            s_audio_work_pending = false;
            send_status = AudioUartDemo_SendControl(kAudioStreamFrame_Stop);
            if (send_status == kProjectStatus_Ok)
            {
                s_stop_frame_sent = true;
            }
        }
        else if (send_status == kProjectStatus_NoData)
        {
            s_audio_work_pending = false;
        }
        else if ((send_status != kProjectStatus_Ok) && (send_status != kProjectStatus_NoData) &&
                 (send_status != kProjectStatus_Busy))
        {
            AudioUartDemo_EnterFault();
        }
    }
}
