#!/usr/bin/env python3
"""Play framed 16-bit mono PCM received from the FRDM-MCXA153 UART."""

from __future__ import annotations

import argparse
import struct
import sys
from dataclasses import dataclass
from typing import BinaryIO

MAGIC = b"WTAU"
VERSION = 1
FRAME_START = 1
FRAME_AUDIO = 2
FRAME_STOP = 3
HEADER = struct.Struct("<4sBBHHHH")
CRC = struct.Struct("<H")
MAX_PAYLOAD = 512


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


@dataclass(frozen=True)
class Frame:
    frame_type: int
    sequence: int
    sample_rate: int
    sample_count: int
    payload: bytes


class FrameReader:
    def __init__(self, port: BinaryIO) -> None:
        self.port = port
        self.buffer = bytearray()

    def read(self) -> Frame:
        while True:
            self._fill(HEADER.size)
            magic_offset = self.buffer.find(MAGIC)
            if magic_offset < 0:
                del self.buffer[:-3]
                continue
            if magic_offset:
                del self.buffer[:magic_offset]
                self._fill(HEADER.size)

            header = bytes(self.buffer[: HEADER.size])
            magic, version, frame_type, sequence, sample_rate, sample_count, payload_size = HEADER.unpack(header)
            if magic != MAGIC or version != VERSION or payload_size > MAX_PAYLOAD:
                del self.buffer[0]
                continue

            frame_size = HEADER.size + payload_size + CRC.size
            self._fill(frame_size)
            candidate = bytes(self.buffer[:frame_size])
            expected_crc = CRC.unpack_from(candidate, frame_size - CRC.size)[0]
            if crc16_ccitt(candidate[:-CRC.size]) != expected_crc:
                del self.buffer[0]
                continue

            del self.buffer[:frame_size]
            payload = candidate[HEADER.size:-CRC.size]
            if frame_type == FRAME_AUDIO and payload_size != sample_count * 2:
                continue
            return Frame(frame_type, sequence, sample_rate, sample_count, payload)

    def _fill(self, size: int) -> None:
        while len(self.buffer) < size:
            chunk = self.port.read(size - len(self.buffer))
            if chunk:
                self.buffer.extend(chunk)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="serial device, for example /dev/ttyACM0 or COM5")
    parser.add_argument("--baud", type=int, default=230400, help="UART baud rate (default: 230400)")
    parser.add_argument("--device", help="optional sounddevice output device name or numeric index")
    parser.add_argument(
        "--delay-ms",
        type=int,
        default=100,
        help="audio to buffer before playback starts (default: 100 ms)",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.delay_ms < 0:
        print("Error: --delay-ms cannot be negative", file=sys.stderr)
        return 2

    try:
        import serial
        import sounddevice as sd
    except ImportError as error:
        print(
            f"Missing dependency: {error}. Install tools/requirements.txt first.",
            file=sys.stderr,
        )
        return 1

    output_device: str | int | None = args.device
    if isinstance(output_device, str) and output_device.isdigit():
        output_device = int(output_device)

    expected_sequence: int | None = None
    stream: sd.RawOutputStream | None = None
    stream_started = False
    prebuffer = bytearray()
    prebuffer_target = 0

    try:
        with serial.Serial(args.port, args.baud, timeout=0.25) as uart:
            reader = FrameReader(uart)
            print(f"Listening on {args.port} at {args.baud} baud. Hold SW2 to speak.", file=sys.stderr)

            while True:
                frame = reader.read()
                if expected_sequence is not None and frame.sequence != expected_sequence:
                    print(
                        f"Sequence gap: expected {expected_sequence}, received {frame.sequence}",
                        file=sys.stderr,
                    )
                expected_sequence = (frame.sequence + 1) & 0xFFFF

                if frame.frame_type == FRAME_START:
                    if stream is not None:
                        if stream_started:
                            stream.stop()
                        stream.close()
                    stream = sd.RawOutputStream(
                        samplerate=frame.sample_rate,
                        channels=1,
                        dtype="int16",
                        device=output_device,
                    )
                    stream_started = False
                    prebuffer.clear()
                    prebuffer_target = (frame.sample_rate * args.delay_ms // 1000) * 2
                    print(
                        f"Stream ready: {frame.sample_rate} Hz mono PCM, "
                        f"{args.delay_ms} ms playback delay",
                        file=sys.stderr,
                    )
                elif frame.frame_type == FRAME_AUDIO and stream is not None:
                    if not stream_started:
                        prebuffer.extend(frame.payload)
                        if len(prebuffer) >= prebuffer_target:
                            stream.start()
                            stream_started = True
                            stream.write(bytes(prebuffer))
                            prebuffer.clear()
                    else:
                        stream.write(frame.payload)
                elif frame.frame_type == FRAME_STOP:
                    if stream is not None:
                        if not stream_started and prebuffer:
                            stream.start()
                            stream_started = True
                            stream.write(bytes(prebuffer))
                            prebuffer.clear()
                        if stream_started:
                            stream.stop()
                        stream.close()
                        stream = None
                        stream_started = False
                    print("Stream stopped", file=sys.stderr)
    except KeyboardInterrupt:
        return 0
    except (serial.SerialException, sd.PortAudioError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1
    finally:
        if stream is not None:
            if stream_started:
                stream.abort()
            stream.close()


if __name__ == "__main__":
    raise SystemExit(main())
