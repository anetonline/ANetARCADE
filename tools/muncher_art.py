"""A-Net Arcade -- the pictures for Dot Muncher.  The mazes are src/mazes.h."""
import pathlib, re
import numpy as np
from draw import Pic, S, noise
from swarm_art import rot
MAZE = [re.findall(r'"([^"]{39})"', b) for b in re.split(r'\n    \{', (pathlib.Path(__file__).resolve().parent.parent / 'src/mazes.h').read_text())[1:]]
LINE = ((70, 110, 255), (60, 210, 120), (200, 90, 240), (250, 140, 50)); GROUND = (5, 5, 16)
def wall(m, x, y): return not (0 <= x < 39 and 0 <= y < 21) or m[y][x] in '#H-'
def field(k):
    m = MAZE[k]; p = Pic(640, 352, GROUND); c = np.array(LINE[k], float); inside = np.zeros(p.a.shape, bool); P = 6.      # the wall stands back this far from the street
    def far(x, y): return wall(m, x, y)
    tx = np.floor((p.x - 8) / 16).astype(int); ty = np.floor((p.y - 8) / 16).astype(int); fx = (p.x - 8) - tx * 16; fy = (p.y - 8) - ty * 16
    G = np.array([[far(x, y) for x in range(-2, 43)] for y in range(-2, 24)]); at = lambda dx, dy: G[np.clip(ty + dy + 2, 0, 25), np.clip(tx + dx + 2, 0, 44)]
    d = np.full(p.a.shape, 99.); d = np.where(at(-1, 0), d, np.minimum(d, fx)); d = np.where(at(1, 0), d, np.minimum(d, 16 - fx)); d = np.where(at(0, -1), d, np.minimum(d, fy)); d = np.where(at(0, 1), d, np.minimum(d, 16 - fy))
    for a in (-1, 1):
        for b in (-1, 1): d = np.where(at(a, b), d, np.minimum(d, np.hypot(fx if a < 0 else 16 - fx, fy if b < 0 else 16 - fy)))
    w = at(0, 0); s = d - P; p.put(w & (s > 0), tuple(c * .17), 1 + .35 * np.sin((p.x + p.y) / 7)); glow = np.exp(-np.abs(s - 1.1) / 2.6) * w; p.c += glow[..., None] * c * .34; p.put(w & (np.abs(s - 1.1) < 1.1), tuple(c)); p.put(w & (np.abs(s - .9) < .4), tuple(np.minimum(255, c * .5 + 140)))
    X, Y = 8 + 16 * 16, 8 + 16 * 9; p.rect(X - 4, Y - 6, 120, 58, tuple(c * .17)); p.rect(X - 1, Y - 3, 114, 52, tuple(c)); p.rect(X + 1, Y - 1, 110, 48, (10, 10, 24)); p.rect(8 + 16 * 18, Y - 10, 48, 11, GROUND); p.rect(8 + 16 * 18, Y - 5, 48, 3, (255, 170, 210)); return p
def maze1(): return field(0)
def maze2(): return field(1)
def maze3(): return field(2)
def maze4(): return field(3)
def flat(k):
    m = MAZE[k]; ch = 'BgmO'[k].replace('O', 'o'); W = lambda X, Y: wall(m, (X - 1) // 2, (Y - 1) // 2); g = []
    for Y in range(44):
        r = ''
        for X in range(80): solid = all(W(X + a, Y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)); r += ch if solid else 'K'
        g.append(r)
    for Y in range(18, 24): g[Y] = g[Y][:34] + 'K' * 12 + g[Y][46:]
    g[17] = g[17][:38] + 'PPPP' + g[17][42:]; return g
def me(open_, d):
    """facing right; open_ 0-2"""
    p = Pic(32, 32); p.oval(16, 16, 12.6, 12.6, (90, 226, 90)); p.round(.36, .34); a = np.abs(np.arctan2(p.y - 16, p.x - 14)); A = (0, .42, .86)[open_]
    if d == 'l': p.oval(17, 9.4, 2.6, 2.8, (255, 255, 250)); p.oval(18, 9.6, 1.2, 1.5, (16, 24, 16))
    else: p.oval(12, 10.4, 2.4, 2.6, (255, 255, 250)); p.oval(13.2, 10.4, 1.2, 1.4, (16, 24, 16))
    [p.oval(x, y, 1.2, 1, (50, 160, 60)) for x, y in ((8, 14), (9, 20), (13, 24))]; p.cut((a < A) & (p.x > 14))
    if open_: p.put((np.abs(a - A) < .1) & (p.x > 15) & (np.hypot(p.x - 16, p.y - 16) < 11.6), (30, 110, 40))
    else: p.line(18, 16, 27, 16, .7, (30, 110, 40))
    return p.outline(.45)
def spook(c, f, face=None):
    p = Pic(32, 32); d = tuple(v * .66 for v in c); p.put(p.O(16, 14, 11, 10.6) | p.R(5, 14, 22, 9), c); [p.line(8 + i * 5.4, 22, 8 + i * 5.4 + (1.8 if (i + f) % 2 else -1.8), 28.4, 2.3, c if i % 2 else d) for i in range(4)]; p.round(.3, .3); p.line(16, 4, 16 + (3 if f else -3), .8, .9, c); p.oval(16 + (3.4 if f else -3.4), 1.8, 1.8, 1.6, tuple(min(255, v + 60) for v in c))
    if face: [p.oval(16 + s * 4.4, 13, 1.9, 2.1, face) for s in (-1, 1)]; [p.line(9 + i * 3.5, 19.6 - (i % 2) * 2.2, 12.5 + i * 3.5, 19.6 - ((i + 1) % 2) * 2.2, .8, face) for i in range(4)]
    return p.outline(.45)
def eyes(dx, dy): p = Pic(32, 16); [(p.oval(16 + s * 4.8, 7, 3.7, 4.4, (255, 255, 255)), p.oval(16 + s * 4.8 + dx * 1.7, 7 + dy * 2, 1.9, 2.2, (30, 40, 150))) for s in (-1, 1)]; return p.outline(.6)
def snack(k):
    p = Pic(32, 32); st = (80, 150, 60)
    if k == 0: p.line(11, 20, 18, 7, .9, st); p.line(21, 21, 18, 7, .9, st); p.oval(10, 21, 5.4, 5.4, (220, 40, 60)); p.oval(21, 22, 5.4, 5.4, (220, 40, 60)); p.oval(22, 7.4, 4, 2, (90, 190, 70))
    elif k == 1: p.poly([(5, 11), (27, 11), (16, 28)], (230, 50, 80)); p.oval(10, 12, 6, 5, (230, 50, 80)); p.oval(22, 12, 6, 5, (230, 50, 80)); [p.oval(x, y, .9, 1.2, (255, 230, 150)) for x, y in ((11, 14), (16, 12), (21, 14), (13, 19), (19, 19), (16, 23))]; p.poly([(8, 9), (16, 4), (24, 9), (16, 11)], (90, 190, 70))
    elif k == 2: p.oval(16, 18, 10, 10, (250, 150, 40)); p.oval(20, 6.6, 5, 2.2, (90, 190, 70)); p.line(16, 9, 16, 5, 1, st)
    elif k == 3: p.put(p.O(16, 9, 14, 17) & (p.y > 10), (50, 150, 60)); p.put(p.O(16, 9, 12, 14.6) & (p.y > 10), (240, 246, 200)); p.put(p.O(16, 9, 11, 13.4) & (p.y > 10), (240, 70, 80)); [p.oval(x, y, .9, 1.4, (30, 20, 20)) for x, y in ((10, 14), (16, 18), (22, 14), (13, 18), (19, 14))]
    elif k == 4: a = np.pi / 5; p.poly([(16 + (13 if i % 2 == 0 else 5.4) * np.sin(i * a), 17 - (13 if i % 2 == 0 else 5.4) * np.cos(i * a)) for i in range(10)], (255, 220, 60))
    elif k == 5: [p.oval(9 + i * .72 + (i / 14) ** 2 * 3, 25 - i * .95 + (i - 9) ** 2 * .05, 1 + 3.6 * np.sin(min(1, i / 11) * 1.57), 3, (230, 40, 40)) for i in range(17)]; p.oval(24, 11, 3.4, 2, (90, 190, 70)); p.line(24, 10, 27, 5, 1.1, st)
    else:
        p.poly([(8, 10), (18, 6), (26, 11), (25, 23), (15, 27), (7, 21)], (150, 214, 250)); p.poly([(8, 10), (18, 6), (26, 11), (16, 15)], (222, 246, 255)); p.line(16, 15, 15, 26, .7, (232, 250, 255))
    p.round(.28, .3); return p.outline(.45)
def sprites():
    out = []; add = lambda n, p, lo: out.append((n, p, lo)); Q = lambda L: [''.join(r) for r in L]
    ML = (['.gg.', 'gkgg', 'gggg', '.gg.'], ['.gg.', 'gkgg', 'gg..', '.gg.'], ['.gg.', 'gkg.', 'gg..', '.ggg'])
    def turned(L, d): a = np.array([list(r) for r in L]); a = {'r': a, 'l': a[:, ::-1], 'd': np.rot90(a, -1), 'u': np.rot90(a, 1)}[d]; return Q(a)
    for d in 'uldr':                                         # the order in muncher.c
        for o in range(3): q = me(o, 'r' if d in 'rl' else 'v'); q = q if d == 'r' else q.flip() if d == 'l' else rot(q, 90 if d == 'd' else -90); add('MUNCH' if d == 'u' and o == 0 else None, q, turned(ML[o], d))
    for i, (c, a) in enumerate((((235, 50, 60), 'r'), ((250, 120, 200), 'p'), ((60, 200, 230), 'c'), ((250, 160, 50), 'y'))):
        for f in (0, 1): add('SPOOK' if i + f == 0 else None, spook(c, f), ['.' + a * 2 + '.', a * 4, a * 4, a + '.' + a + '.' if f == 0 else '.' + a + '.' + a])
    for w in (0, 1):
        for f in (0, 1): add('SCARED' if w + f == 0 else None, spook((236, 236, 250) if w else (50, 60, 200), f, (230, 40, 60) if w else (255, 226, 190)), [['.BB.', 'BPPB', 'BBBB'], ['.WW.', 'WrrW', 'WWWW']][w] + [['B.B.', '.B.B'], ['W.W.', '.W.W']][w][f:f + 1])
    for dx, dy, l in ((0, -1, ['uWWu'[:1].replace('u', '.') + 'vv.', '....']), (-1, 0, ['WvWv'.replace('W', 'v', 1).replace('v', 'W', 2)[0:4], '....']), (0, 1, ['.vv.', '....']), (1, 0, ['WWWv', '....'])): add('EYES' if (dx, dy) == (0, -1) else None, eyes(dx, dy), {(0, -1): ['v..v', 'W..W'], (-1, 0): ['....', 'vW.v'], (0, 1): ['W..W', 'v..v'], (1, 0): ['....', 'v.Wv']}[(dx, dy)])
    SL = (['.g..', '.gg.', 'r..r', 'r..r'], ['.gg.', 'rrrr', '.rr.', '....'], ['..g.', '.oo.', 'oooo', '.oo.'], ['....', 'grrg', '.gg.', '....'], ['.yy.', 'yyyy', '.yy.', 'y..y'], ['...g', '..r.', '.rr.', 'rr..'], ['.CC.', 'CWCC', 'CCWC', '.CC.'])
    for k in range(7): add('SNACK' if k == 0 else None, snack(k), SL[k])
    p = Pic(16, 16); p.oval(8, 8, 2.3, 2.3, (255, 226, 180)); add('DOT', p, ['T.', '..'])
    p = Pic(16, 16); p.oval(8, 8, 6.4, 6.4, (255, 226, 180)); p.oval(6.6, 6.4, 2, 1.8, (255, 255, 250)); add('POWER', p, ['WW', 'WW'])
    p = Pic(16, 16); p.rect(0, 0, 16, 16, GROUND); add('NODOT', p, ['KK', 'KK'])
    return out
