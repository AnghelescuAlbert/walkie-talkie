#include "services/voice_packet.h"
#include <string.h>

void VoicePacket_Build(voice_packet_t *packet, uint8_t session_id, uint8_t sequence, const uint8_t *audio_data, uint8_t length)
{
    if (packet == NULL) return;

    if (length > VOICE_PACKET_MAX_AUDIO)
    {
        length = VOICE_PACKET_MAX_AUDIO;
    }

    packet->header = (uint8_t)((VOICE_PACKET_VERSION & 0x0FU) << 4U) | (session_id & 0x0FU);
    packet->sequence = sequence;
    packet->length = length;
    
    if ((audio_data != NULL) && (length > 0))
    {
        memcpy(packet->audio, audio_data, length);
    }
    
    // Pad the rest of the payload with zeros if not full
    if (length < VOICE_PACKET_MAX_AUDIO)
    {
        memset(&packet->audio[length], 0, VOICE_PACKET_MAX_AUDIO - length);
    }
}

bool VoicePacket_IsValid(const voice_packet_t *packet)
{
    if (packet == NULL) return false;

    // Check version matches
    uint8_t version = (packet->header >> 4U) & 0x0FU;
    if (version != VOICE_PACKET_VERSION)
    {
        return false;
    }

    // Length cannot exceed max capacity
    if (packet->length > VOICE_PACKET_MAX_AUDIO)
    {
        return false;
    }

    return true;
}

uint8_t VoicePacket_GetSessionId(const voice_packet_t *packet)
{
    if (packet == NULL) return 0;
    return packet->header & 0x0FU;
}
