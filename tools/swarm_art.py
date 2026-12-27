"""A-Net Arcade -- the pictures for Star Swarm."""
import numpy as np
from PIL import Image
from draw import Pic, S, noise
def rot(p, deg):
    """clockwise"""
    im = Image.fromarray(np.dstack([np.clip(p.c, 0, 255), p.a * 255]).astype(np.uint8)).rotate(-deg, Image.BICUBIC); a = np.asarray(im).astype(float); q = Pic(p.w, p.h); q.c = a[..., :3]; q.a = (a[..., 3] > 127).astype(float); return q
def both(p, f):
    for s in (-1, 1): f(lambda v, s=s: 16 + s * v)
def drone(w):                                       # all face down; w: wings out or in
    p = Pic(32, 32); c, d = (70, 200, 230), (30, 110, 170)
    def wing(X): k = 13 if w else 10.4; p.poly([(X(3), 11), (X(k), 5 if w else 3), (X(k + 1), 14), (X(8), 19), (X(3), 18)], d); p.poly([(X(4), 12), (X(k - 2), 8 if w else 6), (X(k - 1), 13), (X(7), 17)], (120, 230, 250)); p.line(X(3), 21, X(5), 26, 1.1, (230, 240, 250))
    both(p, wing); p.oval(16, 15, 4.8, 8.4, c); p.oval(16, 21.4, 3.6, 3.4, (250, 230, 120)); p.round(.3, .35)
    both(p, lambda X: p.oval(X(1.7), 21.6, 1.1, 1.5, (30, 20, 50))); p.oval(16, 10, 1.8, 2.6, (210, 250, 255)); return p.outline(.45)
def wasp(w):
    p = Pic(32, 32); c, d = (236, 62, 92), (150, 26, 70)
    def wing(X): k = 14 if w else 11; p.poly([(X(3), 9), (X(9), 2 if w else 1), (X(k), 6), (X(k - 1), 12), (X(4), 15)], d); p.poly([(X(3), 16), (X(k - 2), 15), (X(k - 1), 22), (X(6), 21)], (250, 150, 60)); p.line(X(2), 25, X(4.6), 29.6, .9, (255, 220, 120))
    both(p, wing); p.oval(16, 14, 5, 9.6, c); p.oval(16, 23, 4.2, 4, c); p.round(.3, .35)
    for y in (8, 12.4, 16.8): p.rect(12, y, 8, 1.8, (255, 214, 80))
    both(p, lambda X: p.oval(X(2.2), 23.4, 1.7, 2, (180, 255, 210))); both(p, lambda X: p.oval(X(2.2), 24, .8, 1, (10, 30, 20))); return p.outline(.45)
def chief(w, dent):
    p = Pic(32, 32); c, d = ((80, 210, 110), (24, 110, 70)) if not dent else ((150, 110, 250), (74, 44, 160))
    def wing(X): k = 15 if w else 12.4; p.poly([(X(3), 6), (X(k - 3), 1), (X(k), 9), (X(k - 1), 20), (X(9), 15), (X(3), 19)], d); p.poly([(X(4), 8), (X(k - 4), 4), (X(k - 2), 9), (X(8), 12)], c); p.oval(X(k - 1.6), 9, 1.4, 1.4, (255, 90, 80)); p.poly([(X(2), 24), (X(6), 23), (X(5), 30)], (240, 220, 160))
    both(p, wing); p.oval(16, 14, 5.6, 10, c); p.oval(16, 22.4, 6, 4.8, c); p.round(.34, .36); p.poly([(12, 9), (16, 3), (20, 9), (16, 16)], (250, 214, 70)); p.oval(16, 9.4, 1.6, 2.4, (255, 250, 200))
    both(p, lambda X: p.oval(X(2.8), 22.6, 1.9, 1.7, (255, 250, 120))); both(p, lambda X: p.oval(X(2.6), 23, .9, 1.1, (120, 10, 10))); return p.outline(.45)
def ship():
    p = Pic(32, 32)
    def wing(X): p.poly([(X(3), 13), (X(13), 23), (X(14), 29), (X(3), 26)], (60, 110, 210)); p.poly([(X(4), 16), (X(11.6), 23.6), (X(4), 23)], (120, 170, 250)); p.rect(min(X(13), X(15)), 16, 2, 12, (230, 234, 244)); p.oval(X(14), 16, 1.2, 1.6, (255, 80, 70)); p.rect(min(X(3), X(7)), 26, 4, 3, (90, 94, 110))
    both(p, wing); p.poly([(16, 0), (20, 12), (20.6, 27), (11.4, 27), (12, 12)], (236, 240, 250)); p.poly([(16, 0), (17.6, 7), (14.4, 7)], (240, 70, 70)); p.round(.2, .3); p.oval(16, 15, 2.2, 4.6, (40, 90, 170)); p.oval(15.4, 13.4, .8, 1.6, (190, 230, 255)); return p.outline(.45)
def flame(f): p = Pic(16, 8); p.poly([(5, 0), (11, 0), (8, 7.8 if f else 5)], (90, 170, 255)); p.poly([(6.4, 0), (9.6, 0), (8, 4.4 if f else 3)], (235, 250, 255)); return p
def bolt(): p = Pic(8, 16); p.oval(4, 8, 2.3, 7.6, (40, 200, 120)); p.oval(4, 7, 1.3, 6.2, (220, 255, 230)); return p
def bomb(): p = Pic(8, 16); p.oval(4, 9, 3, 5.6, (240, 80, 40)); p.oval(4, 10, 1.7, 3.4, (255, 236, 130)); p.oval(4, 3.6, 1.1, 3, (200, 50, 40)); return p
def boom(f):
    p = Pic(48, 48); t = (f + 1) / 5; r = np.hypot(p.x - 24, p.y - 24); a = np.arctan2(p.y - 24, p.x - 24); n = noise(48, 48, 7, 60 + f, False) * 5 + 2.6 * np.sin(a * 7 + f); R = 23 * t ** .55
    p.put(r + n < R, (200, 50, 40)); p.put(r + n < R * .82, (250, 140, 40)); p.put(r + n < R * .58, (255, 224, 110)); p.put(r + n < R * .32, (255, 255, 240)); p.cut(r + n < (t - .4) * 36) if t > .4 else 0; q = np.random.default_rng(f)
    for i in range(9): u = i * .7 + f * .1; d = R * (.9 + .3 * q.random()); p.oval(24 + d * np.cos(u), 24 + d * np.sin(u), 1.3, 1.3, (255, 240, 170))
    return p
def capsule(k):
    p = Pic(32, 24); c = ((70, 140, 250), (60, 210, 190), (250, 150, 40))[k]; p.put(p.R(8, 3, 16, 18) | p.O(8, 12, 7, 9) | p.O(24, 12, 7, 9), c); p.round(.35, .35); p.rect(8, 6, 16, 12, tuple(v * .3 for v in c)); w = (255, 255, 255)
    if k == 0: [p.poly([(x, 7), (x + 3, 16), (x - 3, 16)], w) for x in (12, 20)]
    elif k == 1: p.put((np.abs(np.hypot(p.x - 16, p.y - 12) - 4) < 1), w)
    else: [p.rect(x, y, 1.6, 5, w) for x, y in ((11, 11), (15.2, 7), (19.4, 11))]
    return p.outline(.5)
def bubble(): p = Pic(48, 48); r = np.hypot(p.x - 24, p.y - 24); a = np.arctan2(p.y - 24, p.x - 24); p.put(np.abs(r - 22) < .9, (120, 240, 230)); p.put((np.abs(r - 20) < .8) & (np.abs(a + 2.2) < .6), (220, 255, 255)); return p
def star(b): p = Pic(8, 8); p.oval(4, 4, 1.1 if b else .7, 1.1 if b else .7, (255, 255, 255) if b else (150, 170, 220)); return p
def field():
    p = Pic(640, 352, (5, 5, 16)); n = noise(640, 352, 120, 5) * .6 + noise(640, 352, 50, 6) * .3 + noise(640, 352, 20, 7) * .14; m = noise(640, 352, 150, 9) * .7 + noise(640, 352, 40, 10) * .3
    p.c += np.clip(n + .1, 0, 1)[..., None] ** 1.5 * np.array((90, 26, 110)); p.c += np.clip(m, 0, 1)[..., None] ** 1.5 * np.array((14, 60, 110)); r = np.random.default_rng(8)
    for i in range(230): x, y, k = r.random() * 640, r.random() * 352, r.random(); p.oval(x, y, .45 + k * .4, .45 + k * .4, tuple(np.array((190, 205, 255)) * (.35 + .5 * k)))
    d = np.hypot(p.x - 560, p.y - 470); g = np.clip(1 - (d - 190) / 26, 0, 1); p.c += (g ** 2 * (d >= 190))[..., None] * np.array((40, 90, 150)); lit = np.clip(.95 - np.hypot(p.x - 470, p.y - 320) / 260, .05, 1); band = .8 + .2 * np.sin((p.y - 470) / 9 + noise(640, 352, 40, 12) * 2.4); p.put(d < 190, (84, 116, 190), lit * band * .8); return p
def flat():
    r = np.random.default_rng(4); g = [['K'] * 80 for _ in range(44)]
    for _ in range(46): g[r.integers(0, 44)][r.integers(0, 80)] = r.choice(list('uDD'))
    return [''.join(q) for q in g]
LO = dict(d=(['c..c', 'cCCc', '.cc.', '.y..'[:4]], ['.cc.', 'cCCc', 'c..c', '.yy.']), w=(['r..r', 'ryyr', '.rr.', 'o..o'], ['.rr.', 'ryyr', 'r..r', '.oo.']), c=(['gyyg', 'gyyg', 'gggg', '.YY.'], ['.yy.', 'gyyg', 'gggg', 'gYYg']), x=(['myym', 'myym', 'mmmm', '.YY.'], ['.yy.', 'myym', 'mmmm', 'mYYm']))
def sprites():
    out = []; add = lambda n, p, lo=None: out.append((n, p, lo))
    for n, f, k in (('DRONE', drone, 'd'), ('WASP', wasp, 'w'), ('CHIEF', lambda w: chief(w, 0), 'c'), ('DENTED', lambda w: chief(w, 1), 'x')):
        for w in (1, 0): add(n if w else None, f(w), LO[k][1 - w])
        for d in range(8): add(None, rot(f(0), (d - 2) * 45), LO[k][d % 2])      # flying: 0 right, 2 down, 4 left, 6 up
    add('SHIP', ship(), ['.ww.'.replace('w', 'W'), 'BWWB', 'BWWB', 'B..B'])
    for f in (0, 1): add('FLAME' if f == 0 else None, flame(f), ['CC'] if f else ['cc'])
    add('BOLT', bolt(), ['L', 'g']); add('BOMB', bomb(), ['r', 'y'])
    for f in range(5): add('POP' if f == 0 else None, boom(f), [['......', '......', '..YY..', '..YY..', '......', '......'], ['......', '.oyyo.', '.yYYy.', '.yYYy.', '.oyyo.', '......'], ['.oooo.', 'oyyyyo', 'oyYYyo', 'oyYYyo', 'oyyyyo', '.oooo.'], ['r.oo.r', '.o..o.', 'o....o', 'o....o', '.o..o.', 'r.oo.r'], ['r....r', '......', 'r....r', '......', 'r....r', '.r..r.']][f])
    for k in range(3): add('CAPSULE' if k == 0 else None, capsule(k), [['BBBB', 'BWWB', 'BBBB'], ['cccc', 'cWWc', 'cccc'], ['oooo', 'oWWo', 'oooo']][k])
    add('BUBBLE', bubble(), ['.cccc.', 'c....c', 'c....c', 'c....c', 'c....c', '.cccc.'])
    for b in (0, 1): add('STAR' if b == 0 else None, star(b), ['W' if b else 't'])
    return out
