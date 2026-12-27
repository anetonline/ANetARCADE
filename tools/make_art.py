#!/usr/bin/env python3
"""A-Net Arcade -- all the art: writes src/hd_data.c and src/hd.h.

  python3 tools/make_art.py [--png DIR]          (--png: also save the sheets, to look at)

Needs numpy, Pillow, DejaVu fonts and cjxl (libjxl-tools).  *_art.py draw the
pictures for each game, draw.py is the brush.

HD: one sheet of sprites and a few whole pictures, for each size of character
cell SyncTERM's screen modes have, as JPEG XL (for SyncTERMs that decode it)
and PPM (for the rest), and a PBM mask: SyncTERM ignores a JXL's alpha.  PPM
samples are BT.709-encoded (SyncTERM decodes them so), the JXL is sRGB.
Half blocks: the same pictures, an eighth the size; sprites have a small
version drawn by hand where one is given."""
import hashlib, pathlib, subprocess, sys, tempfile, zlib
from multiprocessing import Pool
import numpy as np
from PIL import Image
import hopper_art, lobby_art, swarm_art, paddle_art, bridge_art, manhole_art, muncher_art
ROOT = pathlib.Path(__file__).resolve().parent.parent
CELLS = [(8, 16), (9, 16), (8, 14), (8, 8)]; SHEET_W = 1024
PICS = [('ROOM', lobby_art.room), ('HOPPER', hopper_art.field), ('SWARM', swarm_art.field), ('PADDLE', paddle_art.field), ('BRIDGE', bridge_art.field), ('MANHOLE', manhole_art.field)] + [('MAZE%d' % (k + 1), [muncher_art.maze1, muncher_art.maze2, muncher_art.maze3, muncher_art.maze4][k]) for k in range(4)]
FLAT = dict(ROOM=lobby_art.flat, HOPPER=hopper_art.flat, SWARM=swarm_art.flat, PADDLE=paddle_art.flat, BRIDGE=bridge_art.flat, MANHOLE=manhole_art.flat, **{'MAZE%d' % (k + 1): (lambda k=k: muncher_art.flat(k)) for k in range(4)}); SHARP = {(n, y) for n in ('ROOM', 'MAZE1', 'MAZE2', 'MAZE3', 'MAZE4') for y in range(48)}      # these rows of the flat picture in 24-bit too
# letter: (rgb, xterm color, DOS color); the small sprites and the flat pictures are drawn in these
PALETTE = dict(K=((5, 5, 16), 16, 0), k=((20, 20, 26), 234, 0), W=((246, 248, 250), 231, 15), g=((74, 206, 64), 40, 10), L=((190, 246, 110), 155, 14), p=((236, 90, 170), 205, 13), P=((255, 200, 230), 218, 15), r=((226, 48, 56), 160, 12), C=((200, 236, 255), 195, 15), c=((56, 190, 206), 44, 11),
    b=((40, 70, 120), 24, 1), y=((252, 200, 40), 220, 14), Y=((255, 246, 170), 229, 15), o=((248, 120, 32), 208, 12), B=((48, 110, 214), 27, 9), R=((210, 50, 50), 161, 4), n=((156, 100, 52), 130, 6), N=((120, 72, 36), 94, 6), d=((110, 68, 34), 94, 6), T=((226, 182, 118), 179, 14),
    a=((206, 84, 56), 166, 4), u=((96, 110, 170), 61, 8), e=((92, 146, 66), 64, 2), E=((60, 104, 46), 22, 2), v=((28, 88, 168), 25, 1), V=((44, 112, 196), 26, 1), h=((42, 116, 44), 28, 2), H=((62, 138, 52), 34, 2), s=((52, 53, 60), 236, 0), S=((200, 200, 206), 250, 7), t=((150, 146, 140), 245, 8), m=((130, 80, 220), 98, 5), D=((58, 50, 84), 238, 8), q=((150, 60, 20), 130, 6), w=((120, 40, 150), 90, 5))
PAL = {k: v[0] for k, v in PALETTE.items()}
_sprites = []
def sprites():
    if _sprites: return _sprites
    out = _sprites
    for m in (lobby_art, hopper_art, swarm_art, paddle_art, bridge_art, manhole_art, muncher_art): out.extend(m.sprites())
    return out
def bt709(a):
    v = np.arange(256) / 255.; l = np.where(v <= .04045, v / 12.92, ((v + .055) / 1.055) ** 2.4); t = np.where(l < .018, 4.5 * l, 1.099 * l ** .45 - .099); return np.clip(np.round(t * 255), 0, 255).astype(np.uint8)[a]
def cjxl(rgb, d):
    with tempfile.TemporaryDirectory() as td:
        p = pathlib.Path(td); Image.fromarray(rgb).save(p / 'a.png'); subprocess.run(['cjxl', str(p / 'a.png'), str(p / 'a.jxl'), '-d', str(d), '-e', '8', '--quiet'], check=True, capture_output=True); return (p / 'a.jxl').read_bytes()
def deflate(b): c = zlib.compressobj(9, zlib.DEFLATED, -15, 9); return c.compress(b) + c.flush()
def ppm(rgb): return b'P6\n%d %d\n255\n' % (rgb.shape[1], rgb.shape[0]) + bt709(rgb).tobytes()
def sheet(cell):
    L = [p.done(cell[0] / 8, cell[1] / 16) for n, p, lo in sprites()]; L = [(a, np.ones(a.shape[:2], bool) if m is None else m) for a, m in L]
    order = sorted(range(len(L)), key=lambda i: (-L[i][0].shape[0], -L[i][0].shape[1])); pos = {}; sky = np.zeros(SHEET_W, int)
    for i in order:                                    # each as low as it will go, over the skyline so far
        h, w = L[i][0].shape[:2]; top = np.lib.stride_tricks.sliding_window_view(sky, w).max(1); x = int(np.argmin(top)); y = int(top[x]); pos[i] = (x, y); sky[x:x + w] = y + h
    H = int(sky.max()); rgb = np.zeros((H, SHEET_W, 3), np.uint8); mask = np.zeros((H, SHEET_W), bool)
    for i, (a, m) in enumerate(L): x, y = pos[i]; h, w = m.shape; rgb[y:y + h, x:x + w] = a; mask[y:y + h, x:x + w] = m
    return dict(cell=cell, rect=[(*pos[i], L[i][0].shape[1], L[i][0].shape[0]) for i in range(len(L))], ppm=ppm(rgb), jxl=cjxl(rgb, .6), pbm=b'P4\n%d %d\n' % (SHEET_W, H) + np.packbits(mask, 1).tobytes(), rgb=rgb, mask=mask)
def picture(i): return PICS[i][1]().done(1, 1)[0]
def small(p, lo):
    """an eighth the size: rows of 24-bit colors, 0 for nothing"""
    if lo:
        w, h = round(p.w / 8), round(p.h / 8); assert len(lo) == h and all(len(r) == w for r in lo), (lo, w, h)
        return w, h, [0 if ch == '.' else 0x1000000 | PAL[ch][0] << 16 | PAL[ch][1] << 8 | PAL[ch][2] for r in lo for ch in r]
    a, m = p.done(1 / 8, 1 / 8); m = np.ones(a.shape[:2], bool) if m is None else m
    return a.shape[1], a.shape[0], [0x1000000 | int(c[0]) << 16 | int(c[1]) << 8 | int(c[2]) if k else 0 for c, k in zip(a.reshape(-1, 3), m.reshape(-1))]
def cstr(b):
    """bytes as a C string, short: octal only where it must be"""
    out = []
    for i in range(0, len(b), 96):
        r = b[i:i + 96]; t = []
        for k, c in enumerate(r):
            digit = k + 1 < len(r) and 48 <= r[k + 1] <= 57
            t.append(chr(c) if 32 <= c < 127 and c not in (34, 92, 63) else '\\%03o' % c if digit else '\\%o' % c)
        out.append('"' + ''.join(t) + '"')
    return '\n'.join(out)
def main():
    png = pathlib.Path(sys.argv[sys.argv.index('--png') + 1]) if '--png' in sys.argv else None
    sprites()                                          # before the pool, so each worker has them
    with Pool() as p: a = p.map_async(picture, range(len(PICS))); SH = p.map(sheet, CELLS); IM = a.get()
    names = sprites(); tag = lambda b: hashlib.sha256(b).hexdigest()[:10]; out = ['/* A-Net Arcade -- the art.  Generated by tools/make_art.py: do not edit. */', '#include "hd.h"', '']; table = []; ptable = []
    if png: png.mkdir(parents=True, exist_ok=True); [Image.fromarray(im).save(png / (n.lower() + '.png')) for (n, f), im in zip(PICS, IM)]
    for s in SH:
        k = '%dX%d' % s['cell']; z = deflate(s['ppm']); out.append('static const HdRect RECT%s[HD_COUNT] = {\n%s\n};' % (k, ',\n'.join('    { %d, %d, %d, %d }' % r for r in s['rect'])))
        for n, v in (('PPMZ', z), ('PBM', s['pbm']), ('JXL', s['jxl'])): out.append('static const unsigned char %s%s[] =\n%s;' % (n, k, cstr(v)))
        table.append('    { %d, %d, RECT%s, "anetarcade-%s.ppm", "anetarcade-%s.pbm", "anetarcade-%s.jxl", PPMZ%s, PBM%s, JXL%s, %d, %d, %d, %d }' % (*s['cell'], k, tag(s['ppm']), tag(s['pbm']), tag(s['jxl']), k, k, k, len(z), len(s['ppm']), len(s['pbm']), len(s['jxl']))); row = []
        for (n, f), im in zip(PICS, IM):
            pic = np.asarray(Image.fromarray(im).resize((im.shape[1] * s['cell'][0] // 8, im.shape[0] * s['cell'][1] // 16), Image.LANCZOS)); j = cjxl(pic, 1.2); q = ppm(pic); z2 = deflate(q)
            out.append('static const unsigned char P%s%s[] =\n%s;\nstatic const unsigned char J%s%s[] =\n%s;' % (n, k, cstr(z2), n, k, cstr(j))); row.append('{ "anetarcade-%s.ppm", "anetarcade-%s.jxl", P%s%s, J%s%s, %d, %d, %d, %d, %d }' % (tag(q), tag(j), n, k, n, k, len(z2), len(q), len(j), pic.shape[1], pic.shape[0]))
        ptable.append('    { ' + ',\n      '.join(row) + ' }'); print('%s: %d sprites, sheet %dx%d, PPM %d (packed %d), PBM %d, JXL %d' % (k, len(names), SHEET_W, s['rgb'].shape[0], len(s['ppm']), len(z), len(s['pbm']), len(s['jxl'])))
        if png: v = s['rgb'].copy(); v[~s['mask']] = (90, 0, 90); Image.fromarray(v).save(png / ('sheet%s.png' % k))
    lo = []; idx = []
    for n, p, l in names: w, h, d = small(p, l); idx.append((w, h, len(lo))); lo += d
    out += ['static const unsigned LO[] = {'] + [','.join(map(str, lo[i:i + 16])) + ',' for i in range(0, len(lo), 16)] + ['};', 'const LoArt g_lo[HD_COUNT] = {', ',\n'.join('    { %d, %d, LO + %d, 0 }' % x for x in idx), '};']
    for (n, f), im in zip(PICS, IM):
        a = np.asarray(Image.fromarray(im).resize((80, im.shape[0] // 8), Image.BOX)).reshape(-1, 3); v = [0x1000000 | int(c[0]) << 16 | int(c[1]) << 8 | int(c[2]) for c in a]; rows = FLAT[n](); assert len(rows) == im.shape[0] // 8 and all(len(r) == 80 for r in rows), (n, len(rows), [len(r) for r in rows]); fl = ''.join(rows); rgb = lambda ch: 0x1000000 | PAL[ch][0] << 16 | PAL[ch][1] << 8 | PAL[ch][2]; v = [rgb(ch.lower() if 0 else ch) if (n, i // 80) in SHARP and ch != '.' else x for i, (x, ch) in enumerate(zip(v, fl))]; fl = fl.replace('.', 'k'); out += ['static const unsigned FLAT_%s[] = {' % n] + [','.join(str(rgb(ch)) for ch in fl[i:i + 16]) + ',' for i in range(0, len(fl), 16)] + ['};']; out += ['static const unsigned LO_%s[] = {' % n] + [','.join(map(str, v[i:i + 16])) + ',' for i in range(0, len(v), 16)] + ['};']
    out += ['const LoArt g_lo_picture[PIC_COUNT] = {', ',\n'.join('    { 80, %d, LO_%s, FLAT_%s }' % (im.shape[0] // 8, n, n) for (n, f), im in zip(PICS, IM)), '};', 'const Twin g_twin[TWINS] = {', ',\n'.join('    { %d, %d, %d }' % (0x1000000 | c[0] << 16 | c[1] << 8 | c[2], x, d) for c, x, d in PALETTE.values()), '};', 'const HdSheet g_hd_sheets[HD_SHEETS] = {', ',\n'.join(table), '};', 'const HdPicture g_hd_picture[HD_SHEETS][PIC_COUNT] = {', ',\n'.join(ptable), '};', 'const HdSheet *g_hds = &g_hd_sheets[0];', '']; (ROOT / 'src/hd_data.c').write_text('\n'.join(out))
    (ROOT / 'src/hd.h').write_text('\n'.join(['/* A-Net Arcade -- the art (src/hd_data.c).  Generated by tools/make_art.py: do not edit. */', '#ifndef AA_HD_H', '#define AA_HD_H', '', 'typedef struct { short x, y, w, h; } HdRect;', '', '/* where each group of sprites starts */', 'enum {'] + ['    HD_%s = %d,' % (n[0], i) for i, n in enumerate(names) if n[0]] + ['    HD_COUNT = %d' % len(names), '};', '/* the whole pictures */', 'enum { %s, PIC_COUNT };' % ', '.join('PIC_' + n for n, f in PICS), '',
        '/* one sheet for each size of SyncTERM character cell */', 'typedef struct {', '    int cw, ch;                                    /* the cell in pixels */', '    const HdRect *rect;                            /* [HD_COUNT] */', '    const char *ppm_file, *pbm_file, *jxl_file;    /* the names in the cache */', '    const unsigned char *ppmz, *pbm, *jxl;         /* ppmz: deflated */', '    unsigned ppmz_size, ppm_size, pbm_size, jxl_size;', '} HdSheet;',
        'typedef struct { const char *ppm_file, *jxl_file; const unsigned char *ppmz, *jxl; unsigned ppmz_size, ppm_size, jxl_size; int w, h; } HdPicture;', 'typedef struct { int w, h; const unsigned *px, *flat; } LoArt;       /* half-block pixels: a Color, 0 for nothing; flat: for 256 and 16 colors */', 'typedef struct { unsigned rgb; unsigned char x256, dos; } Twin;       /* hand-picked colors */', '#define TWINS %d' % len(PALETTE), 'extern const Twin g_twin[TWINS];', '#define HD_SHEETS %d' % len(CELLS), 'extern const HdSheet g_hd_sheets[HD_SHEETS];', 'extern const HdPicture g_hd_picture[HD_SHEETS][PIC_COUNT];', 'extern const HdSheet *g_hds;                           /* the one in use (caps.c) */', 'extern const LoArt g_lo[HD_COUNT], g_lo_picture[PIC_COUNT];', '', '#endif', '']))
if __name__ == '__main__': main()
