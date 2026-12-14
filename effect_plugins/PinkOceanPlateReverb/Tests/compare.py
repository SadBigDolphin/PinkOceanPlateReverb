"""Level-match the played section of three offline renders and keep their tails."""
from pathlib import Path
import wave
import numpy as np

folder = Path(__file__).resolve().parents[1] / 'Audition'
parts = []
sr = 48000
for name, seconds in [('01 Dry', 11), ('02 Pink Ocean', 11), ('03 Halo', 16)]:
    with wave.open(str(folder / (name + '.wav')), 'rb') as f:
        assert f.getframerate() == sr and f.getnchannels() == 2 and f.getsampwidth() == 3
        samples = np.frombuffer(f.readframes(sr * seconds), np.uint8).reshape(-1, 3).astype(np.int32)
    data = ((samples[:, 0] << 8) | (samples[:, 1] << 16) | (samples[:, 2] << 24)) / 2**31
    data = data.reshape(-1, 2)
    rms = np.mean(data[:sr * 8] ** 2) ** .5
    data *= 10 ** (-20 / 20) / rms
    data[-sr // 4:] *= np.linspace(1, 0, sr // 4)[:, None]
    peak = np.max(np.abs(data))
    assert peak < 1
    print(f'{name} matched peak {20 * np.log10(peak):.2f} dBFS')
    parts.append(data)
with wave.open(str(folder / 'Pink Ocean - Comparison.wav'), 'wb') as f:
    f.setparams((2, 3, sr, 0, 'NONE', 'not compressed'))
    pcm = np.rint(np.concatenate(parts) * 2**23).astype('<i4')
    f.writeframes(pcm.view(np.uint8).reshape(-1, 4)[:, :3].tobytes())
