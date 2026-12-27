"""A-Net Arcade -- the room: six cabinets under a neon sign (80 x 24 cells)."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from draw import Pic, S, noise
import hopper_art as H
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def text(p, s, cx, cy, size, col, glow=None):
    f = ImageFont.truetype(FONT, int(size * S)); im = Image.new('L', (p.a.shape[1], p.a.shape[0])); d = ImageDraw.Draw(im); d.text((cx * S, cy * S), s, 255, font=f, anchor='mm')
    if glow:
        from PIL import ImageFilter
        for r, k in ((9, .8), (4, .7)): g = np.asarray(im.filter(ImageFilter.GaussianBlur(r * S))) / 255.; p.c += g[..., None] * np.array(glow) * k * 1.6
    m = np.asarray(im) / 255.; p.c = p.c * (1 - m[..., None]) + np.array(col) * m[..., None]; return p
def scr_hopper(p, x, y, w, h):
    f = H.field().done(w / 640 * S, h / 352 * S)[0]; paste(p, f, x, y)
    for n, u, v in ((H.log(96), 8, 14), (H.car((210, 48, 60)), 40, 48), (H.frog(0), 27, 56)): p.over(small(n, .42), x + u, y + v)
def paste(p, a, x, y): p.c[int(y * S):int(y * S) + a.shape[0], int(x * S):int(x * S) + a.shape[1]] = a
def small(q, k):
    a, m = q.done(S * k, S * k); r = Pic(1, 1); r.c = a.astype(float); r.a = (np.ones(a.shape[:2]) if m is None else m).astype(float); return r
def scr_swarm(p, x, y, w, h):
    p.rect(x, y, w, h, (6, 6, 22)); r = np.random.default_rng(2)
    for i in range(24): p.oval(x + 2 + r.random() * (w - 4), y + 2 + r.random() * (h - 4), .6, .6, (200, 210, 255))
    for j in range(3):
        for i in range(5): X, Y = x + 10 + i * 13, y + 11 + j * 11; c = ((240, 70, 90), (80, 200, 250), (250, 200, 60))[j]; p.oval(X, Y, 3, 3.4, c); p.poly([(X - 6, Y - 4), (X - 2, Y), (X - 6, Y + 4)], c); p.poly([(X + 6, Y - 4), (X + 2, Y), (X + 6, Y + 4)], c); p.oval(X, Y - 1, 1, 1, (20, 20, 40))
    X = x + w / 2; p.poly([(X, y + h - 15), (X + 7, y + h - 4), (X - 7, y + h - 4)], (230, 236, 250)); p.rect(X - .8, y + h - 27, 1.6, 9, (120, 255, 160))
def scr_paddle(p, x, y, w, h):
    p.rect(x, y, w, h, (8, 26, 22)); [p.rect(x + w / 2 - .8, y + 3 + i * 8, 1.6, 4, (90, 170, 140)) for i in range(int(h // 8))]
    p.rect(x + 5, y + 20, 3.4, 20, (90, 240, 200)); p.rect(x + w - 8.4, y + 36, 3.4, 20, (255, 140, 90)); p.oval(x + 46, y + 34, 3, 3, (255, 255, 255)); [p.oval(x + 42 - i * 4, y + 32 - i * 2, 2.4 - i * .5, 2.4 - i * .5, (110 - 20 * i, 150 - 24 * i, 140 - 24 * i)) for i in range(4)]
def scr_bridge(p, x, y, w, h):
    t = ((p.y - y) / h).clip(0, 1); m = p.R(x, y, w, h); p.put(m, (250, 170, 110), 1.15 - .5 * t); p.rect(x, y + h * .6, w, h * .4, (26, 96, 170)); p.rect(x, y + h * .5, 11, h * .5, (70, 140, 60)); p.rect(x + w - 11, y + h * .5, 11, h * .5, (70, 140, 60))
    for i in range(3): X = x + 20 + i * 18; p.oval(X, y + h * .62, 7, 5, (80, 160, 80)); p.oval(X + 7, y + h * .6, 2.6, 2.2, (130, 200, 90))
    X = x + 38; Y = y + h * .5; p.line(X, Y - 10, X, Y, 1.8, (40, 60, 160)); p.oval(X, Y - 14, 3, 3, (250, 206, 160)); p.rect(X - 4, Y - 23, 8, 6, (170, 110, 60))
def scr_manhole(p, x, y, w, h):
    p.rect(x, y, w, h, (110, 116, 128)); p.rect(x, y, w, h * .3, (170, 200, 226)); [p.rect(x + i * 19, y + h * (.05 + .05 * (i % 2)), 16, h * .3, (120 + i * 12, 96, 110)) for i in range(4)]
    for i, j in ((.3, .52), (.72, .52), (.3, .84), (.72, .84)): p.oval(x + w * i, y + h * j, 9, 4.4, (30, 30, 36))
    X, Y = x + w * .5, y + h * .72; p.line(X, Y - 8, X, Y, 2.2, (240, 130, 40)); p.oval(X, Y - 12, 3.2, 3.2, (250, 206, 160)); p.rect(X - 3.6, Y - 16, 7.2, 2.6, (250, 210, 40)); p.oval(X + 9, Y - 5, 6, 3, (170, 176, 190))
def scr_muncher(p, x, y, w, h):
    p.rect(x, y, w, h, (4, 4, 16)); c = (60, 90, 250)
    for X, Y, W_, H_ in ((6, 8, 20, 14), (42, 8, 20, 14), (6, 32, 12, 18), (50, 32, 12, 18), (26, 34, 16, 12), (6, 60, 20, 10), (42, 60, 20, 10)): p.rect(x + X, y + Y, W_, H_, c); p.rect(x + X + 1.4, y + Y + 1.4, W_ - 2.8, H_ - 2.8, (4, 4, 16))
    [p.oval(x + 4 + i * 6.4, y + 27, .9, .9, (255, 230, 190)) for i in range(5, 11)]
    X, Y = x + 27, y + 27; p.oval(X, Y, 5.6, 5.6, (90, 230, 120)); p.cut(p.x < 0); p.poly([(X, Y), (X + 6, Y - 4), (X + 6, Y + 4)], (4, 4, 16)); p.oval(X, Y - 3, 1, 1, (10, 10, 10))
    X, Y = x + 46, y + 55; p.oval(X, Y, 5, 5, (255, 120, 190)); p.rect(X - 5, Y, 10, 5, (255, 120, 190)); p.oval(X - 2, Y - 1, 1.6, 2, (255, 255, 255)); p.oval(X + 2, Y - 1, 1.6, 2, (255, 255, 255))
CABS = [('HOPPER', (60, 190, 70), scr_hopper), ('STAR SWARM', (120, 90, 240), scr_swarm), ('PADDLE BATTLE', (30, 180, 170), scr_paddle), ('TURTLE BRIDGE', (240, 140, 50), scr_bridge), ('MANHOLE', (220, 70, 80), scr_manhole), ('DOT MUNCHER', (240, 200, 40), scr_muncher)]
def room():
    p = Pic(640, 384, (18, 14, 34)); wall = 1.25 - np.abs(p.x - 320) / 700; p.c *= wall[..., None]
    for i in range(41): p.rect(i * 16, 0, .8, 236, (26, 21, 46))
    # carpet, in perspective
    m = p.y >= 236; z = 90 / (p.y - 214).clip(1); u = (p.x - 320) * z / 26; v = z * 7; p.put(m, (36, 20, 66)); p.put(m & (np.abs((u + v) % 2 - 1) < .09), (190, 60, 170)); p.put(m & (np.abs((u - v) % 2 - 1) < .09), (50, 170, 200)); p.put(m & (np.hypot((u % 2 - 1), (v % 2 - 1)) < .2), (240, 190, 60)); p.c[m] *= (.34 + .4 * ((p.y - 236) / 148))[m][..., None]
    for i, (name, col, scr) in enumerate(CABS):
        x = 14 + i * 104; y = 78; c = np.array(col, float); dk = tuple(c * .34); md = tuple(c * .62)
        g = np.exp(-(((p.x - x - 46) / 62) ** 2 + ((p.y - 306) / 22) ** 2)); p.c += (g * .55)[..., None] * c                       # its light on the carpet
        p.oval(x + 46, 296, 50, 7, (8, 6, 16))
        p.poly([(x, y + 6), (x + 92, y + 6), (x + 92, y + 40), (x + 88, y + 116), (x + 96, y + 142), (x + 92, y + 218), (x, y + 218), (x - 4, y + 142), (x + 4, y + 116), (x, y + 40)], dk)
        p.rect(x + 2, y + 2, 88, 24, md); p.rect(x + 4, y + 4, 84, 20, tuple(np.minimum(255, c * 1.15 + 20))); w = name.split()
        if len(w) == 1: text(p, name, x + 46, y + 14.4, 14, (20, 12, 30))
        else: text(p, w[0], x + 46, y + 9.6, 8.6, (20, 12, 30)); text(p, w[1], x + 46, y + 18.6, 8.6, (20, 12, 30))
        p.rect(x + 6, y + 30, 80, 84, (10, 10, 14)); scr(p, x + 10, y + 34, 72, 76); q = p.R(x + 10, y + 34, 72, 76); p.c[q] *= (1.06 + .16 * ((p.x - x) + (p.y - y) < 74))[q][..., None]; p.c[q] *= (.93 + .07 * np.sin(p.y * np.pi))[q][..., None]
        p.poly([(x + 2, y + 118), (x + 90, y + 118), (x + 96, y + 140), (x - 4, y + 140)], md); p.poly([(x - 4, y + 140), (x + 96, y + 140), (x + 95, y + 146), (x - 3, y + 146)], tuple(c * .2))
        p.line(x + 22, y + 131, x + 22, y + 122, 1.5, (180, 184, 196)); p.oval(x + 22, y + 120, 4, 4, (232, 40, 50)); p.oval(x + 21, y + 118.8, 1.2, 1.2, (255, 190, 190))
        for k, b in enumerate(((250, 220, 60), (70, 220, 120), (80, 170, 250))): p.oval(x + 50 + k * 13, y + 130 - k % 2 * 3, 4.4, 3, tuple(v * .5 for v in b)); p.oval(x + 50 + k * 13, y + 129 - k % 2 * 3, 4, 2.6, b)
        p.rect(x + 14, y + 156, 64, 44, tuple(c * .24)); p.bevel(x + 14, y + 156, 64, 44, 1.5, .5, 1)
        for k in (0, 1): p.rect(x + 22 + k * 28, y + 163, 20, 26, (24, 22, 30)); p.rect(x + 30.6 + k * 28, y + 167, 2.8, 9, (250, 150, 40)); p.rect(x + 25 + k * 28, y + 181, 14, 5, (8, 8, 10))
        p.rect(x, y + 6, 1.6, 212, tuple(np.minimum(255, c * .9))); p.rect(x + 90.4, y + 6, 1.6, 212, tuple(c * .5))
    p.c[p.y > 300] *= .5
    for w, col in ((2.2, (40, 120, 200)), (1., (150, 236, 255))): p.put(np.abs(np.maximum(np.abs(p.x - 320) - 236, np.abs(p.y - 36) - 24)) < w, col)
    g = np.exp(-(np.maximum(0, np.abs(p.x - 320) - 200) / 90) ** 2 - ((p.y - 38) / 46) ** 2); p.c += (g * .32)[..., None] * np.array((150, 40, 150))
    text(p, 'A-NET  ARCADE', 320, 37, 38, (255, 236, 250), (255, 50, 170))
    p.a[:] = 1; return p
TINY = {'A': ('.#.', '#.#', '###', '#.#', '#.#'), '-': ('...', '...', '###', '...', '...'), 'N': ('#..#', '##.#', '#.##', '#..#', '#..#'), 'E': ('###', '#..', '##.', '#..', '###'), 'T': ('###', '.#.', '.#.', '.#.', '.#.'), 'R': ('##.', '#.#', '##.', '#.#', '#.#'), 'C': ('.##', '#..', '#..', '#..', '.##'), 'D': ('##.', '#.#', '#.#', '#.#', '##.'), ' ': ('..',) * 5}
def flat():
    """the room in plain colors, 80 x 48"""
    g = [['k'] * 80 for _ in range(48)]
    def box(x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w): g[j][i] = c
    box(10, 0, 60, 8, 'c'); box(11, 1, 58, 6, 'k'); s = 'A-NET ARCADE'; w = sum(len(TINY[c][0]) + 1 for c in s) - 1; x = (80 - w) // 2
    for c in s:
        for j in range(5):
            for i, q in enumerate(TINY[c][j]):
                if q == '#': g[j + 1 + (j > 9)][x + i] = 'P' if j < 2 else 'p'
        x += len(TINY[c][0]) + 1
    pics = [['VVVVVVVVV', 'VVnnnnVVV', 'VVVVVVVVV', 'HHHHHHHHH', 'sssssrrrs', 'sssssssss', 'syyysssss', 'ssssgssss', 'HHHHgHHHH'], ['kkkkkkkkk', 'krkrkrkrk', 'kkckckckk', 'kykykykyk', 'kkkkkkkkk', 'kkkkgkkkk', 'kkkkkkkkk', 'kkkkWkkkk', 'kkkWWWkkk'],
            ['kkkktkkkk', 'gkkkkkkkk', 'gkkktkkkk', 'gkkkkkkkk', 'kkkktWkkk', 'kkkkkkkko', 'kkkktkkko', 'kkkkkkkko', 'kkkktkkkk'], ['TTTTTTTTT', 'TTTTnTTTT', 'TTTTYTTTT', 'TTTTBTTTT', 'HTTTBTTTH', 'HHgvgvgHH', 'HHvvvvvHH', 'HHvvvvvHH', 'HHvvvvvHH'],
            ['CCCCCCCCC', 'aaCnnCaaC', 'aaCnnCaaC', 'ttttttttt', 'tkkkykkkt', 'ttttottta'[:9], 'ttttottSS', 'tkkkttkkk'[:9], 'ttttttttt'], ['BBBBBBBBB', 'BkkkkkkkB', 'BkBBkBBkB', 'BkkkkkkkB', 'BkyYkYkYB', 'BkBBkBBkB', 'BkkkpkkkB', 'BkBBkBBkB', 'BBBBBBBBB']]
    for i, c in enumerate('gmcoRy'):
        x = 2 + i * 13; box(x, 9, 11, 4, c); box(x, 13, 11, 11, c)
        for j in range(9):
            for k in range(9): g[14 + j][x + 1 + k] = pics[i][j][k]
        box(x - 1, 24, 13, 3, c); g[24][x + 2] = g[25][x + 2] = 'S'; g[24][x + 2] = 'r' if c != 'R' else 'W'; g[25][x + 6] = 'Y'; g[25][x + 8] = 'W'; box(x - 1, 27, 13, 1, 'D')
        box(x, 28, 11, 9, 'E' if c == 'g' else 'w' if c == 'm' else 'b' if c == 'c' else 'q' if c == 'o' else 'R' if c == 'R' else 'N'); box(x + 2, 30, 7, 5, 'k')
        for k in (3, 7): g[31][x + k] = 'o'; g[32][x + k] = 'o'
    return [''.join(r) for r in g]
def sprites():
    p = Pic(104, 226); d = np.maximum(np.abs(p.x - 52) - 48, np.abs(p.y - 113) - 109); p.put(np.abs(d) < 2.6, (255, 236, 90)); p.put(np.abs(d) < 1, (255, 255, 230)); return [('PICK', p, None)]
