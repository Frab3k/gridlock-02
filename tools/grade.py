"""Even streets, railway and tunnels. The elevation model is a grid of samples 8 m apart that knows nothing of kerbs, abutments or cuttings, so streets laid
straight on it roll like a pump track. Here every way gets a smooth profile first, and the land is then fitted to the ways."""
import math
import numpy as np
from streets import unit

ROAD_TUNNEL = 4840733, 4937130                             # Tunel Wislostrady, one tube each way
FLOOR, CLEAR, RCLEAR = 1.6, 4.5, 5.9                       # level of the roadway in the tunnel, headroom for cars and for trains
STOPS = dict(((4937130, ((132, -53), (161, -19))), (4840733, ((191, -46), (162, -78)))))      # platforms halfway: Metro Centrum Nauki Kopernik 01 and 02
RAIL_Z = -604                                              # the railway is modelled up to here; the game carries it on to the horizon

def densify(ids, p, step, tag):
    n, q = [ids[0]], [p[0]]
    for i, (a, b) in enumerate(zip(p, p[1:])):
        k = max(1, int(math.ceil(math.dist(a, b) / step)))
        for j in range(1, k): n.append((tag, i, j)); q.append((a[0] + (b[0]-a[0])*j/k, a[1] + (b[1]-a[1])*j/k))
        n.append(ids[i+1]); q.append(p[i+1])
    return n, q

def solve(n, data, weight, triples, pairs, rounds=1500):
    """Least squares: stay near the data, bend little (triples a, b, c, share of a, weight), climb little (pairs a, b, weight)."""
    a, b, c, f, k = (np.array(v) for v in zip(*triples)); a, b, c = a.astype(int), b.astype(int), c.astype(int)
    u, v, t = (np.array(q) for q in zip(*pairs)); u, v = u.astype(int), v.astype(int)
    def A(h):
        r = k * (h[b] - f*h[a] - (1-f)*h[c]); s = t * (h[u] - h[v])
        return weight*h + np.bincount(b, r, n) - np.bincount(a, r*f, n) - np.bincount(c, r*(1-f), n) + np.bincount(u, s, n) - np.bincount(v, s, n)
    D = weight + np.bincount(b, k, n) + np.bincount(a, k*f*f, n) + np.bincount(c, k*(1-f)**2, n) + np.bincount(u, t, n) + np.bincount(v, t, n)
    h = data.copy(); r = weight*data - A(h); z = r / D; p = z.copy(); rz = r @ z
    for i in range(rounds):
        q = A(p); al = rz / (p @ q); h += al*p; r -= al*q
        if np.abs(r / D).max() < 1e-5: break
        z = r / D; new = r @ z; p = z + p*(new/rz); rz = new
    return h

class Profile:
    """A polyline with distances along it."""
    def __init__(self, p):
        self.p = [tuple(q) for q in p]; self.s = [0]
        for a, b in zip(self.p, self.p[1:]): self.s.append(self.s[-1] + math.dist(a, b))
        self.L = self.s[-1]
    def at(self, s):                                       # point and direction
        i = min(max(int(np.searchsorted(self.s, s)) - 1, 0), len(self.p) - 2); a, b = self.p[i], self.p[i+1]; d = unit(a, b); t = s - self.s[i]
        return (a[0] + d[0]*t, a[1] + d[1]*t), d
    def of(self, q):                                       # distance along, offset to the right
        best = (1e9, 0, 0)
        for i, (a, b) in enumerate(zip(self.p, self.p[1:])):
            d = unit(a, b); L = self.s[i+1] - self.s[i]; t = min(L, max(0, (q[0]-a[0])*d[0] + (q[1]-a[1])*d[1])); c = (a[0]+d[0]*t, a[1]+d[1]*t); o = math.dist(c, q)
            if o < best[0]: best = (o, self.s[i] + t, (q[1]-a[1])*d[0] - (q[0]-a[0])*d[1])
        return best[1], math.copysign(best[0], best[2])

def chain(ways):                                           # ways that share end nodes, joined to one line
    ways = [list(zip(n, p)) for n, p in ways]; line = ways.pop(0); again = True
    while again:
        again = False
        for w in ways:
            for v in (w, w[::-1]):
                if v[0][0] == line[-1][0]: line = line + v[1:]; again = True; break
                if v[-1][0] == line[0][0]: line = v[:-1] + line; again = True; break
            if again: ways.remove(w); break
    return [p for _, p in line]

def railway(osm, line, land):
    group = {}
    for e in osm:
        t = e.get('tags', {})
        if e['type'] != 'way' or t.get('railway') != 'rail' or t.get('service') or not e.get('geometry') or not all(e['geometry']): continue
        k = t.get('railway:track_ref', '')
        if k[:1] in '1234' and k[1:] in ('\u015aR', 'C', 'S', ''): group.setdefault(k[0], []).append((e['nodes'], line(e['geometry']), t))
    tracks, raw, holes = {}, [], []
    for k, ways in sorted(group.items()):
        mouth = next(p for n, p, t in ways if t.get('tunnel') != 'yes' and math.dist(p[0], (-86, 834)) < 12)[0]
        p = Profile(chain([(n, q) for n, q, _ in ways])); s, _ = p.of(mouth)
        if p.at(p.L)[0][1] > p.at(0)[0][1]: p = Profile(p.p[::-1]); s, _ = p.of(mouth)
        end = next(q for q in np.arange(s + 1200, p.L, 1) if p.at(q)[0][1] < RAIL_Z)
        q = [p.at(v)[0] for v in np.append(np.arange(s - 150, end, 5), end)]
        tracks[k] = Profile(q)
        for n, w, t in ways:
            if t.get('tunnel') == 'yes': continue
            (holes if t.get('bridge') else raw).append(Profile(w))
    ref = tracks['1']; data = []
    ends = [ref.of(q)[0] for h in holes for q in (h.p[0], h.p[-1])]
    for w in raw:
        for v in np.arange(0, w.L, 4):
            c, _ = w.at(v); s, _ = ref.of(c)
            if s > 156 and all(abs(s - e) > 11 for e in ends): data.append((s, land.at(*c, land.dry)))
    s = np.arange(0, ref.L + 5, 5); data = np.array(data); h, w = np.zeros(len(s)), np.zeros(len(s))
    for i, v in enumerate(s):
        q = data[np.abs(data[:, 0] - v) < 22, 1]
        if len(q) > 5: h[i], w[i] = np.percentile(q, 65), 1
        elif v < 150: h[i], w[i] = 0, 0
    n = len(s); y = solve(n, np.where(w > 0, h, h[w > 0].mean()), w + 1e-6, [(i-1, i, i+1, .5, 9e4) for i in range(1, n-1)], [(i, i+1, 4.) for i in range(n-1)], 6000)
    level = lambda q: float(np.interp(ref.of(q)[0], s, y))
    out = {k: [(*q, level(q)) for q in p.p] for k, p in tracks.items()}
    spans = []                                             # where the track has nothing beneath it
    for h in holes: a, b = sorted(ref.of(q)[0] for q in (h.p[0], h.p[-1])); spans.append((a, b))
    return tracks, out, level, lambda q: any(a <= ref.of(q)[0] <= b for a, b in spans), ref

def shape(land, osm, line, width, cars, num, bounds):
    """Fits the land to the ways. Returns the heights of the nodes of road bridges, the railway and the tunnels."""
    X0, Z0, X1, Z1 = bounds; near = lambda p: max(v[0] for v in p) > X0-90 and min(v[0] for v in p) < X1+90 and max(v[1] for v in p) > Z0-190 and min(v[1] for v in p) < Z1+90
    tracks, rail, level, hollow, ref = railway(osm, line, land)
    ways = []
    for e in osm:
        t = e.get('tags', {}); hw = t.get('highway')
        if e['type'] != 'way' or not hw or not e.get('geometry') or not all(e['geometry']) or len(e['geometry']) < 2 or t.get('indoor') == 'yes' or t.get('area') == 'yes': continue
        if hw in ('proposed', 'construction', 'corridor', 'elevator', 'platform', 'raceway', 'steps'): continue
        p = line(e['geometry'])
        if not near(p): continue
        road = hw.replace('_link', '') in cars; bridge = t.get('bridge', 'no') != 'no'; tube = e['id'] in ROAD_TUNNEL
        if not tube and (t.get('tunnel', 'no') not in ('no', 'building_passage') or (num(t.get('layer')) or 0) < 0 and hw != 'service') or bridge and not road: continue
        n, q = densify(e['nodes'], p, 6, e['id']); ways.append(dict(id=e['id'], n=n, p=q, hw=width(t)/2, road=road, bridge=bridge, tube=tube, rank=1 if road else .002))
    # what makes the samples unreliable: abutments, viaducts and tunnel mouths
    bad = {}
    def mark(q, r, w):
        k = int(r // 10) + 1
        for a in range(-k, k+1):
            for b in range(-k, k+1): bad.setdefault((int(q[0]//10)+a, int(q[1]//10)+b), []).append((*q, r, w))
    for p in tracks.values():
        for v in np.arange(150, p.L, 5): mark(p.at(v)[0], 15, 0)
    for w in ways:
        if w['bridge']:
            for q in w['p']: mark(q, w['hw'] + 6, .03)
            for q in (w['p'][0], w['p'][-1]): mark(q, w['hw'] + 11, 0)
        if w['tube']:
            for q in (w['p'][0], w['p'][-1]): mark(q, 75, 0)
    def trust(q): return min((w for x, z, r, w in bad.get((int(q[0]//10), int(q[1]//10)), ()) if math.dist(q, (x, z)) < r), default=1)
    index, pos, data, weight, triples, pairs, touch = {}, [], [], [], [], [], {}
    for w in ways:
        w['i'] = []
        s = 0; L = sum(math.dist(a, b) for a, b in zip(w['p'], w['p'][1:]))
        for j, (n, q) in enumerate(zip(w['n'], w['p'])):
            if j: s += math.dist(w['p'][j-1], q)
            if n not in index: index[n] = len(pos); pos.append(q); data.append([]); weight.append([])
            i = index[n]; w['i'].append(i); d = unit(w['p'][max(0, j-1)], w['p'][min(j+1, len(w['p'])-1)])
            if w['tube']:
                e = min(s, L - s); data[i].append(FLOOR + 1.0*max(0, 1 - e/50)); weight[i].append(8.)
            elif not w['bridge']:
                y = np.median([land.at(q[0] - d[1]*o, q[1] + d[0]*o, land.dry) for o in (-w['hw']*.6, 0, w['hw']*.6)]); g = trust(q)
                data[i].append(max(y, -1.2)); weight[i].append(g * (1 if w['road'] else .3))
        for a, b, c, u, v, x in zip(w['i'], w['i'][1:], w['i'][2:], w['p'], w['p'][1:], w['p'][2:]):
            e, f = math.dist(u, v), math.dist(v, x)
            if e + f > .5: triples.append((a, b, c, f/(e+f), (500 if w['road'] else 25) * min(4, (6/max(1, (e+f)/2))**3)))
        for a, b, u, v in zip(w['i'], w['i'][1:], w['p'], w['p'][1:]): pairs.append((a, b, .02 * 6/max(.6, math.dist(u, v))))
        if w['road']:
            for j, k in ((0, 1), (-1, -2)): touch.setdefault(w['i'][j], []).append((w['i'][k], w['p'][j], w['p'][k]))
    for b, o in touch.items():                             # streets run on across the joints between ways
        for j, (a, u, v) in enumerate(o):
            for c, _, x in o[j+1:]:
                d, e = unit(u, v), unit(u, x); m, n = math.dist(u, v), math.dist(u, x)
                if d[0]*e[0] + d[1]*e[1] < -.6 and min(m, n) > .3: triples.append((a, b, c, n/(m+n), 500 * min(4, (6/max(1, (m+n)/2))**3)))
    n = len(pos); W = np.array([sum(w) for w in weight]); H = np.array([sum(a*b for a, b in zip(d, w))/sum(w) if w and sum(w) > 0 else land.at(*q, land.dry) for d, w, q in zip(data, weight, pos)])
    before = H.copy(); h = solve(n, H, W + 1e-4, triples, pairs)
    T = [t for t in triples if t[4] > 100]; bend = lambda y: np.abs([y[b] - f*y[a] - (1-f)*y[c] for a, b, c, f, _ in T])
    print(f'profiles: {n} points; roughness 99 % {np.percentile(bend(before), 99):.2f} -> {np.percentile(bend(h), 99):.3f} m, worst {bend(before).max():.2f} -> {bend(h).max():.3f} m')
    # the land follows
    gx, gz = land.nx, land.nz; ST = 4; num_, den = np.zeros((gz, gx)), np.zeros((gz, gx)); full = np.zeros((gz, gx))
    def paint(a, b, ya, yb, hw, rank, core, fade):
        R = hw + fade; i0, i1 = max(0, int((min(a[0], b[0])-R-land.x0)//ST)), min(gx-1, int((max(a[0], b[0])+R-land.x0)//ST)+1); j0, j1 = max(0, int((min(a[1], b[1])-R-land.z0)//ST)), min(gz-1, int((max(a[1], b[1])+R-land.z0)//ST)+1)
        if i1 < i0 or j1 < j0: return
        x, z = np.meshgrid(land.x0 + ST*np.arange(i0, i1+1), land.z0 + ST*np.arange(j0, j1+1)); dx, dz = b[0]-a[0], b[1]-a[1]
        t = np.clip(((x-a[0])*dx + (z-a[1])*dz) / max(1e-6, dx*dx + dz*dz), 0, 1); e = np.maximum(0, np.hypot(x-a[0]-dx*t, z-a[1]-dz*t) - hw)
        w = np.where(e < fade, rank / (e + .25)**3, 0); k = (slice(j0, j1+1), slice(i0, i1+1)); num_[k] += w*(ya + (yb-ya)*t); den[k] += w
        u = np.clip((fade - e) / (fade - core), 0, 1); full[k] = np.maximum(full[k], u*u*(3-2*u))
    for w in ways:
        if w['bridge'] or w['tube']: continue
        for a, b, i, j in zip(w['p'], w['p'][1:], w['i'], w['i'][1:]): paint(a, b, h[i], h[j], w['hw'], w['rank'], 5.8 if w['road'] else 2.5, 13 if w['road'] else 6)
    natural = land.dry.copy(); level_ = np.where(den > 0, num_/np.maximum(den, 1e-12), natural); land.dry = natural + (level_ - natural)*full
    tubes = []
    def cover(p, top, hw, more=0):                         # enough earth over a tunnel, and a little in front of its ends: the land there is cut away
        for n_, ((x, z, y), (u, v, q)) in enumerate(zip(p, p[1:])):
            e0, e1 = more if n_ == 0 else 0, more if n_ == len(p) - 2 else 0
            for j in range(max(0, int((min(z, v)-hw-more-land.z0)//ST)), min(gz-1, int((max(z, v)+hw+more-land.z0)//ST)+1)+1):
                for i in range(max(0, int((min(x, u)-hw-more-land.x0)//ST)), min(gx-1, int((max(x, u)+hw+more-land.x0)//ST)+1)+1):
                    c = (land.x0 + i*ST, land.z0 + j*ST); d = unit((x, z), (u, v)); L = math.dist((x, z), (u, v)); s = (c[0]-x)*d[0] + (c[1]-z)*d[1]; o = abs((c[1]-z)*d[0] - (c[0]-x)*d[1])
                    if -.01 - e0 <= s <= L + .01 + e1 and o < hw: land.dry[j, i] = max(land.dry[j, i], y + (q-y)*min(1, max(0, s/L)) + top)
    heights = {}
    for w in ways:
        if w['bridge'] or w['tube']:
            for n_, i in zip(w['n'], w['i']): heights[n_] = float(h[i])
        if w['tube']:
            p = [(*q, float(h[i])) for q, i in zip(w['p'], w['i'])]; o = w['hw'] + 1.5; cover(p, CLEAR + 1.3, o + 4, 5.7)
            tubes.append(dict(k='road', clear=CLEAR, open=0, cap=[1, 1], p=[[x, y, z, -o, o, 0] for x, z, y in p]))
            for end in (0, -1):                            # the last metres in front of the portal, where the land is cut away
                m = [(*w['p'][end], float(h[w['i'][end]]))]; left = 12; at, came = w['i'][end], w['id']
                while left > .01:
                    v = next(v for v in ways if v['id'] != came and v['road'] and at in (v['i'][0], v['i'][-1])); q = list(zip(v['p'], v['i'])); q = q if q[0][1] == at else q[::-1]
                    for c, i in q[1:]:
                        d = math.dist(c, m[-1][:2]); f = min(1, left/max(d, .01)); m.append((m[-1][0] + (c[0]-m[-1][0])*f, m[-1][1] + (c[1]-m[-1][1])*f, m[-1][2] + (float(h[i])-m[-1][2])*f)); left -= d*f
                        if left <= .01: break
                    at, came = q[-1][1], v['id']
                m = [m[0], m[-1]]; tubes.append(dict(k='road', clear=0, open=1, cap=[1, 0], p=[[x, y, z, -o, o, 0] for x, z, y in m]))
            a, b = STOPS[w['id']]; axis = Profile(w['p']); (s0, o0), (s1, _) = axis.of(a), axis.of(b); s0, s1 = sorted((s0, s1)); q = []; floor = lambda s: float(np.interp(s, axis.s, [v[2] for v in p])) + .15
            for s in np.append(np.arange(s0 - 1, s1 - 1, 5), s1 + 1): c, _ = axis.at(s); q.append([c[0], floor(s), c[1], o - .1, o0 + 2.2, 0])
            tubes.append(dict(k='stop', clear=CLEAR - .15, open=0, cap=[1, 1], p=q, id=w['id'], mid=o0))
            for s, sg in ((s0 - 1, -1), (s1 + 1, 1)):      # stairs to the surface at both ends
                (x, z), d = axis.at(s); x, z = x - d[1]*o0, z + d[0]*o0; y = floor(s); L = 10
                while True:
                    c = (x + sg*d[0]*L, z + sg*d[1]*L); t = land.at(*c, land.dry) + .03
                    if (t - y) / L < .56 or L > 24: break
                    L += .25
                tubes.append(dict(k='stairs', clear=0, open=1, cap=[1, 0], id=w['id'], p=[[x, y, z, -1.5, 1.5, 0], [c[0], t, c[1], -1.5, 1.5, 0]]))
    beds = {}
    for k, p in rail.items():
        q = []; prof = tracks[k]
        for j, (x, z, y) in enumerate(p):
            c, d = prof.at(prof.s[j]); side = [99, 99]
            for o in tracks:
                if o == k: continue
                s, off = tracks[o].of((x, z)); m = tracks[o].at(s)[0]; r = (m[1]-z)*d[0] - (m[0]-x)*d[1]
                if abs(off) < 7.5: side[int(r > 0)] = min(side[int(r > 0)], abs(off)/2)
            side = [2.2 if v > 90 else v for v in side]; q.append([x, y, z, -side[0], side[1], int(hollow((x, z)))])
        beds[k] = q
        t = [v for v, s in zip(q, prof.s) if s <= 150.5]; tubes.append(dict(k='rail', clear=RCLEAR, open=0, cap=[1, 1], p=[[v[0], v[1], v[2], -2.7, 2.7, 0] for v in t])); cover([(v[0], v[2], v[1]) for v in t], RCLEAR + .7, 6.5)
        for (x, y, z, l, r, b), s in zip(q, prof.s):
            if s < 154: continue
            for j in range(int((z-8-land.z0)//ST), int((z+8-land.z0)//ST)+2):
                for i in range(int((x-8-land.x0)//ST), int((x+8-land.x0)//ST)+2):
                    if 0 <= i < gx and 0 <= j < gz and math.dist((land.x0+i*ST, land.z0+j*ST), (x, z)) < 6.2: land.dry[j, i] = min(land.dry[j, i], y - .45)
    t = tracks['4']; m = [(t.at(v)[0], level(t.at(v)[0])) for v in (150, 154.5, 159)]                 # the cutting in front of the tunnel, platforms and all
    tubes.append(dict(k='rail', clear=0, open=1, cap=[1, 0], p=[[c[0], y, c[1], -15.6, 11.6, 0] for c, y in m]))
    for v in np.arange(156, 372, 3):
        (x, z), d = t.at(v); y = level((x, z))
        for o in np.arange(-15.5, 11.6, 2):
            i, j = int(round((x - d[1]*o - land.x0)/ST)), int(round((z + d[0]*o - land.z0)/ST)); land.dry[j, i] = min(land.dry[j, i], y + (-.45 if o < 5 else .3))
    land.h = np.where(land.wet, land.h, np.maximum(land.dry, -1.4)).round(2)
    return heights, dict(tracks=tracks, beds=beds, level=level, hollow=hollow, ref=ref), tubes

def platforms(rail, osm, line):
    """Platforms beside tracks 4 (on its left) and 3 (on its right), as long and as wide as mapped."""
    out = []
    for name, ids in (('Powi\u015ble', (93781365, 108196721)), ('Stadion', (44184230, 44184229))):
        for i, k, side in ((ids[0], '4', -1), (ids[1], '3', 1)):
            e = next(e for e in osm if e['type'] == 'way' and e['id'] == i); q = line(e['geometry']); t = rail['tracks'][k]; s = [t.of(v) for v in q]
            a, b = min(v[0] for v in s), max(v[0] for v in s); area = abs(sum(u[0]*v[1] - v[0]*u[1] for u, v in zip(q, q[1:] + q[:1]))) / 2; W = max(3.2, min(9, area / (b - a)))
            p = []; a = max(a, 153)
            for v in np.append(np.arange(a, b, 6), b):
                (x, z), d = t.at(v); w = W
                for o in rail['tracks']:
                    if o == k: continue
                    f, off = rail['tracks'][o].of((x, z)); m = rail['tracks'][o].at(f)[0]; r = ((m[1]-z)*d[0] - (m[0]-x)*d[1]) * side
                    if r > 2: w = min(w, abs(off) - 3.3)
                if w > 2.2: p.append([x, rail['level']((x, z)) + .76, z, *(sorted((side*1.62, side*(1.62 + w))))])
            out.append(dict(name=name, track=int(k), side=side, p=p, s=[a, b]))
    return out

def access(rail, land, stands):
    """Stairs between platforms and the land around: ((top), (bottom), width)."""
    out = []; t4 = rail['tracks']['4']
    def flight(top, d, w=2.6, slope=.53, down=1):
        L = 1.5
        while L < 34:
            c = (top[0] + d[0]*L, top[2] + d[1]*L); y = land.at(*c)
            if y >= top[1] - slope*L: break
            L += .25
        out.append([list(map(float, top)), [float(c[0]), float(y) + .02, float(c[1])], w])
    for st in stands:
        t = rail['tracks'][str(st['track'])]; q = st['p']; mid = lambda v: (v[3] + v[4]) / 2; a, b = st['s']
        def spot(v, o): (x, z), d = t.at(v); return (x - d[1]*o, z + d[0]*o), d
        if st['name'].startswith('Pow'):
            top, d = spot(150.4, mid(q[0])); y = land.at(*spot(147.5, mid(q[0]))[0]) + .05; base = q[0][1]; L = (y - base) / .56      # down from the roof of the tunnel on to the platform
            out.append([[float(top[0]), float(y), float(top[1])], [float(top[0] + d[0]*L), float(base), float(top[1] + d[1]*L)], 2.4])
            if st['side'] > 0: c, d = spot(b - 4, q[-1][4]); flight((c[0], q[-1][1], c[1]), (-d[1], d[0]))
        else:
            c, d = spot(a, mid(q[0])); flight((c[0], q[0][1], c[1]), (-d[0], -d[1]), 4)
    return out

def gantries(rail):
    out = []; t = rail['tracks']['4']
    for v in np.arange(172, t.L - 4, 52):
        (x, z), d = t.at(v); o = [0]
        for k, u in rail['tracks'].items():
            if k != '4': c = u.at(u.of((x, z))[0])[0]; o.append((c[1]-z)*d[0] - (c[0]-x)*d[1])
        a, b = min(o) - 2.7, max(o) + 2.7; out.append([float(x - d[1]*a), float(z + d[0]*a), float(x - d[1]*b), float(z + d[0]*b), rail['level']((x, z))])
    return out
