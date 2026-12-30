import sys
import numpy as np
import librosa
from basic_pitch.inference import predict

MAJ = [6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88]
MIN = [6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17]
NOTES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]

def analyze(path):
    y, sr = librosa.load(path, sr=22050, mono=True)
    tempo, _ = librosa.beat.beat_track(y=y, sr=sr)
    bpm = float(np.atleast_1d(tempo)[0])
    if bpm <= 0: bpm = 120.0
    while bpm < 70: bpm *= 2
    while bpm > 180: bpm /= 2
    chroma = librosa.feature.chroma_cqt(y=librosa.effects.harmonic(y), sr=sr).mean(axis=1)
    scores = [(np.corrcoef(np.roll(p, i), chroma)[0, 1], f"{NOTES[i]} {m}")
              for m, p in (("major", MAJ), ("minor", MIN)) for i in range(12)]
    return round(bpm, 1), max(scores)[1]

if __name__ == "__main__":
    src, dst = sys.argv[1], sys.argv[2]
    bpm, key = analyze(src)
    _, midi, _ = predict(src, onset_threshold=0.5, frame_threshold=0.3,
                         minimum_note_length=60, midi_tempo=bpm)
    midi.write(dst)
    print(f"RESULT|{bpm}|{key}", flush=True)
