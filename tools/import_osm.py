"""Build worlds/powisle-osm/geo.json: a 1:1 model of Powisle in Warsaw.

Sources
  streets, buildings, trees   OpenStreetMap contributors, ODbL 1.0 (Overpass API)
  terrain                     GUGiK, NMT elevation service

Local frame: metres on a transverse Mercator plane centred on Elektrownia Powisle,
x east, z south, y up. y = 0 lies DATUM metres above sea level, which puts the
mean water level of the Vistula at the engine's WATER_Y (-2.2).

Usage: py tools/import_osm.py [--refresh]     (needs numpy; downloads are cached in build/osm-cache)
"""
import json, math, os, subprocess, sys, time, zlib
from concurrent.futures import ThreadPoolExecutor
import numpy as np
import interiors

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, 'build', 'osm-cache')
OUT = os.path.join(ROOT, 'worlds', 'powisle-osm')
AGENT = 'osm-import-script/1.0'
LAT0, LON0 = 52.24077, 21.02783
X0, Z0, X1, Z1 = -880, -420, 800, 520          # playable rectangle
STEP = 4
DATUM, RIVERBED = 79.1, -9.0
RIVER = 2147531                                # Vistula multipolygon

# ---------------------------------------------------------------- projections
A = 6378137.0; F = 1 / 298.257222101; E2 = F * (2 - F); EP = E2 / (1 - E2)
def tm(lat, lon, lon0, k=1.0):
    p = np.radians(lat); l = np.radians(np.asarray(lon) - lon0)
    N = A / np.sqrt(1 - E2 * np.sin(p) ** 2); T = np.tan(p) ** 2; C = EP * np.cos(p) ** 2; a = l * np.cos(p)
    M = A * ((1 - E2/4 - 3*E2**2/64 - 5*E2**3/256) * p - (3*E2/8 + 3*E2**2/32 + 45*E2**3/1024) * np.sin(2*p)
             + (15*E2**2/256 + 45*E2**3/1024) * np.sin(4*p) - (35*E2**3/3072) * np.sin(6*p))
    e = k * N * (a + (1-T+C) * a**3/6 + (5 - 18*T + T*T + 72*C - 58*EP) * a**5/120)
    n = k * (M + N * np.tan(p) * (a*a/2 + (5-T+9*C+4*C*C) * a**4/24 + (61-58*T+T*T+600*C-330*EP) * a**6/720))
    return e, n
NORTH0 = tm(LAT0, LON0, LON0)[1]
def local(lat, lon):
    e, n = tm(lat, lon, LON0); return e, NORTH0 - n
def inverse(x, z):
    la = LAT0 - z / 111250; lo = LON0 + x / 68300
    for _ in range(4):
        X, Z = local(la, lo); la = la - (z - Z) / 111250; lo = lo + (x - X) / 68300
    return la, lo
def line(g):
    la = np.array([p['lat'] for p in g if p]); lo = np.array([p['lon'] for p in g if p])
    x, z = local(la, lo); return [(float(a), float(b)) for a, b in zip(x, z)]

# ---------------------------------------------------------------- downloads
CURL = os.path.join(os.environ.get('SystemRoot', ''), 'System32', 'curl.exe') if os.name == 'nt' else 'curl'
def curl(*a, t=20):
    return subprocess.run([CURL, '-sS', '-m', str(t), '-A', AGENT, *a], capture_output=True, text=True, encoding='utf8')
QUERY = '''[out:json][timeout:120][bbox:52.2300,21.0120,52.2460,21.0480];
(way["building"];relation["building"];way["building:part"];way["highway"];way["railway"];way["natural"];relation["natural"];
way["landuse"];relation["landuse"];way["leisure"];relation["leisure"];way["waterway"];node["natural"="tree"];
node["highway"="street_lamp"];node["amenity"="bench"];way["man_made"];way["barrier"];);out body geom;'''
def fetch_osm():
    p = os.path.join(CACHE, 'osm.json')
    if not os.path.exists(p):
        r = curl('--data-urlencode', 'data=' + QUERY, 'https://overpass-api.de/api/interpreter', t=180)
        json.loads(r.stdout)
        open(p, 'w', encoding='utf8').write(r.stdout)
    return json.load(open(p, encoding='utf8'))['elements']

GX, GZ, GS, GNX, GNZ = -912, -608, 8, 229, 165  # raw elevation samples
def fetch_dem():
    xs, zs = np.meshgrid(GX + GS * np.arange(GNX), GZ + GS * np.arange(GNZ))
    la, lo = inverse(xs.ravel().astype(float), zs.ravel().astype(float))
    e, n = tm(la, lo, 19.0, .9993)                   # EPSG:2180
    pts = [f'{b - 5300000:.0f}%20{a + 500000:.0f}' for a, b in zip(e, n)]
    d = os.path.join(CACHE, 'dem'); os.makedirs(d, exist_ok=True)
    def job(i):
        p = os.path.join(d, f'{i}.json'); q = pts[i:i + 250]
        if os.path.exists(p):
            v = json.load(open(p))
            if len(v) == len(q) and min(v) > 60: return v
        v = []
        for t in range(5):                             # the service answers 0 when it is overloaded
            r = curl('https://services.gugik.gov.pl/nmt/?request=GetHByPointList&list=' + ','.join(q))
            try:
                v = [float(s.split()[2]) for s in r.stdout.strip().split(',') if s.strip()]
                if len(v) == len(q) and min(v) > 60:
                    json.dump(v, open(p, 'w')); return v
            except (ValueError, IndexError): pass
            time.sleep(1 + t)
        raise SystemExit(f'elevation block {i} incomplete: {len(v)} values, {sum(h <= 60 for h in v)} empty')
    with ThreadPoolExecutor(4) as ex: v = list(ex.map(job, range(0, len(pts), 250)))
    return np.array(sum(v, [])).reshape(GNZ, GNX)

# ---------------------------------------------------------------- geometry
def area(p): return .5 * sum(a[0]*b[1] - b[0]*a[1] for a, b in zip(p, p[1:] + p[:1]))
def cross(a, b, c): return (b[0]-a[0]) * (c[1]-a[1]) - (b[1]-a[1]) * (c[0]-a[0])
def simplify(p, tol):                                  # open or closed polyline, Douglas-Peucker
    if len(p) < 3: return p
    a, b = p[0], p[-1]; dx, dz = b[0]-a[0], b[1]-a[1]; L = math.hypot(dx, dz); best, at = 0, 0
    for i in range(1, len(p) - 1):
        q = p[i]
        d = abs(dx*(q[1]-a[1]) - dz*(q[0]-a[0])) / L if L > 1e-6 else math.hypot(q[0]-a[0], q[1]-a[1])
        if d > best: best, at = d, i
    return [a, b] if best <= tol else simplify(p[:at+1], tol)[:-1] + simplify(p[at:], tol)
def ring(p, tol=.12):
    if len(p) > 1 and math.dist(p[0], p[-1]) < .02: p = p[:-1]
    if len(p) < 3: return []
    p = simplify(p + [p[0]], tol)[:-1]
    q = []
    for v in p:
        v = (round(v[0], 2), round(v[1], 2))
        if not q or math.dist(v, q[-1]) > .05: q.append(v)
    return q if len(q) > 2 else []
def inside(q, rings):
    c = False
    for r in rings:
        for a, b in zip(r, r[1:] + r[:1]):
            if (a[1] > q[1]) != (b[1] > q[1]) and q[0] < (b[0]-a[0]) * (q[1]-a[1]) / (b[1]-a[1]) + a[0]: c = not c
    return c
def intriangle(p, a, b, c):
    return cross(a, b, p) >= -1e-9 and cross(b, c, p) >= -1e-9 and cross(c, a, p) >= -1e-9
def triangulate(rings):
    """Ear clipping. Holes are joined to the outline first. Returns points and index triples."""
    out = rings[0] if area(rings[0]) > 0 else rings[0][::-1]
    out = list(out)
    for h in sorted(rings[1:], key=lambda r: -max(v[0] for v in r)):
        h = list(h if area(h) < 0 else h[::-1])
        k = max(range(len(h)), key=lambda i: h[i][0]); h = h[k:] + h[:k]; a = h[0]
        def clear(b):
            for e in (out, h):
                for u, v in zip(e, e[1:] + e[:1]):
                    if a in (u, v) or b in (u, v): continue
                    if cross(a, b, u) * cross(a, b, v) <= 0 and cross(u, v, a) * cross(u, v, b) <= 0: return False
            return True
        for i in sorted(range(len(out)), key=lambda i: math.dist(out[i], a)):
            u, v, w = out[i-1], out[i], out[(i+1) % len(out)]
            wedge = cross(u, v, a) > 0 and cross(v, w, a) > 0 if cross(u, v, w) > 0 else cross(u, v, a) > 0 or cross(v, w, a) > 0
            if wedge and clear(v): out = out[:i+1] + h + [a] + out[i:]; break
    idx = list(range(len(out))); tris = []
    while len(idx) > 3:
        best = None
        for k in range(len(idx)):
            i, j, l = idx[k-1], idx[k], idx[(k+1) % len(idx)]; a, b, c = out[i], out[j], out[l]
            s = cross(a, b, c)
            if s < -1e-9: continue
            if s <= 1e-9: best = (9, k); break
            if any(intriangle(out[m], a, b, c) for m in idx if m not in (i, j, l) and out[m] not in (a, b, c)): continue
            q = s / max(math.dist(a, b), math.dist(b, c), math.dist(c, a)) ** 2
            if best is None or q > best[0]: best = (q, k)
        if best is None: return out, None
        k = best[1]
        if best[0] != 9: tris.append((idx[k-1], idx[k], idx[(k+1) % len(idx)]))
        idx.pop(k)
    if cross(*(out[i] for i in idx)) > 1e-9: tris.append(tuple(idx))
    return out, tris
def convex(rings, limit=6):
    """Convex pieces of at most `limit` corners, or None when the outline is broken."""
    pts, tris = triangulate(rings)
    if not tris: return None
    want = abs(area(rings[0])) - sum(abs(area(h)) for h in rings[1:])
    if abs(sum(cross(*(pts[i] for i in t)) / 2 for t in tris) - want) > .02 * want + .2: return None
    polys = [[pts[i] for i in t] for t in tris]
    while True:                                        # merge neighbours while the result stays convex
        edge = {(p[k], p[(k+1) % len(p)]): (n, k) for n, p in enumerate(polys) for k in range(len(p))}
        used, made = set(), []
        for (a, b), (n, k) in edge.items():
            m, j = edge.get((b, a), (n, 0))
            if m == n or n in used or m in used: continue
            p, q = polys[n], polys[m]
            r = p[k+1:] + p[:k+1] + (q[j+1:] + q[:j+1])[1:-1]
            if len(r) > limit or len(set(r)) < len(r): continue
            if all(cross(r[i-1], r[i], r[(i+1) % len(r)]) >= -1e-9 for i in range(len(r))):
                used |= {n, m}; made.append(r)
        if not made: return polys
        polys = [p for n, p in enumerate(polys) if n not in used] + made
def pieces(rings):
    """Convex pieces, retrying with a coarser outline for slightly broken input."""
    for tol in (0, .3, .8):
        r = [ring(q, tol) if tol else q for q in rings]; r = [q for q in r if len(q) > 2 and abs(area(q)) > .3]
        if not r: return None, None
        c = convex(r)
        if c: return r, c
    return None, None
def assemble(members, role):                           # join multipolygon ways into closed rings
    parts = [line(m['geometry']) for m in members if m.get('geometry') and (m['role'] or 'outer') == role]
    rings = []
    while parts:
        r = parts.pop()
        while math.dist(r[0], r[-1]) > .05:
            for i, q in enumerate(parts):
                if math.dist(q[0], r[-1]) < .05: r += parts.pop(i)[1:]; break
                if math.dist(q[-1], r[-1]) < .05: r += parts.pop(i)[::-1][1:]; break
            else: break
        if math.dist(r[0], r[-1]) <= .05 and len(r) > 3: rings.append(r)
    return rings
def shapes(e, tol=.12):                                # [outer, holes...] for an area way or relation
    if e['type'] == 'way':
        g = line(e.get('geometry', []))
        if len(g) < 4 or math.dist(g[0], g[-1]) > .05: return []
        r = ring(g, tol); return [[r]] if r else []
    outs = [q for q in (ring(r, tol) for r in assemble(e['members'], 'outer')) if q]
    ins = [q for q in (ring(r, tol) for r in assemble(e['members'], 'inner')) if q]
    return [[o] + [h for h in ins if inside(h[0], [o])] for o in outs]
def center(p): return sum(v[0] for v in p) / len(p), sum(v[1] for v in p) / len(p)
def rnd(*k): return zlib.crc32(repr(k).encode()) / 2 ** 32
def flat(p): return [round(c, 2) for v in p for c in v]
def plain(s): return s.translate(str.maketrans('ąćęłńóśźżĄĆĘŁŃÓŚŹŻ„”', 'acelnoszzACELNOSZZ""'))
def num(s):
    try: return float(str(s).replace(',', '.').replace('m', '').split(';')[0])
    except ValueError: return None

# ---------------------------------------------------------------- terrain
class Land:
    def __init__(self, raw, water):
        self.x0, self.z0 = GX, GZ
        self.nx, self.nz = (GNX - 1) * GS // STEP + 1, (GNZ - 1) * GS // STEP + 1
        xs = np.arange(self.nx) * STEP / GS; zs = np.arange(self.nz) * STEP / GS
        i = np.minimum(xs.astype(int), GNX - 2); j = np.minimum(zs.astype(int), GNZ - 2)
        u = xs - i; v = (zs - j)[:, None]; r = raw - DATUM
        self.dry = (r[j][:, i] * (1-u) + r[j][:, i+1] * u) * (1-v) + (r[j+1][:, i] * (1-u) + r[j+1][:, i+1] * u) * v
        px, pz = np.meshgrid(GX + STEP * np.arange(self.nx), GZ + STEP * np.arange(self.nz))
        wet = np.zeros(px.shape, bool)                 # even-odd rule over every ring at once
        for w in water:
            for a, b in zip(w, w[1:]):
                if a[1] == b[1]: continue
                k = (a[1] > pz) != (b[1] > pz)
                wet ^= k & (px < (b[0]-a[0]) * (pz-a[1]) / (b[1]-a[1]) + a[0])
        self.wet = wet
        self.h = np.where(wet, RIVERBED, np.maximum(self.dry, -1.4)).round(2)
    def at(self, x, z, grid=None):                     # same triangles as the engine
        h = self.h if grid is None else grid
        a = min(max((x - self.x0) / STEP, 0), self.nx - 1.001); b = min(max((z - self.z0) / STEP, 0), self.nz - 1.001)
        i, j = int(a), int(b); u, v = a - i, b - j
        p, q, r, s = h[j, i], h[j, i+1], h[j+1, i], h[j+1, i+1]
        return float(p + (q-p)*u + (s-q)*v if u > v else p + (s-r)*u + (r-p)*v)
    def under(self, x, z): return self.at(x, z) < -1.6

# ---------------------------------------------------------------- styling
WIDTH = dict(motorway=11, trunk=11, primary=10, secondary=9, tertiary=7.5, unclassified=6, residential=6, living_street=5, service=3.8,
             pedestrian=5, track=3, footway=2.2, cycleway=2.4, path=1.6, steps=2.4)
CARS = {'motorway', 'trunk', 'primary', 'secondary', 'tertiary', 'unclassified', 'residential', 'living_street', 'service'}
NAMED = dict(white=0xe8e4da, grey=0x9a9a96, gray=0x9a9a96, black=0x3a3a3c, brown=0x7a5a42, red=0x9a4a3a, yellow=0xd8bc78, beige=0xd2c2a0,
             green=0x7d9478, orange=0xc88a56, pink=0xd0a298, silver=0xb8bcbe, blue=0x7c93a6)
PLASTER = [0xcdbd9e, 0xc4b08c, 0xd6cbb4, 0xb9ab95, 0xc9c0b0, 0xbda184, 0xa9a194, 0xd2b48e, 0xb8b2a4, 0xc7a98f]
BRICK = 0x954e37
def colour(s):
    s = str(s or '').lower()
    if s.startswith('#'):
        s = s[1:]
        if len(s) == 3: s = ''.join(c * 2 for c in s)
        try: return int(s, 16)
        except ValueError: return None
    return NAMED.get(s)
def height(t, size):
    h = num(t.get('height')); lv = num(t.get('building:levels'))
    if h and h > 1: return h, 'height'
    if lv: return max(2.6, lv * 3.2 + (1 if lv > 1 else 0) + (num(t.get('roof:levels')) or 0) * 2), 'levels'
    k = t.get('building', '')
    d = dict(garage=2.8, garages=2.8, shed=2.6, kiosk=3, hut=2.6, roof=4, service=3.4, church=18, cathedral=24, chapel=9, house=7, train_station=7)
    return d.get(k, 3.4 if size < 40 else 7 if size < 150 else 13.8), 'default'
def width(t):
    k = t['highway'].replace('_link', ''); w = num(t.get('width')); n = num(t.get('lanes'))
    if w and 0.8 <= w <= 30: return w
    if n and k in CARS: return max(3.2, n * 3.2)
    w = WIDTH.get(k, 2.2)
    return w * .7 if t.get('oneway') == 'yes' and k in CARS and w > 6 else w

def main():
    os.makedirs(CACHE, exist_ok=True); os.makedirs(OUT, exist_ok=True)
    if '--refresh' in sys.argv:
        os.replace(os.path.join(CACHE, 'osm.json'), os.path.join(CACHE, 'osm.old.json'))
    osm = fetch_osm(); raw = fetch_dem()
    river = next(e for e in osm if e['type'] == 'relation' and e['id'] == RIVER)
    land = Land(raw, [line(m['geometry']) for m in river['members'] if m.get('geometry')])
    def touches(p, pad=0): return max(v[0] for v in p) > X0-pad and min(v[0] for v in p) < X1+pad and max(v[1] for v in p) > Z0-pad and min(v[1] for v in p) < Z1+pad
    def within(x, z, pad=0): return X0+pad < x < X1-pad and Z0+pad < z < Z1-pad
    stats = {}
    def count(k, n=1): stats[k] = stats.get(k, 0) + n

    # buildings
    parts = []
    for e in osm:
        t = e.get('tags', {})
        if 'building:part' in t and 'building' not in t:
            for s in shapes(e): parts.append((center(s[0]), t))
    buildings = []
    for e in osm:
        t = e.get('tags', {}); k = t.get('building')
        if not k or k in ('no', 'construction', 'ruins') or (num(t.get('layer')) or 0) < 0 or t.get('location') == 'underground': continue
        for s in shapes(e):
            if not all(within(*c, 3) for c in s[0]): continue
            size = abs(area(s[0]))
            if size < 5: continue
            s, tri = pieces(s)
            if not tri: count('broken outlines'); continue
            hgt, how = height(t, size); name = t.get('name', '')
            if how == 'default':
                got = [height(q, 100) for c, q in parts if inside(c, s)]
                got = [h for h, w in got if w != 'default']
                if got: hgt, how = max(got), 'parts'
            if name == 'Elektrownia Powi\u015ble' and how == 'default': hgt, how = 21, 'estimated'
            if name == 'Centrum Nauki Kopernik': hgt = 13.2
            if 'Planetarium' in name: hgt = 15
            count('building height from ' + how)
            ground = [land.at(*v) for v in s[0]]; lo = min(ground); c = center(s[0])
            if lo < -1.6: lo = min([g for g in ground if g > -1.6] or [2])
            r = rnd(e['id']); wall = colour(t.get('building:colour'))
            style, material = int(r * 997) % 4, 0
            if wall is None: wall = PLASTER[int(r * len(PLASTER))]
            if 'Elektrownia' in name: wall = BRICK
            if 'Biblioteka Uniw' in name: wall = 0x7fa08e
            if t.get('building:material') == 'brick' and not t.get('building:colour'): wall = 0x9a5a42
            if t.get('building:material') == 'glass' or k in ('office', 'commercial') and 'Elektrownia' not in name and r > .4: material = 1
            if hgt < 4.2 or k in ('church', 'garage', 'garages', 'shed', 'roof', 'service'): material = 2
            low = num(t.get('min_height')) or 0
            if k == 'roof': low = max(low, hgt - .4)
            buildings.append(dict(id=f"{e['type'][0]}{e['id']}", name=name, y=round(lo, 2), low=round(low, 2), h=round(hgt, 2), wall=wall, style=style,
                                  mat=material, x=round(c[0], 2), z=round(c[1], 2), rings=[flat(q) for q in s], tri=[flat(q) for q in tri], _s=s, _k=k))
    solid = [b for b in buildings if b['low'] < 2]
    grid = {}
    for b in solid:
        o = b['_s'][0]
        for i in range(int(min(v[0] for v in o) // 20), int(max(v[0] for v in o) // 20) + 1):
            for j in range(int(min(v[1] for v in o) // 20), int(max(v[1] for v in o) // 20) + 1): grid.setdefault((i, j), []).append(b)
    def housed(x, z): return any(inside((x, z), b['_s']) for b in grid.get((x // 20, z // 20), []))
    def free(x, z, r=.6): return not any(housed(x + r*math.cos(a), z + r*math.sin(a)) for a in [k * math.pi / 4 for k in range(8)]) and not housed(x, z)

    # floor plans
    began = time.time(); land_at = lambda x, z: land.at(x, z)
    memo_path = os.path.join(CACHE, 'plans.json'); memo = json.load(open(memo_path)) if os.path.exists(memo_path) else {}; fresh = {}
    stamp = zlib.crc32(open(interiors.__file__, 'rb').read()) ^ zlib.crc32(repr([b['rings'] for b in buildings]).encode()) ^ zlib.crc32(land.h.tobytes())
    for b in buildings:
        k = b['_k']
        if b['low'] > .5 or k in ('roof', 'garage', 'garages', 'shed', 'hut', 'service', 'church', 'cathedral', 'chapel', 'houseboat', 'boat', 'ship') or 'Planetarium' in b['name'] or 'elektroenergetyczna' in b['name']: continue
        r, t = b['_s'], [[(p[i], p[i+1]) for i in range(0, len(p), 2)] for p in b['tri']]
        if land.under(b['x'], b['z']) or min(land.at(*v) for v in r[0]) < -1: continue
        key = f"{stamp} {b['id']} {b['h']}"
        if key in memo: plan = memo[key]
        elif b['name'] == 'Elektrownia Powi\u015ble': plan = interiors.landmark('mall', r, t, 5.0, 3, land_at, housed, within)
        elif b['name'] == 'Centrum Nauki Kopernik': plan = interiors.landmark('science', r, t, 5.6, 2, land_at, housed, within)
        else: plan = interiors.standard(r, t, b['y'], b['h'], land_at, housed, within)
        fresh[key] = plan and dict(plan)
        if not plan: count('buildings without an entrance'); continue
        if plan['kind'] == 'house': plan['use'] = 'office' if k in ('office', 'commercial', 'public', 'university', 'school', 'educational_research', 'college', 'civic', 'government', 'retail') else 'flat'
        else: plan['use'] = plan['kind']
        if plan['kind'] == 'science': b['h'] = round(plan['y'] - b['y'] + 2*5.6 + 1.6, 2)     # two tall storeys above the entrance level
        count('plans: ' + plan['kind']); count('doors per storey', len(plan['doors']) + len(plan['entries']))
        def neat(v): return round(v, 3) if isinstance(v, float) else [neat(q) for q in v] if isinstance(v, (list, tuple)) else v
        b['plan'] = {q: neat([flat(p) for p in v]) if q in ('slab', 'paved', 'atria') else neat(v) for q, v in plan.items() if q != 'cells'}
    json.dump(fresh, open(memo_path, 'w'), default=float)
    print(f'floor plans {time.time()-began:.1f} s')

    # ground cover, streets and decks
    COVER = {('landuse', 'grass'): 'grass', ('leisure', 'garden'): 'grass', ('leisure', 'park'): 'grass', ('natural', 'scrub'): 'wood', ('natural', 'sand'): 'sand',
             ('natural', 'wood'): 'wood', ('landuse', 'forest'): 'wood', ('landuse', 'meadow'): 'grass', ('natural', 'grassland'): 'grass', ('leisure', 'pitch'): 'pitch',
             ('landuse', 'flowerbed'): 'grass', ('natural', 'water'): 'water', ('natural', 'shoal'): 'sand', ('leisure', 'playground'): 'sand'}
    areas, roads, bridges, woods = [], [], [], []
    for e in osm:
        t = e.get('tags', {}); layer = num(t.get('layer')) or 0
        kind = next((v for (a, b), v in COVER.items() if t.get(a) == b), None)
        plaza = t.get('area') == 'yes' and t.get('highway') in ('pedestrian', 'footway')
        if (kind or plaza) and e.get('id') != RIVER and layer >= 0 and t.get('indoor') != 'yes':
            for s in shapes(e, .25):
                if not touches(s[0]) or abs(area(s[0])) < 6: continue
                s, tri = pieces(s)
                if not tri: count('broken areas'); continue
                areas.append(dict(k=kind or 'plaza', p=[flat(q) for q in tri]))
                if kind == 'wood': woods.append(s)
            continue
        if e['type'] != 'way' or 'geometry' not in e: continue
        p = simplify(line(e['geometry']), .08)
        if len(p) < 2 or not touches(p): continue
        rail = t.get('railway') in ('rail', 'tram', 'light_rail'); hw = t.get('highway')
        bridge = t.get('bridge', 'no') != 'no'
        if not (rail or hw) or hw in ('proposed', 'construction', 'corridor', 'elevator', 'platform', 'raceway') or t.get('indoor') == 'yes': continue
        if t.get('tunnel', 'no') not in ('no', 'building_passage') or layer < 0: count('tunnel ways left out'); continue
        w = 3.2 if rail else width(t)
        kind = 'rail' if rail else 'steps' if hw == 'steps' else 'road' if hw.replace('_link', '') in CARS else 'cycle' if hw == 'cycleway' else 'walk'
        (bridges if bridge else roads).append(dict(id=e['id'], name=t.get('name', ''), k=kind, w=round(w, 2), p=p, hw=hw or 'rail'))
    # The Swietokrzyski deck is one slab with footways on both sides.
    main_ = [b for b in bridges if b['name'].startswith('Most \u015awi') and b['k'] == 'road']
    def near(p, q): 
        dx, dz = q[1][0]-q[0][0], q[1][1]-q[0][1]; L = dx*dx + dz*dz or 1; u = min(1, max(0, ((p[0]-q[0][0])*dx + (p[1]-q[0][1])*dz) / L))
        return math.dist(p, (q[0][0]+u*dx, q[0][1]+u*dz))
    def beside(b): return b not in main_ and all(min(near(v, (g['p'][i], g['p'][i+1])) for g in main_ for i in range(len(g['p'])-1)) < 16 for v in (b['p'][0], b['p'][-1]))
    bridges = [b for b in bridges if not beside(b)]
    for b in main_: b['w'] = 30
    chains = []
    for b in bridges:                                  # join consecutive bridge ways, so that heights come from the abutments
        b = dict(b)
        again = True
        while again:
            again = False
            for c in chains:
                if c['k'] != b['k'] or c['w'] != b['w']: continue
                for p, q in ((c['p'], b['p']), (c['p'], b['p'][::-1]), (c['p'][::-1], b['p']), (c['p'][::-1], b['p'][::-1])):
                    if math.dist(p[-1], q[0]) < .1: b['p'] = p + q[1:]; chains.remove(c); again = True; break
                if again: break
        chains.append(b)
    pair = [c for c in chains if c['name'].startswith('Most \u015awi')]     # two carriageways on one deck: keep the centre line
    if len(pair) == 2:
        a, b = (c['p'] if c['p'][0][0] < c['p'][-1][0] else c['p'][::-1] for c in pair)
        chains = [c for c in chains if c not in pair] + [dict(pair[0], p=[tuple((u+v)/2 for u, v in zip(a[i], b[i])) for i in (0, -1)])]
    chains = [c for c in chains if any(within(*c['p'][i]) for i in (0, -1))]       # Poniatowski only clips the corner of the map
    decks = []
    for c in chains:
        p = c['p']; L = [0]
        for a, b in zip(p, p[1:]): L.append(L[-1] + math.dist(a, b))
        ya, yb = land.at(*p[0], land.dry) + .06, land.at(*p[-1], land.dry) + .06
        decks.append(dict(name=c['name'], k=c['k'], w=c['w'], p=[[round(v[0], 2), round(ya + (yb-ya) * l / max(L[-1], .1), 2), round(v[1], 2)] for v, l in zip(p, L)]))

    # trees, lamps, benches
    trees, lamps, benches = [], [], []
    for e in osm:
        if e['type'] != 'node': continue
        t = e['tags']; x, z = (float(v) for v in local(e['lat'], e['lon']))
        if not within(x, z, 2) or land.under(x, z) or not free(x, z, .3): continue
        if t.get('natural') == 'tree': trees.append([round(x, 1), round(z, 1), round(min(22, num(t.get('height')) or 7 + 6 * rnd(e['id'])), 1)])
        elif t.get('highway') == 'street_lamp': lamps.append([round(x, 1), round(z, 1)])
        elif t.get('amenity') == 'bench': benches.append([round(x, 1), round(z, 1)])
    have = {(int(t[0] // 6), int(t[1] // 6)) for t in trees}
    for s in woods:                                    # mapped woodland without single trees
        o = s[0]
        for i in range(int(min(v[0] for v in o) // 9), int(max(v[0] for v in o) // 9) + 1):
            for j in range(int(min(v[1] for v in o) // 9), int(max(v[1] for v in o) // 9) + 1):
                x, z = i * 9 + 8 * rnd(i, j), j * 9 + 8 * rnd(j, i, 1)
                if (int(x // 6), int(z // 6)) in have or not within(x, z, 2) or not inside((x, z), s) or land.under(x, z) or not free(x, z, 1): continue
                have.add((int(x // 6), int(z // 6))); trees.append([round(x, 1), round(z, 1), round(7 + 6 * rnd(i, j, 2), 1)]); count('trees filled into woodland')

    # greenery that is not mapped: street trees, lawns with trees in courtyards, hedges and beds along the walls
    doors_ = [e for b in buildings if b.get('plan') for e in b['plan']['entries']]
    pave = {}
    for p, w in [(r['p'], r['w']) for r in roads] + [([(q[0], q[2]) for q in d['p']], d['w']) for d in decks]:
        for a, b in zip(p, p[1:]):
            L = math.dist(a, b)
            for s in np.arange(0, L + .01, max(.7, w/4)): q = (a[0]+(b[0]-a[0])*s/max(L, .1), a[1]+(b[1]-a[1])*s/max(L, .1)); pave.setdefault((int(q[0]//10), int(q[1]//10)), []).append((*q, w/2))
    def clear(x, z, r):
        if not within(x, z, 3) or land.under(x, z) or any(abs(x-e[0]-e[2]*2.5) < 3.4 and abs(z-e[1]-e[3]*2.5) < 3.4 for e in doors_): return False
        i, j = int(x//10), int(z//10)
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for q in pave.get((i+a, j+b), ()):
                    if (x-q[0])**2 + (z-q[1])**2 < (q[2]+r)**2: return False
        return free(x, z, r)
    spot = {}
    for t in trees: spot.setdefault((int(t[0]//6), int(t[1]//6)), []).append(t)
    def lonely(x, z, d): return all(math.hypot(x-t[0], z-t[1]) > d for a in (-1, 0, 1) for b in (-1, 0, 1) for t in spot.get((int(x//6)+a, int(z//6)+b), ()))
    def plant_tree(x, z, h, why):
        t = [round(x, 1), round(z, 1), round(h, 1)]; trees.append(t); spot.setdefault((int(x//6), int(z//6)), []).append(t); count(why)
    for r in roads:
        if r['k'] != 'road': continue
        for a, b in zip(r['p'], r['p'][1:]):
            L = math.dist(a, b)
            if L < 6: continue
            d = ((b[0]-a[0])/L, (b[1]-a[1])/L)
            for s in np.arange(3, L - 2, 4.0):
                for side in (-1, 1):
                    o = side * (r['w']/2 + 1.3); x, z = a[0]+d[0]*s-d[1]*o, a[1]+d[1]*s+d[0]*o
                    if lonely(x, z, 5.8) and clear(x, z, .9): plant_tree(x, z, 8 + 5*rnd(r['id'], s, side), 'street trees added')
    def polys(ok): return [[(p[i], p[i+1]) for i in range(0, len(p), 2)] for a in areas if ok(a['k']) for p in a['p']]
    n_, m_ = int((X1-X0)//4), int((Z1-Z0)//4); gx, gz = np.meshgrid(X0 + 2 + 4*np.arange(n_), Z0 + 2 + 4*np.arange(m_), indexing='ij')
    def cover(ps):
        g = np.zeros(gx.shape, bool)
        for p in ps:
            i0, i1 = max(0, int((min(v[0] for v in p)-X0)//4)), max(0, int((max(v[0] for v in p)-X0)//4)+1); j0, j1 = max(0, int((min(v[1] for v in p)-Z0)//4)), max(0, int((max(v[1] for v in p)-Z0)//4)+1)
            x, z = gx[i0:i1, j0:j1], gz[i0:i1, j0:j1]; k = np.zeros(x.shape, bool)
            for a, b in zip(p, p[1:] + p[:1]):
                if a[1] != b[1]: k ^= ((a[1] > z) != (b[1] > z)) & (x < (b[0]-a[0])*(z-a[1])/(b[1]-a[1]) + a[0])
            g[i0:i1, j0:j1] |= k
        return g
    onlawn, onother = cover(polys(lambda k: k == 'grass')), cover(polys(lambda k: k != 'grass')); green = np.zeros(gx.shape, bool)
    for i, j in np.argwhere(~onlawn & ~onother).tolist():
        x, z = float(gx[i, j]), float(gz[i, j]); g = sum(rnd((i+a)//5, (j+b)//5, 77) for a, b in ((0, 0), (2, 0), (0, 2), (2, 2))) / 4
        if g > .4 and clear(x, z, 2.2): green[i, j] = True
    for i0, j0, i1, j1 in interiors.tiles(green):
        a, b, c, d = X0+4*i0, Z0+4*j0, X0+4*i1, Z0+4*j1; areas.append(dict(k='grass', p=[[a, b, c, b, c, d, a, d]])); count('courtyard lawns added')
    bushes = []                                        # x, z, length, angle, kind: 0 shrub, 1 hedge, 2 flower bed
    for i, j in np.argwhere(green | onlawn).tolist():
        x, z = float(gx[i, j]) + 3*rnd(i, j, 5) - 1.5, float(gz[i, j]) + 3*rnd(j, i, 6) - 1.5
        if rnd(i, j, 7) < .3 and lonely(x, z, 5.5) and clear(x, z, 1.2): plant_tree(x, z, 6 + 7*rnd(i, j, 8), 'lawn trees added')
        x, z = float(gx[i, j]) + 3*rnd(i, j, 9) - 1.5, float(gz[i, j]) + 3*rnd(j, i, 10) - 1.5
        if rnd(i, j, 11) < .3 and clear(x, z, .8): bushes.append([round(x, 1), round(z, 1), round(.7 + .9*rnd(i, j, 12), 2), 0, 0])
    for b in buildings:
        if b['low'] > .5 or 'Planetarium' in b['name'] or b['name'] == 'Elektrownia Powi\u015ble': continue
        o = b['_s'][0]; sg = 1 if area(o) > 0 else -1
        for a, c in zip(o, o[1:] + o[:1]):
            L = math.dist(a, c)
            if L < 5: continue
            d = ((c[0]-a[0])/L, (c[1]-a[1])/L); n = (sg*d[1], -sg*d[0])
            for s in np.arange(2, L - 1.5, 3.1):
                x, z = a[0]+d[0]*s+n[0]*.75, a[1]+d[1]*s+n[1]*.75
                if rnd(b['x'], s, 3) < .45 and all(clear(x+d[0]*q+n[0]*.35, z+d[1]*q+n[1]*.35, .15) for q in (-1.4, 0, 1.4)):
                    bushes.append([round(x, 2), round(z, 2), 2.9, round(math.atan2(d[1], d[0]), 3), 1 if rnd(b['x'], 4) < .6 else 2])

    # parked cars and strolls
    drive = [r for r in roads if r['k'] == 'road']; strolls, parked = [], []
    for r in roads:
        for a, b in zip(r['p'], r['p'][1:]):
            L = math.dist(a, b)
            if not (within(*a, 4) and within(*b, 4)): continue
            d = ((b[0]-a[0]) / max(L, .1), (b[1]-a[1]) / max(L, .1))
            if r['k'] == 'walk' and L > 28 and all(free(a[0]+d[0]*s, a[1]+d[1]*s, .5) for s in range(0, int(L), 3)): strolls.append([round(v, 1) for v in (*a, *b)])
            if r['hw'] in ('residential', 'living_street', 'tertiary') and L > 14:
                for s in range(7, int(L) - 6, 7):
                    if rnd(r['id'], s) > .45: continue
                    o = r['w'] / 2 - 1.05; x, z = a[0]+d[0]*s - d[1]*o, a[1]+d[1]*s + d[0]*o
                    if free(x, z, 2.6): parked.append([round(x, 1), round(z, 1), round(math.atan2(d[1], d[0]), 3)])
    base = (0, 40); strolls.sort(key=lambda s: math.dist(s[:2], base)); parked.sort(key=lambda s: math.dist(s[:2], base))

    # the stakeout: an outside ladder on the power station and a lookout visible from its roof
    plant = max((b for b in buildings if b['name'] == 'Elektrownia Powi\u015ble'), key=lambda b: abs(area(b['_s'][0])))
    def sees(a, b):
        n = int(math.dist(a, b)); return not any(housed(a[0]+(b[0]-a[0])*i/n, a[1]+(b[1]-a[1])*i/n) for i in range(1, n))
    paths = []
    for r in roads:
        if r['k'] == 'walk':
            for a, b in zip(r['p'], r['p'][1:]): 
                n = max(1, int(math.dist(a, b) // 4)); paths += [(a[0]+(b[0]-a[0])*i/n, a[1]+(b[1]-a[1])*i/n) for i in range(n)]
    paths = [q for q in paths if within(*q, 8) and free(*q, 1.2) and not land.under(*q)]
    floors = 5; rise = (plant['h'] - 3.6) / floors; best = None
    ring_ = plant['_s'][0]; sg = 1 if area(ring_) > 0 else -1
    for a, b in zip(ring_, ring_[1:] + ring_[:1]):
        L = math.dist(a, b)
        if L < 4.6: continue
        n = (sg*(b[1]-a[1])/L, -sg*(b[0]-a[0])/L); r = (n[1], -n[0]); m = ((a[0]+b[0])/2 - r[0]*1.5, (a[1]+b[1])/2 - r[1]*1.5)
        out = [(m[0]+r[0]*u+n[0]*v, m[1]+r[1]*u+n[1]*v) for u in (-.4, .5, 1.5, 2.5, 3.4) for v in (.5, 1.5, 2.6, 4)]
        if any(housed(*q) for q in out) or max(abs(land.at(*q) - land.at(*m)) for q in out) > .5: continue
        roof = (m[0] + r[0]*1.92 - n[0]*1.15, m[1] + r[1]*1.92 - n[1]*1.15)
        if not housed(*roof): continue
        eye = (roof[0] + n[0]*1.6, roof[1] + n[1]*1.6)
        seen = [q for q in paths if 24 < math.dist(q, eye) < 60 and (q[0]-eye[0])*n[0] + (q[1]-eye[1])*n[1] > 18 and sees(eye, q)]
        if seen and (best is None or len(seen) > best[0]): best = (len(seen), m, n, roof, sorted(seen, key=lambda q: abs(math.dist(q, eye) - 38))[0], out[7])
    if not best: raise SystemExit('no wall of the power station suits the ladder')
    _, m, n, roof, lookout, foot = best
    plant['y'] = round(land.at(*m), 2)
    ladder = dict(x=round(m[0], 3), z=round(m[1], 3), nx=round(n[0], 5), nz=round(n[1], 5), y=plant['y'], ground=3.6, rise=round(rise, 4), floors=floors)
    spawn = min((q for q in paths if 9 < math.dist(q, foot) < 60), key=lambda q: math.dist(q, foot))
    def place(name, *also):
        c = [b for b in buildings if name in b['name']]
        c = center(max(c, key=lambda b: abs(area(b['_s'][0])))['_s'][0]) if c else also[0]
        q = min(paths, key=lambda q: math.dist(q, c)); return dict(x=round(q[0], 1), z=round(q[1], 1))
    spots = dict(ladder=dict(x=round(foot[0], 1), z=round(foot[1], 1)), lookout=dict(x=round(lookout[0], 1), z=round(lookout[1], 1)),
                 library=place('Biblioteka Uniw'), kopernik=place('Centrum Nauki Kopernik'), bridge=place('?', (232, 30)), tamka=place('?', (-330, 330)),
                 topiel=place('?', (-240, 110)), scarp=place('?', (-520, 60)), quay=place('?', (330, 130)), plant=place('Elektrownia'))
    names, seen = [], {}
    for r in roads:
        if not r['name'] or r['k'] not in ('road', 'walk'): continue
        for a, b in zip(r['p'], r['p'][1:]):
            L = math.dist(a, b); c = ((a[0]+b[0])/2, (a[1]+b[1])/2)
            if L < 18 or not within(*c, 10) or any(math.dist(c, q) < 190 for q in seen.get(r['name'], [])): continue
            seen.setdefault(r['name'], []).append(c); g = math.atan2(b[1]-a[1], b[0]-a[0])
            names.append(dict(name=plain(r['name']), x=round(c[0], 1), z=round(c[1], 1), a=round((g + math.pi/2) % math.pi - math.pi/2, 3)))
    for b in buildings: del b['_s'], b['_k']
    geo = dict(attribution='Streets, buildings and trees: (c) OpenStreetMap contributors, ODbL 1.0. Terrain: GUGiK (NMT).', origin=[LAT0, LON0], datum=DATUM,
               bounds=[X0, Z0, X1, Z1], terrain=dict(x=GX, z=GZ, step=STEP, nx=land.nx, nz=land.nz, h=[int(round(v * 100)) for v in land.h.ravel()]),
               buildings=buildings, areas=areas, roads=[dict(name=plain(r['name']), k=r['k'], w=r['w'], p=flat(r['p'])) for r in roads], decks=decks,
               trees=trees, bushes=bushes, lamps=lamps, benches=benches, strolls=strolls[:64], parked=parked[:60], names=names, ladder=ladder, spots=spots,
               spawn=[round(v, 1) for v in spawn], roof=[round(v, 2) for v in roof])
    json.dump(geo, open(os.path.join(OUT, 'geo.json'), 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':'))
    dry = float((~land.wet[(Z0-GZ)//STEP:(Z1-GZ)//STEP, (X0-GX)//STEP:(X1-GX)//STEP]).sum()) * STEP * STEP / 1e6
    print(f'land {dry:.2f} km2 of {(X1-X0)*(Z1-Z0)/1e6:.2f} km2; land heights {land.h[~land.wet].min():.1f}..{land.h.max():.1f}')
    for k in ('buildings', 'areas', 'roads', 'decks', 'trees', 'bushes', 'lamps', 'benches', 'strolls', 'parked', 'names'): print(k, len(geo[k]))
    print(stats); print('ladder', ladder); print('spots', spots); print('spawn', geo['spawn'], 'plant', plant['h'], 'decks', [(d['name'], d['k'], d['p'][0], d['p'][-1]) for d in decks if len(d['name'])])
if __name__ == '__main__': main()
