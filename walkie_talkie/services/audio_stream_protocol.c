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

uint8_t AudioStreamProtocol_LinearToALaw(int16_t pcm_val)
{
    int16_t mask;
    int16_t seg;
    uint8_t aval;

    if (pcm_val >= 0)
    {
        mask = 0xD5;
    }
    else
    {
        mask = 0x55;
        pcm_val = -pcm_val - 1;
    }

    if (pcm_val >= 32767) pcm_val = 32767;

    /* Convert the scaled magnitude to segment number */
    if (pcm_val < 256)
    {
        seg = 0;
    }
    else if (pcm_val < 512)
    {
        seg = 1;
    }
    else if (pcm_val < 1024)
    {
        seg = 2;
    }
    else if (pcm_val < 2048)
    {
        seg = 3;
    }
    else if (pcm_val < 4096)
    {
        seg = 4;
    }
    else if (pcm_val < 8192)
    {
        seg = 5;
    }
    else if (pcm_val < 16384)
    {
        seg = 6;
    }
    else
    {
        seg = 7;
    }

    if (seg == 0)
    {
        aval = (uint8_t)(pcm_val >> 4);
    }
    else
    {
        aval = (uint8_t)((pcm_val >> (seg + 3)) & 0x0F);
        aval |= (uint8_t)(seg << 4);
    }
    
    return (aval ^ mask);
}

int16_t AudioStreamProtocol_ALawToLinear(uint8_t a_val)
{
    int16_t t;
    int16_t seg;

    a_val ^= 0x55;

    t = (a_val & 0x0F) << 4;
    seg = ((unsigned int)a_val & 0x70) >> 4;
    switch (seg)
    {
        case 0:
            t += 8;
            break;
        case 1:
            t += 0x108;
            break;
        default:
            t += 0x108;
            t <<= (seg - 1);
            break;
    }
    return ((a_val & 0x80) ? t : -t);
}

project_status_t AudioStreamProtocol_EncodeAudioALaw(uint8_t *destination,
                                                    size_t capacity,
                                                    uint16_t sequence,
                                                    uint16_t sample_rate_hz,
                                                    const int16_t *samples,
                                                    uint16_t sample_count,
                                                    size_t *encoded_size)
{
    uint16_t payload_size = sample_count; // 1 byte per sample in A-Law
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
    destination[3] = 'L'; // 'L' for a-Law encoded stream
    destination[4] = AUDIO_STREAM_VERSION;
    destination[5] = (uint8_t)kAudioStreamFrame_Audio;
    AudioStreamProtocol_WriteU16(&destination[6], sequence);
    AudioStreamProtocol_WriteU16(&destination[8], sample_rate_hz);
    AudioStreamProtocol_WriteU16(&destination[10], sample_count);
    AudioStreamProtocol_WriteU16(&destination[12], payload_size);

    for (index = 0U; index < sample_count; index++)
    {
        destination[AUDIO_STREAM_HEADER_SIZE + index] = AudioStreamProtocol_LinearToALaw(samples[index]);
    }

    crc = AudioStreamProtocol_Crc16(destination, AUDIO_STREAM_HEADER_SIZE + payload_size);
    AudioStreamProtocol_WriteU16(&destination[AUDIO_STREAM_HEADER_SIZE + payload_size], crc);
    *encoded_size = frame_size;
    return kProjectStatus_Ok;
}

project_status_t AudioStreamProtocol_DecodeAudioALaw(const uint8_t *source,
                                                    size_t source_size,
                                                    uint16_t *sequence,
                                                    uint16_t *sample_rate_hz,
                                                    int16_t *samples_out,
                                                    uint16_t max_samples,
                                                    uint16_t *sample_count_out)
{
    if ((source == NULL) || (sequence == NULL) || (sample_rate_hz == NULL) || 
        (samples_out == NULL) || (sample_count_out == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }

    if (source_size < AUDIO_STREAM_HEADER_SIZE + AUDIO_STREAM_CRC_SIZE)
    {
        return kProjectStatus_InvalidArgument;
    }

    // Verify preamble
    if (source[0] != 'W' || source[1] != 'T' || source[2] != 'A' || source[3] != 'L')
    {
        return kProjectStatus_InvalidArgument;
    }

    uint8_t version = source[4];
    if (version != AUDIO_STREAM_VERSION)
    {
        return kProjectStatus_InvalidArgument;
    }

    uint8_t type = source[5];
    if (type != (uint8_t)kAudioStreamFrame_Audio)
    {
        return kProjectStatus_InvalidArgument;
    }

    *sequence       = (uint16_t)source[6] | ((uint16_t)source[7] << 8);
    *sample_rate_hz = (uint16_t)source[8] | ((uint16_t)source[9] << 8);
    uint16_t sample_count = (uint16_t)source[10] | ((uint16_t)source[11] << 8);
    uint16_t payload_size = (uint16_t)source[12] | ((uint16_t)source[13] << 8);

    if (payload_size != sample_count)
    {
        return kProjectStatus_InvalidArgument;
    }

    if (source_size < AUDIO_STREAM_HEADER_SIZE + payload_size + AUDIO_STREAM_CRC_SIZE)
    {
        return kProjectStatus_InvalidArgument;
    }

    // Verify CRC
    uint16_t received_crc = (uint16_t)source[AUDIO_STREAM_HEADER_SIZE + payload_size] |
                            ((uint16_t)source[AUDIO_STREAM_HEADER_SIZE + payload_size + 1] << 8);
    uint16_t computed_crc = AudioStreamProtocol_Crc16(source, AUDIO_STREAM_HEADER_SIZE + payload_size);
    if (computed_crc != received_crc)
    {
        return kProjectStatus_HardwareError; // CRC failure
    }

    if (sample_count > max_samples)
    {
        return kProjectStatus_InvalidArgument;
    }

    for (size_t i = 0; i < sample_count; i++)
    {
        samples_out[i] = AudioStreamProtocol_ALawToLinear(source[AUDIO_STREAM_HEADER_SIZE + i]);
    }

    *sample_count_out = sample_count;
    return kProjectStatus_Ok;
}
