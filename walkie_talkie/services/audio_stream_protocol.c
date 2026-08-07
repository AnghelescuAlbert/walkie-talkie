#include "services/audio_stream_protocol.h"

#include <stddef.h>

#define AUDIO_STREAM_HEADER_SIZE (14U)
#define AUDIO_STREAM_CRC_SIZE    (2U)
#define AUDIO_STREAM_VERSION     (1U)

static void AudioStreamProtocol_WriteU16(uint8_t *destination, uint16_t value)
{
    destination[0] = (uint8_t)(value & 0xFFU);
    destination[1] = (uint8_t)(value >> 8U);
}

static uint16_t AudioStreamProtocol_Crc16(const uint8_t *data, size_t size)
{
    uint16_t crc = 0xFFFFU;
    size_t index;
    uint8_t bit;

    for (index = 0U; index < size; index++)
    {
        crc ^= (uint16_t)data[index] << 8U;
        for (bit = 0U; bit < 8U; bit++)
        {
            crc = ((crc & 0x8000U) != 0U) ? (uint16_t)((crc << 1U) ^ 0x1021U) : (uint16_t)(crc << 1U);
        }
    }
    return crc;
}

static project_status_t AudioStreamProtocol_Encode(uint8_t *destination,
                                                   size_t capacity,
                                                   audio_stream_frame_type_t type,
                                                   uint16_t sequence,
                                                   uint16_t sample_rate_hz,
                                                   const int16_t *samples,
                                                   uint16_t sample_count,
                                                   size_t *encoded_size)
{
    uint16_t payload_size = (uint16_t)(sample_count * sizeof(int16_t));
    size_t frame_size     = AUDIO_STREAM_HEADER_SIZE + payload_size + AUDIO_STREAM_CRC_SIZE;
    size_t index;
    uint16_t crc;

    if ((destination == NULL) || (encoded_size == NULL) || (capacity < frame_size))
    {
        return kProjectStatus_InvalidArgument;
    }
    if ((sample_count > 0U) && (samples == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }

    destination[0] = 'W';
    destination[1] = 'T';
    destination[2] = 'A';
    destination[3] = 'U';
    destination[4] = AUDIO_STREAM_VERSION;
    destination[5] = (uint8_t)type;
    AudioStreamProtocol_WriteU16(&destination[6], sequence);
    AudioStreamProtocol_WriteU16(&destination[8], sample_rate_hz);
    AudioStreamProtocol_WriteU16(&destination[10], sample_count);
    AudioStreamProtocol_WriteU16(&destination[12], payload_size);

    for (index = 0U; index < sample_count; index++)
    {
        AudioStreamProtocol_WriteU16(&destination[AUDIO_STREAM_HEADER_SIZE + (index * 2U)],
                                     (uint16_t)samples[index]);
    }

    crc = AudioStreamProtocol_Crc16(destination, AUDIO_STREAM_HEADER_SIZE + payload_size);
    AudioStreamProtocol_WriteU16(&destination[AUDIO_STREAM_HEADER_SIZE + payload_size], crc);
    *encoded_size = frame_size;
    return kProjectStatus_Ok;
}

project_status_t AudioStreamProtocol_EncodeControl(uint8_t *destination,
                                                  size_t capacity,
                                                  audio_stream_frame_type_t type,
                                                  uint16_t sequence,
                                                  uint16_t sample_rate_hz,
                                                  size_t *encoded_size)
{
    if ((type != kAudioStreamFrame_Start) && (type != kAudioStreamFrame_Stop))
    {
        return kProjectStatus_InvalidArgument;
    }
    return AudioStreamProtocol_Encode(
        destination, capacity, type, sequence, sample_rate_hz, NULL, 0U, encoded_size);
}

project_status_t AudioStreamProtocol_EncodeAudio(uint8_t *destination,
                                                size_t capacity,
                                                uint16_t sequence,
                                                uint16_t sample_rate_hz,
                                                const int16_t *samples,
                                                uint16_t sample_count,
                                                size_t *encoded_size)
{
    return AudioStreamProtocol_Encode(destination,
                                      capacity,
                                      kAudioStreamFrame_Audio,
                                      sequence,
                                      sample_rate_hz,
                                      samples,
                                      sample_count,
                                      encoded_size);
}
