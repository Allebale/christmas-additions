# the hockey match's music: a rink organ tune, bass, drums, sleigh bells, glockenspiel (original; 150 BPM, 32 bars, loops)
import numpy as np, subprocess
SR = 32000; BPM = 150; E8 = 60 / BPM / 2  # an eighth
NOTE = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'E': 4, 'F': 5, 'F#': 6, 'G': 7, 'G#': 8, 'A': 9, 'A#': 10, 'B': 11}
def hz(n):
    name, octv = n[:-1], int(n[-1]); return 440 * 2 ** ((NOTE[name] + 12 * (octv + 1) - 69) / 12)
A = ["G4 C5 E5 G5 - E5 C5 E5", "A5 - G5 E5 C5 - A4 C5", "F5 - A5 F5 C5 - A4 C5", "D5 E5 F5 G5 - - . .",
     "G4 C5 E5 G5 - E5 C5 E5", "A5 - C6 A5 G5 - E5 G5", "F5 E5 D5 F5 B4 D5 G5 F5", "E5 - C5 - C6 - . ."]
B = ["A5 A5 . A5 C6 - A5 F5", "G5 G5 . G5 E5 - C5 E5", "D5 D5 . D5 G5 - F5 D5", "E5 - A5 - C6 - B5 A5",
     "A5 A5 . A5 C6 - A5 F5", "G5 E5 G5 C6 - G5 E5 C5", "F#5 - A5 - C6 - A5 F#5", "G5 - - - F5 D5 B4 G4"]
CA = [['C'], ['A'], ['F'], ['G'], ['C'], ['A'], ['D', 'G'], ['C']]
CB = [['F'], ['C'], ['G'], ['A'], ['F'], ['C'], ['D'], ['G']]
QUAL = {('A', 'A'): 'm', ('D', 'A'): 'm'}
mel = A + B + A + B; chords = CA + CB + CA + CB
bars = len(mel); N = int(bars * 8 * E8 * SR) + SR
L = np.zeros(N); R = np.zeros(N)
t_all = np.arange(N) / SR
def add(sig, at, pan=0.0, g=1.0):
    i = int(at * SR); j = min(N, i + len(sig)); s = sig[:j - i] * g
    L[i:j] += s * (1 - pan) ; R[i:j] += s * (1 + pan)
def env(n, a, r):
    e = np.ones(n); a = max(1, int(a * SR)); r = max(1, int(r * SR))
    e[:a] = np.linspace(0, 1, a); e[-r:] *= np.linspace(1, 0, r); return e
def organ(f, dur):
    n = int(dur * SR); t = np.arange(n) / SR
    x = sum(a * np.sin(2 * np.pi * f * h * t) for h, a in [(1, 1), (2, .7), (3, .45), (4, .3), (6, .15), (8, .12)])
    x *= 1 + 0.18 * np.sin(2 * np.pi * 6.3 * t)  # the Leslie's swirl
    return x * env(n, 0.006, 0.03)
def glock(f, dur):
    n = int(min(dur, 0.8) * SR); t = np.arange(n) / SR
    return (np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * f * 2.76 * t)) * np.exp(-t * 6) * env(n, 0.002, 0.02)
def bass(f, dur):
    n = int(dur * SR); t = np.arange(n) / SR
    saw = 2 * ((f * t) % 1) - 1; x = np.zeros(n); y = 0
    a = 0.06
    for k in range(n): y += (saw[k] - y) * a; x[k] = y
    return x * env(n, 0.004, 0.03) * (0.6 + 0.4 * np.exp(-t * 8))
rng = np.random.default_rng(3)
def kick():
    n = int(0.25 * SR); t = np.arange(n) / SR
    return np.sin(2 * np.pi * (50 + 90 * np.exp(-t * 30)) * t) * np.exp(-t * 12)
def snare():
    n = int(0.2 * SR); t = np.arange(n) / SR
    nz = rng.standard_normal(n); nz = np.diff(np.concatenate([[0], nz]))
    return (0.6 * nz * np.exp(-t * 18) + 0.5 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 25))
def hat(open_=False):
    n = int((0.12 if open_ else 0.04) * SR); t = np.arange(n) / SR
    nz = np.diff(np.concatenate([[0], rng.standard_normal(n)])); nz = np.diff(np.concatenate([[0], nz]))
    return nz * np.exp(-t * (20 if open_ else 80)) * 0.25
def bells():
    n = int(0.18 * SR); t = np.arange(n) / SR
    x = sum(np.sin(2 * np.pi * f * t + rng.random() * 6) for f in (5200, 6100, 7350, 8400)) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * 38 * t)))
    return x * np.exp(-t * 14) * 0.12
def clap():
    n = int(0.15 * SR); t = np.arange(n) / SR
    nz = np.diff(np.concatenate([[0], rng.standard_normal(n)]))
    e = np.exp(-t * 30) + 0.6 * np.exp(-np.maximum(0, t - 0.012) * 30) * (t > 0.012) + 0.4 * np.exp(-np.maximum(0, t - 0.024) * 30) * (t > 0.024)
    return nz * e * 0.35
K, S_, C_ = kick(), snare(), clap()
for b in range(bars):
    t0 = b * 8 * E8
    # the melody: organ, and the glockenspiel an octave up in the second section
    toks = mel[b].split(); k = 0
    while k < 8:
        tk = toks[k]; d = 1
        while k + d < 8 and toks[k + d] == '-': d += 1
        if tk not in '.-':
            f = hz(tk); add(organ(f, d * E8 * 0.95), t0 + k * E8, -0.15, 0.16); add(organ(f / 2, d * E8 * 0.95), t0 + k * E8, -0.15, 0.06)
            if (b // 8) % 2 == 1: add(glock(f * 2, d * E8), t0 + k * E8, 0.3, 0.12)
        k += d
    # organ chords on the off-beats (the stabs), and the bass
    ch = chords[b]
    for half, root in enumerate(ch if len(ch) == 2 else ch * 2):
        r = hz(root + '3'); third = 3 if root in ('A', 'D') and not (root == 'D' and b % 16 == 14) else 4
        notes = [r, r * 2 ** (third / 12), r * 2 ** (7 / 12)]
        if root == 'G' and b % 8 == 7: notes.append(r * 2 ** (10 / 12))
        for beat in (1, 3):
            at = t0 + (half * 4 + beat) * E8
            for f in notes: add(organ(f * 2, E8 * 0.7), at, 0.2, 0.05)
        for e, mul in enumerate([1, 1, 1.5, 1, 2, 1, 1.5, 1]):
            if e // 4 == half: pass
        pat = [1, 1, 1.5, 2] if half == 0 else [1, 1.5, 2, 1.5]
        for e in range(4):
            add(bass(hz(root + '2') * pat[e], E8 * 0.9), t0 + (half * 4 + e) * E8, 0, 0.3)
    # the drums: kick on 1 and 3 (and the and of 3), snare and claps on 2 and 4, hats on the eighths, a fill every 4 bars
    for e in range(8):
        at = t0 + e * E8
        if e in (0, 4, 5): add(K, at, 0, 0.55)
        if e in (2, 6): add(S_, at, 0.05, 0.35); add(C_, at, -0.1, 0.6)
        add(hat(e % 2 == 1 and e == 7), at, 0.25, 1.0 if e % 2 else 0.7)
        add(bells(), at, -0.3, 1.0 if e % 2 == 0 else 0.55)
    if b % 4 == 3:
        for q in range(4): add(S_, t0 + 6 * E8 + q * E8 / 2, 0.05, 0.25 + 0.05 * q)
L_, R_ = L[:int(bars * 8 * E8 * SR)], R[:int(bars * 8 * E8 * SR)]
# the tails past the end round to the start, so it loops without a seam
tail = int(bars * 8 * E8 * SR); L_[:N - tail] += L[tail:]; R_[:N - tail] += R[tail:]
m = max(np.abs(L_).max(), np.abs(R_).max()); st = np.stack([L_, R_], 1) / m * 0.89
st.astype('<f4').tofile('/tmp/hkm/hockey.f32')
subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '/tmp/hkm/hockey.f32', '-c:a', 'libvorbis', '-q:a', '5', '/tmp/hkm/hockey.ogg'], check=True)
subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-i', '/tmp/hkm/hockey.ogg', '-t', '30', '-c:a', 'libmp3lame', '-q:a', '3', '/tmp/hkm/hockey-preview.mp3'], check=True)
print('seconds', len(L_) / SR)
