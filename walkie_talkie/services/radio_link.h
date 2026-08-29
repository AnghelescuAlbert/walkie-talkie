#ifndef RADIO_LINK_H
#define RADIO_LINK_H

#include <stdint.h>
#include <stdbool.h>
#include "common/project_status.h"
#include "services/voice_packet.h"

// Define how many consecutive missing/invalid packets or how much time triggers a drop
#define RADIOLINK_TIMEOUT_MS 50U

typedef struct
{
    bool is_transmitting;
    bool is_receiving;
    uint8_t current_session_id;
    uint16_t last_tx_sequence;
    uint16_t last_rx_sequence;
    uint32_t dropped_packets;
} radio_link_state_t;

project_status_t RadioLink_Init(void);
project_status_t RadioLink_StartTransmit(void);
project_status_t RadioLink_StopTransmit(void);
project_status_t RadioLink_TransmitAudio(const int16_t *pcm_data, uint8_t sample_count);

project_status_t RadioLink_StartReceive(void);
project_status_t RadioLink_StopReceive(void);
project_status_t RadioLink_ProcessReceive(int16_t *pcm_out, uint8_t *samples_received);

void RadioLink_GetState(radio_link_state_t *state);

#endif /* RADIO_LINK_H */
