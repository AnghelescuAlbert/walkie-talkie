#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "services/audio_stream_protocol.h"

static uint16_t ReadU16(const uint8_t *source)
{
    return (uint16_t)source[0] | ((uint16_t)source[1] << 8U);
}

static uint16_t Crc16(const uint8_t *data, size_t size)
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

int main(void)
{
    uint8_t frame[64];
    size_t frame_size;
    int16_t samples[] = {(int16_t)0x1234, (int16_t)-2};

    assert(AudioStreamProtocol_EncodeControl(
               frame, sizeof(frame), kAudioStreamFrame_Start, 7U, 8000U, &frame_size) == kProjectStatus_Ok);
    assert(frame_size == 16U);
    assert(frame[0] == 'W' && frame[1] == 'T' && frame[2] == 'A' && frame[3] == 'U');
    assert(frame[4] == 1U);
    assert(frame[5] == (uint8_t)kAudioStreamFrame_Start);
    assert(ReadU16(&frame[6]) == 7U);
    assert(ReadU16(&frame[8]) == 8000U);
    assert(ReadU16(&frame[10]) == 0U);
    assert(ReadU16(&frame[14]) == Crc16(frame, 14U));

    assert(AudioStreamProtocol_EncodeAudio(
               frame, sizeof(frame), 8U, 8000U, samples, 2U, &frame_size) == kProjectStatus_Ok);
    assert(frame_size == 20U);
    assert(frame[5] == (uint8_t)kAudioStreamFrame_Audio);
    assert(ReadU16(&frame[10]) == 2U);
    assert(ReadU16(&frame[12]) == 4U);
    assert(frame[14] == 0x34U && frame[15] == 0x12U);
    assert(frame[16] == 0xFEU && frame[17] == 0xFFU);
    assert(ReadU16(&frame[18]) == Crc16(frame, 18U));
    return 0;
}
