"""A-Net Arcade -- the pictures for Manhole."""
import numpy as np
from draw import Pic, S, noise
SK, SK2, SK3 = (238, 188, 142), (196, 134, 92), (130, 84, 56)
HX = ((170, 410), (230, 470)); LY = (112, 280)
def legs(p, f, c, shoe=(40, 30, 30), top=33, skin=None):
    a, b = ((10, 21) if f == 0 else (14, 18)); [p.line(16, top, x, 44.6, 2.2, skin or c) for x in (a, b)]; [p.oval(x + 1.4, 46.2, 3.6, 1.7, shoe) for x in (a, b)]
def body(p, c, w=6): p.put(p.R(16 - w, 19, 2 * w, 16) | p.O(16, 20, w + .6, 4), c); p.round(.22, .3)
def head(p, s, y=12, x=16.6): p.oval(x, y, 5.4, 5.8, s); p.oval(x + 2.8, y - .4, .8, 1.2, (30, 20, 20)); p.line(x + 2.6, y + 3.2, x + 4.4, y + 2.9, .5, (150, 60, 50))
def arms(p, f, c, s): d = 5 if f == 0 else -3; p.line(16, 21, 16 + d, 27, 1.9, c); p.line(16 + d, 27, 18 + d * 1.5, 32, 1.6, s)
def man(f): p = Pic(32, 48); c = (70, 84, 120); legs(p, f, (50, 60, 90)); body(p, c); p.poly([(18, 19), (22.4, 19), (21.6, 27)], (245, 245, 245)); p.line(20.6, 20, 21, 26, .8, (210, 50, 50)); arms(p, f, (56, 68, 100), SK); head(p, SK); p.put(p.O(16, 8, 5.8, 3.8) & (p.y < 9), (60, 50, 50)); p.oval(16.6, 8.6, 8.4, 1.4, (60, 50, 50)); p.rect(12, 6.6, 9.6, 1.4, (150, 60, 50)); p.rect(7 - f * 2, 32, 8, 6, (140, 90, 50)); return p.outline(.45)
def lady(f): p = Pic(32, 48); legs(p, f, SK2, (200, 40, 80), 33); p.poly([(12, 19), (20, 19), (25, 38), (7, 38)], (220, 70, 130)); p.round(.22, .3); arms(p, f, (220, 70, 130), SK2); p.oval(12.6, 13, 5.4, 8, (90, 46, 24)); head(p, SK2); p.put(p.O(16, 9, 6.4, 5) & (p.y < 10), (90, 46, 24)); p.rect(7, 28, 6, 5, (250, 210, 80)); return p.outline(.45)
def kid(f): p = Pic(32, 48); p.line(15, 32, 10, 40, 2, (70, 110, 60)); p.line(17, 32, 22, 40, 2, (70, 110, 60)); p.rect(4, 42, 24, 2, (230, 90, 50)); [p.oval(x, 45.4, 2.2, 2, (240, 240, 230) if f else (190, 190, 180)) for x in (9, 23)]; [p.oval(x, 41, 3, 1.4, (240, 240, 245)) for x in (10, 22)]; body(p, (250, 190, 40), 5); p.line(13, 22, 5, 24 - f * 3, 1.8, SK); p.line(19, 22, 27, 25 + f * 2, 1.8, SK); head(p, SK, 13); p.put(p.O(16, 10, 6, 5) & (p.y < 11), (60, 130, 220)); p.oval(10 if f else 11, 10, 4, 1.4, (60, 130, 220)); return p.outline(.45)
def granny(f): p = Pic(32, 48); legs(p, f, (150, 120, 110), (70, 50, 60), 36); p.poly([(11, 21), (19, 21), (22, 41), (9, 41)], (140, 110, 190)); p.round(.22, .3); p.line(16, 25, 24, 29, 1.8, (140, 110, 190)); p.line(25, 27, 26 + f, 46, .9, (120, 76, 40)); head(p, SK, 15, 18); p.put(p.O(16.6, 11.4, 6, 4.4) & (p.y < 13), (226, 226, 236)); p.oval(11.4, 11, 3.2, 3.2, (226, 226, 236)); p.put(np.abs(np.hypot(p.x - 21, p.y - 14.6) - 1.8) < .5, (60, 60, 70)); return p.outline(.45)
def thief(f): p = Pic(32, 48); legs(p, f, (36, 36, 46)); body(p, (240, 240, 240)); [p.rect(9.6, y, 12.8, 2, (30, 30, 40)) for y in (20, 24, 28, 32)]; p.cut(p.x < 0); p.oval(8, 25, 7, 8, (190, 150, 90)); p.line(9, 17, 11, 19, 1.4, (150, 110, 60)); p.poly([(5.4, 23), (10.6, 23), (8, 29)], (120, 84, 44)); arms(p, f, (240, 240, 240), SK); head(p, SK); p.rect(12, 9.8, 10.4, 3.4, (20, 20, 26)); p.oval(19.4, 11.4, 1.1, 1.1, (255, 255, 255)); p.put(p.O(16, 8, 5.8, 4) & (p.y < 9), (30, 30, 40)); return p.outline(.45)
def fixer(f): p = Pic(32, 48); legs(p, f, (50, 100, 200)); body(p, (240, 130, 40)); p.rect(12, 23, 8, 11, (50, 100, 200)); arms(p, f, (240, 130, 40), SK3); head(p, SK3); p.put(p.O(16.4, 9.4, 6.4, 5) & (p.y < 10), (250, 214, 40)); p.rect(10, 9, 14, 1.4, (250, 214, 40)); p.rect(20 + f * 2, 32, 9, 6, (210, 50, 50)); p.rect(22.6 + f * 2, 30.4, 4, 1.6, (90, 90, 100)); return p.outline(.45)
def mayor(f): p = Pic(32, 48); legs(p, f, (40, 40, 54)); body(p, (46, 46, 62), 7); p.line(11, 19, 22, 34, 1.7, (250, 200, 50)); p.oval(21, 33, 2.4, 2.4, (255, 226, 110)); arms(p, f, (46, 46, 62), SK); head(p, SK); p.oval(20, 15, 3, 1.2, (230, 230, 236)); p.rect(11.4, 1, 10, 7.6, (30, 30, 42)); p.rect(11.4, 5.4, 10, 1.6, (250, 200, 50)); p.oval(16.4, 8.6, 8.6, 1.5, (30, 30, 42)); return p.outline(.45)
def worker(k):
    """k 0: holds it up; 1: on the way"""
    p = Pic(32, 48); O, Y = (250, 140, 30), (250, 214, 40); p.line(13, 34, 11, 45, 2.4, (60, 80, 130)); p.line(19, 34, 21, 45, 2.4, (60, 80, 130)); [p.oval(x, 46, 4, 1.9, (230, 200, 60)) for x in (10.6, 21.4)]; body(p, O, 6.4); p.rect(9.6, 24, 12.8, 2, (240, 250, 190)); p.rect(9.6, 29, 12.8, 2, (240, 250, 190))
    if k == 0: [(p.line(16 + s * 6, 21, 16 + s * 10, 12, 2, O), p.line(16 + s * 10, 12, 16 + s * 8, 2, 1.8, SK)) for s in (-1, 1)]
    else: p.line(10, 22, 4, 28, 2, O); p.line(22, 22, 28, 16, 2, O); p.line(28, 16, 29, 9, 1.8, SK)
    p.oval(16, 14, 5.4, 5.6, SK); [p.oval(16 + s * 2, 14, .8, 1.2, (30, 20, 20)) for s in (-1, 1)]; p.line(14, 17.4, 18, 17.4, .5, (140, 60, 50)); p.put(p.O(16, 11, 7, 6) & (p.y < 11.4), Y); p.rect(8.4, 10.4, 15.2, 1.5, Y); p.rect(15, 5, 2, 5, (255, 240, 150)); return p.outline(.45)
def cover(): p = Pic(48, 8); p.rect(0, 1, 48, 6, (150, 156, 170)); p.bevel(0, 1, 48, 6, 1.35, .6, 1.2); [p.rect(5 + i * 8, 3, 4, 2, (96, 100, 114)) for i in range(5)]; return p.outline(.4)
def planks(): p = Pic(48, 8); [p.rect(i * 16, 1, 15.4, 6, (200, 150, 84) if i % 2 else (184, 132, 70)) for i in range(3)]; p.bevel(0, 1, 48, 6, 1.2, .7, 1); [p.oval(x, 4, .8, .8, (90, 60, 40)) for x in (3, 13, 19, 29, 35, 45)]; return p.outline(.4)
def field():
    p = Pic(640, 352, (0, 0, 0)); t = (p.y / 112)[..., None]; r = np.random.default_rng(6); p.c[:] = np.array((120, 180, 236)) * (1 - t) + np.array((230, 226, 220)) * t; n = noise(640, 352, 30, 2); sm = noise(640, 352, 9, 8)
    [p.oval(x, y, w, 6, (250, 250, 252)) for x, y, w in ((90, 18, 34), (112, 13, 20), (430, 24, 40), (408, 19, 20))]
    x = -8
    while x < 640:                                           # the far row, then the near one
        w, h = r.integers(34, 60), r.integers(50, 92); p.rect(x, 112 - h, w, h, (150, 166, 196)); [p.rect(x + 6 + i * 9, 112 - h + 8 + j * 12, 4, 6, (176, 192, 218)) for i in range(int((w - 8) / 9)) for j in range(int(h / 12))]; x += w + 2
    x = 6; C = ((176, 84, 70), (206, 172, 120), (112, 136, 116), (150, 104, 130), (190, 130, 84)); k = 0
    while x < 620:
        w, h = r.integers(78, 104), r.integers(52, 84); c = C[k % 5]; k += 1; g = 1 - .16 * ((p.y % 6) < 1); p.rect(x, 112 - h, w, h, c, g); p.rect(x - 2, 112 - h - 4, w + 4, 5, tuple(v * .7 for v in c))
        for i in range(int((w - 12) / 17)):
            for j in range(int((h - 34) / 20)): X, Y = x + 9 + i * 17, 112 - h + 8 + j * 20; lit = r.random() < .4; p.rect(X - 1, Y - 1, 11, 14, tuple(v * .55 for v in c)); p.rect(X, Y, 9, 12, (255, 224, 140) if lit else (70, 96, 130)); p.rect(X + 4, Y, 1, 12, tuple(v * .55 for v in c))
        a = C[(k + 1) % 5]; p.rect(x + 5, 84, w - 10, 28, (54, 70, 90)); p.rect(x + 8, 88, w - 34, 20, (150, 200, 220)); p.rect(x + w - 22, 88, 13, 24, (100, 60, 40)); m = p.R(x + 3, 78, w - 6, 8); p.put(m & ((p.x - x) % 12 < 6), (245, 245, 240)); p.put(m & ((p.x - x) % 12 >= 6), tuple(min(255, v * 1.2) for v in a)); x += w + 4
    # the lower street: an arcade under the ground, tiled and lit
    m = p.R(0, 186, 640, 94); p.put(m, (206, 210, 200), 1 - .3 * ((p.y - 186) / 94)); q = ((p.x % 14) < 1) | (((p.y - 186) % 10) < 1); p.put(m & q, (160, 166, 160)); p.put(p.R(0, 240, 640, 5), (50, 130, 120)); p.put(p.R(0, 247, 640, 2), (50, 130, 120))
    for i in range(7):
        X = 26 + i * 96; c = ((40, 110, 190), (200, 70, 60), (60, 140, 80), (210, 150, 40))[i % 4]; p.rect(X, 200, 56, 32, (60, 60, 70)); p.rect(X + 2, 202, 52, 28, c); [p.oval(X + 12 + j * 14, 214 + 3 * (-1) ** (i + j), 5, 6, (250, 240, 210)) for j in range(3)]; p.rect(X + 8, 224, 40, 2.4, (250, 250, 240)); L = X + 72; p.oval(L, 191, 7, 4, (255, 250, 210)); d = np.hypot((p.x - L) / 1.2, p.y - 194); p.c += (m * np.exp(-(d / 26) ** 2))[..., None] * np.array((60, 54, 26))
    for l in (0, 1):
        y = LY[l]; b = 176 if l == 0 else 352; m = p.R(0, y, 640, 11); p.put(m, (128, 132, 142) if l == 0 else (150, 140, 128), 1 + .06 * sm); p.put(p.R(0, y, 640, 2), (190, 194, 202)); [p.rect(i * 40, y, 1, 11, (96, 98, 108)) for i in range(16)]
        m = p.R(0, y + 11, 640, b - y - 11); br = (((p.x + 9 * ((p.y - y - 11) // 8 % 2)) % 18) < 1) | (((p.y - y - 11) % 8) < 1); p.put(m, (74, 62, 70), 1 + .18 * n + .1 * sm); p.put(m & br, (48, 40, 50)); w = p.R(0, b - 12, 640, 12); p.put(w, (54, 110, 74), 1 - .3 * ((p.y - b + 12) / 12)); p.put(p.R(0, b - 13, 640, 1.6), (130, 190, 120))
        for i in range(9): X = 40 + i * 72 + 20 * l; p.oval(X, y + 24, 6, 6, (40, 34, 42)); p.oval(X, y + 24, 4, 4, (24, 20, 28))
        for X in HX[l]:
            p.rect(X - 22, y - .4, 44, 12, (22, 18, 26)); [p.rect(X + s * 23 - 2, y, 4, 12, (240, 200, 50)) for s in (-1, 1)]; d = np.abs(p.x - X) / (24 + (p.y - y) * .5); p.c += (p.R(0, y + 11, 640, b - y - 24) * np.clip(1 - d, 0, 1))[..., None] * np.array((74, 72, 50)); [p.rect(X + 17, y + 12 + j * 6, 9, 1.6, (150, 150, 160)) for j in range(7)]; p.rect(X + 16, y + 11, 1.4, 43, (120, 120, 130)); p.rect(X + 25, y + 11, 1.4, 43, (120, 120, 130)); p.rect(X - 24, b - 15, 48, 4, (110, 100, 104))
    p.rect(0, 176, 640, 10, (90, 74, 62), 1 + .3 * sm); p.rect(0, 185, 640, 1.4, (50, 42, 40)); return p
def flat():
    g = [['C'] * 80 for _ in range(44)]; r = np.random.default_rng(6); x = 0; k = 0
    while x < 80:
        w = int(r.integers(8, 13)); h = int(r.integers(6, 11)); c = 'qutNb'[k % 5]; k += 1
        for y in range(14 - h, 14):
            for X in range(x, min(80, x + w)): g[y][X] = 'y' if (X - x) % 3 == 1 and (y - 14 + h) % 3 == 1 and X < x + w - 1 else c
        x += w + 1
    for l in (0, 1):
        y = 14 if l == 0 else 35; b = 22 if l == 0 else 44
        for x in range(80):
            if l: [g[Y].__setitem__(x, 'D' if Y > 23 else 'N') for Y in range(22, 35)]; g[30][x] = 'v'
            g[y][x] = 't' if l == 0 else 'S'
            for Y in range(y + 1, b): g[Y][x] = 'k'
            g[b - 1][x] = 'h'
            if any(abs(x * 8 + 4 - X) < 22 for X in HX[l]): g[y][x] = 'k'
    return [''.join(q) for q in g]
def sprites():
    out = []; add = lambda n, p, lo: out.append((n, p, lo))
    LO = dict(man=['.NN.', '.TT.', '.uu.', '.uu.', '.bb.'], lady=['.NN.', '.TT.', '.pp.', '.pp.', 'pppp'], kid=['.BB.', '.TT.', '.yy.', '.yy.', '.gg.'], granny=['....', '.WW.', '.TT.', '.mm.', 'mmm.'], thief=['.kk.', '.TT.', 'nWW.', 'nkk.', '.WW.'], fixer=['.yy.', '.TT.', '.oo.', '.BB.', '.BBr'], mayor=['.mm.', '.mm.', '.TT.', '.yk.', '.my.'])
    FT = dict(man='bb', lady='TT', kid='rr', granny='TT', thief='tt', fixer='BB', mayor='mm')
    for n, f in (('man', man), ('lady', lady), ('kid', kid), ('granny', granny), ('thief', thief), ('fixer', fixer), ('mayor', mayor)):
        for d in (0, 1):
            for k in (0, 1): q = f(k); L = LO[n] + [FT[n][0] + '..' + FT[n][0] if k == 0 else '.' + FT[n] + '.']; add('WALKER' if n == 'man' and d + k == 0 else None, q.flip() if d else q, [r[::-1] if d else r for r in L])
    for k in (0, 1): add('WORKER' if k == 0 else None, worker(k), ['oyyo', 'oTTo', '.oo.', '.YY.', '.BB.', 'y..y'] if k == 0 else ['.yyo', '.TTo', 'ooo.', '.YY.', '.BB.', 'y..y'])
    add('COVER', cover(), ['WWWWWW']); add('PLANKS', planks(), ['nTnTnT'])
    p = Pic(32, 24); p.poly([(11, 1), (21, 1), (21, 11), (28, 11), (16, 23), (4, 11), (11, 11)], (255, 220, 50)); p.round(.25, .3); add('ARROW', p.outline(.6), ['.yy.', 'yyyy', '.yy.']); return out
