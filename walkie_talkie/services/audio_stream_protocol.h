#ifndef AUDIO_STREAM_PROTOCOL_H
#define AUDIO_STREAM_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#include "common/project_status.h"

typedef enum
{
    kAudioStreamFrame_Start = 1U,
    kAudioStreamFrame_Audio = 2U,
    kAudioStreamFrame_Stop  = 3U
} audio_stream_frame_type_t;

project_status_t AudioStreamProtocol_EncodeControl(uint8_t *destination,
                                                  size_t capacity,
                                                  audio_stream_frame_type_t type,
                                                  uint16_t sequence,
                                                  uint16_t sample_rate_hz,
                                                  size_t *encoded_size);
project_status_t AudioStreamProtocol_EncodeAudio(uint8_t *destination,
                                                size_t capacity,
                                                uint16_t sequence,
                                                uint16_t sample_rate_hz,
                                                const int16_t *samples,
                                                uint16_t sample_count,
                                                size_t *encoded_size);

#endif /* AUDIO_STREAM_PROTOCOL_H */
