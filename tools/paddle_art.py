"""A-Net Arcade -- the pictures for Paddle Battle."""
import numpy as np
from draw import Pic, S, noise
def paddle(h, c):
    p = Pic(16, h); p.put(p.R(2, 7, 12, h - 14) | p.O(8, 8, 6, 7) | p.O(8, h - 8, 6, 7), c); g = 1.25 - np.abs(p.x - 6) / 11; p.mul(g); p.rect(5, 9, 2, h - 18, tuple(min(255, v + 90) for v in c))
    for y in np.arange(12, h - 11, 8): p.rect(10, y, 2.6, 3, tuple(v * .45 for v in c))
    return p.outline(.4)
def ball(): p = Pic(16, 16); p.oval(8, 8, 7, 7, (235, 240, 250)); p.round(.2, .35); p.oval(5.8, 5.6, 1.9, 1.7, (255, 255, 255)); return p
def fireball(): p = Pic(16, 16); p.oval(8, 8, 7.6, 7.6, (240, 80, 30)); p.oval(8, 8, 5.4, 5.4, (255, 170, 40)); p.oval(8, 8, 3, 3, (255, 250, 190)); return p
def ember(): p = Pic(16, 16); n = noise(16, 16, 5, 3, False) * 1.6; r = np.hypot(p.x - 8, p.y - 8); p.put(r + n < 5.4, (220, 70, 30)); p.put(r + n < 3, (255, 180, 60)); return p
def bumper():
    p = Pic(48, 48); p.oval(24, 24, 22, 22, (90, 50, 170)); p.round(.3, .35); r = np.hypot(p.x - 24, p.y - 24); p.put(np.abs(r - 18) < 1.8, (250, 120, 230)); p.oval(24, 24, 12, 12, (250, 214, 90)); p.oval(24, 24, 9.4, 9.4, (235, 90, 60)); p.oval(20.6, 20, 3, 2.4, (255, 210, 180))
    for i in range(8): a = i * np.pi / 4; p.oval(24 + 14.6 * np.cos(a), 24 + 14.6 * np.sin(a), 1.4, 1.4, (255, 250, 210))
    return p.outline(.4)
def gift(k):
    p = Pic(32, 32); c = ((60, 190, 80), (215, 50, 60), (60, 120, 240), (245, 140, 30))[k]; w = (255, 255, 255); p.put(p.R(3, 7, 26, 18) | p.R(7, 3, 18, 26) | p.O(7, 7, 4, 4) | p.O(25, 7, 4, 4) | p.O(7, 25, 4, 4) | p.O(25, 25, 4, 4), c); p.round(.3, .35); p.put(p.R(7, 7, 18, 18), tuple(v * .35 for v in c))
    if k == 0: p.rect(14, 8, 4, 16, w)
    elif k == 1: p.rect(14, 13, 4, 6, w); [p.poly([(12, y0), (20, y0), (16, y1)], w) for y0, y1 in ((8, 11.6), (24, 20.4))]
    elif k == 2: [p.oval(x, y, 2.8, 2.8, w) for x, y in ((16, 11.4), (11.6, 19), (20.4, 19))]
    else: p.poly([(16, 7.4), (21, 14), (21, 20), (16, 24.4), (11, 20), (11, 15), (13.6, 16)], (255, 190, 60)); p.poly([(16, 14), (18.6, 19), (16, 23), (13.4, 19)], (255, 250, 200))
    return p.outline(.5)
SEG = ('abcdef', 'bc', 'abged', 'abgcd', 'fgbc', 'afgcd', 'afgedc', 'abc')
LOD = (['www', 'w.w', 'w.w', 'w.w', 'www'], ['.w.', '.w.', '.w.', '.w.', '.w.'], ['www', '..w', 'www', 'w..', 'www'], ['www', '..w', 'www', '..w', 'www'], ['w.w', 'w.w', 'www', '..w', '..w'], ['www', 'w..', 'www', '..w', 'www'], ['www', 'w..', 'www', 'w.w', 'www'], ['www', '..w', '..w', '..w', '..w'])
def digit(n):
    p = Pic(32, 48); R = dict(a=(5, 3, 22, 5), g=(5, 21.5, 22, 5), d=(5, 40, 22, 5), f=(3, 5, 5, 18), b=(24, 5, 5, 18), e=(3, 25, 5, 18), c=(24, 25, 5, 18))
    for s in SEG[n]: x, y, w, h = R[s]; p.rect(x, y, w, h, (70, 140, 190)); p.rect(x + 1.4, y + 1.4, w - 2.8, h - 2.8, (150, 230, 255))
    return p
def field():
    p = Pic(640, 352, (8, 12, 30)); gx = np.abs((p.x + 16) % 32 - 16); gy = np.abs((p.y + 8) % 32 - 16)
    p.c += (np.clip(1 - gx / 1.4, 0, 1) + np.clip(1 - gy / 1.4, 0, 1))[..., None] * np.array((14, 26, 52)); d = np.hypot((p.x - 320) / 1.5, p.y - 176); p.c += np.clip(1 - d / 230, 0, 1)[..., None] * np.array((26, 22, 70))
    for x0, c in ((0, (0, 90, 120)), (640, (130, 40, 20))): p.c += (np.clip(1 - np.abs(p.x - x0) / 130, 0, 1) ** 2)[..., None] * np.array(c)
    r = np.abs(np.hypot(p.x - 320, p.y - 176) - 74); p.c += (np.exp(-(r / 1.6) ** 2) + .35 * np.exp(-r / 6))[..., None] * np.array((60, 80, 150))
    l = np.abs(p.x - 320); on = (p.y % 24 < 14); p.c += ((np.exp(-(l / 2) ** 2) + .3 * np.exp(-l / 6)) * on)[..., None] * np.array((90, 150, 200))
    e = np.minimum(p.y, 352 - p.y); p.c += (np.exp(-(e / 2.4) ** 2) + .5 * np.exp(-e / 7))[..., None] * np.array((120, 60, 200)); return p
def flat():
    g = [['K'] * 80 for _ in range(44)]
    for y in range(44):
        if y % 3 < 2: g[y][39] = g[y][40] = 'b'
    for x in range(80): g[0][x] = g[43][x] = 'm'
    return [''.join(q) for q in g]
def sprites():
    out = []; add = lambda n, p, lo: out.append((n, p, lo)); size = (40, 64, 96)
    for n, c, a in (('PADA', (40, 190, 220), 'c'), ('PADB', (240, 110, 50), 'o')):
        for i, h in enumerate(size): add(n if i == 0 else None, paddle(h, c), [a + a] * (h // 8))
    add('BALL', ball(), ['WW', 'WW']); add('FIREBALL', fireball(), ['yy', 'yy']); add('EMBER', ember(), ['.r', 'r.'])
    add('BUMPER', bumper(), ['.mmmm.', 'mPPPPm', 'mPyyPm', 'mPyyPm', 'mPPPPm', '.mmmm.'])
    for k, a in enumerate('grBo'): add('GIFT' if k == 0 else None, gift(k), [a * 4, a + 'WW' + a, a + 'WW' + a, a * 4])
    for n in range(8): add('DIGIT' if n == 0 else None, digit(n), [l.replace('w', 'S') + '.' for l in LOD[n]] + ['....'])
    return out
