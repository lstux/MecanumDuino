#!/usr/bin/env python3
"""Usage : python3 tools/protoboard/telecommande_supermini.py docs/telecommande-supermini.json

Plan ProtoBoardDesigner de la télécommande S3 Super Mini, tracé à la main, avec contrôle des réseaux."""
import json, sys

# ---------- géométrie (même convention que l'app : tf = retournement puis quarts de tour) ----------
def tf(p, lx, ly):
    x, y = (-lx if p.get('f') else lx), ly
    for _ in range(p.get('r', 0)):
        x, y = -y, x
    return (p['x'] + x, p['y'] + y)

LIBPINS = {
    'esp32-s3-super-mini': [(0, i, n) for i, n in enumerate(['5V', 'GND', '3V3', 'IO13', 'IO12', 'IO11', 'IO10', 'IO9', 'IO8'])]
                         + [(6, i, n) for i, n in enumerate(['IO43', 'IO44', 'IO1', 'IO2', 'IO3', 'IO4', 'IO5', 'IO6', 'IO7'])],
    'oled-sh1106-i2c': [(i, 0, n) for i, n in enumerate(['GND', 'VCC', 'SCL', 'SDA'])],
    'bouton-poussoir-6mm': [(0, 0, '1a'), (2, 0, '2a'), (0, 2, '1b'), (2, 2, '2b')],
}

def pins_of(p):
    t = p['type']
    if t in LIBPINS:
        loc = LIBPINS[t]
    elif t in ('hdrM', 'hdrF'):
        loc = [(i, 0, str(i + 1)) for i in range(p['n'])]
    elif t == 'axial':
        loc = [(0, 0, '1'), (p['n'], 0, '2')]
    names = p.get('names') or []
    return {(names[i] if i < len(names) and names[i] else n): tf(p, x, y) for i, (x, y, n) in enumerate(loc)}


def part(id_, type_, x, y, r=0, label='', **kw):
    d = {'id': id_, 'type': type_, 'x': x, 'y': y, 'r': r, 'f': False, 'label': label, 'names': []}
    d.update(kw)
    return d

W, H = 17, 37
parts = [
    part('oled', 'oled-sh1106-i2c', 10, 12, r=2, label='OLED 1,3" (tête en bas)'),
    part('s3', 'esp32-s3-super-mini', 2, 20, r=3, label='S3 Super Mini'),
    part('elrs', 'hdrF', 2, 22, label='Module ELRS', n=3, rows=1, names=['5V', 'GND', 'CRSF']),
    part('up', 'bouton-poussoir-6mm', 8, 23, label='HAUT'),
    part('left', 'bouton-poussoir-6mm', 4, 27, label='GAUCHE'),
    part('ok', 'bouton-poussoir-6mm', 8, 27, label='OK'),
    part('right', 'bouton-poussoir-6mm', 12, 27, label='DROITE'),
    part('down', 'bouton-poussoir-6mm', 8, 31, label='BAS'),
]
P = {p['id']: pins_of(p) for p in parts}

C = {'GND': '#212121', '3V3': '#e53935', '5V': '#fb8c00', 'SDA': '#1e88e5', 'SCL': '#fdd835',
     'CRSF': '#8e24aa', 'BTN': '#43a047'}
W_ = []
def wire(net, *pts, col=None):
    W_.append({'id': f'{net.lower()}-{len(W_)}', 'net': net, 'c': col or C.get(net, C['BTN']), 'pts': [list(p) for p in pts]})

# I2C : droit vers l'OLED
wire('SDA', (7, 14), (7, 12))
wire('SCL', (8, 14), (8, 12))
# Alimentation de l'OLED par le dessous du module S3 puis le côté droit
wire('3V3', (4, 20), (4, 19), (12, 19), (12, 11), (9, 11), (9, 12))
wire('GND', (3, 20), (3, 18), (11, 18), (11, 12), (10, 12))
# Module ELRS
wire('5V', (2, 20), (2, 22))
wire('GND', (3, 20), (3, 22))
wire('CRSF', (5, 20), (5, 21), (4, 21), (4, 22))
# Masse des boutons : descente à gauche, rail en bas
wire('GND', (3, 22), (3, 29), (3, 35))
wire('GND', (3, 35), (8, 35), (12, 35))
wire('GND', (4, 29), (3, 29))                       # GAUCHE
wire('GND', (8, 33), (8, 35))                       # BAS
wire('GND', (10, 25), (11, 25), (11, 27), (12, 27)) # HAUT -> DROITE
wire('GND', (10, 27), (11, 27))                     # OK
wire('GND', (12, 29), (12, 35))                     # DROITE -> rail
# Boutons
wire('LEFT', (6, 20), (6, 27))
wire('UP', (8, 20), (8, 23))
wire('OK', (7, 20), (7, 27), (8, 27))
wire('DOWN', (9, 20), (9, 31), (10, 31))
wire('RIGHT', (10, 20), (10, 21), (15, 21), (15, 27), (14, 27))

nets = {
    'GND':  ['s3.GND', 'oled.GND', 'elrs.GND', 'up.2b', 'left.1b', 'ok.2a', 'right.1a', 'down.1b'],
    '3V3':  ['s3.3V3', 'oled.VCC'],
    '5V':   ['s3.5V', 'elrs.5V'],
    'SDA':  ['s3.IO4', 'oled.SDA'],
    'SCL':  ['s3.IO5', 'oled.SCL'],
    'CRSF': ['s3.IO13', 'elrs.CRSF'],
    'UP':   ['s3.IO10', 'up.1a'],
    'DOWN': ['s3.IO9', 'down.2a'],
    'LEFT': ['s3.IO12', 'left.2a'],
    'RIGHT':['s3.IO8', 'right.2a'],
    'OK':   ['s3.IO11', 'ok.1a'],
}
term = lambda t: P[t.split('.')[0]][t.split('.', 1)[1]]

# ---- contrôles ----
parent = {}
def find(a):
    while parent.get(a, a) != a: a = parent[a]
    return a
def union(a, b):
    ra, rb = find(a), find(b)
    if ra != rb: parent[ra] = rb
for w in W_:
    for q in w['pts'][1:]: union(tuple(w['pts'][0]), tuple(q))
for b in ('up', 'left', 'ok', 'right', 'down'):
    union(P[b]['1a'], P[b]['1b']); union(P[b]['2a'], P[b]['2b'])
for net, ts in nets.items():
    assert len({find(term(t)) for t in ts}) == 1, f'{net} non relié'
roots = {net: find(term(ts[0])) for net, ts in nets.items()}
assert len(set(roots.values())) == len(roots), 'court-circuit entre réseaux'
pin_net = {}
for p in P.values():
    for xy in p.values(): pin_net[xy] = None
for net, ts in nets.items():
    for t in ts: pin_net[term(t)] = net
for b in ('up', 'left', 'ok', 'right', 'down'):
    for a_, b_ in (('1a', '1b'), ('2a', '2b')):
        n = pin_net[P[b][a_]] or pin_net[P[b][b_]]
        pin_net[P[b][a_]] = pin_net[P[b][b_]] = n
cells = {}
for w in W_:
    for a, b in zip(w['pts'], w['pts'][1:]):
        assert a[0] == b[0] or a[1] == b[1], f'{w["id"]} : segment en biais'
        for x in range(min(a[0], b[0]), max(a[0], b[0]) + 1):
            for y in range(min(a[1], b[1]), max(a[1], b[1]) + 1):
                c = (x, y)
                assert 0 <= x < W and 0 <= y < H, f'{w["id"]} hors plaque {c}'
                if c in pin_net: assert pin_net[c] == w['net'], f'{w["id"]} passe sur la broche {c} ({pin_net[c]})'
                assert cells.get(c, w['net']) == w['net'], f'{w["id"]} croise {cells[c]} en {c}'
                cells[c] = w['net']
for w in W_: del w['net']
doc = {'app': 'ProtoBoardDesigner', 'version': 1, 'board': {'w': W, 'h': H, 'show': True}, 'parts': parts, 'wires': W_}
json.dump(doc, open(sys.argv[1], 'w'), ensure_ascii=False, indent=1)
print('OK :', len(W_), 'fils, aucun croisement, réseaux corrects')
