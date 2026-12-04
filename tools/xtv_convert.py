#!/usr/bin/env python3
"""Converte qualquer vídeo em .xtv + .mp3 para a TV do XPlayer.

Uso:  python3 tools/xtv_convert.py video.mp4 saida/nome_do_video [--fps 24] [--qualidade 5]
Gera: saida/nome_do_video.xtv  e  saida/nome_do_video.mp3
Requer: ffmpeg no PATH.

Formato .xtv (big-endian): "XTV1", largura(256), altura(144), fps, quadros,
depois quadros+1 posições (a partir do início do arquivo) e os JPEGs em sequência.
O .mp3 tem de ser MPEG-1 Layer 3, 48 kHz, taxa fixa (CBR), sem tag ID3 nem cabeçalho Xing.
"""
import argparse, glob, os, struct, subprocess, sys, tempfile

W, H = 256, 144
MAX_FRAME = 256 * 1024

def run(cmd):
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("entrada")
    ap.add_argument("saida", help="caminho sem extensão")
    ap.add_argument("--fps", type=int, default=24)
    ap.add_argument("--qualidade", type=int, default=5, help="JPEG 2 (melhor) a 31 (pior)")
    ap.add_argument("--kbps", type=int, default=128, help="bitrate do MP3 (CBR)")
    a = ap.parse_args()
    if not 1 <= a.fps <= 60:
        sys.exit("fps deve ficar entre 1 e 60")
    os.makedirs(os.path.dirname(os.path.abspath(a.saida)), exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        vf = (f"fps={a.fps},scale={W}:{H}:force_original_aspect_ratio=decrease,"
              f"pad={W}:{H}:(ow-iw)/2:(oh-ih)/2:black,setsar=1")
        run(["ffmpeg", "-y", "-i", a.entrada, "-an", "-vf", vf, "-c:v", "mjpeg",
             "-pix_fmt", "yuvj420p", "-q:v", str(a.qualidade), f"{tmp}/f%07d.jpg"])
        files = sorted(glob.glob(f"{tmp}/f*.jpg"))
        if not files:
            sys.exit("ffmpeg não gerou quadros")
        datas = [open(f, "rb").read() for f in files]
        big = [i for i, d in enumerate(datas) if len(d) > MAX_FRAME]
        if big:
            sys.exit(f"quadro {big[0]} passa de 256 KB; use --qualidade maior (ex.: 8)")
        n = len(datas)
        pos, p = [], 20 + 4 * (n + 1)
        for d in datas:
            pos.append(p)
            p += len(d)
        pos.append(p)
        with open(a.saida + ".xtv", "wb") as out:
            out.write(b"XTV1" + struct.pack(">IIII", W, H, a.fps, n))
            out.write(struct.pack(f">{n + 1}I", *pos))
            for d in datas:
                out.write(d)
    run(["ffmpeg", "-y", "-i", a.entrada, "-vn", "-ac", "2", "-ar", "48000",
         "-c:a", "libmp3lame", "-b:a", f"{a.kbps}k", "-write_xing", "0",
         "-id3v2_version", "0", "-write_id3v1", "0", a.saida + ".mp3"])
    print(f"OK: {a.saida}.xtv ({n} quadros, {a.fps} fps) + {a.saida}.mp3")

if __name__ == "__main__":
    main()
