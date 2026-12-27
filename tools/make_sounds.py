#!/usr/bin/env python3
"""A-Net Arcade sound effects: writes src/sound_data.c and src/sound_ids.h.
Every sound is built here from noise, ringing modes and moving
filters -- no recordings.  Needs numpy, and ffmpeg to pack them.

  python3 tools/make_sounds.py [--wav DIR]     (--wav: also save them, to listen)

They are 32 kHz mono IMA ADPCM .wav files, which every libsndfile reads.
SyncTERM keeps them in its cache, so each is sent once per BBS."""
import sys, subprocess, hashlib, pathlib, tempfile
import numpy as np
SR = 32000; ROOT = pathlib.Path(__file__).resolve().parent.parent
rng = np.random.RandomState(1)
def T(d): return np.arange(int(d * SR)) / SR
def noise(d): return rng.randn(int(d * SR))
def curve(d, *pts):
    """straight lines through (second, value)"""
    return np.interp(T(d), [p[0] for p in pts], [p[1] for p in pts])
def decay(d, t, a=.002): x = T(d); return np.minimum(1, x / a) * np.exp(-x / t)
def shape(x, gain):
    """filter that changes with time: gain(freqs, seconds) -> amplitude"""
    n, h = 1024, 256; w = np.hanning(n + 1)[:n]; p = np.concatenate([np.zeros(n), x, np.zeros(2 * n)]); out = np.zeros(len(p)); f = np.fft.rfftfreq(n, 1 / SR)
    for i in range(0, len(p) - n, h): out[i:i + n] += np.fft.irfft(np.fft.rfft(p[i:i + n] * w) * gain(f, max(0, (i - n / 2) / SR)), n) * w
    return out[n:n + len(x)] / 1.5
def band(x, c, octs=.6):
    """keep around c Hz (a number, or (second, Hz) points)"""
    c = [(0, c), (9, c)] if np.isscalar(c) else c; a, b = [p[0] for p in c], np.log2([p[1] for p in c]); return shape(x, lambda f, t: np.exp(-((np.log2(np.maximum(f, 10)) - np.interp(t, a, b)) / octs) ** 2))
def low(x, c): return shape(x, lambda f, t: 1 / (1 + (f / c) ** 4))
def high(x, c): return shape(x, lambda f, t: 1 - 1 / (1 + (f / c) ** 4))
def ring(d, modes, a=.0008):
    """struck metal, wood, glass: (Hz, seconds to die, loudness)"""
    x = T(d); return sum(g * np.sin(2 * np.pi * f * x + i) * np.exp(-x / t) for i, (f, t, g) in enumerate(modes)) * np.minimum(1, x / a)
def thump(d, f0, f1, t): x = T(d); f = f1 + (f0 - f1) * np.exp(-x / .025); return np.sin(2 * np.pi * np.cumsum(f) / SR) * decay(d, t)
def mix(d, *parts):
    """(second, loudness, sound)"""
    o = np.zeros(int(d * SR))
    for at, g, s in parts: i = int(at * SR); n = min(len(s), len(o) - i); o[i:i + n] += s[:n] * g
    return o
def n1(x): return x / (np.abs(x).max() + 1e-9)
def drive(x, k): return np.tanh(n1(x) * k) / np.tanh(k)
def room(x, t=.25, wet=.2, bright=4000):
    n = int(t * 3 * SR); ir = low(noise(t * 3) * np.exp(-np.arange(n) / SR / t), bright); ir[:int(.008 * SR)] = 0; ir /= np.sqrt((ir ** 2).sum()); m = len(x) + n; f = np.fft.rfft(x, 2 ** int(np.ceil(np.log2(m)))) * np.fft.rfft(ir, 2 ** int(np.ceil(np.log2(m)))); return x + np.fft.irfft(f)[:len(x)] * wet
def sweep(d, *pts): return 2 * np.pi * np.cumsum(curve(d, *pts)) / SR
def saw(ph): return 2 * ((ph / (2 * np.pi)) % 1) - 1
def steel(d, f, t): return ring(d, [(f * r, t * q, g) for r, q, g in ((1, 1, .6), (1.483, .8, .9), (2.09, .75, .8), (2.756, .6, .9), (3.41, .5, .6), (4.27, .42, .6), (5.404, .3, .5), (6.61, .25, .35), (7.9, .18, .3))])

# ---- the sounds ----
def tone(d, f, t, a=.004): return ring(d, [(f, t, 1), (f * 2, t * .6, .4), (f * 3, t * .4, .22), (f * 1.004, t, .5)], a)
def notes(d, *n): return mix(d, *[(t, g, tone(min(d - t, .9), f, .18)) for t, g, f in n])
def square(d, *pts): ph = sweep(d, *pts); return sum(np.sin(k * ph) / k for k in (1, 3, 5, 7, 9))
def beep(d, *pts): return square(d, *pts) * curve(d, (0, 0), (.004, 1), (d * .7, .8), (d, 0))
def tune(d, step, *n): return room(mix(d, *[(i * step, .8, beep(step * 1.5, (0, f), (1, f))) for i, f in enumerate(n) if f], *[(i * step, .5, tone(.6, f, .16)) for i, f in enumerate(n) if f]), .25, .22)
def hop(v): return beep(.11, (0, 330 + 40 * v), (.06, 760 + 60 * v), (.11, 620)) + .4 * thump(.11, 180, 90, .03)
def squash(): return drive(mix(.7, (0, 1.2, thump(.6, 170, 40, .1)), (0, .9, n1(band(noise(.4), [(0, 1500), (.4, 300)], .8) * decay(.4, .08))), (.1, .5, beep(.5, (0, 420), (.5, 70)))), 1.5)
def splash(): d = .9; return room(mix(d, (0, .5, thump(d, 130, 55, .06)), (0, 1., n1(band(noise(d), [(0, 1300), (.12, 2400), (.9, 800)], 1.1) * curve(d, (0, 0), (.02, 1), (.2, .45), (.9, 0)))), (.2, .4, beep(.4, (0, 300), (.4, 90)))), .3, .2)
def home(): return tune(1., .085, 523, 659, 784, 1047, 784, 1047)
def level(): return tune(2.6, .12, 523, 523, 659, 784, 0, 659, 784, 1047, 0, 784, 1047, 1319, 1568)
def bonus(): return tune(.8, .055, 988, 1319, 1568, 1976, 2637)
def life(): return tune(1.2, .09, 659, 784, 1319, 1047, 1175, 1568)
def hurry(): return mix(.8, *[(i * .2, 1, beep(.13, (0, 880 if i % 2 else 1175), (1, 880 if i % 2 else 1175))) for i in range(4)])
def over(): return tune(2.4, .22, 523, 494, 466, 440, 392, 330, 262)
def coin(): return room(mix(.9, (0, .7, steel(.5, 2300, .09)), (.07, .6, steel(.5, 2700, .07)), (.16, .8, beep(.08, (0, 988), (1, 988))), (.24, .9, beep(.4, (0, 1319), (1, 1319)))), .2, .15)
def select(): return ring(.1, [(980, .014, 1), (1570, .01, .6)]) + .25 * n1(high(noise(.1), 1500)) * decay(.1, .004)
def friend(): return tune(.7, .07, 784, 988, 784, 1175)
def shot(v): return beep(.13, (0, 1500 + 90 * v), (.13, 380)) + .3 * n1(high(noise(.13), 4000)) * decay(.13, .012)
def pop(v): return drive(mix(.5, (0, 1., thump(.5, 210 - 24 * v, 55, .07)), (0, 1., n1(band(noise(.5), [(0, 2200 - 200 * v), (.4, 260)], .9) * decay(.5, .1))), (0, .4, beep(.2, (0, 700), (.2, 120)))), 1.6)
def dent(): return mix(.3, (0, 1, steel(.3, 900, .06)), (0, .5, thump(.2, 260, 120, .03)))
def dive(v): d = .75; return beep(d, (0, 1250 - 120 * v), (d, 260)) * (1 + .5 * np.sin(2 * np.pi * 22 * T(d)))
def catch(): return tune(.7, .06, 659, 880, 1109, 1319, 1760)
def crash(): return drive(room(mix(1.7, (0, 1.3, thump(1.2, 150, 32, .3)), (0, 1., n1(low(noise(1.4), 1800) * decay(1.4, .16))), (.05, .9, n1(low(noise(1.4), 320) * decay(1.4, .4))), (0, .5, beep(1.1, (0, 900), (1.1, 60)))), .4, .3, 2600), 2)
def ready(): return tune(1.5, .13, 440, 587, 659, 880, 0, 659, 880)
def knock(v): return mix(.16, (0, 1, ring(.16, [(520 + 60 * v, .03, 1), (1240 + 90 * v, .014, .5), (260, .03, .6)])), (0, .3, n1(high(noise(.03), 2000)) * decay(.03, .004)))
def tick(): return ring(.09, [(880, .016, 1), (1760, .008, .3)])
def boing(): return mix(.4, (0, 1, beep(.3, (0, 300), (.05, 620), (.12, 420), (.2, 560), (.3, 480)) * decay(.3, .1)), (0, .5, steel(.4, 700, .07)))
def burn(): return drive(mix(.6, (0, 1., n1(band(noise(.6), [(0, 500), (.15, 2400), (.6, 700)], .9)) * curve(.6, (0, 0), (.04, 1), (.6, 0))), (0, .7, thump(.4, 190, 60, .08))), 1.4)
def miss(): return tune(.7, .1, 392, 330, 262)
def squawk(v): return room(mix(.6, *[(i * .2, 1, saw(sweep(.17, (0, 700 + 80 * v), (.05, 1150), (.17, 620))) * curve(.17, (0, 0), (.02, 1), (.17, 0))) for i in range(2)]), .2, .2, 3000)
def bubble(v): return mix(.4, *[(i * .08, .9, ring(.12, [(420 + 90 * i + 50 * v, .025, 1), (900 + 160 * i, .012, .4)])) for i in range(4)])
def pack_(): return mix(.2, (0, 1, thump(.2, 200, 110, .03)), (0, .5, n1(band(noise(.1), 900, .8)) * decay(.1, .02)), (.05, .5, beep(.1, (0, 660), (.1, 880))))
def clank(v): return mix(.4, (0, 1, steel(.4, 620 + 50 * v, .07)), (0, .5, thump(.12, 300, 150, .02)))
def munch(v): return beep(.07, (0, 420 + 120 * v), (.035, 780 + 120 * v), (.07, 360 + 120 * v)) + .3 * n1(band(noise(.07), 1200, .7)) * decay(.07, .015)
def gulp(): return mix(.6, (0, 1, beep(.2, (0, 300), (.2, 1200))), (.18, 1, thump(.3, 300, 80, .06)), (.26, .5, tone(.3, 1319, .08)))
def power(): return mix(.8, *[(i * .1, .9, beep(.12, (0, 330 + 110 * i), (.12, 520 + 130 * i))) for i in range(5)])
two_ = lambda f: [lambda: f(0), lambda: f(1)]
three = lambda f: [lambda: f(0), lambda: f(1), lambda: f(2)]
# id: (loudness, [the versions of it])
S = {'HOP': (-25, three(hop)), 'SQUASH': (-16, [squash]), 'SPLASH': (-18, [splash]), 'HOME': (-19, [home]), 'LEVEL': (-17, [level]), 'BONUS': (-20, [bonus]), 'LIFE': (-18, [life]),
     'HURRY': (-20, [hurry]), 'OVER': (-17, [over]), 'COIN': (-19, [coin]), 'SELECT': (-27, [select]), 'FRIEND': (-21, [friend]),
     'SHOT': (-28, two_(shot)), 'POP': (-20, [lambda: pop(0), lambda: pop(1), lambda: pop(2)]), 'DENT': (-23, [dent]), 'DIVE': (-28, two_(dive)), 'CATCH': (-20, [catch]), 'CRASH': (-13, [crash]), 'READY': (-20, [ready]),
     'KNOCK': (-20, three(knock)), 'TICK': (-27, [tick]), 'BOING': (-21, [boing]), 'BURN': (-18, [burn]), 'MISS': (-20, [miss]),
     'SQUAWK': (-22, two_(squawk)), 'BUBBLE': (-24, two_(bubble)), 'PACK': (-23, [pack_]), 'CLANK': (-22, three(clank)),
     'MUNCH': (-27, two_(munch)), 'GULP': (-19, [gulp]), 'POWER': (-20, [power])}
def finish(x, db):
    """trim the silence, set how loud the loudest quarter second is, and round off the peaks"""
    x = x - x.mean(); k = np.nonzero(np.abs(x) > np.abs(x).max() * .003)[0]; x = x[max(0, k[0] - 16):k[-1] + 1].copy(); n = min(len(x), 320); x[-n:] *= np.linspace(1, 0, n); w = SR // 4; p = np.convolve(high(x, 60) ** 2, np.ones(w) / w); x = x * 10 ** (db / 20) / np.sqrt(p.max()); a = np.abs(x); return np.where(a > .6, np.sign(x) * (.6 + .36 * np.tanh((a - .6) / .36)), x)
def pack(x):
    with tempfile.TemporaryDirectory() as t:
        p = subprocess.run(['ffmpeg', '-v', 'error', '-f', 's16le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'adpcm_ima_wav', '-block_size', '512', '-bitexact', '-map_metadata', '-1', '-y', t + '/a.wav'], input=(np.clip(x, -1, 1) * 32767).astype('<i2').tobytes(), check=True); return open(t + '/a.wav', 'rb').read()
def main():
    out = ['/* A-Net Arcade -- the sound effects.  Generated by tools/make_sounds.py: do not edit. */', '#include "sound_ids.h"', '']; tab = []; first = []; total = 0
    for name, (db, vs) in S.items():
        first.append((len(tab), len(vs)))
        for i, f in enumerate(vs):
            rng.seed(sum(name.encode()) * 7 + i); x = finish(f(), db); z = pack(x); total += len(z); ident = '%s%d' % (name.lower(), i)
            if '--wav' in sys.argv: d = pathlib.Path(sys.argv[sys.argv.index('--wav') + 1]); d.mkdir(parents=True, exist_ok=True); (d / (ident + '.wav')).write_bytes(z)
            sp = np.abs(np.fft.rfft(x)) ** 2; fr = np.fft.rfftfreq(len(x), 1 / SR); print('%-9s %.2fs peak %.2f center %5d Hz %6d bytes' % (ident, len(x) / SR, np.abs(x).max(), (sp * fr).sum() / sp.sum(), len(z)))
            out.append('static const unsigned char %s[] = {' % ident); out += [','.join(map(str, z[j:j + 32])) + ',' for j in range(0, len(z), 32)]; out.append('};'); tab.append('    { "anetarcade-%s-%s.wav", %s, %d },' % (ident, hashlib.sha256(z).hexdigest()[:8], ident, len(z)))
    out += ['const SoundFile g_sound_files[SOUND_FILES] = {'] + tab + ['};', '/* first file, how many versions */', 'const unsigned char g_sound_of[SFX_COUNT][2] = { %s };' % ', '.join('{ %d, %d }' % f for f in first), '']; (ROOT / 'src/sound_data.c').write_text('\n'.join(out))
    (ROOT / 'src/sound_ids.h').write_text('\n'.join(['/* A-Net Arcade -- the sound effects.  Generated by tools/make_sounds.py: do not edit. */', '#ifndef AC_SOUND_IDS_H', '#define AC_SOUND_IDS_H', 'enum {'] + ['    SFX_%s,' % n for n in S] + ['    SFX_COUNT', '};', '#define SOUND_FILES %d' % len(tab), 'typedef struct { const char *file; const unsigned char *data; unsigned size; } SoundFile;', 'extern const SoundFile g_sound_files[SOUND_FILES];', 'extern const unsigned char g_sound_of[SFX_COUNT][2];', '#endif', '']))
    print('%d sounds, %d files, %d KB' % (len(S), len(tab), total // 1024))
if __name__ == '__main__': main()
