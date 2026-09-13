#include "services/radio_link.h"
#include "services/audio_stream_protocol.h"
#include "drivers/nrf24l01.h"
#include "config/board_bindings.h"
#include "platform/platform_init.h"
#include "platform/platform_time.h"
#include <string.h>

static nrf24_t s_radio;
static radio_link_state_t s_state;

project_status_t RadioLink_Init(void)
{
    memset(&s_state, 0, sizeof(s_state));

    project_status_t status = Platform_InitRadioRouting();
    if (status != kProjectStatus_Ok) return status;

    nrf24_config_t config = {
        .spi_base = BOARD_NRF24_SPI,
        .ce_gpio = BOARD_NRF24_CE_GPIO,
        .ce_pin = BOARD_NRF24_CE_PIN,
        .csn_gpio = GPIO2,
        .csn_pin = 6U,
        .irq_gpio = BOARD_NRF24_IRQ_GPIO,
        .irq_pin = BOARD_NRF24_IRQ_PIN,
        .channel = 40U,
        .datarate = kNrf24DataRate_2Mbps,
        .power = kNrf24Db_0,
        .payload_size = VOICE_PACKET_SIZE
    };

    // Initialize CSN GPIO
    gpio_pin_config_t csnConfig = {
        .pinDirection = kGPIO_DigitalOutput,
        .outputLogic = 1U
    };
    GPIO_PinInit(config.csn_gpio, config.csn_pin, &csnConfig);

    status = Nrf24_Init(&s_radio, &config);
    if (status != kProjectStatus_Ok) return status;

    // Default to RX mode
    return RadioLink_StartReceive();
}

project_status_t RadioLink_StartTransmit(void)
{
    s_state.is_transmitting = true;
    s_state.is_receiving = false;
    
    // Increment session ID, wrapping at 15 (4 bits)
    s_state.current_session_id = (s_state.current_session_id + 1) & 0x0F;
    s_state.last_tx_sequence = 0;
    
    return Nrf24_SetTxMode(&s_radio);
}

project_status_t RadioLink_StopTransmit(void)
{
    if (s_state.is_transmitting)
    {
        // Send one empty packet to signal end of stream
        voice_packet_t eos_packet;
        VoicePacket_Build(&eos_packet, s_state.current_session_id, s_state.last_tx_sequence++, NULL, 0);
        // WritePayload handles CE internally
        Nrf24_WritePayload(&s_radio, (const uint8_t *)&eos_packet, sizeof(eos_packet));
        
        // Wait for EOS packet to go out
        uint32_t timeout = 0;
        while (timeout < 50000)
        {
            uint8_t status_reg = Nrf24_GetStatus(&s_radio);
            if (status_reg & (NRF24_FLAG_TX_DS | NRF24_FLAG_MAX_RT))
            {
                Nrf24_ClearInterrupts(&s_radio, NRF24_FLAG_TX_DS | NRF24_FLAG_MAX_RT);
                break;
            }
            timeout++;
        }
    }
    
    s_state.is_transmitting = false;
    return kProjectStatus_Ok;
}

project_status_t RadioLink_TransmitAudio(const int16_t *pcm_data, uint8_t sample_count)
{
    if (!s_state.is_transmitting) return kProjectStatus_NotInitialized;
    if (sample_count > VOICE_PACKET_MAX_AUDIO) return kProjectStatus_InvalidArgument;

    uint8_t encoded[VOICE_PACKET_MAX_AUDIO] = {0};
    for (uint8_t i = 0; i < sample_count; i++)
    {
        encoded[i] = AudioStreamProtocol_LinearToALaw(pcm_data[i]);
    }

    voice_packet_t packet;
    VoicePacket_Build(&packet, s_state.current_session_id, s_state.last_tx_sequence++, encoded, sample_count);

    project_status_t status = Nrf24_WritePayload(&s_radio, (const uint8_t *)&packet, sizeof(packet));
    
    // Wait for transmission to complete to avoid filling up the TX FIFO
    uint32_t timeout = 0;
    while (true)
    {
        uint8_t status_reg = Nrf24_GetStatus(&s_radio);
        if (status_reg & NRF24_FLAG_TX_DS)
        {
            Nrf24_ClearInterrupts(&s_radio, NRF24_FLAG_TX_DS);
            break;
        }
        if (status_reg & NRF24_FLAG_MAX_RT)
        {
            // Retransmission limit reached, receiver might be out of range
            Nrf24_FlushTx(&s_radio);
            Nrf24_ClearInterrupts(&s_radio, NRF24_FLAG_MAX_RT);
            break;
        }
        
        timeout++;
        if (timeout > 50000) 
        {
            // Hardware timeout (shouldn't happen unless SPI is dead)
            Nrf24_FlushTx(&s_radio);
            break; 
        }
    }
    
    // Remove artificial delay to ensure transmission of 12 chunks takes < 20ms.
    // At 500kHz SPI, reading takes ~528us, writing takes ~528us + 278us TX_DS = ~800us.
    // The receiver can easily keep up.

    return status;
}

project_status_t RadioLink_StartReceive(void)
{
    s_state.is_receiving = true;
    s_state.is_transmitting = false;
    return Nrf24_SetRxMode(&s_radio);
}

project_status_t RadioLink_StopReceive(void)
{
    s_state.is_receiving = false;
    return kProjectStatus_Ok;
}

project_status_t RadioLink_ProcessReceive(int16_t *pcm_out, uint8_t *samples_received)
{
    if (!s_state.is_receiving) return kProjectStatus_NotInitialized;
    if (pcm_out == NULL || samples_received == NULL) return kProjectStatus_InvalidArgument;

    *samples_received = 0;

    // We must check if the RX FIFO is empty, because RX_DR is an interrupt flag 
    // that could be cleared while data is still in the FIFO.
    uint8_t fifo_status = Nrf24_ReadRegByte(&s_radio, NRF24_REG_FIFO_STATUS);
    if (fifo_status & 0x01U) // Bit 0 is RX_EMPTY
    {
        // No data ready. Clear RX_DR just in case it got stuck.
        Nrf24_ClearInterrupts(&s_radio, NRF24_FLAG_RX_DR);
        return kProjectStatus_NoData;
    }

    voice_packet_t packet;
    (void)Nrf24_ReadPayload(&s_radio, (uint8_t *)&packet, sizeof(packet));
    
    // Clear RX_DR interrupt flag
    Nrf24_ClearInterrupts(&s_radio, NRF24_FLAG_RX_DR);

    if (!VoicePacket_IsValid(&packet))
    {
        return kProjectStatus_NoData; // Ignore invalid
    }

    uint8_t sid = VoicePacket_GetSessionId(&packet);
    if (sid != s_state.current_session_id)
    {
        // New session - reset tracking
        s_state.current_session_id = sid;
        s_state.last_rx_sequence = packet.sequence;
    }
    else
    {
        // Check for missed packets.
        // CRITICAL: sequence is uint8_t on the wire (wraps 255->0).
        // Use uint8_t subtraction so the wrap is handled correctly.
        uint8_t expected = (uint8_t)(s_state.last_rx_sequence + 1U);
        uint8_t got      = packet.sequence;
        if (got != expected)
        {
            uint8_t gap = (uint8_t)(got - expected); // correct even on wrap
            s_state.dropped_packets += gap;
        }
        s_state.last_rx_sequence = packet.sequence;
    }

    if (packet.length == 0)
    {
        // EOS packet received - signal clean end of stream
        return kProjectStatus_NoData; 
    }

    // Decode audio
    for (uint8_t i = 0; i < packet.length; i++)
    {
        pcm_out[i] = AudioStreamProtocol_ALawToLinear(packet.audio[i]);
    }
    *samples_received = packet.length;

    return kProjectStatus_Ok;
}

void RadioLink_GetState(radio_link_state_t *state)
{
    if (state != NULL)
    {
        *state = s_state;
    }
}
