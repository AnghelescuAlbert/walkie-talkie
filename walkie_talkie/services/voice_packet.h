#ifndef VOICE_PACKET_H
#define VOICE_PACKET_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "common/project_status.h"

#define VOICE_PACKET_SIZE       32U
#define VOICE_PACKET_MAX_AUDIO  29U
#define VOICE_PACKET_VERSION    1U

// Packed structure for the 32-byte payload over the air
typedef struct __attribute__((packed))
{
    uint8_t header;     // Bits 7:4 Version, Bits 3:0 Session ID
    uint8_t sequence;   // 0-255 wrapping sequence
    uint8_t length;     // Number of valid audio bytes (0-29)
    uint8_t audio[VOICE_PACKET_MAX_AUDIO]; // A-law compressed audio
} voice_packet_t;

// Validate that the packet size is exactly 32 bytes
_Static_assert(sizeof(voice_packet_t) == VOICE_PACKET_SIZE, "voice_packet_t must be exactly 32 bytes");

// Helper functions to build and parse packets
void VoicePacket_Build(voice_packet_t *packet, uint8_t session_id, uint8_t sequence, const uint8_t *audio_data, uint8_t length);
bool VoicePacket_IsValid(const voice_packet_t *packet);
uint8_t VoicePacket_GetSessionId(const voice_packet_t *packet);

#endif /* VOICE_PACKET_H */
