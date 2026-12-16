"""Validate the actual dialogue assets before packaging, including optional routes."""
import re
import wave
from pathlib import Path

header = Path("Source/Undercast/CastLines.h").read_text(encoding="utf-8")
clips = re.findall(r'constexpr CastLine\s+\w+\s*\{\s*"([^"]+)"', header)
voices = Path("Art/Voices")
files = {p.stem for p in voices.glob("VC*.wav")}
if not clips or set(clips) != files:
    raise SystemExit(f"Missing voice clips {sorted(set(clips)-files)}, unused clips {sorted(files-set(clips))}")

# These rescue captions advance on a timer, even without a button press.
windows = {"VCTree1": 1.6, "VCTree3": .86 + .63, "VCTree4": 2.6}
for clip in clips:
    with wave.open(str(voices / (clip + ".wav")), "rb") as audio:
        frames = audio.getnframes()
        if (audio.getnchannels(), audio.getsampwidth(), audio.getframerate()) != (1, 2, 24000):
            raise SystemExit(f"{clip} must be 24 kHz mono PCM16")
        if not frames or len(audio.readframes(frames)) != 2 * frames:
            raise SystemExit(f"Empty or truncated recording for {clip}")
        if clip in windows and frames > windows[clip] * audio.getframerate():
            raise SystemExit(f"Automatic caption change cuts off {clip}")
print(f"Verified {len(clips)} dialogue recordings")
