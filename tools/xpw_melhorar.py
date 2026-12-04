#!/usr/bin/env python3
"""Reconverte walls/*.xpw (XPW1) para 640x360 com upscale Lanczos, leve suavizacao de blocos e realce.
Uso: python3 xpw_melhorar.py pasta_entrada pasta_saida [qualidade=90]"""
import io, struct, sys, os
from multiprocessing import Pool
from PIL import Image, ImageFilter
W, H = 640, 360

def conv(args):
    src, dst, q = args
    d = open(src, 'rb').read()
    assert d[:4] == b'XPW1'
    n, ms = struct.unpack('>II', d[4:12])
    at, out = 12, [b'XPW1', struct.pack('>II', n, ms)]
    for _ in range(n):
        (ln,) = struct.unpack('>I', d[at:at+4]); at += 4
        im = Image.open(io.BytesIO(d[at:at+ln])).convert('RGB'); at += ln
        if im.size != (W, H):
            im = im.filter(ImageFilter.GaussianBlur(0.5))  # apaga blocos do JPEG antigo
            im = im.resize((W, H), Image.LANCZOS)
        im = im.filter(ImageFilter.UnsharpMask(radius=1.2, percent=70, threshold=2))
        b = io.BytesIO(); im.save(b, 'JPEG', quality=q, subsampling=0, optimize=True)
        out += [struct.pack('>I', len(b.getvalue())), b.getvalue()]
    open(dst, 'wb').write(b''.join(out))
    return os.path.basename(src), os.path.getsize(dst)

if __name__ == '__main__':
    a, b = sys.argv[1], sys.argv[2]
    q = int(sys.argv[3]) if len(sys.argv) > 3 else 90
    os.makedirs(b, exist_ok=True)
    jobs = [(os.path.join(a, f), os.path.join(b, f), q) for f in sorted(os.listdir(a)) if f.endswith('.xpw')]
    with Pool() as p:
        r = p.map(conv, jobs)
    print(len(r), 'arquivos,', sum(s for _, s in r) // 1048576, 'MB; maior', max(s for _, s in r) // 1024, 'KB')
