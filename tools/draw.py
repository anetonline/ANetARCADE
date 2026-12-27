"""ANetCRAFT -- drawing: a picture in units of a sixteenth of a block, drawn
four times as fine and averaged down to each size of character cell."""
import numpy as np
from PIL import Image
S = 4
def rng(*k): return np.random.default_rng(abs(hash(k)) % (1 << 32) if not all(isinstance(i, int) for i in k) else list(k))
def noise(w, h, cell, seed, wrap=True):
    """smooth noise, -1..1, that repeats at its edges; cell in units"""
    W, H = w * S, h * S; gw, gh = max(1, round(w / cell)), max(1, round(h / cell)); g = np.random.default_rng(seed).random((gh, gw)) * 2 - 1
    y = np.arange(H) / H * gh; x = np.arange(W) / W * gw; iy, ix = y.astype(int), x.astype(int); fy, fx = y - iy, x - ix; fy = (fy * fy * (3 - 2 * fy))[:, None]; fx = (fx * fx * (3 - 2 * fx))[None]
    a = g[iy % gh][:, ix % gw]; b = g[iy % gh][:, (ix + 1) % gw]; c = g[(iy + 1) % gh][:, ix % gw]; d = g[(iy + 1) % gh][:, (ix + 1) % gw]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy
def grain(w, h, seed, cell=1): return np.kron(np.random.default_rng(seed).random((int(h / cell), int(w / cell))) * 2 - 1, np.ones((int(S * cell), int(S * cell))))

class Pic:
    def __init__(s, w=16, h=16, col=None):
        s.w, s.h = w, h; s.c = np.zeros((h * S, w * S, 3)); s.a = np.zeros((h * S, w * S)); s.y, s.x = (np.mgrid[0:h * S, 0:w * S] + .5) / S
        if col is not None: s.c[:] = col; s.a[:] = 1
    def put(s, m, col, shade=None):
        """color where the mask is; shade: a field, 1 = as it is"""
        col = np.broadcast_to(np.asarray(col, float), s.c.shape); s.c[m] = (col if shade is None else col * shade[..., None])[m]; s.a[m] = 1; return s
    def cut(s, m): s.a[m] = 0; return s
    def rect(s, x, y, w, h, col, shade=None): return s.put(s.R(x, y, w, h), col, shade)
    def R(s, x, y, w, h): return (s.x >= x) & (s.x < x + w) & (s.y >= y) & (s.y < y + h)
    def oval(s, cx, cy, rx, ry, col, shade=None): return s.put(s.O(cx, cy, rx, ry), col, shade)
    def O(s, cx, cy, rx, ry): return ((s.x - cx) / rx) ** 2 + ((s.y - cy) / ry) ** 2 < 1
    def line(s, x0, y0, x1, y1, r, col):
        dx, dy = x1 - x0, y1 - y0; t = np.clip(((s.x - x0) * dx + (s.y - y0) * dy) / (dx * dx + dy * dy + 1e-9), 0, 1); return s.put(np.hypot(s.x - x0 - t * dx, s.y - y0 - t * dy) < r, col)
    def poly(s, pts, col):
        m = np.zeros(s.a.shape, bool)
        for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
            if y0 != y1: m ^= ((s.y > min(y0, y1)) & (s.y <= max(y0, y1))) & (s.x < x0 + (s.y - y0) * (x1 - x0) / (y1 - y0))
        return s.put(m, col)
    def mul(s, f): s.c *= (f[..., None] if isinstance(f, np.ndarray) else f); return s
    def bevel(s, x=0, y=0, w=16, h=16, up=1.22, down=.7, t=1):
        """a lit top and left edge, a shaded bottom and right one"""
        for m, k in ((s.R(x, y, w, t), up), (s.R(x, y, t, h), (up + 1) / 2), (s.R(x, y + h - t, w, t), down), (s.R(x + w - t, y, t, h), (down + 1) / 2)): s.c[m] *= k
        return s
    def round(s, up=.32, down=.34):
        """shades a cut-out shape as if it stood out: light from the upper left"""
        a = np.pad(s.a > .5, 6); f = np.ones(s.a.shape)
        for d in range(1, 7): f += np.where(~a[6 - d:6 - d + s.a.shape[0], 6 - (d + 1) // 2:6 - (d + 1) // 2 + s.a.shape[1]], up / 6, 0); f -= np.where(~a[6 + d:6 + d + s.a.shape[0], 6 + (d + 1) // 2:6 + (d + 1) // 2 + s.a.shape[1]], down / 6, 0)
        s.c *= f[..., None]; return s
    def outline(s, k=.35):
        a = s.a > .5; p = np.pad(a, S); e = np.zeros_like(a)
        for dx, dy in ((S // 2, 0), (-S // 2, 0), (0, S // 2), (0, -S // 2)): e |= ~p[S + dy:S + dy + a.shape[0], S + dx:S + dx + a.shape[1]]
        s.c[a & e] *= k; return s
    def flip(s): p = Pic(s.w, s.h); p.c = s.c[:, ::-1].copy(); p.a = s.a[:, ::-1].copy(); return p
    def copy(s): p = Pic(s.w, s.h); p.c = s.c.copy(); p.a = s.a.copy(); return p
    def over(s, q, x, y):
        """q laid on top, at (x, y) in units"""
        X, Y = round(x * S), round(y * S); h, w = q.a.shape; x0, y0, x1, y1 = max(0, X), max(0, Y), min(s.a.shape[1], X + w), min(s.a.shape[0], Y + h)
        if x1 > x0 and y1 > y0: k = q.a[y0 - Y:y1 - Y, x0 - X:x1 - X] > .5; s.c[y0:y1, x0:x1][k] = q.c[y0 - Y:y1 - Y, x0 - X:x1 - X][k]; s.a[y0:y1, x0:x1][k] = 1
        return s
    def done(s, sx, sy, light=1., tint=None):
        """(rgb, mask or None) at this cell's size"""
        W, H = max(1, round(s.w * sx)), max(1, round(s.h * sy)); a = Image.fromarray((s.a * 255).astype(np.uint8)).resize((W, H), Image.BOX); a = np.asarray(a) / 255.
        c = np.stack([np.asarray(Image.fromarray((s.c[..., i] * s.a).astype(np.float32)).resize((W, H), Image.BOX)) for i in range(3)], -1) / np.maximum(a, .01)[..., None]
        c = c * light
        if tint is not None: c = c * (1 - tint[3]) + np.array(tint[:3]) * tint[3]
        return np.clip(c + .5, 0, 255).astype(np.uint8), None if a.min() > .99 else a >= .5
