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
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
import numpy as np
import interiors, streets, grade, edge

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, 'build', 'osm-cache')
OUT = os.path.join(ROOT, 'worlds', 'powisle-osm')
AGENT = 'osm-import-script/1.0'
LAT0, LON0 = 52.24077, 21.02783
X0, Z0, X1, Z1 = -880, -420, 1720, 2240        # playable rectangle: Krakowskie Przedmiescie to Zieleniecka, Swietokrzyski bridge to Trasa Lazienkowska
STEP = 4
DATUM, RIVERBED = 79.1, -9.0
RIVER = 2147531, 12316374                      # Vistula multipolygons, north and south of Most Lazienkowski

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
QUERY = """[out:json][timeout:170][bbox:52.2195,21.0120,52.2475,21.0580];
(way["building"];relation["building"];way["building:part"];way["highway"];way["railway"];way["natural"];relation["natural"];
way["landuse"];relation["landuse"];way["leisure"];relation["leisure"];way["waterway"];way["man_made"];way["barrier"];way["amenity"="parking"];
node["natural"="tree"];node["highway"~"street_lamp|crossing|traffic_signals|bus_stop|give_way|stop"];
node["amenity"~"bench|bicycle_parking|waste_basket"];node["advertising"="column"];);out body geom;"""
def fetch_osm():
    p = os.path.join(CACHE, f'osm-{zlib.crc32(QUERY.encode()):08x}.json')
    if '--refresh' in sys.argv and os.path.exists(p): os.replace(p, p + '.old')
    if not os.path.exists(p):
        open(os.path.join(CACHE, 'query.txt'), 'w', encoding='utf8').write(QUERY)
        r = subprocess.run([CURL, '-sS', '-m', '180', '-A', AGENT, '--data-urlencode', 'data@query.txt', 'https://overpass-api.de/api/interpreter'], capture_output=True, cwd=CACHE)
        json.loads(r.stdout)
        open(p, 'wb').write(r.stdout)
    return json.load(open(p, encoding='utf8'))['elements']

GX, GZ, GS, GNX, GNZ = -912, -608, 8, 337, 365  # raw elevation samples, fetched in rectangles so that an extension keeps what is there
BLOCKS = [('dem', 0, 0, 229, 165), ('dem-east', 229, 0, 108, 165), ('dem-south', 0, 165, 337, 200)]
def fetch_dem():
    out = np.zeros((GNZ, GNX))
    for name, i, j, nx, nz in BLOCKS: out[j:j+nz, i:i+nx] = fetch_block(name, GX + i*GS, GZ + j*GS, nx, nz)
    return out
def fetch_block(name, gx, gz, nx, nz):
    xs, zs = np.meshgrid(gx + GS * np.arange(nx), gz + GS * np.arange(nz))
    la, lo = inverse(xs.ravel().astype(float), zs.ravel().astype(float))
    e, n = tm(la, lo, 19.0, .9993)                   # EPSG:2180
    pts = [f'{b - 5300000:.0f}%20{a + 500000:.0f}' for a, b in zip(e, n)]
    d = os.path.join(CACHE, name); os.makedirs(d, exist_ok=True)
    def job(i):
        p = os.path.join(d, f'{i}.json'); q = pts[i:i + 250]
        if os.path.exists(p):
            v = json.load(open(p))
            if len(v) == len(q) and min(v) > 60: return v
        v = []
        for t in range(12):                            # the service answers 0 when it is overloaded
            r = curl('https://services.gugik.gov.pl/nmt/?request=GetHByPointList&list=' + ','.join(q))
            try:
                v = [float(s.split()[2]) for s in r.stdout.strip().split(',') if s.strip()]
                if len(v) == len(q) and min(v) > 60:
                    json.dump(v, open(p, 'w')); return v
            except (ValueError, IndexError): pass
            time.sleep(2 + 2 * t)
        raise SystemExit(f'elevation block {name}/{i} incomplete: {len(v)} values, {sum(h <= 60 for h in v)} empty')
    with ThreadPoolExecutor(4) as ex: v = list(ex.map(job, range(0, len(pts), 250)))
    return np.array(sum(v, [])).reshape(nz, nx)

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
def plain(s): return s.translate(str.maketrans('„”', '""'))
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
        wet = np.zeros(px.shape, bool)
        for rings in water:                            # even-odd rule over all rings of one stretch at once
            part = np.zeros(px.shape, bool)
            for w in rings:
                for a, b in zip(w, w[1:]):
                    if a[1] == b[1]: continue
                    k = (a[1] > pz) != (b[1] > pz)
                    part ^= k & (px < (b[0]-a[0]) * (pz-a[1]) / (b[1]-a[1]) + a[0])
            wet |= part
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

def plan_state(rings, land):                           # in every worker: what stands where
    grid = {}
    for s in rings:
        o = s[0]
        for i in range(int(min(v[0] for v in o) // 20), int(max(v[0] for v in o) // 20) + 1):
            for j in range(int(min(v[1] for v in o) // 20), int(max(v[1] for v in o) // 20) + 1): grid.setdefault((i, j), []).append(s)
    STATE.update(land=lambda x, z: land.at(x, z), housed=lambda x, z: any(inside((x, z), s) for s in grid.get((x // 20, z // 20), [])),
                 within=lambda x, z, pad=0: X0+pad < x < X1-pad and Z0+pad < z < Z1-pad)
STATE = {}
def plan_job(a):
    what, r, t, y, h = a; q = STATE['land'], STATE['housed'], STATE['within']
    if what == 'standard': return interiors.standard(r, t, y, h, *q)
    return interiors.landmark(what, r, t, *((5.0, 3) if what == 'mall' else (5.6, 2)), *q)

def main():
    os.makedirs(CACHE, exist_ok=True); os.makedirs(OUT, exist_ok=True)
    osm = fetch_osm(); raw = fetch_dem()
    rivers = [e for e in osm if e['type'] == 'relation' and e['id'] in RIVER]
    if len(rivers) != len(RIVER): raise SystemExit('part of the river is missing from the map data')
    land = Land(raw, [[line(m['geometry']) for m in e['members'] if m.get('geometry')] for e in rivers])
    def touches(p, pad=0): return max(v[0] for v in p) > X0-pad and min(v[0] for v in p) < X1+pad and max(v[1] for v in p) > Z0-pad and min(v[1] for v in p) < Z1+pad
    def within(x, z, pad=0): return X0+pad < x < X1-pad and Z0+pad < z < Z1-pad
    began = time.time(); sunk, rail, tubes = grade.shape(land, osm, line, width, CARS, num, (X0, Z0, X1, Z1)); stands = grade.platforms(rail, osm, line); flights = grade.access(rail, land, stands)
    print(f'land graded {time.time()-began:.0f} s', flush=True)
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
            hall = name == 'Dworzec PKP Powi\u015ble'      # stands on the roof of the railway tunnel; a little further back, to leave room for the stairs
            if hall: s, tri = ([[(x - 7, z + 3.8) for x, z in q] for q in o] for o in (s, tri))
            if how == 'default':
                got = [height(q, 100) for c, q in parts if inside(c, s)]
                got = [h for h, w in got if w != 'default']
                if got: hgt, how = max(got), 'parts'
            if name == 'Elektrownia Powi\u015ble' and how == 'default': hgt, how = 15.96, 'estimated'      # up to the terraces; the nave and the gables stand on them
            if name == 'Centrum Nauki Kopernik': hgt = 13.2
            if 'Planetarium' in name: hgt = 15
            if t.get('building') == 'stadium' and size > 20000: name, hgt = name or 'Stadion Narodowy', min(hgt, 42)      # mapped with its spire
            count('building height from ' + how)
            ground = [land.at(*v) for v in s[0]]; lo = min(ground); c = center(s[0])
            if hall: lo = sorted(ground)[len(ground)//2]
            if k == 'roof': lo = max(ground)               # a canopy must clear the highest ground below it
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
    # 2 m cells with a building within 6 m: elsewhere there is nothing to look for
    hood = np.zeros((int((X1-X0)//2) + 9, int((Z1-Z0)//2) + 9), bool)
    for b in buildings:
        o = b['_s'][0]
        for u, v in zip(o, o[1:] + o[:1]):
            n = int(math.dist(u, v)) + 1
            for k in range(n): hood[min(max(int((u[0]+(v[0]-u[0])*k/n-X0)//2) + 4, 0), hood.shape[0]-1), min(max(int((u[1]+(v[1]-u[1])*k/n-Z0)//2) + 4, 0), hood.shape[1]-1)] = True
        i0, i1 = (int((f(q[0] for q in o)-X0)//2) for f in (min, max)); j0, j1 = (int((f(q[1] for q in o)-Z0)//2) for f in (min, max))
        for i in range(max(i0, -4), min(i1 + 1, hood.shape[0]-4)):
            for j in range(max(j0, -4), min(j1 + 1, hood.shape[1]-4)):
                if not hood[i+4, j+4] and inside((X0+2*i+1, Z0+2*j+1), b['_s']): hood[i+4, j+4] = True
    for _ in range(4):
        w = np.pad(hood, 1); hood = w[1:-1, 1:-1] | w[:-2, 1:-1] | w[2:, 1:-1] | w[1:-1, :-2] | w[1:-1, 2:] | w[:-2, :-2] | w[2:, 2:] | w[:-2, 2:] | w[2:, :-2]
    hood = hood.tolist()
    def free(x, z, r=.6):
        i, j = int((x-X0)//2) + 4, int((z-Z0)//2) + 4
        if r <= 4 and 0 <= i < len(hood) and 0 <= j < len(hood[0]) and not hood[i][j]: return True
        return not any(housed(x + r*math.cos(a), z + r*math.sin(a)) for a in [k * math.pi / 4 for k in range(8)]) and not housed(x, z)

    # floor plans, several at a time
    began = time.time()
    memo_path = os.path.join(CACHE, 'plans.json'); memo = json.load(open(memo_path)) if os.path.exists(memo_path) else {}; fresh, jobs = {}, []
    stamp = zlib.crc32(open(interiors.__file__, 'rb').read()) ^ zlib.crc32(repr([b['rings'] for b in buildings]).encode()) ^ zlib.crc32(land.h.tobytes())
    for b in buildings:
        k = b['_k']
        if b['low'] > .5 or k in ('roof', 'garage', 'garages', 'shed', 'hut', 'service', 'church', 'cathedral', 'chapel', 'houseboat', 'boat', 'ship') or 'Planetarium' in b['name'] or 'elektroenergetyczna' in b['name']: continue
        r, t = b['_s'], [[(p[i], p[i+1]) for i in range(0, len(p), 2)] for p in b['tri']]
        if land.under(b['x'], b['z']) or min(land.at(*v) for v in r[0]) < -1: continue
        what = {'Elektrownia Powi\u015ble': 'mall', 'Centrum Nauki Kopernik': 'science'}.get(b['name'], 'standard')
        jobs.append((b, f"{stamp} {b['id']} {b['h']}", (what, r, t, b['y'], b['h'])))
    todo = [j for j in jobs if j[1] not in memo]
    if todo:
        with ProcessPoolExecutor(min(8, max(1, (os.cpu_count() or 2) // 2)), initializer=plan_state, initargs=([b['_s'] for b in solid], land)) as ex:
            for j, plan in zip(todo, ex.map(plan_job, [j[2] for j in todo], chunksize=6)): memo[j[1]] = plan and json.loads(json.dumps(plan, default=float))
    for b, key, _ in jobs:
        k = b['_k']; plan = memo[key]; fresh[key] = plan and dict(plan)
        if not plan: count('buildings without an entrance'); continue
        if plan['kind'] == 'house': plan['use'] = 'office' if k in ('office', 'commercial', 'public', 'university', 'school', 'educational_research', 'college', 'civic', 'government', 'retail') else 'flat'
        else: plan['use'] = plan['kind']
        if plan['kind'] == 'science': b['h'] = round(plan['y'] - b['y'] + 2*5.6 + 1.6, 2)     # two tall storeys above the entrance level
        count('plans: ' + plan['kind']); count('doors per storey', len(plan['doors']) + len(plan['entries']))
        def neat(v): return round(v, 3) if isinstance(v, float) else [neat(q) for q in v] if isinstance(v, (list, tuple)) else v
        b['plan'] = {q: neat([flat(p) for p in v]) if q in ('slab', 'paved', 'atria') else neat(v) for q, v in plan.items() if q != 'cells'}
    json.dump(fresh, open(memo_path, 'w'), default=float)
    print(f'{len(buildings)} buildings, floor plans {time.time()-began:.1f} s', flush=True)

    # ground cover, streets and decks
    COVER = {('landuse', 'grass'): 'grass', ('leisure', 'garden'): 'grass', ('leisure', 'park'): 'grass', ('natural', 'scrub'): 'wood', ('natural', 'sand'): 'sand',
             ('natural', 'wood'): 'wood', ('landuse', 'forest'): 'wood', ('landuse', 'meadow'): 'grass', ('natural', 'grassland'): 'grass', ('leisure', 'pitch'): 'pitch',
             ('landuse', 'flowerbed'): 'bed', ('natural', 'water'): 'water', ('natural', 'shoal'): 'sand', ('leisure', 'playground'): 'sand', ('amenity', 'parking'): 'parking'}
    areas, roads, bridges, woods, lots, plots, lawns = [], [], [], [], [], [], []
    tunnels, nodes_, tubes_, rail_ = set(), {}, [], rail['tracks']
    for e in osm:
        if e['type'] == 'node': nodes_[e['id']] = e
        t = e.get('tags', {}); layer = num(t.get('layer')) or 0
        kind = next((v for (a, b), v in COVER.items() if t.get(a) == b), None)
        if kind == 'parking' and t.get('parking') in ('underground', 'multi-storey', 'rooftop', 'garage_boxes', 'carports'): continue
        plaza = t.get('area') == 'yes' and t.get('highway') in ('pedestrian', 'footway')
        if (kind or plaza) and e.get('id') not in RIVER and layer >= 0 and t.get('indoor') != 'yes' and e['type'] != 'node':
            for s in shapes(e, .25):
                if not touches(s[0]) or abs(area(s[0])) < 4: continue
                s, tri = pieces(s)
                if not tri: count('broken areas'); continue
                areas.append(dict(k=kind or 'plaza', p=[flat(q) for q in tri]))
                if kind == 'wood': woods.append(s)
                if kind == 'parking': lots.append(s[0])
                if kind == 'bed': plots.append(s)
                if kind in ('grass', 'bed'): lawns.append(s)
            continue
        if e['type'] != 'way' or 'geometry' not in e: continue
        if not all(e['geometry']) or len(e['geometry']) < 2: continue
        full = line(e['geometry'])
        if not touches(full, 60): continue
        rail_way = t.get('railway') in ('rail', 'tram', 'light_rail'); hw = t.get('highway')
        bridge = t.get('bridge', 'no') != 'no'
        if not (rail_way or hw) or hw in ('proposed', 'construction', 'corridor', 'elevator', 'platform', 'raceway') or t.get('indoor') == 'yes': continue
        if rail_way and t['railway'] == 'rail' and min(abs(u.of(full[len(full)//2])[1]) for u in rail_.values()) < 2.5: continue      # part of the railway, built as a whole
        if e['id'] in grade.ROAD_TUNNEL:
            tubes_.append(dict(id=e['id'], name='Tunel Wis\u0142ostrady', k='road', w=round(width(t), 2), p=full, n=e['nodes'], hw=hw, t=t, rank=streets.RANK[hw.replace('_link', '')], bridge=True)); continue
        if t.get('tunnel', 'no') not in ('no', 'building_passage') or layer < 0:
            count('tunnel ways left out')
            if hw and hw.replace('_link', '') in CARS: tunnels.update((e['nodes'][0], e['nodes'][-1]))
            continue
        w = 3.2 if rail_way else width(t)
        kind = 'rail' if rail_way else 'steps' if hw == 'steps' else 'road' if hw.replace('_link', '') in CARS else 'cycle' if hw == 'cycleway' else 'walk'
        rank = streets.RANK.get((hw or '').replace('_link', ''))
        (bridges if bridge else roads).append(dict(id=e['id'], name=t.get('name', ''), k=kind, w=round(w, 2), p=full, n=e['nodes'], hw=hw or 'rail', t=t, rank=rank, bridge=bridge))
    for u in tubes:                                    # stairs that now lead under ground
        if u['k'] != 'stairs': continue
        c = ((u['p'][0][0] + u['p'][1][0])/2, (u['p'][0][2] + u['p'][1][2])/2)
        roads = [r for r in roads if r['k'] != 'steps' or math.dist(((r['p'][0][0] + r['p'][-1][0])/2, (r['p'][0][1] + r['p'][-1][1])/2), c) > 5]
    # heights of the bridges, with the stairs that lead up to them
    grounded = {}
    for r in roads:
        if r['k'] != 'steps':
            for n in r['n']: grounded.setdefault(r['k'] in ('road', 'rail'), set()).add(n)
    dry = lambda x, z: land.at(x, z, land.dry)
    heights = {}
    for road in (True, False): heights.update(streets.bridge_heights([b for b in bridges if (b['k'] in ('road', 'rail')) == road], grounded.get(road, set()), dry))
    spans = {}                                         # tracks and paths on a road bridge lie level with its roadway
    for b in bridges:
        if b['k'] != 'road': continue
        for i in range(len(b['p'])-1):
            p, q = b['p'][i], b['p'][i+1]
            for x in range(int((min(p[0], q[0])-14)//40), int((max(p[0], q[0])+14)//40) + 1):
                for z in range(int((min(p[1], q[1])-14)//40), int((max(p[1], q[1])+14)//40) + 1): spans.setdefault((x, z), []).append((p, q, heights[b['n'][i]], heights[b['n'][i+1]]))
    for b in bridges:
        if b['k'] == 'road': continue
        for i, (n, c) in enumerate(zip(b['n'], b['p'])):
            d = streets.unit(b['p'][max(0, i-1)], b['p'][min(len(b['p'])-1, i+1)]); best = (14, None)
            for p, q, u, v in spans.get((int(c[0]//40), int(c[1]//40)), ()):
                e = streets.unit(p, q); t = ((c[0]-p[0])*e[0] + (c[1]-p[1])*e[1]) / max(.1, math.dist(p, q))
                if abs(d[0]*e[0] + d[1]*e[1]) < .96 or not -.05 < t < 1.05: continue
                o = abs((c[0]-p[0])*e[1] - (c[1]-p[1])*e[0])
                if o < best[0] and abs(u + (v-u)*t - heights[n]) < 5: best = (o, u + (v-u)*t)
            if best[1] is not None: heights[n] = best[1]
    for r in [r for r in roads if r['k'] == 'steps']:
        a, b = r['n'][0], r['n'][-1]
        if (a in heights) == (b in heights): continue
        top, low = (a, b) if a in heights else (b, a); L = [0]
        for u, v in zip(r['p'], r['p'][1:]): L.append(L[-1] + math.dist(u, v))
        yl = land.at(*(r['p'][-1] if low == b else r['p'][0])) + .06; yt = heights[top]
        if yt - yl < .8 or (yt - yl) / L[-1] > 1.1: continue
        for n, l in zip(r['n'], L):
            if n != top: heights[n] = yt + (yl - yt) * (l if top == a else L[-1] - l) / L[-1]
        roads.remove(r); r['bridge'] = True; bridges.append(r); count('stairs up to bridges')
    for w in tubes_:                                   # both tubes of the tunnel, and where the streets run into them
        for n in w['n']: heights[n] = sunk[n] + .05
    mouths = {w['n'][i] for w in tubes_ for i in (0, -1)}
    def cutting(q):                                    # the roadway in front of a portal lies below the land of the height grid
        for u in tubes:
            if u['k'] != 'road' or not u['open']: continue
            a, b = u['p']; L = math.dist((a[0], a[2]), (b[0], b[2])); d = streets.unit((a[0], a[2]), (b[0], b[2])); s = (q[0]-a[0])*d[0] + (q[1]-a[2])*d[1]
            if -.5 < s < L + .5 and abs((q[1]-a[2])*d[0] - (q[0]-a[0])*d[1]) < b[4] + .5: return a[1] + (b[1]-a[1])*s/L + .05
    def height_at(n, q, bridge):
        c = None if n in heights else cutting(q)
        return c if c is not None else heights[n] if n in heights and (bridge or n in mouths) else land.at(*q) + .05

    # traffic and pavements
    cross_ = [e for e in nodes_.values() if e['tags'].get('highway') == 'crossing']
    at_ = lambda e: tuple(float(v) for v in local(e['lat'], e['lon']))
    lights = [at_(e) for e in nodes_.values() if e['tags'].get('highway') == 'traffic_signals' or e['tags'].get('highway') == 'crossing' and e['tags'].get('crossing') == 'traffic_signals']
    cgrid = {}
    for e in cross_: q = at_(e); cgrid.setdefault((int(q[0]//40), int(q[1]//40)), []).append(q)
    drive = tubes_ + [r for r in roads + bridges if r['k'] == 'road' and r['rank'] and r['t'].get('access') not in ('no', 'private') and r['t'].get('motor_vehicle') not in ('no', 'private') and r['t'].get('area') != 'yes']
    J, E = streets.traffic(drive, tunnels, lights, cgrid, (X0, Z0, X1, Z1), height_at)
    span = 2; gw, gd = int((X1-X0)//span), int((Z1-Z0)//span); rx, rz = np.meshgrid(X0 + span*(np.arange(gw)+.5), Z0 + span*(np.arange(gd)+.5), indexing='ij')
    def raster(ps, x_=rx, z_=rz, s_=span):
        g = np.zeros(x_.shape, bool)
        for p in ps:
            i0, i1 = max(0, int((min(v[0] for v in p)-X0)//s_)), max(0, int((max(v[0] for v in p)-X0)//s_)+1); j0, j1 = max(0, int((min(v[1] for v in p)-Z0)//s_)), max(0, int((max(v[1] for v in p)-Z0)//s_)+1)
            x, z = x_[i0:i1, j0:j1], z_[i0:i1, j0:j1]; k = np.zeros(x.shape, bool)
            for a, b in zip(p, p[1:] + p[:1]):
                if a[1] != b[1]: k ^= ((a[1] > z) != (b[1] > z)) & (x < (b[0]-a[0])*(z-a[1])/(b[1]-a[1]) + a[0])
            g[i0:i1, j0:j1] |= k
        return g
    def polys(ok): return [[(p[i], p[i+1]) for i in range(0, len(p), 2)] for a in areas if ok(a['k']) for p in a['p']]
    soft = raster(polys(lambda k: k in ('grass', 'wood', 'bed')))
    def on_green(x, z):
        i, j = int((x-X0)//span), int((z-Z0)//span); return 0 <= i < gw and 0 <= j < gd and bool(soft[i, j])
    feet = [r for r in roads + bridges if r['k'] in ('walk', 'steps') and r['t'].get('area') != 'yes']
    def path(name, pts, w=2.4):                        # people also walk where the map has no ordinary pavement: under ground and on the platforms
        n = []
        for i, q in enumerate(pts):
            k = q[3] if len(q) > 3 and q[3] else (name, i); n.append(k); heights[k] = q[1]
        feet.append(dict(k='walk', t={}, bridge=True, w=w, n=n, p=[(q[0], q[2]) for q in pts]))
    ends_ = [(n, q) for r in roads if r['k'] in ('walk', 'steps') for n, q in zip(r['n'], r['p'])]
    def shift(a, b, o): d = streets.unit((a[0], a[2]), (b[0], b[2])); return a[0] - d[1]*o, a[2] + d[0]*o
    for u in tubes:
        if u['k'] != 'stop': continue
        q = u['p']; pts = []
        for i, v in enumerate(q): a, b = (v, q[i+1]) if i + 1 < len(q) else (q[i-1], v); d = streets.unit((a[0], a[2]), (b[0], b[2])); pts.append((v[0] - d[1]*u['mid'], v[1], v[2] + d[0]*u['mid']))
        for v in tubes:
            if v['k'] != 'stairs' or v['id'] != u['id']: continue
            t = v['p'][1]; n, c = min(ends_, key=lambda e: math.dist(e[1], (t[0], t[2]))); top = [(t[0], t[1], t[2])]
            if math.dist(c, (t[0], t[2])) < 25: top.append((c[0], land.at(*c) + .05, c[1], n))
            pts = pts + top if math.dist((t[0], t[2]), (pts[-1][0], pts[-1][2])) < math.dist((t[0], t[2]), (pts[0][0], pts[0][2])) else top[::-1] + pts
        path(f"stop{u['id']}", pts)
    for i, st in enumerate(stands):
        pts = []; q = st['p']
        for j, v in enumerate(q): a, b = (v, q[j+1]) if j + 1 < len(q) else (q[j-1], v); pts.append((*shift(a, b, 0), 0) if False else None); d = streets.unit((a[0], a[2]), (b[0], b[2])); o = (v[3] + v[4])/2; pts[-1] = (v[0] - d[1]*o, v[1], v[2] + d[0]*o)
        path(f'platform{i}', pts, max(1.6, q[0][4] - q[0][3] - 2.2))
    for i, (a, b, w) in enumerate(flights):
        n, c = min(ends_, key=lambda e: math.dist(e[1], (b[0], b[2])) + (99 if abs(land.at(*e[1]) - b[1]) > 3 else 0)); low = [tuple(b)]
        k, m = min(((k, m) for f in feet if str(f['n'][0]).startswith("('platform") for k, m in zip(f['n'], f['p'])), key=lambda e: math.dist(e[1], (a[0], a[2])) if abs(heights[e[0]] - a[1]) < 1 else math.dist(e[1], (b[0], b[2])))
        if abs(heights[k] - a[1]) < 1:                 # from the platform down to the land
            if math.dist(c, (b[0], b[2])) < 45: low.append((c[0], land.at(*c) + .05, c[1], n))
            path(f'flight{i}', [(m[0], heights[k], m[1], k), tuple(a)] + low, w - .6)
        else:
            n, c = min(ends_, key=lambda e: math.dist(e[1], (a[0], a[2]))); high = [(c[0], land.at(*c) + .05, c[1], n)] if math.dist(c, (a[0], a[2])) < 45 else []
            path(f'flight{i}', high + [tuple(a), tuple(b), (m[0], heights[k], m[1], k)], w - .6)
    wn, wl, made = streets.pavements(feet, on_green, height_at, lambda x, z: land.at(x, z) + .04, free, lambda x, z, pad: (within(x, z, pad) or 1066 < x < 1146 and -590 < z < 0) and not (land.under(x, z) and False), (J, E), drive)
    for p in made: roads.append(dict(id=0, name='', k='walk', w=2.2, p=p, n=[], hw='footway', t={}, rank=None, bridge=False))
    print(f'traffic: {len(J)} junctions, {sum(j["lit"] for j in J)} lit, {len(E)} stretches; people: {len(wn)} nodes, {len(wl)} links, {len(made)} pavements added; {time.time()-began:.0f} s', flush=True)
    for r in roads + bridges: r['q'] = simplify(r['p'], .08)
    roads = [r for r in roads if touches(r['q'])]

    # The Swietokrzyski deck is one slab with footways on both sides.
    main_ = [b for b in bridges if b['name'].startswith('Most \u015awi') and b['k'] == 'road']
    def near(p, q):
        dx, dz = q[1][0]-q[0][0], q[1][1]-q[0][1]; L = dx*dx + dz*dz or 1; u = min(1, max(0, ((p[0]-q[0][0])*dx + (p[1]-q[0][1])*dz) / L))
        return math.dist(p, (q[0][0]+u*dx, q[0][1]+u*dz))
    def beside(b): return b not in main_ and all(min(near(v, (g['p'][i], g['p'][i+1])) for g in main_ for i in range(len(g['p'])-1)) < 16 for v in (b['p'][0], b['p'][-1]))
    decks = []
    def deck(b, p, w): decks.append(dict(name=b['name'], k=b['k'], w=w, p=[[round(v, 2) for v in q] for q in p]))
    chains = []
    for b in main_:
        p = [(q[0], heights[n], q[1]) for n, q in zip(b['n'], b['p'])]
        again = True
        while again:
            again = False
            for c in chains:
                for u, v in ((c, p), (c, p[::-1]), (c[::-1], p), (c[::-1], p[::-1])):
                    if math.dist(u[-1], v[0]) < .3: p = u + v[1:]; chains.remove(c); again = True; break
                if again: break
        chains.append(p)
    if len(chains) == 2: a, b = (c if c[0][0] < c[-1][0] else c[::-1] for c in chains); deck(main_[0], [tuple((u+v)/2 for u, v in zip(a[i], b[i])) for i in (0, -1)], 30)
    else: raise SystemExit(f'the Swietokrzyski bridge has {len(chains)} carriageways')
    for b in bridges:
        if b in main_ or beside(b) or not touches(b['p']): continue
        q = [(v[0], heights[n], v[1]) for n, v in zip(b['n'], b['p'])]; keep = [q[0]]
        for u, v, w in zip(q, q[1:], q[2:]):              # drop what adds nothing
            f = math.dist(streets.xz(u), streets.xz(v)) / max(.01, math.dist(streets.xz(u), streets.xz(v)) + math.dist(streets.xz(v), streets.xz(w)))
            if abs(cross(streets.xz(keep[-1]), streets.xz(v), streets.xz(w))) > .15 * math.dist(streets.xz(keep[-1]), streets.xz(w)) or abs(u[1] + (w[1]-u[1])*f - v[1]) > .05: keep.append(v)
        deck(b, keep + [q[-1]], b['w'])

    # what is paved, for keeping other things off it: discs along the ways, those people use apart
    doors_ = {}
    for b in buildings:
        for e in (b.get('plan') or {}).get('entries', ()): doors_.setdefault((int(e[0]//10), int(e[1]//10)), []).append(e)
    pave, small, large = {}, {}, {}                    # everything; for quick checks the discs up to 2 m in 5 m cells, and the larger ones
    def block(x, z, r, what=''):
        q = (x, z, r, what); c = (int(x//10), int(z//10)); pave.setdefault(c, []).append(q)
        if r <= 1.9: small.setdefault((int(x//5), int(z//5)), []).append(q)
        else: large.setdefault(c, []).append(q)
    for r in roads:
        for a, b in zip(r['q'], r['q'][1:]):
            L = math.dist(a, b)
            for s in np.arange(0, L + .01, max(.7, r['w']/4)): block(a[0]+(b[0]-a[0])*s/max(L, .1), a[1]+(b[1]-a[1])*s/max(L, .1), r['w']/2, r['k'])
    def along(p, every=1.5):                           # points with height and sides along a strip
        for a, b in zip(p, p[1:]):
            L = math.dist((a[0], a[2]), (b[0], b[2])); d = streets.unit((a[0], a[2]), (b[0], b[2]))
            for s in np.arange(0, L + .01, every): yield [u + (v-u)*s/max(L, .01) for u, v in zip(a, b)], d
    for u in tubes:
        if u['open']:
            for v, d in along(u['p']):
                for o in np.arange(v[3] - .5, v[4] + 1.6, 2): block(v[0] - d[1]*o, v[2] + d[0]*o, 1.5, 'pit')
    for u in list(rail['beds'].values()):
        for v, d in along(u[30:], 2): block(v[0], v[2], 3.1, 'track' if not v[5] else 'high')
    for st in stands:
        for v, d in along(st['p'], 2): block(v[0] - d[1]*(v[3]+v[4])/2, v[2] + d[0]*(v[3]+v[4])/2, (v[4]-v[3])/2 + .6, 'platform')
    for a, b, w in flights:
        for v, d in along([a, b], 1): block(v[0], v[2], w/2 + .5, 'platform')
    for d in decks:
        for a, b in zip(d['p'], d['p'][1:]):
            L = math.dist((a[0], a[2]), (b[0], b[2]))
            for s in np.arange(0, L + .01, max(1, d['w']/4)):
                x, y, z = (u + (v-u)*s/max(L, .1) for u, v in zip(a, b))
                if y - land.at(x, z) < 9: block(x, z, d['w']/2, 'deck')
    def around(x, z, r):
        i, j, k = int(x//10), int(z//10), int(r//10) + 1
        return [q for a in range(-k, k+1) for b in range(-k, k+1) for q in pave.get((i+a, j+b), ())]
    def clear(x, z, r, skip=()):
        if not within(x, z, 3) or land.under(x, z): return False
        i, j = int(x//10), int(z//10)
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                if any(abs(x-e[0]-e[2]*2.5) < 3.4 and abs(z-e[1]-e[3]*2.5) < 3.4 for e in doors_.get((i+a, j+b), ())): return False
                for q in large.get((i+a, j+b), ()):
                    if (x-q[0])**2 + (z-q[1])**2 < (q[2]+r)**2 and q[3] not in skip: return False
        i, j = int(x//5), int(z//5)
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for q in small.get((i+a, j+b), ()):
                    if (x-q[0])**2 + (z-q[1])**2 < (q[2]+r)**2 and q[3] not in skip: return False
        return free(x, z, r)
    def facing(x, z, kinds, reach=14):                 # heading from here to the nearest way of these kinds
        c = min((q for q in around(x, z, reach) if q[3] in kinds and .3 < math.dist(q[:2], (x, z)) < reach), key=lambda q: math.dist(q[:2], (x, z)) - q[2], default=None)
        return streets.unit((x, z), c[:2]) if c else None
    turn = lambda u: round(math.atan2(u[0], -u[1]), 3)       # for things whose front is their -z side

    # zebras
    zebra, seen_z = [], {n: e for n, e in nodes_.items() if e['tags'].get('highway') == 'crossing' and e['tags'].get('crossing') not in ('unmarked', 'no', 'informal') and e['tags'].get('crossing:markings') != 'no'}
    for r in roads + [b for b in bridges if b['k'] == 'road']:
        if r['k'] != 'road' or r['bridge'] and r in main_: continue
        for i, n in enumerate(r['n']):
            if n not in seen_z or not within(*r['p'][i], 4) or r['bridge']: continue
            a, b = r['p'][max(0, i-1)], r['p'][min(len(r['p'])-1, i+1)]; d = streets.unit(a, b); t = seen_z.pop(n)['tags']
            zebra.append(dict(p=r['p'][i], d=d, w=r['w'], lit=t.get('crossing') == 'traffic_signals', one=r['t'].get('oneway') == 'yes', rank=r['rank'] or 0))

    # parked cars: marked car parks, then along quiet streets
    parked, spots_ = [], {}
    def park(x, z, a):
        if not within(x, z, 6) or land.under(x, z) or not free(x, z, 1.2) or any(math.dist((x, z), q) < 2.3 for u in (-1, 0, 1) for v in (-1, 0, 1) for q in spots_.get((int(x//8)+u, int(z//8)+v), ())): return False
        spots_.setdefault((int(x//8), int(z//8)), []).append((x, z)); parked.append([round(x, 1), round(z, 1), round(a, 3)]); block(x, z, 1.9, 'car'); return True
    for o in lots:
        e = max(zip(o, o[1:] + o[:1]), key=lambda s: math.dist(*s)); u = streets.unit(*e); v = (-u[1], u[0])
        a0, a1 = min(q[0]*u[0]+q[1]*u[1] for q in o), max(q[0]*u[0]+q[1]*u[1] for q in o); b0, b1 = min(q[0]*v[0]+q[1]*v[1] for q in o), max(q[0]*v[0]+q[1]*v[1] for q in o)
        deep = b1 - b0; along_ = deep < 3.6
        rows = [deep/2] if deep < 9 else [k for i in range(20) for k in (2.7 + 16*i, 13.7 + 16*i) if k < deep - 2]
        for k in rows:
            for s in np.arange(3.1 if along_ else 1.5, a1 - a0 - 1.2, 6.2 if along_ else 2.7):
                x, z = u[0]*(a0+s) + v[0]*(b0+k), u[1]*(a0+s) + v[1]*(b0+k)
                if rnd(round(x), round(z), 'lot') < .74 and inside((x, z), [o]) and not any(math.dist((x, z), q[:2]) < q[2] + .4 for q in around(x, z, 6) if q[3] == 'road' and q[2] > 1.9): park(x, z, math.atan2(u[1], u[0]) if along_ else math.atan2(v[1], v[0]) + (math.pi if rnd(x) < .3 else 0))
    zspots = [z['p'] for z in zebra]
    for r in roads:
        if r['k'] != 'road' or r['hw'] not in ('residential', 'living_street', 'tertiary', 'unclassified'): continue
        for a, b in zip(r['p'], r['p'][1:]):
            L = math.dist(a, b)
            if L < 13: continue
            d = streets.unit(a, b)
            for s in np.arange(6.5, L - 6, 6.1):
                for side in (-1, 1):
                    if rnd(r['id'], round(s), side) > .62: continue
                    o = side * (r['w']/2 + 1.12); x, z = a[0]+d[0]*s - d[1]*o, a[1]+d[1]*s + d[0]*o
                    if all(math.dist((x, z), q) > 11 for q in zspots) and all(clear(x+d[0]*k, z+d[1]*k, .75, ('road',) if abs(k) < 1 else ()) for k in (-2, 0, 2)): park(x, z, math.atan2(d[1], d[0]) + (math.pi if side < 0 else 0))

    # lamps, benches, bins, bicycle stands, stops, kiosks
    lamps, benches, bins, racks, stops, kiosks = [], [], [], [], [], []
    def apart(q, o, d): return all(abs(q[0]-p[0]) > d or abs(q[1]-p[1]) > d or math.dist(q, p[:2]) > d for p in o)
    for e in nodes_.values():
        t = e['tags']; x, z = at_(e)
        if not within(x, z, 3) or land.under(x, z) or not free(x, z, .4): continue
        q = [round(x, 1), round(z, 1)]
        if t.get('highway') == 'street_lamp': lamps.append(q)
        elif t.get('amenity') == 'waste_basket': bins.append(q)
        elif t.get('amenity') == 'bench':
            g = num(t.get('direction')); u = None if g is not None else facing(x, z, ('walk', 'steps', 'cycle'))
            benches.append(q + [round(math.radians(g), 3) if g is not None else turn(u) if u else round(6.28*rnd(x, z), 3)]); count('benches mapped')
        elif t.get('amenity') == 'bicycle_parking':
            u = facing(x, z, ('walk', 'road', 'cycle')) or (1, 0); racks.append(q + [turn(u), max(1, min(4, int((num(t.get('capacity')) or 8) // 5)))]); count('bicycle stands mapped')
        elif t.get('advertising') == 'column': kiosks.append(q + [0, 2])
        elif t.get('highway') == 'bus_stop' and any(math.dist((x, z), c) < 14 for q in grade.STOPS.values() for a, b in [q] for c in (a, b, ((a[0]+b[0])/2, (a[1]+b[1])/2))): continue
        elif t.get('highway') == 'bus_stop':
            u = facing(x, z, ('road',), 20)
            if not u or not apart((x, z), stops, 25): continue
            for k in (0, .8, 1.6, 2.4, 3.2, 4.4):
                a, b = x - u[0]*k, z - u[1]*k
                if clear(a, b, 1.1, ('walk',)) and clear(a - u[1]*1.6, b + u[0]*1.6, .8, ('walk',)) and clear(a + u[1]*1.6, b - u[0]*1.6, .8, ('walk',)):
                    stops.append([round(a, 1), round(b, 1), turn(u)]); block(a, b, 2.3, 'thing'); break
    for o in benches: block(o[0], o[1], .9, 'thing')
    for o in racks: block(o[0], o[1], 1.2, 'thing')
    for o in lamps + bins: block(o[0], o[1], .3, 'thing')
    hold = {}
    def scarce(q, d, what):                            # keeps things of one sort d metres apart
        c = (what, int(q[0]//d), int(q[1]//d))
        if any(math.dist(q, p) < d for a in (-1, 0, 1) for b in (-1, 0, 1) for p in hold.get((what, c[1]+a, c[2]+b), ())): return False
        hold.setdefault(c, []).append(tuple(q)); return True
    for o in benches: scarce(o[:2], 24, 'bench')
    for o in lamps: scarce(o, 26, 'lamp')
    for o in bins: scarce(o, 40, 'bin')
    for o in racks: scarce(o[:2], 40, 'rack')
    for r in roads:
        if r['k'] not in ('walk', 'road'): continue
        for a, b in zip(r['q'], r['q'][1:]):
            L = math.dist(a, b)
            if L < 9: continue
            d = streets.unit(a, b)
            for s in np.arange(4 + 4*rnd(r['id'], round(L)), L - 3, 8):
                for side in ((-1, 1) if rnd(r['id'], s) < .5 else (1, -1)):
                    n = (-d[1]*side, d[0]*side); c = (a[0]+d[0]*s, a[1]+d[1]*s)
                    if r['k'] == 'walk' and r['hw'] != 'path':
                        o = r['w']/2 + .55; x, z = c[0]+n[0]*o, c[1]+n[1]*o
                        if all(clear(x+d[0]*k, z+d[1]*k, .42) for k in (-.8, 0, .8)) and scarce((x, z), 24, 'bench'):
                            benches.append([round(x, 1), round(z, 1), turn((-n[0], -n[1]))]); block(x, z, 1, 'thing'); count('benches added along pavements')
                            x, z = x + d[0]*1.7, z + d[1]*1.7
                            if clear(x, z, .3) and scarce((x, z), 40, 'bin'): bins.append([round(x, 1), round(z, 1)]); block(x, z, .4, 'thing')
                        elif r['w'] >= 3 and clear(x+n[0], z+n[1], 1.5) and scarce((x, z), 170, 'kiosk'):
                            kiosks.append([round(x+n[0], 1), round(z+n[1], 1), turn((-n[0], -n[1])), int(rnd(x) < .55)]); block(x+n[0], z+n[1], 1.7, 'thing')
                    if r['k'] == 'road' and (r['rank'] or 0) > 1:
                        o = r['w']/2 + .7; x, z = c[0]+n[0]*o, c[1]+n[1]*o
                        if clear(x, z, .2) and scarce((x, z), 26, 'lamp'): lamps.append([round(x, 1), round(z, 1)]); block(x, z, .3, 'thing'); count('lamps added')
    for b in buildings:                                # stands for bicycles beside the way in
        if not b.get('plan') or b['plan']['use'] == 'flat' and rnd(b['x']) > .35: continue
        for e in b['plan']['entries'][:1]:
            for k in (4.6, -4.6, 6.5, -6.5):
                x, z = e[0] + e[2]*1.5 - e[3]*k, e[1] + e[3]*1.5 + e[2]*k
                if all(clear(x - e[3]*j, z + e[2]*j, .5) for j in (-1, 0, 1)) and scarce((x, z), 22, 'rack'):
                    racks.append([round(x, 1), round(z, 1), turn((e[2], e[3])), 1]); block(x, z, 1.3, 'thing'); count('bicycle stands added'); break

    # road signs: 0 pedestrian crossing, 1 give way, 2 stop, 3 priority road, 4 limit 30, 5 limit 50, 6 no parking, 7 one way, 8 cycleway, 9 bus stop, 10 no entry, 11 car park
    signs = []
    def sign(kind, c, d, off, gap=2.2):                # beside the road at c, on the right of whoever comes along d
        for k in (0, .5, 1, 1.6):
            x, z = c[0] - d[1]*(off+k), c[1] + d[0]*(off+k)
            if clear(x, z, .12, ('walk', 'cycle')) and scarce((x, z), gap, 'sign'): signs.append([round(x, 2), round(z, 2), round(math.atan2(-d[1], -d[0]), 3), kind]); block(x, z, .2, 'thing'); return
    for z in zebra:
        if z['lit']: continue
        d, c, o = z['d'], z['p'], z['w']/2 + .55
        sign(0, (c[0]-d[0]*2.9, c[1]-d[1]*2.9), d, o)
        if not z['one']: sign(0, (c[0]+d[0]*2.9, c[1]+d[1]*2.9), (-d[0], -d[1]), o)
    legs = {}
    for e in E:
        for k in ('a', 'b'): legs.setdefault(e[k], []).append(e)
    for i, e in enumerate(E):
        if e['bridge']: continue
        p = [streets.xz(q) for q in e['p']]; L = sum(math.dist(a, b) for a, b in zip(p, p[1:])); o = e['hw'] + .55
        one = not e['back']; d0, d1 = streets.unit(p[0], p[1]), streets.unit(p[-2], p[-1]); neg = lambda d: (-d[0], -d[1])
        for node, c, d, comes in ((e['b'], p[-1], d1, True), (e['a'], p[0], neg(d0), not one)):
            top = max(x['rank'] for x in legs[node])
            if not comes or J[node]['lit'] or J[node]['exit'] or len(legs[node]) < 3: continue
            if e['rank'] < top: sign(2 if rnd(i, node) < .12 else 1, c, d, o)
            elif e['rank'] > 2: sign(3, (c[0]-d[0]*6, c[1]-d[1]*6), d, o)
        if one and L > 30 and e['rank'] < 5: sign(7, (p[0][0]+d0[0]*2, p[0][1]+d0[1]*2), d0, o); sign(10, p[-1], neg(d1), o)
        mid = len(p)//2; dm = streets.unit(p[mid-1], p[mid])
        if L > 60 and e['rank'] == 2: sign(4 if rnd(i) < .5 else 6, p[mid], dm, o, 40)
        if L > 110 and e['rank'] > 2: sign(5 if rnd(i) < .6 else 6, p[mid], dm, o, 60)
    for r in roads:
        if r['k'] == 'cycle' and math.dist(r['q'][0], r['q'][-1]) > 25 and scarce(r['q'][0], 70, 'cycle'): sign(8, r['q'][0], streets.unit(*r['q'][:2]), r['w']/2 + .4)
    for s in stops: u = (math.sin(s[2]), -math.cos(s[2])); sign(9, (s[0] - u[1]*3.1 + u[0]*.6, s[1] + u[0]*3.1 + u[1]*.6), (-u[1], u[0]), 0)
    for o in lots:
        if abs(area(o)) > 160: c = o[0]; sign(11, c, (1, 0), .4, 30)

    # flower beds with stone rims: x, z, half length, half width, angle, 1 with a small tree in the middle
    beds, trees, spot = [], [], {}
    def lonely(x, z, d): return all(math.hypot(x-t[0], z-t[1]) > d for a in (-1, 0, 1) for b in (-1, 0, 1) for t in spot.get((int(x//9)+a, int(z//9)+b), ()))
    def plant_tree(x, z, h, why, pit=None):            # pit: a bed of its own in the pavement
        t = [round(x, 1), round(z, 1), round(h, 1), int(not on_green(x, z)) if pit is None else pit]
        trees.append(t); spot.setdefault((int(x//9), int(z//9)), []).append(t); count(why)
    def grown(x, z, *k):                               # small, medium or large, as the place allows
        r, q = rnd(*k), rnd(*k, 1)
        if r > .68 and free(x, z, 3.6): return 12.5 + 5*q
        if r > .28 and free(x, z, 2): return 7 + 3.6*q
        return 3.6 + 2*q
    for r in roads:
        if r['k'] != 'walk': continue
        for a, b in zip(r['q'], r['q'][1:]):
            L = math.dist(a, b)
            if L < 6: continue
            d = streets.unit(a, b)
            for s in np.arange(3, L - 2, 5):
                for side in (-1, 1):
                    R = 1.3 + 1.5*rnd(r['id'], round(s), side, 'bed'); q = .62 + .38*rnd(s, side); o = side * (r['w']/2 + R*q + .7); x, z = a[0]+d[0]*s-d[1]*o, a[1]+d[1]*s+d[0]*o
                    if rnd(s, r['id'], side) < .5 and on_green(x, z) and all(on_green(x+R*u, z+R*v) for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1))) and clear(x, z, R + .25) and scarce((x, z), 21, 'bed'):
                        k = int(rnd(x, z) < .6); beds.append([round(x, 1), round(z, 1), round(R, 2), round(R*q, 2), round(math.atan2(d[1], d[0]), 3), k])
                        if k: plant_tree(x, z, 3.4 + 1.8*rnd(z, x), 'trees in flower beds', 0)
                        block(x, z, R + .2, 'thing')
    for e in nodes_.values():
        t = e['tags']
        if t.get('natural') != 'tree': continue
        x, z = at_(e)
        if not within(x, z, 2) or land.under(x, z) or not free(x, z, .3) or not lonely(x, z, 1.6): continue
        if any((x-q[0])**2 + (z-q[1])**2 < (q[2]+.1)**2 for q in around(x, z, 5) if q[3] in ('road', 'thing', 'car')): count('mapped trees in the way'); continue
        h = num(t.get('height')); plant_tree(x, z, min(20, max(3, h)) if h else grown(x, z, e['id']), 'mapped trees')
    for s in woods:                                    # mapped woodland without single trees
        o = s[0]
        for i in range(int(min(v[0] for v in o) // 8), int(max(v[0] for v in o) // 8) + 1):
            for j in range(int(min(v[1] for v in o) // 8), int(max(v[1] for v in o) // 8) + 1):
                x, z = i * 8 + 7 * rnd(i, j), j * 8 + 7 * rnd(j, i, 1)
                if inside((x, z), s) and lonely(x, z, 4.5) and clear(x, z, .8): plant_tree(x, z, grown(x, z, i, j, 2), 'trees filled into woodland', 0)
    for r in roads:
        if r['k'] != 'road' or not r['rank']: continue
        for a, b in zip(r['p'], r['p'][1:]):
            L = math.dist(a, b)
            if L < 6: continue
            d = streets.unit(a, b)
            for s in np.arange(3, L - 2, 4.0):
                for side in (-1, 1):
                    o = side * (r['w']/2 + 1.5); x, z = a[0]+d[0]*s-d[1]*o, a[1]+d[1]*s+d[0]*o
                    if lonely(x, z, 8.5) and clear(x, z, 1.05): plant_tree(x, z, grown(x, z, r['id'], round(s), side), 'street trees added'); block(x, z, .9, 'thing')

    # lawns in the courtyards, and what grows on them
    n_, m_ = int((X1-X0)//4), int((Z1-Z0)//4); gx, gz = np.meshgrid(X0 + 2 + 4*np.arange(n_), Z0 + 2 + 4*np.arange(m_), indexing='ij')
    onlawn, onother = raster(polys(lambda k: k == 'grass'), gx, gz, 4), raster(polys(lambda k: k != 'grass'), gx, gz, 4); green = np.zeros(gx.shape, bool)
    for i, j in np.argwhere(~onlawn & ~onother).tolist():
        x, z = float(gx[i, j]), float(gz[i, j]); g = sum(rnd((i+a)//5, (j+b)//5, 77) for a, b in ((0, 0), (2, 0), (0, 2), (2, 2))) / 4
        if g > .4 and clear(x, z, 2.2): green[i, j] = True
    k = np.pad(green, 1); full = k[:-1, :-1] & k[1:, :-1] & k[:-1, 1:] & k[1:, 1:]        # only lawns at least two cells wide
    green = full[:-1, :-1] | full[1:, :-1] | full[:-1, 1:] | full[1:, 1:]
    rims = [flat(q + [q[0]]) for s in lawns for q in s]
    bits = [(i+a, j+b, i+c, j+d) for i in range(0, n_, 32) for j in range(0, m_, 32) for a, b, c, d in interiors.tiles(green[i:i+32, j:j+32])]
    for i0, j0, i1, j1 in bits:
        a, b, c, d = X0+4*i0, Z0+4*j0, X0+4*i1, Z0+4*j1; areas.append(dict(k='grass', p=[[a, b, c, b, c, d, a, d]])); count('courtyard lawns added')
    k = np.pad(green, 1)
    for axis in (0, 1):                                # straight stretches of their outline
        edge = k[1:, 1:-1] != k[:-1, 1:-1] if axis == 0 else (k[1:-1, 1:] != k[1:-1, :-1]).T
        for i in range(edge.shape[0]):
            for s, e, on in interiors.runs([True if v else None for v in edge[i].tolist()]):
                rims.append([X0+4*i, Z0+4*s, X0+4*i, Z0+4*e] if axis == 0 else [X0+4*s, Z0+4*i, X0+4*e, Z0+4*i])
    bushes = []                                        # x, z, length, angle, kind: 0 shrub, 1 hedge, 2 flower strip, 3 flowers
    for i, j in np.argwhere(green | onlawn).tolist():
        x, z = float(gx[i, j]) + 3*rnd(i, j, 5) - 1.5, float(gz[i, j]) + 3*rnd(j, i, 6) - 1.5
        if rnd(i, j, 7) < .34 and lonely(x, z, 6) and clear(x, z, 1.1): plant_tree(x, z, grown(x, z, i, j, 8), 'lawn trees added', 0)
        x, z = float(gx[i, j]) + 3*rnd(i, j, 9) - 1.5, float(gz[i, j]) + 3*rnd(j, i, 10) - 1.5
        if rnd(i, j, 11) < .1 and clear(x, z, .8): bushes.append([round(x, 1), round(z, 1), round(.7 + .9*rnd(i, j, 12), 2), 0, 0])
    for s in plots:
        o = s[0]
        for x in np.arange(min(v[0] for v in o) + .5, max(v[0] for v in o), 1.3):
            for z in np.arange(min(v[1] for v in o) + .5, max(v[1] for v in o), 1.3):
                x_, z_ = float(x) + .6*rnd(x, z), float(z) + .6*rnd(z, x)
                if inside((x_, z_), s) and within(x_, z_, 3): bushes.append([round(x_, 1), round(z_, 1), .8, 0, 3])
    for e in osm:
        if e['type'] == 'way' and e.get('tags', {}).get('barrier') == 'hedge' and all(e.get('geometry') or [None]):
            p = streets.resample([(q[0], 0, q[1]) for q in line(e['geometry'])], 2.7)
            for a, b in zip(p, p[1:]):
                L = math.dist(a, b); x, z = (a[0]+b[0])/2, (a[2]+b[2])/2
                if L > .6 and within(x, z, 3) and clear(x, z, .1): bushes.append([round(x, 2), round(z, 2), round(L, 2), round(math.atan2(b[2]-a[2], b[0]-a[0]), 3), 1]); count('mapped hedges')
    for b in buildings:
        if b['low'] > .5 or 'Planetarium' in b['name'] or b['name'] == 'Elektrownia Powi\u015ble': continue
        o = b['_s'][0]; sg = 1 if area(o) > 0 else -1
        for a, c in zip(o, o[1:] + o[:1]):
            L = math.dist(a, c)
            if L < 5: continue
            d = ((c[0]-a[0])/L, (c[1]-a[1])/L); n = (sg*d[1], -sg*d[0])
            for s in np.arange(2, L - 1.5, 3.1):
                x, z = a[0]+d[0]*s+n[0]*.75, a[1]+d[1]*s+n[1]*.75
                if rnd(b['x'], s, 3) < .36 and all(clear(x+d[0]*q+n[0]*.35, z+d[1]*q+n[1]*.35, .15) for q in (-1.4, 0, 1.4)):
                    bushes.append([round(x, 2), round(z, 2), 2.9, round(math.atan2(d[1], d[0]), 3), 1 if rnd(b['x'], 4) < .6 else 2])
    for d in decks:                                    # piers, clear of what runs underneath
        d['piers'] = []
        if d['k'] not in ('road', 'rail') or d['name'].startswith('Most \u015awi'): continue
        for a, b in zip(d['p'], d['p'][1:]):
            L = math.dist((a[0], a[2]), (b[0], b[2]))
            for s in np.arange(9, L - 4, 26):
                x, y, z = (u + (v-u)*s/L for u, v in zip(a, b))
                if y - land.at(x, z) > 3 and within(x, z, 2) and not any(math.dist((x, z), q[:2]) < q[2] + 1.5 for q in around(x, z, 14) if q[3] in ('road', 'rail', 'walk', 'cycle', 'car')) and scarce((x, z), 6, 'pier'): d['piers'].append([round(x, 1), round(z, 1), round(y, 2)])
    pillars = []; last = {}
    for k, u in rail['beds'].items():                  # pillars of the railway bridges stand clear of the streets below
        run = 0
        for v, d in along(u[30:], 1):
            run = run + 1 if v[5] > .99 else 0; g = land.at(v[0], v[2])
            if run < 6 or v[1] - g < 3 or math.dist(last.get(k, (0, 0)), (v[0], v[2])) < 15: continue
            if any(math.dist((v[0], v[2]), q[:2]) < q[2] + 1.6 for q in around(v[0], v[2], 14) if q[3] in ('road', 'walk', 'cycle', 'steps', 'car')): continue
            last[k] = (v[0], v[2]); pillars.append([round(v[0], 1), round(v[1], 2), round(v[2], 1)])
    tight = [(round(d['p'][0][0]), round(d['p'][0][2]), d['name'], round(c, 1)) for d in decks for c in [min((v[1] - 1.1 - land.at(v[0], v[2]) for v, _ in along([[*q] for q in d['p']], 1) if any(math.dist((v[0], v[2]), q[:2]) < 1.5 for q in around(v[0], v[2], 6) if q[3] == 'road')), default=9)] if d['k'] != 'steps' and 1 < c < 4]
    low = min((v[1] - 1.1 - land.at(v[0], v[2]), round(v[0]), round(v[2])) for u in rail['beds'].values() for v, _ in along(u[30:], 1) if any(math.dist((v[0], v[2]), q[:2]) < q[2] for q in around(v[0], v[2], 14) if q[3] == 'road'))
    print(f'{len(pillars)} railway pillars; least room for a street under the railway {low}; low decks {tight}')
    for r in roads: r['p'] = r['q']
    print(f'streets furnished {time.time()-began:.0f} s', flush=True)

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
    floors = 4; rise = (plant['h'] - 3.56) / floors; best = None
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
    ladder = dict(x=round(m[0], 3), z=round(m[1], 3), nx=round(n[0], 5), nz=round(n[1], 5), y=plant['y'], ground=3.56, rise=round(rise, 4), floors=floors)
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
               trees=trees, bushes=bushes, lamps=lamps, benches=benches, bins=bins, racks=racks, stops=stops, kiosks=kiosks, signs=signs, beds=beds, rims=rims, parked=parked,
               zebra=[[round(z['p'][0], 2), round(z['p'][1], 2), round(math.atan2(z['d'][1], z['d'][0]), 3), z['w']] for z in zebra],
               junctions=[[round(j['c'][0], 1), round(j['c'][1], 1), round(j['r'], 1), int(j['lit']), int(j['exit'])] for j in J],
               streets=[dict(name=plain(e['name']), a=e['a'], b=e['b'], hw=round(e['hw'], 2), fwd=[round(o, 2) for o in e['fwd']], back=[round(o, 2) for o in e['back']], v=e['v'], rank=e['rank'],
                             bridge=int(e['bridge']), pa=e['pa'], pb=e['pb'], p=[round(c, 2) for q in e['p'] for c in q]) for e in E],
               walkers=dict(p=[c for q in wn for c in q], l=[[l[0], l[1], l[2], round(l[3], 2), round(l[4], 2), l[5], l[6]] for l in wl]), names=names, ladder=ladder,
               strips=[dict(k=u['k'], clear=u['clear'], open=u['open'], cap=u['cap'], p=[round(float(c), 2) for v in u['p'] for c in v]) for u in tubes],
               railway=dict(tracks=[dict(k=int(k), p=[round(float(c), 2) for v in u for c in v]) for k, u in sorted(rail['beds'].items())], pillars=pillars, gantries=[[round(v, 2) for v in q] for q in grade.gantries(rail)],
                            platforms=[dict(name=st['name'], track=st['track'], side=st['side'], s=[round(float(v), 1) for v in st['s']], p=[round(float(c), 2) for v in st['p'] for c in [*v, 0]]) for st in stands],
                            stairs=[[round(v, 2) for v in [*a, *b, w]] for a, b, w in flights], notch=[1062, -596, 1150, Z0]), spots=spots,
               spawn=[round(v, 1) for v in spawn], roof=[round(v, 2) for v in roof])
    edge.apply(geo)                                            # the street along the rim and its junctions
    json.dump(geo, open(os.path.join(OUT, 'geo.json'), 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':'))
    dry = float((~land.wet[(Z0-GZ)//STEP:(Z1-GZ)//STEP, (X0-GX)//STEP:(X1-GX)//STEP]).sum()) * STEP * STEP / 1e6
    print(f'land {dry:.2f} km2 of {(X1-X0)*(Z1-Z0)/1e6:.2f} km2; land heights {land.h[~land.wet].min():.1f}..{land.h.max():.1f}')
    for k in ('buildings', 'areas', 'roads', 'decks', 'trees', 'bushes', 'lamps', 'benches', 'bins', 'racks', 'stops', 'kiosks', 'signs', 'beds', 'rims', 'parked', 'zebra', 'names'): print(k, len(geo[k]))
    print(stats); print('ladder', ladder); print('spots', spots); print('spawn', geo['spawn'], 'plant', plant['h'], 'decks', [(d['name'], d['k'], d['p'][0], d['p'][-1]) for d in decks if len(d['name'])])
if __name__ == '__main__': main()
