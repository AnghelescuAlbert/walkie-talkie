import io
import struct
import unittest

from tools.uart_audio_player import (
    CRC,
    FRAME_AUDIO,
    HEADER,
    MAGIC,
    FrameReader,
    crc16_ccitt,
)


def make_frame(sequence: int, payload: bytes) -> bytes:
    header = HEADER.pack(MAGIC, 1, FRAME_AUDIO, sequence, 8000, len(payload) // 2, len(payload))
    return header + payload + CRC.pack(crc16_ccitt(header + payload))


class FrameReaderTest(unittest.TestCase):
    def test_resynchronizes_and_decodes_audio(self) -> None:
        payload = struct.pack("<hh", 1234, -1234)
        reader = FrameReader(io.BytesIO(b"noise" + make_frame(9, payload)))

        frame = reader.read()

        self.assertEqual(frame.sequence, 9)
        self.assertEqual(frame.sample_rate, 8000)
        self.assertEqual(frame.sample_count, 2)
        self.assertEqual(frame.payload, payload)

    def test_skips_bad_crc(self) -> None:
        bad = bytearray(make_frame(10, b"\x00\x00"))
        bad[-1] ^= 0xFF
        good = make_frame(11, b"\x01\x00")
        reader = FrameReader(io.BytesIO(bytes(bad) + good))

        self.assertEqual(reader.read().sequence, 11)


if __name__ == "__main__":
    unittest.main()
