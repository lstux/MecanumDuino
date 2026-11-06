#!/usr/bin/env python3
"""Lecture d'un lidar au protocole YDLidar (X2/X2L et compatibles) sur port série.

Le lidar émet en continu à 115200 bauds, sans commande. Trame :
  AA 55 | CT | LSN | FSA(u16) | LSA(u16) | CS(u16) | LSN x Si(u16)    (little endian)
  CT bit0 = début de tour ; angle = (FSA >> 1) / 64 ° ; distance = Si / 4 mm (0 = pas de mesure)
  CS = XOR des mots 16 bits : 0x55AA, FSA, (LSN<<8 | CT), LSA, Si...

Usage :
  tools/lidar_ydlidar.py [--port /dev/ttyUSB0] [--revs 20]      # stats par tour
  tools/lidar_ydlidar.py --svg scan.svg                          # dessine un tour
  tools/lidar_ydlidar.py --raw capture.bin --seconds 10          # capture brute (rejouable dans lidar_viewer.html)
Dépendance : pyserial.
"""
import argparse
import struct
import sys

import serial

HEADER = b"\xaa\x55"


def frames(ser):
    """Génère (ct, fsa, lsa, samples) pour chaque trame au checksum valide."""
    buf = b""
    while True:
        buf += ser.read(4096)
        while True:
            i = buf.find(HEADER)
            if i < 0:
                buf = buf[-1:]
                break
            if len(buf) < i + 10:
                buf = buf[i:]
                break
            ct, lsn = buf[i + 2], buf[i + 3]
            fsa, lsa, cs = struct.unpack_from("<HHH", buf, i + 4)
            end = i + 10 + 2 * lsn
            if len(buf) < end:
                buf = buf[i:]
                break
            samples = struct.unpack_from("<%dH" % lsn, buf, i + 10)
            x = 0x55AA ^ fsa ^ ((lsn << 8) | ct) ^ lsa
            for s in samples:
                x ^= s
            if x != cs:
                buf = buf[i + 2:]
                continue
            buf = buf[end:]
            yield ct, fsa, lsa, samples


def revolutions(ser):
    """Génère un tour complet à la fois : liste de (angle_deg, distance_mm)."""
    cur = None
    for ct, fsa, lsa, samples in frames(ser):
        if ct & 1:
            if cur is not None:
                yield cur
            cur = []
            continue
        if cur is None:
            continue
        a1 = (fsa >> 1) / 64.0
        span = (((lsa >> 1) / 64.0) - a1) % 360.0
        n = len(samples)
        for k, s in enumerate(samples):
            if s:
                cur.append(((a1 + span * k / max(n - 1, 1)) % 360.0, s / 4.0))


def write_svg(path, points, max_mm=5000):
    import math
    size, c = 600, 300
    scale = (c - 10) / max_mm
    rings = "".join(
        f'<circle cx="{c}" cy="{c}" r="{r * scale:.0f}" fill="none" stroke="#ccc"/>'
        f'<text x="{c + 3}" y="{c - r * scale + 12:.0f}" font-size="10" fill="#888">{r // 1000} m</text>'
        for r in range(1000, max_mm + 1, 1000))
    dots = "".join(
        f'<circle cx="{c + d * scale * math.sin(math.radians(a)):.1f}" '
        f'cy="{c - d * scale * math.cos(math.radians(a)):.1f}" r="2" fill="#d33"/>'
        for a, d in points if d <= max_mm)
    with open(path, "w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}">'
                f'<rect width="100%" height="100%" fill="white"/>{rings}'
                f'<line x1="{c}" y1="{c}" x2="{c}" y2="10" stroke="#39f"/>'
                f'<text x="{c + 4}" y="20" font-size="11" fill="#39f">0°</text>'
                f'<circle cx="{c}" cy="{c}" r="4" fill="#000"/>{dots}</svg>')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="/dev/ttyUSB0")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--revs", type=int, default=20, help="nombre de tours à afficher")
    ap.add_argument("--svg", help="enregistre un tour en SVG et quitte")
    ap.add_argument("--raw", help="enregistre les octets bruts du port dans ce fichier et quitte")
    ap.add_argument("--seconds", type=float, default=10, help="durée de la capture brute")
    args = ap.parse_args()

    with serial.Serial(args.port, args.baud, timeout=0.5) as ser:
        if args.raw:
            import time
            end = time.time() + args.seconds
            with open(args.raw, "wb") as f:
                while time.time() < end:
                    f.write(ser.read(4096))
            print(f"capture -> {args.raw}")
            return
        revs = revolutions(ser)
        next(revs)  # premier tour souvent incomplet
        if args.svg:
            pts = next(revs)
            write_svg(args.svg, pts)
            print(f"{len(pts)} points -> {args.svg}")
            return
        for _ in range(args.revs):
            pts = next(revs)
            ds = sorted(d for _, d in pts)
            if not ds:
                print("tour vide")
                continue
            front = [d for a, d in pts if a < 15 or a > 345]
            print(f"{len(pts):4d} pts | min {ds[0]:6.0f} mm | médiane {ds[len(ds) // 2]:6.0f} mm"
                  f" | devant (±15°) {min(front) if front else float('nan'):6.0f} mm")


if __name__ == "__main__":
    sys.exit(main())
