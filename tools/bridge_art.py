"""A-Net Arcade -- the pictures for Turtle Bridge."""
import numpy as np
from draw import Pic, S, noise
SKIN, SHIRT, PANTS, HAT = (236, 184, 136), (225, 60, 60), (50, 80, 170), (240, 214, 130)
def porter(pose):
    """facing right, feet at the bottom; pose: 0 stand, 1 leap, 2 duck, 3 falling"""
    p = Pic(32, 48); y = {0: 0, 1: 0, 2: 14, 3: 0}[pose]
    if pose == 0: p.line(13, 34, 12, 45, 2.4, PANTS); p.line(18, 34, 19, 45, 2.4, PANTS); p.oval(13, 46, 4, 1.8, (70, 40, 24)); p.oval(20, 46, 4, 1.8, (70, 40, 24))
    elif pose == 1: p.line(14, 33, 5, 40, 2.4, PANTS); p.line(18, 33, 27, 37, 2.4, PANTS); p.oval(4, 41.4, 2.6, 2.6, (70, 40, 24)); p.oval(28.4, 38, 3, 2.2, (70, 40, 24))
    elif pose == 2: p.line(13, 40, 9, 45, 2.6, PANTS); p.line(18, 40, 22, 45, 2.6, PANTS); p.oval(9, 46, 4, 1.8, (70, 40, 24)); p.oval(23, 46, 4, 1.8, (70, 40, 24))
    else: p.line(14, 33, 8, 43, 2.4, PANTS); p.line(18, 33, 25, 43, 2.4, PANTS)
    b = y * .8; p.put(p.R(10, 20 + b, 12, 15 - b * .3) | p.O(16, 21 + b, 6, 4), SHIRT)
    if pose == 3: p.line(11, 23, 3, 12, 1.9, SKIN); p.line(21, 23, 29, 12, 1.9, SKIN)
    elif pose == 2: p.line(11, 23 + b, 8, 20 + b, 1.9, SKIN); p.line(21, 23 + b, 24, 20 + b, 1.9, SKIN)
    else: p.line(11, 23, 6, 16, 1.9, SHIRT); p.line(6, 16, 9, 8, 1.7, SKIN); p.line(21, 23, 26, 16, 1.9, SHIRT); p.line(26, 16, 23, 8, 1.7, SKIN)
    p.round(.2, .3); p.oval(16, 14 + y, 5.8, 5.8, SKIN); p.oval(16, 9.6 + y, 9, 2, HAT); p.put(p.O(16, 8.6 + y, 5.6, 4) & (p.y < 10 + y), HAT); p.rect(10.6, 8.2 + y, 10.8, 1.4, (150, 60, 40))
    p.oval(18, 14 + y, 1, 1.4, (30, 20, 20)); p.oval(21, 14 + y, .8, 1.3, (30, 20, 20)); p.line(17, 17.4 + y, 20, 17 + y, .6, (150, 60, 50)); return p.outline(.45)
def parcel(k): p = Pic(24, 16); c = ((190, 134, 76), (206, 150, 90), (170, 118, 66))[k]; p.rect(1, 1, 22, 14, c); p.bevel(1, 1, 22, 14, 1.2, .72, 1.2); p.rect(10.6, 1, 2.8, 14, ((210, 50, 60), (50, 110, 210), (50, 160, 80))[k]); p.rect(1, 6.8, 22, 2.4, ((210, 50, 60), (50, 110, 210), (50, 160, 80))[k]); return p.outline(.45)
def turtle(f):
    """seen from the side, facing right; its back is 4 down; f: 0-1 paddling, 2 looking down, 3 half under"""
    p = Pic(80, 40); d = {2: 2, 3: 9}.get(f, 0); G, GD = (120, 184, 84), (74, 130, 60)
    hy = 21 if f < 2 else 27 + d * .3; a = 3 if f == 1 else 0
    p.line(60, 20 + d, 68, hy, 4, G); p.oval(71, hy, 6.6, 5, G); p.oval(73, hy - 1.6, 1.7, 1.9, (255, 255, 245)); p.oval(73.8, hy - 1.4 + (f == 2), .9, 1.1, (10, 20, 10)); p.line(73, hy + 2.6, 76.6, hy + 2, .6, GD)
    p.oval(20 - a, 27 + d, 8, 3.6, GD); p.oval(55 + a, 27 + d, 8, 3.6, GD); p.poly([(8, 21 + d), (2, 25 + d), (10, 25 + d)], G)
    m = p.O(38, 23 + d, 29, 19) & (p.y < 24 + d); p.put(m, (150, 92, 50)); q = (np.abs(((p.x - 38) / 13 + 50.5) % 1 - .5) > .42) | (np.abs(p.y - 13 - d - (p.x - 38) ** 2 / 90) < 1.1); p.put(m & q, (96, 56, 32)); p.put(p.R(10, 21.4 + d, 56, 4), (206, 164, 96)); p.round(.36, .3); p.outline(.45)
    p.cut(p.y > 30); w = np.sin(p.x / 4 + f) * .8; p.put((np.abs(p.y - 28.4 - w) < 1.1) & (p.x > 3) & (p.x < 77), (196, 232, 250)); return p
def ripple(f): p = Pic(80, 16); r = np.hypot((p.x - 40) / (15 + 8 * f), (p.y - 8) / (3 + 1.8 * f)); p.put(np.abs(r - 1) < .13, (196, 232, 250)); [p.oval(x, y, 1.9, 1.7, (226, 246, 255)) for x, y in ((34, 7 - f * 2), (43, 5 + f), (49, 9 - f * 3))]; return p
def fish(f): p = Pic(32, 16); c = (250, 150, 50); a = 2 if f else -1; p.poly([(10, 8), (1, 2 + a), (3, 8), (1, 14 - a)], (220, 90, 40)); p.oval(18, 8, 11, 5.4, c); p.round(.3, .3); p.poly([(14, 3), (22, 3), (17, 7)], (220, 90, 40)); p.rect(19, 3.4, 1.8, 9, (255, 236, 200)); p.oval(25, 6.8, 1.5, 1.6, (255, 255, 255)); p.oval(25.6, 6.8, .8, .9, (10, 10, 20)); return p.outline(.45)
def pelican(f):
    p = Pic(64, 40); w = (240, 240, 246); p.poly([(4, 21), (16, 18), (16, 26)], (200, 204, 216)); p.oval(26, 22, 14, 6.6, w); p.line(38, 19, 43, 12, 3, w); p.oval(45, 11, 5, 4.4, w); p.put(p.O(53, 14.4, 9.6, 5) & (p.y > 11.4), (250, 170, 50)); p.poly([(47, 9), (63.4, 11.4), (47, 12.4)], (250, 200, 70)); p.oval(46, 9.8, 1.1, 1.3, (20, 20, 30))
    p.poly([(18, 19), (34, 19), (22, 2), (10, 3)] if f == 0 else [(18, 21), (34, 21), (24, 38), (12, 36)], (214, 218, 230)); p.poly([(10, 3), (22, 2), (20, 8), (12, 9)] if f == 0 else [(12, 36), (24, 38), (22, 32), (13, 30)], (60, 64, 80)); p.round(.16, .26); return p.outline(.45)
def drop(k):
    p = Pic(16, 16)
    if k == 0: p.oval(8, 8, 7, 7, (120, 74, 42)); p.round(.3, .4); [p.oval(x, y, 1.1, 1.1, (50, 28, 16)) for x, y in ((6, 5.6), (10, 5.6), (8, 9))]
    elif k == 1: p.oval(8, 8.6, 6, 6.6, (250, 150, 40)); p.oval(6, 8, 3, 4, (250, 90, 60)); p.round(.36, .3); p.line(8, 3, 9, .6, 1, (90, 60, 30)); p.oval(11.6, 2.4, 2.6, 1.4, (70, 170, 60))
    elif k == 2: p.oval(8, 8, 7, 7, (255, 220, 60)); p.round(.3, .3); p.cut(((p.x - 11) / 7) ** 2 + ((p.y - 3) / 6.6) ** 2 < 1); p.oval(2.6, 5, 1.2, 1.2, (110, 80, 30))
    else: p.put(p.O(8, 4, 7.6, 9.6) & (p.y > 4), (50, 150, 60)); p.put(p.O(8, 4, 6.4, 8.2) & (p.y > 4), (240, 70, 80)); [p.oval(x, y, .7, 1.1, (30, 20, 20)) for x, y in ((5, 6.4), (8, 9), (11, 6.4))]
    return p.outline(.45)
def leaf(): p = Pic(32, 16); [p.poly([(16, 2), (16 + s * 15, 12), (16 + s * 8, 5)], (60, 170, 70)) for s in (-1, 1)]; p.poly([(14, 2), (18, 2), (16, 15)], (90, 200, 90)); p.oval(16, 4, 3.6, 3.4, (120, 74, 42)); return p.outline(.4)
def tourist(f):
    p = Pic(32, 48); p.line(13, 36, 13, 45, 2.2, SKIN); p.line(19, 36, 19, 45, 2.2, SKIN); p.oval(12, 46, 4, 1.8, (230, 230, 240)); p.oval(20, 46, 4, 1.8, (230, 230, 240)); p.rect(10, 30, 12, 8, (230, 200, 130)); p.put(p.R(9, 19, 14, 13) | p.O(16, 20, 7, 4), (60, 180, 200)); [p.oval(x, y, 1.5, 1.5, (255, 230, 90)) for x, y in ((12, 22), (18, 21), (14, 27), (20, 28))]
    p.line(10, 21, 5, 29, 1.8, SKIN); p.line(22, 21, 28 if f else 26, 12 if f else 14, 1.8, SKIN); p.oval(29 if f else 26, 9 if f else 11, 2.2, 2.4, SKIN); p.round(.2, .3); p.oval(16, 13, 5.6, 5.8, SKIN); p.put(p.O(16, 9, 6, 4) & (p.y < 10), (250, 246, 236)); p.oval(16, 9.6, 8, 1.4, (250, 246, 236)); p.rect(10.4, 12, 4.8, 3, (20, 20, 30)); p.rect(10.4, 12.4, 11, 1, (20, 20, 30)); p.oval(14, 17, 1.8, 1, (150, 50, 50)); return p.outline(.45)
def palm(p, x, y, h, lean):
    for i in range(int(h)): u = i / h; p.oval(x + lean * u * u, y - i, 4.6 - 1.8 * u, 1.4, (118 + 24 * (i // 5 % 2), 80 + 14 * (i // 5 % 2), 46))
    X, Y = x + lean, y - h
    for a in np.linspace(-.35, 3.5, 9):
        for i in range(30): t = i / 30; q = 44 * t; cx = X + np.cos(a) * q; cy = Y - np.sin(a) * q * .7 + 26 * t * t; p.oval(cx, cy, 2.4, 5.4 * (1 - t) + 1.2, (28 + 30 * t, 104 + 50 * t, 48))
def field():
    p = Pic(640, 352, (0, 0, 0)); t = (p.y / 236).clip(0, 1)[..., None]; p.c[:] = np.array((250, 120, 90)) * t + np.array((66, 50, 120)) * (1 - t); p.c += (np.exp(-((p.y - 226) / 44) ** 2))[..., None] * np.array((40, 76, 20)); d = np.hypot(p.x - 380, p.y - 176); p.c += (np.exp(-(d / 90) ** 2))[..., None] * np.array((60, 50, 10)); p.put(d < 34, (255, 226, 150))
    n = noise(640, 352, 60, 3) + .5 * noise(640, 352, 24, 4)
    for i, (y, c) in enumerate(((176, (150, 76, 110)), (196, (100, 60, 100)), (214, (50, 56, 84)))): r = y + 16 * np.sin(p.x / (54 + 17 * i) + i * 2) + 7 * np.sin(p.x / 19 + i * 3); p.put(p.y > r, c)
    [p.oval(x, y, w, 5, (255, 190, 160)) for x, y, w in ((120, 60, 40), (150, 54, 28), (500, 88, 46), (470, 82, 24))]
    u = ((p.y - 244) / 108).clip(0, 1); w = p.y > 244; p.put(w, (34, 120, 170), 1.15 - .72 * u); p.c += (w * (np.exp(-((p.x - 380) / 46) ** 2)) * (.5 + .5 * np.sin(p.y * 1.3 + np.sin(p.x / 9) * 2)) * (1 - u))[..., None] * np.array((150, 90, 40)); p.put(w & (p.y < 246.4 + np.sin(p.x / 7)), (176, 222, 244)); q = np.sin(p.x / 21 + p.y / 5 + n * 3) > .93; p.c[w & q] *= 1.14
    for i in range(22): x = 104 + i * 20 + 7 * np.sin(i * 5); h = 14 + 16 * abs(np.sin(i * 2.3)); [p.oval(x + 3 * np.sin(k / 4 + i), 352 - k, 1.8, 1.4, (26, 96, 84)) for k in range(int(h))]
    for x0, x1, s in ((-10, 100, 1), (540, 650, -1)):
        e = (x1 if s > 0 else x0) + s * (-(p.y - 236) * .12 + 3 * np.sin(p.y / 7)); m = (p.y > 238) & ((p.x < e) if s > 0 else (p.x > e)); p.put(m, (116, 78, 48), 1.1 - .5 * ((p.y - 236) / 116).clip(0, 1) + .12 * n); p.put(m & (p.y < 247 + 2.4 * np.sin(p.x / 3)), (84, 170, 66)); p.put(m & (p.y < 240), (130, 214, 90))
    palm(p, 14, 238, 124, 26); palm(p, 628, 238, 138, -30)
    p.rect(2, 190, 24, 48, (150, 104, 60)); [p.rect(2 + i * 5, 190, 1, 48, (110, 74, 42)) for i in range(5)]; p.poly([(-4, 194), (12, 170), (34, 194)], (214, 176, 92)); p.rect(6, 206, 12, 32, (60, 38, 28))
    p.rect(612, 186, 28, 52, (236, 230, 214)); p.poly([(604, 190), (628, 166), (644, 190)], (200, 70, 60)); p.rect(620, 208, 14, 30, (70, 110, 150)); p.rect(614, 194, 24, 8, (40, 90, 170)); return p
def flat():
    g = [[('w' if y < 12 else 'r' if y < 20 else 'o') for x in range(80)] for y in range(44)]
    for y in range(44):
        for x in range(80):
            if y < 30 and (x - 47) ** 2 + (y - 19) ** 2 < 11: g[y][x] = 'y'
            if 25 + 2 * np.sin(x / 6) < y < 30: g[y][x] = 'D'
            if y >= 30: g[y][x] = 'V' if y == 30 else 'v'
            if y >= 30 and (x < 12 or x > 67): g[y][x] = 'g' if y == 30 else 'N'
            if 23 < y < 30 and (x < 3 or x > 76): g[y][x] = 'n' if x < 3 else 'S'
    return [''.join(q) for q in g]
def sprites():
    out = []; add = lambda n, p, lo: out.append((n, p, lo))
    PO = [['.yy.', '.TT.', 'rrrr', '.rr.', '.BB.', '.BB.'], ['.yy.', '.TT.', 'rrrr', '.rr.', 'BBBB', 'B..B'], ['....', '....', '.yy.', '.TT.', 'rrrr', 'BBBB'], ['T..T', '.TT.', 'rrrr', '.rr.', 'BBBB', 'B..B']]
    for d in (0, 1):
        for k in range(4): q = porter(k); add('PORTER' if d + k == 0 else None, q.flip() if d else q, PO[k])
    for k in range(3): add('PARCEL' if k == 0 else None, parcel(k), [['nrn', 'nrn'], ['TBT', 'TBT'], ['ngn', 'ngn']][k])
    TU = [['..nnnnn...', '.nNnNnNngg', '.eTTTTTege', '.ee...ee..', '..........'], ['..nnnnn...', '.nNnNnNngg', '.eTTTTTege', 'ee.....ee.', '..........'], ['..........', '..nnnnn...', '.nNnNnNn..', '.eTTTTTegg', '.ee...eegg'], ['..........', '..........', '..nnnnn...', 'CCCCCCCCCC', '..........']]
    for f in range(4): add('TURTLE' if f == 0 else None, turtle(f), TU[f])
    for f in range(2): add('RIPPLE' if f == 0 else None, ripple(f), [['...CCCC...', '..........'], ['..C....C..', '...CCCC...']][f])
    for d in (0, 1):
        for f in (0, 1): q = fish(f); add('FISH' if d + f == 0 else None, q.flip() if d else q, [['ooWo', 'oooo'], ['oWoo', 'oooo']][d])
    PE = [['..SS....', '..SSSWW.', 'SWWWWWoo', '........', '........'], ['.....WW.', 'SWWWWWoo', '..SSS...', '..SS....', '........']]
    for d in (0, 1):
        for f in (0, 1): q = pelican(f); add('PELICAN' if d + f == 0 else None, q.flip() if d else q, [r[::-1] if d else r for r in PE[f]])
    for k, a in enumerate(('NN', 'oo', 'yy', 'gr')): add('DROP' if k == 0 else None, drop(k), [a[0] * 2, a[1] * 2])
    add('LEAF', leaf(), ['gggg', '.NN.'])
    for f in (0, 1): add('TOURIST' if f == 0 else None, tourist(f), ['.WWT' if f else '.WW.', '.TTT' if f else '.TTT', 'Tccc', '.cc.', '.TT.', '.TT.'])
    return out
