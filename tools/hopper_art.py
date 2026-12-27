"""A-Net Arcade -- the pictures for Hopper.  One unit is one pixel at 8x16 cells."""
import numpy as np
from draw import Pic, S, noise
G, GD, GL = (70, 190, 60), (34, 120, 44), (170, 236, 96)

def turn(p, d):
    """drawn facing up; d: 0 up, 1 right, 2 down, 3 left"""
    q = Pic(p.w, p.h) if d % 2 == 0 else Pic(p.h, p.w); q.c = np.rot90(p.c, -d).copy(); q.a = np.rot90(p.a, -d).copy(); return q
def frog(leap, col=G, dark=GD, light=GL):
    p = Pic(32, 32)
    for s in (-1, 1):
        X = lambda v: 16 + s * v
        if leap:
            p.line(X(6), 20, X(9), 27, 2.4, dark); p.line(X(9), 27, X(7), 31, 1.6, dark); p.line(X(6), 11, X(10), 4, 1.8, dark); p.oval(X(10), 3.4, 2.6, 1.8, dark)
        else:
            p.oval(X(9), 22, 3.6, 6, dark); p.line(X(10), 26, X(13), 29, 1.7, dark); p.line(X(6), 12, X(11), 9, 1.8, dark); p.line(X(11), 9, X(12), 5.6, 1.5, dark); p.oval(X(12), 29.4, 2.8, 1.6, dark)
    p.oval(16, 18, 8.4, 10.4 if leap else 9.4, col); p.oval(16, 9.6, 7, 5.4, col); p.oval(16, 19, 3, 8, light)
    for s in (-1, 1): p.oval(16 + s * 4, 14 + 4, 1.3, 1.6, dark); p.oval(16 + s * 5, 24, 1.2, 1.5, dark)
    p.round(.3, .4)
    for s in (-1, 1): p.oval(16 + s * 5, 7, 2.9, 2.9, (250, 250, 230)); p.oval(16 + s * 5, 6.2, 1.4, 1.7, (16, 20, 16))
    return p.outline(.45)
def wheels(p, w, xs):
    for x in xs:
        for y in (3, 25): p.rect(x, y, 8, 4, (18, 18, 22))
def car(body, w=48, kind='car'):
    """facing right"""
    p = Pic(w, 32); d = tuple(c * .62 for c in body); glass = (36, 60, 92)
    wheels(p, w, (8, w - 17)); p.put(p.O(9, 16, 7, 11) | p.O(w - 10, 16, 9, 11) | p.R(8, 5, w - 18, 22), body)
    p.round(.34, .4)
    if kind == 'racer':
        p.rect(1, 4, 5, 24, d); p.rect(4, 14.4, w - 8, 3.4, (250, 250, 250)); p.oval(w * .45, 16, 8, 6.4, glass); p.oval(w * .45 + 2, 14, 3, 2, (150, 200, 240))
    else:
        p.rect(14, 7, 20, 18, d); p.rect(16, 8, 14, 16, body, 1.12 * np.ones(p.a.shape)); p.poly([(31, 8), (36, 6.4), (36, 25.6), (31, 24)], glass); p.poly([(15, 8), (11, 7), (11, 25), (15, 24)], glass); p.line(33, 9, 35, 13, .7, (170, 210, 240))
        if kind == 'taxi':
            p.rect(20, 12, 6, 8, (20, 20, 20)); p.rect(21, 13, 4, 6, (255, 246, 190))
            for i in range(6): p.rect(12 + i * 4, 5.4 + 2 * (i % 2), 4, 2, (20, 20, 20)); p.rect(12 + i * 4, 22.6 + 2 * (i % 2), 4, 2, (20, 20, 20))
    for y in (8.4, 23.6): p.oval(w - 3.4, y, 2, 2.4, (255, 250, 200)); p.rect(2, y - 1.6, 1.8, 3.4, (230, 30, 30))
    return p.outline(.4)
def truck():
    p = Pic(80, 32); wheels(p, 80, (6, 18, 44, 64)); p.rect(1, 3, 54, 26, (206, 210, 220)); p.bevel(1, 3, 54, 26, 1.15, .6, 1.4)
    for i in range(6): p.rect(8 + i * 8, 5, 1, 22, (164, 170, 184))
    p.rect(1, 13, 54, 6, (206, 52, 44)); p.rect(55, 12, 4, 8, (40, 40, 46)); p.put(p.R(58, 5, 14, 22) | p.O(72, 16, 7, 11), (36, 96, 190)); p.poly([(68, 7), (73, 8.6), (73, 23.4), (68, 25)], (26, 40, 64)); p.line(70, 9, 72, 13, .7, (170, 210, 240))
    for y in (8.4, 23.6): p.oval(77, y, 1.7, 2.3, (255, 250, 200))
    return p.outline(.4)
def log(w):
    p = Pic(w, 32); n = noise(w, 32, 7, w)[..., :] ; g = 1 - ((p.y - 14) / 15) ** 2 * .5 + .10 * np.sin(p.y * 2.4 + n * 2.4)
    p.put(p.R(7, 4, w - 14, 24) | p.O(8, 16, 7, 12) | p.O(w - 8, 16, 7, 12), (142, 92, 48), g)
    r = np.random.default_rng(w)
    for i in range(w // 32): x, y = 22 + i * 32 + r.integers(0, 8), r.integers(9, 22); p.oval(x, y, 3.4, 2.2, (92, 56, 28)); p.oval(x, y, 1.6, 1, (60, 34, 18))
    for i in range(w // 26): p.oval(18 + i * 26 + r.integers(0, 9), 6.4 + r.random() * 2, 5, 1.8, (84, 146, 52))
    for rx, c in ((6.4, (110, 70, 38)), (5.4, (222, 176, 112)), (3.8, (176, 124, 70)), (2.6, (222, 176, 112)), (1.2, (150, 100, 56))): p.oval(w - 8, 16, rx, rx * 1.75, c)
    return p.outline(.45)
def turtles(n, state):
    """state 0-1 paddling, 2 going down"""
    p = Pic(32 * n, 32); k = .82 if state == 2 else 1
    for i in range(n):
        x = 32 * i + 16; y = 16; a = 2.4 if state == 1 else -1.4
        if state == 2: p.put(np.abs(np.hypot((p.x - x) / 15, (p.y - y) / 14) - .93) < .05, (206, 236, 255))
        for s in (-1, 1): p.oval(x - 7 * k + a, y + s * 10 * k, 4.6 * k, 2.8 * k, (98, 158, 70)); p.oval(x + 7 * k - a, y + s * 10 * k, 4.6 * k, 2.8 * k, (98, 158, 70))
        p.oval(x - 14 * k, y, 4 * k, 3.4 * k, (120, 184, 84)); p.oval(x - 15.4 * k, y - 1.5, .9, .8, (10, 20, 10)); p.oval(x - 15.4 * k, y + 1.5, .9, .8, (10, 20, 10))
        sh = (186, 72, 50) if state != 2 else (96, 82, 104); m = p.O(x, y, 10.6 * k, 9.8 * k); d = np.hypot((p.x - x) / 10.6, (p.y - y) / 9.8); p.put(m, sh, 1.18 - .5 * d ** 2)
        for q in range(6): t = q * np.pi / 3; p.line(x + 4 * k * np.cos(t), y + 4 * k * np.sin(t), x + 10 * k * np.cos(t), y + 9 * k * np.sin(t), .7, tuple(c * .55 for c in sh)); u = t + np.pi / 3; p.line(x + 4 * k * np.cos(t), y + 4 * k * np.sin(t), x + 4 * k * np.cos(u), y + 4 * k * np.sin(u), .7, tuple(c * .55 for c in sh))
    return p if state == 2 else p.outline(.5)
def croc(snap):
    """faces right: its mouth is the last 26 units"""
    p = Pic(96, 32); c = (76, 126, 58); p.poly([(0, 16), (26, 8), (26, 24)], c); p.oval(44, 16, 24, 11, c)
    for x in (30, 56):
        for y in (5, 27): p.oval(x, y, 5, 3, (58, 100, 46))
    if snap: p.poly([(64, 7), (95, 2), (95, 8), (72, 15)], c); p.poly([(64, 25), (95, 30), (95, 24), (72, 17)], c); p.poly([(70, 15), (92, 8), (92, 24), (70, 17)], (190, 60, 70)); [p.poly([(76 + 4 * i, 12.6 - i), (78 + 4 * i, 16 - i), (80 + 4 * i, 11.6 - i)], (250, 250, 240)) for i in range(4)]; [p.poly([(76 + 4 * i, 19.4 + i), (78 + 4 * i, 16 + i), (80 + 4 * i, 20.4 + i)], (250, 250, 240)) for i in range(4)]
    else: p.poly([(62, 7), (94, 11), (94, 21), (62, 25)], c); p.line(70, 16, 94, 16, .6, (30, 50, 24)); [p.oval(74 + 5 * i, 12.4, 1, 1.3, (250, 250, 240)) for i in range(4)]
    p.round(.25, .4)
    for i in range(10): p.oval(10 + 5.6 * i, 16, 2, 2.6, (46, 84, 38))
    for y in (9, 23): p.oval(66, y, 3, 2.6, (250, 220, 60)); p.oval(67, y, 1, 2.2, (10, 10, 10))
    return p.outline(.45)
def snake(f):
    p = Pic(64, 32); x = np.linspace(4, 52, 60); y = 16 + 6 * np.sin(x / 6 + f * np.pi)
    for i in range(60): p.oval(x[i], y[i], 3.4, 3.4 * min(1, .4 + i / 25), (214, 70, 150) if i // 5 % 2 else (250, 214, 90))
    p.oval(55, y[-1], 6.4, 4.8, (214, 70, 150)); p.line(60, y[-1], 63, y[-1], .6, (255, 40, 40)); p.round(.25, .3); p.oval(57, y[-1] - 2.3, 1.2, 1.2, (10, 10, 10)); p.oval(57, y[-1] + 2.3, 1.2, 1.2, (10, 10, 10)); return p.outline(.5)
def fly():
    p = Pic(32, 32)
    for s in (-1, 1): p.oval(16 + s * 6, 13, 6, 4, (214, 232, 250))
    p.oval(16, 17, 4, 6, (50, 44, 70)); p.oval(16, 10, 3.6, 3, (70, 60, 90)); p.oval(14, 9.6, 1.6, 1.6, (240, 50, 50)); p.oval(18, 9.6, 1.6, 1.6, (240, 50, 50)); return p.outline(.6)
def homecroc():
    p = Pic(32, 32); p.oval(16, 20, 10, 12, (76, 126, 58)); p.rect(8, 20, 16, 12, (190, 60, 70)); [p.poly([(8 + 4 * i, 20), (10 + 4 * i, 25), (12 + 4 * i, 20)], (250, 250, 240)) for i in range(4)]
    for x in (11, 21): p.oval(x, 10, 3.6, 3.6, (250, 220, 60)); p.oval(x, 10.6, 1.1, 2.8, (10, 10, 10))
    return p.outline(.5)
def splat():
    p = Pic(32, 32); r = np.random.default_rng(4); p.oval(16, 16, 9, 7, G)
    for i in range(11): a = i * .571; d = 9 + r.random() * 5; p.line(16, 16, 16 + d * np.cos(a), 16 + d * np.sin(a), 1.5, G); p.oval(16 + d * np.cos(a), 16 + d * np.sin(a), 2, 2, G)
    for x in (12, 20): p.line(x - 2, 13, x + 2, 17, .7, (20, 30, 20)); p.line(x + 2, 13, x - 2, 17, .7, (20, 30, 20))
    return p.outline(.5)
def splash(f):
    p = Pic(32, 32); r = 5 + f * 4.4; d = np.hypot(p.x - 16, (p.y - 16) * 1.15)
    p.put(np.abs(d - r) < 1.5 - f * .3, (226, 244, 255)); p.put(np.abs(d - r * .55) < .8, (180, 220, 250))
    for i in range(8): a = i * .785 + .3; p.oval(16 + (r + 1) * np.cos(a), 15 + (r + 1) * np.sin(a) * .85, 1.5, 1.8, (240, 250, 255))
    return p
def field():
    """640 x 352: homes, river, bank, road, start"""
    p = Pic(640, 352, (0, 0, 0)); n = noise(640, 352, 9, 3)
    grass = lambda y, h, s: p.rect(0, y, 640, h, (62, 138, 52), 1 + .13 * noise(640, 352, 3, s) + .10 * n)
    t = (p.y - 32) / 128; w = np.sin(p.y * 1.1 + 3 * noise(640, 352, 22, 8)) * .06 + noise(640, 352, 14, 9) * .10
    p.put(p.R(0, 0, 640, 160), (28, 88, 168), 1 + w)
    r = np.random.default_rng(5)
    for i in range(110): x, y, l = r.integers(0, 630), 36 + r.integers(0, 120), r.integers(6, 20); p.line(x, y, x + l, y, .5, (74, 140, 210))
    hedge = p.R(0, 0, 640, 32)
    for i in range(5): hedge &= ~(p.R(48 + i * 128 - 6, 7, 44, 30))
    p.put(hedge, (42, 116, 44), 1 + .28 * noise(640, 352, 3, 14) + .12 * n)
    for i in range(5):
        x = 48 + i * 128; p.rect(x - 8, 5, 48, 3, (30, 78, 34)); p.rect(x - 8, 5, 3, 27, (30, 78, 34)); p.rect(x + 37, 5, 3, 27, (30, 78, 34)); p.oval(x + 16, 20, 17, 9, (66, 160, 70)); p.poly([(x + 16, 20), (x + 36, 13), (x + 36, 19)], (28, 88, 168)); p.oval(x + 13, 17.4, 9, 3.4, (96, 186, 88))
    grass(160, 32, 21); grass(320, 32, 22)
    for i in range(70): x, y = r.integers(4, 636), 163 + r.integers(0, 26) + (160 if i % 2 else 0); c = ((250, 220, 80), (246, 246, 250), (232, 110, 150))[i % 3]; p.oval(x, y, 1.6, 1.5, c); p.oval(x, y, .6, .6, (250, 180, 40))
    for y in (160, 188, 320): p.rect(0, y, 640, 4, (150, 146, 140), 1 + .1 * noise(640, 352, 4, 40)); p.rect(0, y + 3, 640, 1, (90, 88, 86))
    p.rect(0, 192, 640, 128, (52, 53, 60), 1 + .07 * noise(640, 352, 2, 30) + .05 * n)
    for k, y in enumerate((224, 256, 288)):
        if k == 1: p.rect(0, y - 2.4, 640, 1.6, (232, 190, 60)); p.rect(0, y + .8, 640, 1.6, (232, 190, 60))
        else:
            for i in range(20): p.rect(6 + i * 32, y - 1, 18, 2, (210, 210, 214))
    return p
def flat():
    """the field in plain colors, 80 x 44"""
    r = np.random.default_rng(3); g = [['v'] * 80 for _ in range(44)]
    for y in range(4): g[y] = ['h'] * 80
    for i in range(5):
        for y in range(1, 4):
            for x in range(4): g[y][6 + i * 16 + x] = 'v' if y < 2 else 'e'
        for y in range(1, 4): g[y][5 + i * 16] = g[y][10 + i * 16] = 'E'
    for _ in range(46): x, y = r.integers(0, 76), r.integers(4, 20); g[y][x] = g[y][x + 1] = g[y][x + 2] = 'V'
    for y in (*range(20, 24), *range(40, 44)): g[y] = ['H'] * 80
    for _ in range(16): g[r.choice((21, 22, 41, 42, 43))][r.integers(0, 80)] = r.choice(list('yWp'))
    for y in (20, 23, 40): g[y] = ['t'] * 80
    for y in range(24, 40): g[y] = ['s'] * 80
    for x in range(80):
        if x % 6 < 3: g[27][x] = g[35][x] = 't'
        g[31][x] = 'n'
    return [''.join(q) for q in g]
LO_FROG = ['WggW', 'gLLg', '.gg.', 'g..g']
def sprites():
    out = []; add = lambda n, p, lo=None: out.append((n, p, lo))
    rot = lambda rows, d: [''.join(r) for r in np.rot90(np.array([list(r) for r in rows]), -d)]
    for d in range(4): add('FROG' if d == 0 else None, turn(frog(0), d), rot(LO_FROG, d)); add(None, turn(frog(1), d), rot(LO_FROG, d))
    q = frog(0, (240, 130, 190), (180, 70, 130), (255, 214, 236)); add('FROGLET', q, ['WppW', 'pPPp', '.pp.', 'p..p'])
    add('SPLAT', splat(), ['r..r', '.rr.', '.rr.', 'r..r'])
    for f in range(3): add('SPLASH' if f == 0 else None, splash(f), [['....', '.CC.', '.CC.', '....'], ['.CC.', 'C..C', 'C..C', '.CC.'], ['C..C', '....', '....', 'C..C']][f])
    for i, c in enumerate(((210, 48, 60), (60, 170, 190))): add('CAR' if i == 0 else None, car(c), ['.' + 'krrkrk'[1:] if 0 else 'k.rr.k'.replace('.', 'r'), 'rrrbbY', 'rrrbbY', 'krrrrk'] if i == 0 else ['kccckc'[:6].replace('k', 'c'), 'cccbbY', 'cccbbY', 'kcccck'])
    add('TAXI', car((250, 196, 40), 48, 'taxi').flip(), ['kyyyyk', 'Wbbkyy', 'Wbbkyy', 'kyyyyk'])
    add('RACER', car((236, 236, 242), 48, 'racer') if 0 else car((244, 110, 30), 48, 'racer'), ['k.oook', 'kWWbWW', 'kWWbWW', 'k.oook'])
    add('TRUCK', truck().flip(), ['kWWkWWWWWk'[:10].replace('k', 'B', 1), 'BbBkWWWWWW', 'BbBkRRRRRR', 'BWWkWWWWWk'])
    for w in (96, 160): n = w // 8; add('LOG' if w == 96 else None, log(w), ['.' + 'n' * (n - 2) + '.', 'nNnnNnnnNnnNnnnnNnnN'[:n - 2] + 'TT', 'n' * (n - 2) + 'TT', '.' + 'd' * (n - 2) + '.'])
    for n in (2, 3):
        for s in range(3): add('TURTLES' if n == 2 and s == 0 else None, turtles(n, s), [''.join(['.gg.', '.gg.', '....'][s] for _ in range(n)), ''.join(['gaag', 'gaag', '.uu.'][s] for _ in range(n)), ''.join(['gaag', 'gaag', '.uu.'][s] for _ in range(n)), ''.join(['.gg.', 'g..g', '....'][s] for _ in range(n))])
    for s in (0, 1): add('CROC' if s == 0 else None, croc(s), ['..eeeeeeY...', 'eeeEeEeEeeee', 'eeeeeeeeeWWW', '..ee..eeY...'] if s == 0 else ['..eeeeeeYeee', 'eeeEeEeEeRRR', 'eeeeeeeeeRRR', '..ee..eeYeee'])
    for d in range(2):
        for f in (0, 1): q = snake(f); L = ['........', '.pp..ppp', 'p..pp..Y', '........'] if f == 0 else ['........', 'p.pp..pp', '.p..pp.Y', '........']; add('SNAKE' if d + f == 0 else None, q.flip() if d else q, [r[::-1] for r in L] if d else L)
    add('FLY', fly(), ['....', 'W..W', '.kk.', '.rr.']); add('HOMECROC', homecroc(), ['Y..Y', 'eeee', 'WRRW', 'eRRe'])
    q = frog(0); q.oval(16, 13, 3.4, 1.8, (200, 60, 80)); add('HOMEFROG', q, LO_FROG)
    return out
