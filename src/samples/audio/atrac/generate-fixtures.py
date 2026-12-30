#!/usr/bin/env python3
"""Regenerate the two original, non-musical 44.1 kHz stereo test tones.

Requires the open-source atracdenc 0.2.3 executable on PATH, or pass its
path as the first argument. No encoder is needed to build/run the PSP sample.
"""

import math
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid
import wave

RATE = 44100
SAMPLES = 32768
DESTINATION = pathlib.Path(__file__).resolve().parent


def write_tone(path, hz):
    data = bytearray()
    for i in range(SAMPLES):
        # A short linear ramp avoids a discontinuity at either end.
        gain = min(1, i / 256, (SAMPLES - 1 - i) / 256)
        data += struct.pack(
            "<hh",
            round(6000 * gain * math.sin(2 * math.pi * hz * i / RATE)),
            round(4500 * gain * math.sin(2 * math.pi * (hz + 137) * i / RATE)),
        )
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(data)


def chunk(tag, data):
    return tag + struct.pack("<I", len(data)) + data + b"\0" * (len(data) & 1)


def wrap_atrac3plus(oma):
    # atracdenc 0.2.3 emits an untagged 96-byte EA3 header.
    assert oma[:4] == b"EA3\x01" and int.from_bytes(oma[4:6], "big") == 96
    assert oma[32] == 1  # ATRAC3plus
    params = int.from_bytes(oma[33:36], "big")
    frame_bytes = ((params & 0x3FF) + 1) * 8
    assert (params >> 13) & 7 == 1  # 44100 Hz
    assert (params >> 10) & 7 == 2  # stereo
    frames = oma[96:]
    assert frames and len(frames) % frame_bytes == 0

    fmt = struct.pack(
        "<HHIIHHH", 0xFFFE, 2, RATE, frame_bytes * RATE // 2048,
        frame_bytes, 0, 34
    )
    # WAVEFORMATEXTENSIBLE's channel mask and ATRAC3plus subformat GUID.
    fmt += struct.pack("<HI", 2048, 3)
    fmt += uuid.UUID("e923aabf-cb58-4471-a119-fffa01e4ce62").bytes_le
    # Sony's codec extension repeats the packed channel/frame parameters.
    fmt += b"\0\0" + oma[34:36] + b"\0" * 8
    assert len(fmt) == 52
    return chunk(b"RIFF", b"WAVE" + chunk(b"fmt ", fmt) + chunk(b"data", frames))


def main():
    encoder = (
        pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1
        else shutil.which("atracdenc")
    )
    if not encoder:
        raise SystemExit("atracdenc 0.2.3 not found; specify the executable path")

    with tempfile.TemporaryDirectory() as temp:
        temp = pathlib.Path(temp)
        for codec, frequency, extension in [
            ("atrac3", 503, ".at3"),
            ("atrac3plus", 997, ".oma"),
        ]:
            source = temp / (codec + ".wav")
            encoded = temp / (codec + extension)
            write_tone(source, frequency)
            subprocess.run(
                [str(encoder), "-e", codec, "-i", str(source), "-o", str(encoded)],
                check=True,
            )
            blob = encoded.read_bytes()
            if codec == "atrac3":
                # Correct the older encoder's RIFF size (excludes first 8 bytes).
                assert blob[:4] == b"RIFF" and blob[8:12] == b"WAVE"
                blob = blob[:4] + struct.pack("<I", len(blob) - 8) + blob[8:]
            else:
                blob = wrap_atrac3plus(blob)
            (DESTINATION / (codec + ".at3")).write_bytes(blob)


if __name__ == "__main__":
    main()
