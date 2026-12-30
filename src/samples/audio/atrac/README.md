# ATRAC3 and ATRAC3plus playback

This standalone user-mode sample plays two short 44.1 kHz stereo RIFF/WAVE
ATRAC files using only PSPSDK APIs. It loads the required AVCODEC and ATRAC
modules, creates an ATRAC ID from the complete file, queries the decoder's
frame size, decodes PCM through a double-buffered output channel, and drains
and releases resources at the end. It plays once, then exits. Press X to quit
early.

## Build and run

In an installed PSPSDK samples directory:

```sh
make
```

In the PSPSDK source tree, equivalently run `make -f Makefile.sample`.

Copy `EBOOT.PBP`, `atrac3.at3` and `atrac3plus.at3` together to a directory
under `PSP/GAME/` on the Memory Stick. Launch **ATRAC Playback Sample** from
the Game menu. Two short tones should play in sequence, and the console should
show completed playback for both. Output volume is limited to half maximum;
the sample exits after displaying its final status for two seconds.

The sample intentionally loads short files (up to 8 MiB) entirely into RAM;
it does not implement streaming, compressed formats other than ATRAC, or
mono/resampling. The supplied files use 1024 and 2048 decoded samples per
channel per ATRAC frame. Short first/final frames are accumulated, and only
the final output block is padded with silence. Errors and cancellation use
the same resource cleanup path. The separate streaming API is not required
for this example.

## Test inputs

Both supplied files are original synthetic non-musical tones, encoded from
32,768 stereo PCM samples at 44,100 Hz. The left/right frequencies are
503/640 Hz for ATRAC3 and 997/1134 Hz for ATRAC3plus. There is no source music
or game audio.

To regenerate them, build the open-source
[atracdenc 0.2.3 release](https://github.com/dcherednik/atracdenc/releases/tag/0.2.3)
and run:

```sh
python3 generate-fixtures.py /path/to/atracdenc
```

ATRAC3 is encoded directly as RIFF; ATRAC3plus is encoded as OMA, then the
generator wraps the original compressed frames in a RIFF/WAVE header.
No proprietary tools or external audio are required, and the encoder is
not part of the PSP application.
