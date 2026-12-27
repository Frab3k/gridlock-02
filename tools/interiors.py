"""Floor plans for imported buildings, worked out on a grid of 0.4 m cells aligned with the longest walls.

A plan holds one layout shared by all storeys: a corridor through every wing, a stairwell beside an entrance hall, and rooms along
the corridor, each with its own door. Landmarks get open atria with galleries, shops or exhibition bays and straight stairs instead.
"""
import heapq, math
from collections import deque
import numpy as np

C = .4
CORR, STAIR, HALL, ATRIUM, ROOM = 1, 2, 3, 4, 10
N4 = ((1, 0), (-1, 0), (0, 1), (0, -1))

def largest(m):
    """Largest rectangle of true cells: i0, j0, i1, j1 (exclusive)."""
    best = (0, 0, 0, 0, 0); h = [0] * m.shape[1]
    for i, row in enumerate(m.tolist()):
        stack = []
        for j, on in enumerate(row + [False]):
            c = 0
            if j < len(row): c = h[j] = h[j] + 1 if on else 0
            at = j
            while stack and stack[-1][1] >= c:
                at, t = stack.pop(); a = t * (j - at)
                if a > best[0]: best = (a, i - t + 1, at, i + 1, j)
            stack.append((at, c))
    return best[1:]
def runs(v):
    """Maximal runs of equal consecutive items that are not None: (start, end, item)."""
    s = 0
    for k in range(1, len(v) + 1):
        if k == len(v) or v[k] != v[s]:
            if v[s] is not None: yield s, k, v[s]
            s = k
def flood(lab, free, seeds):
    q = deque(seeds); d = {s: 0 for s in seeds}
    while q:
        c = q.popleft()
        for a, b in N4:
            n = (c[0]+a, c[1]+b)
            if n in d or not (0 <= n[0] < lab.shape[0] and 0 <= n[1] < lab.shape[1]) or not free[n]: continue
            d[n] = d[c] + 1; q.append(n)
    return d

class Grid:
    def __init__(self, rings, turn=0):
        o = rings[0]; e = sum(math.dist(a, b) * np.exp(4j * math.atan2(b[1]-a[1], b[0]-a[0])) for r in rings[:1] for a, b in zip(r, r[1:] + r[:1]))
        t = np.angle(e) / 4 + turn * math.pi / 2; self.u, self.v = (math.cos(t), math.sin(t)), (-math.sin(t), math.cos(t)); self.rings = rings
        p = [(x*self.u[0] + z*self.u[1], x*self.v[0] + z*self.v[1]) for x, z in o]
        self.a, self.b = min(q[0] for q in p) - C, min(q[1] for q in p) - C
        self.ni, self.nj = int((max(q[0] for q in p) - self.a) / C) + 2, int((max(q[1] for q in p) - self.b) / C) + 2
        i, j = np.meshgrid(np.arange(self.ni), np.arange(self.nj), indexing='ij'); x, z = self.w(i + .5, j + .5); m = np.zeros(x.shape, bool)
        for r in rings:
            for a, b in zip(r, r[1:] + r[:1]):
                if a[1] != b[1]: m ^= ((a[1] > z) != (b[1] > z)) & (x < (b[0]-a[0]) * (z-a[1]) / (b[1]-a[1]) + a[0])
        self.m = m; self.lab = np.where(m, -1, 0)
    def w(self, i, j):
        a, b = self.a + i * C, self.b + j * C
        return a*self.u[0] + b*self.v[0], a*self.u[1] + b*self.v[1]
    def dir(self, a, b): return a*self.u[0] + b*self.v[0], a*self.u[1] + b*self.v[1]
    def ray(self, p, d, far=60):
        """First outline hit: distance, outward normal, distance to the nearer end of that wall."""
        best = None
        for k, r in enumerate(self.rings):
            for a, b in zip(r, r[1:] + r[:1]):
                e = (b[0]-a[0], b[1]-a[1]); q = d[0]*e[1] - d[1]*e[0]
                if abs(q) < 1e-9: continue
                f = (a[0]-p[0], a[1]-p[1]); t = (f[0]*e[1] - f[1]*e[0]) / q; s = (f[0]*d[1] - f[1]*d[0]) / q
                if 0 < t < far and 0 <= s <= 1 and (best is None or t < best[0]):
                    L = math.hypot(*e); n = (e[1]/L, -e[0]/L)
                    if n[0]*d[0] + n[1]*d[1] < 0: n = (-n[0], -n[1])
                    best = (t, n, min(s, 1-s) * L, k)
        return best
    def path(self, starts, goal, brush):
        """Cheapest way with few turns for a square brush; paints it as corridor."""
        k = brush // 2; ok = self.m & (self.lab != STAIR); s = np.cumsum(np.cumsum(np.pad(ok.astype(int), ((1, 0), (1, 0))), 0), 1)
        def fits(i, j): return i-k >= 0 and j-k >= 0 and i+k+1 <= self.ni and j+k+1 <= self.nj and s[i+k+1, j+k+1] - s[i-k, j+k+1] - s[i+k+1, j-k] + s[i-k, j-k] == brush*brush
        heap = [(0, c, 9, None) for c in starts if fits(*c)]; seen = {}; heapq.heapify(heap)
        while heap:
            d, c, w, prev = heapq.heappop(heap)
            if (c, w) in seen: continue
            seen[c, w] = prev
            if goal(self.lab[c]):
                at = (c, w)
                while at:
                    (i, j), _ = at; g = self.lab[i-k:i+k+1, j-k:j+k+1]; g[(g == -1) | (g >= ROOM)] = CORR; at = seen[at]
                return True
            for n, (a, b) in enumerate(N4):
                q = (c[0]+a, c[1]+b)
                if (q, n) not in seen and fits(*q): heapq.heappush(heap, (d + 1 + (12 if n != w and w != 9 else 0), q, n, (c, w)))
        return False
    def quad(self, i0, j0, i1, j1): return [self.w(i0, j0), self.w(i1, j0), self.w(i1, j1), self.w(i0, j1)]

def shallow(g, r):
    i0, j0, i1, j1 = largest(g.lab == r); return min(i1-i0, j1-j0) < 4
def split(g, bay):
    """Divide what is left into rooms: columns at right angles to the corridor, then clean up small ones."""
    lab, ni, nj = g.lab, g.ni, g.nj; hit = [[None] * nj for _ in range(ni)]; opened = lambda v: v in (CORR, HALL)
    for across in (0, 1):                                       # rays across the main corridor win, so that corners stay square
        for a in range(ni if across == 0 else nj):
            for rev in (0, 1):
                last = None; n = nj if across == 0 else ni
                for b in (range(n - 1, -1, -1) if rev else range(n)):
                    c = (a, b) if across == 0 else (b, a); v = lab[c]
                    if opened(v): last = b
                    elif v != -1: last = None
                    elif last is not None:
                        d = abs(b - last); old = hit[c[0]][c[1]]
                        if old is None or (old[1] == across and d < old[0]): hit[c[0]][c[1]] = (d, across, rev, last, a // bay)
    keys = {}; new = lab.copy()
    for i in range(ni):
        for j in range(nj):
            if lab[i, j] == -1 and hit[i][j]: new[i, j] = keys.setdefault(hit[i][j][1:], ROOM + len(keys))
    seeds = [tuple(c) for c in np.argwhere(new >= ROOM)]; q = deque(seeds)
    while q:                                                    # corners no ray reaches join a neighbour
        c = q.popleft()
        for a, b in N4:
            n = (c[0]+a, c[1]+b)
            if new[n] == -1: new[n] = new[c]; q.append(n)
    out = np.where(new >= ROOM, 0, new); k = ROOM               # one label per connected part
    for c in map(tuple, np.argwhere(new >= ROOM)):
        if out[c]: continue
        for p in flood(new, new == new[c], [c]): out[p] = k
        k += 1
    lab[:] = out
    for _ in range(400):
        ids, count = np.unique(lab[lab >= ROOM], return_counts=True); fine = fronts(g)
        bad = [(n, r) for r, n in zip(ids.tolist(), count.tolist()) if n * C * C < 9 or r not in fine or (n * C * C < 40 and shallow(g, r))]
        done = True
        for n, r in sorted(bad):
            near = {}
            for i, j in np.argwhere(lab == r):
                for a, b in N4:
                    v = lab[i+a, j+b]
                    if v >= ROOM and v != r: near[v] = near.get(v, 0) + 1
            if near: lab[lab == r] = max(near, key=near.get); done = False; break
        if done: break
def borders(g):
    """Wall runs between unlike cells: axis, line, start, end, (low label, high label)."""
    l = g.lab
    for i in range(g.ni - 1):
        v = [(int(a), int(b)) if a and b and a != b else None for a, b in zip(l[i], l[i+1])]
        for s, e, p in runs(v): yield 0, i + 1, s, e, p
    for j in range(g.nj - 1):
        v = [(int(a), int(b)) if a and b and a != b else None for a, b in zip(l[:, j], l[:, j+1])]
        for s, e, p in runs(v): yield 1, j + 1, s, e, p
def fronts(g, need=4):
    best = {}
    for r in borders(g):
        lo, hi = sorted(r[4])
        if hi >= ROOM and lo in (CORR, HALL) and r[3] - r[2] >= need and r[3] - r[2] > best.get(hi, (0,))[0]: best[hi] = (r[3] - r[2], r)
    return best
def cut(polys, q):
    """Convex pieces minus a convex quad."""
    def clip(p, a, n):
        r = []
        for s, t in zip(p, p[1:] + p[:1]):
            ds, dt = (s[0]-a[0])*n[0] + (s[1]-a[1])*n[1], (t[0]-a[0])*n[0] + (t[1]-a[1])*n[1]
            if ds >= 0: r.append(s)
            if (ds > 0) != (dt > 0) and abs(ds - dt) > 1e-9: k = ds / (ds - dt); r.append((s[0] + (t[0]-s[0])*k, s[1] + (t[1]-s[1])*k))
        return r
    def area(p): return abs(sum(a[0]*b[1] - b[0]*a[1] for a, b in zip(p, p[1:] + p[:1]))) / 2
    c = (sum(v[0] for v in q) / 4, sum(v[1] for v in q) / 4); out = []
    for p in polys:
        for a, b in zip(q, q[1:] + q[:1]):
            n = (b[1]-a[1], a[0]-b[0])
            if (c[0]-a[0])*n[0] + (c[1]-a[1])*n[1] > 0: n = (-n[0], -n[1])
            r = clip(p, a, n)                                   # the part beyond this side is kept
            while len(r) > 6: out.append(r[:6]); r = [r[0]] + r[5:]
            if len(r) > 2 and area(r) > .01: out.append(r)
            p = clip(p, a, (-n[0], -n[1]))
            if len(p) < 3: break
    return out
def tiles(m):
    m = m.copy()
    while m.any():
        i0, j0, i1, j1 = largest(m)
        yield i0, j0, i1, j1
        m[i0:i1, j0:j1] = False

def rooms_and_walls(g, plan, shop):
    walls, doors, rails, glazed = [], [], [], []
    best = fronts(g); own = {id_: r for id_, (n, r) in best.items() if shop or not shallow(g, id_)}   # strips too thin to enter stay walled up
    def pt(axis, line, t): return g.w(line, t) if axis == 0 else g.w(t, line)
    for r in borders(g):
        axis, line, s, e, p = r; lo, hi = sorted(p)
        if (lo, hi) in ((CORR, HALL), (CORR, ATRIUM), (HALL, ATRIUM)):
            if hi == ATRIUM: rails.append((*pt(axis, line, s), *pt(axis, line, e)))
            continue
        if STAIR in p and CORR in p and plan.get('_open') == (axis, line): continue
        a, b = pt(axis, line, s), pt(axis, line, e); d = g.dir(*((0, 1) if axis == 0 else (1, 0)))
        cell = (lambda t: g.lab[line-1:line+1, t]) if axis == 0 else (lambda t: g.lab[t, line-1:line+1])
        for end, sign, t in ((0, -1, s-1), (1, 1, e)):          # reach the outer wall where the grid stops short of it
            if (cell(t) == 0).any():
                q = (b if end else a); h = g.ray((q[0] - d[0]*sign*.05, q[1] - d[1]*sign*.05), (d[0]*sign, d[1]*sign), 1.5)
                if h:
                    q = (q[0] + d[0]*sign*(h[0]-.05), q[1] + d[1]*sign*(h[0]-.05))
                    if end: b = q
                    else: a = q
        if own.get(hi) is r or own.get(hi) == r:
            if shop: glazed.append((*a, *b)); continue
            def room_for(t):                                    # free cells straight ahead on both sides of a door centred on t
                a_, b_ = int(math.floor(t - 1.2)), int(math.ceil(t + 1.2)); n = 9
                for lo_side in (1, 0):
                    v = p[0] if lo_side else p[1]; k = 0
                    while k < 4:
                        q = line - 1 - k if lo_side else line + k
                        band = (g.lab[q, max(0, a_):b_] if axis == 0 else g.lab[max(0, a_):b_, q]) if 0 <= q < (g.ni if axis == 0 else g.nj) else []
                        if len(band) == 0 or not all(c == v or (v in (CORR, HALL) and c in (CORR, HALL)) for c in band): break
                        k += 1
                    n = min(n, k)
                return n
            mid_ = (s + e) / 2; at = max([s + 2 + .5*k for k in range(int((e - s - 4) * 2) + 1)] or [mid_], key=lambda t: (room_for(t), -abs(t - mid_)))
            m = pt(axis, line, at); doors.append((*m, *d)); h = .5
            walls += [(*a, m[0]-d[0]*h, m[1]-d[1]*h), (m[0]+d[0]*h, m[1]+d[1]*h, *b)]
        else: walls.append((*a, *b))
    plan.update(walls=walls, doors=doors, rails=rails, fronts=glazed)
    plan['paved'] = [g.quad(*t) for t in tiles((g.lab == CORR) | (g.lab == HALL) | (g.lab == ATRIUM))]
    plan['rooms'] = []
    for r in np.unique(g.lab[g.lab >= ROOM]):
        if not shop and int(r) not in own: continue
        i0, j0, i1, j1 = largest(g.lab == r); c = g.w((i0+i1)/2, (j0+j1)/2); f = own.get(int(r))
        # the frame looks from the back of the room toward its door
        side = (0, 0)
        if f: side = ((1 if f[1] > (i0+i1)/2 else -1), 0) if f[0] == 0 else (0, (1 if f[1] > (j0+j1)/2 else -1))
        n = g.dir(*(side if f else (0, 1))); hw, hd = ((j1-j0)*C/2, (i1-i0)*C/2) if f and f[0] == 0 else ((i1-i0)*C/2, (j1-j0)*C/2)
        plan['rooms'].append((*c, *n, hw, hd))
    plan['cells'] = float(g.m.sum())

def outside_ok(q, n, housed, within, w=1.2):
    s = (-n[1], n[0])
    return all(within(q[0]+n[0]*t, q[1]+n[1]*t) and not housed(q[0]+n[0]*t+s[0]*k, q[1]+n[1]*t+s[1]*k) for t in (.5, 1.2, 2.2, 3.2) for k in (-w, 0, w))

def standard(rings, tri, y, h, land, housed, within, wings=7):
    g = Grid(rings); r = largest(g.m)
    if r[3]-r[1] > r[2]-r[0]: g = Grid(rings, 1); r = largest(g.m)
    floor = max([land(*p) for q in rings for p in q] + [land(*g.w(i+.5, j+.5)) for i, j in np.argwhere(g.m)[::60]]) + .12
    n = max(1, round(h / 3.3)); f = (y + h - floor) / n
    if f < 2.75 and n > 1: n -= 1; f = (y + h - floor) / n
    if f < 2.4 or floor - y > 2.2: return None
    i0, j0, i1, j1 = r; deep, best = j1-j0, None
    big = i1-i0 >= 24 and deep >= 19
    if big:
        for side in (-1, 1):
            c0 = j0 + (deep-5)//2 if deep >= 33 else (j0+14 if side < 0 else j1-19) if deep >= 26 else (j1-5 if side < 0 else j0)
            for i in range(i0, i1-13, 2):
                for mirror in (0, 1):
                    hall = i + (0 if mirror else 7) + 3.5; o = g.w(hall, c0 + 2.5); d = g.dir(0, side); hit = g.ray(o, d)
                    if not hit or hit[3] or hit[2] < 1.15 or hit[1][0]*d[0] + hit[1][1]*d[1] < .8: continue
                    q = (o[0]+d[0]*hit[0], o[1]+d[1]*hit[0]); edge = (j0 if side < 0 else j1)
                    if abs(hit[0] - abs(c0+2.5-edge)*C) > 3 or not outside_ok(q, hit[1], housed, within): continue
                    drop = floor - land(q[0]+hit[1][0]*1.5, q[1]+hit[1][1]*1.5)
                    if not -.1 < drop < 1.5: continue
                    cost = drop + .01 * abs(i + 7 - (i0+i1)/2)
                    if best is None or cost < best[0]: best = (cost, side, c0, i, mirror, q, hit[1], drop)
    plan = dict(y=floor, n=n, f=f, kind='house')
    if not best:                                               # too small or hemmed in: one open room at street level
        o = rings[0]; got = None
        for a, b in zip(o, o[1:] + o[:1]):
            L = math.dist(a, b)
            if L < 3 or g.m.sum()*C*C > 450: continue
            m = ((a[0]+b[0])/2, (a[1]+b[1])/2); e = ((b[1]-a[1])/L, (a[0]-b[0])/L)
            for e in (e, (-e[0], -e[1])):
                back = g.ray((m[0]-e[0]*.02, m[1]-e[1]*.02), (-e[0], -e[1]))
                if not back or back[0] < 2.4 or not outside_ok(m, e, housed, within, .6): continue
                drop = floor - land(m[0]+e[0]*1.5, m[1]+e[1]*1.5)
                if -.1 < drop < 1.5 and (got is None or drop - L*.02 < got[0]): got = (drop - L*.02, m, e, drop)
        if not got: return None
        c = g.w((i0+i1)/2, (j0+j1)/2); n_ = got[2]
        flip = abs(n_[0]*g.u[0] + n_[1]*g.u[1]) > .7; hw, hd = (i1-i0)*C/2, (j1-j0)*C/2
        plan.update(kind='small', entries=[(*got[1], *got[2], 1.0, got[3])], walls=[], doors=[], rails=[], fronts=[], paved=[], slab=tri,
                    rooms=[(*c, *n_, *((hd, hw) if flip else (hw, hd)))] if g.m.sum()*C*C > 14 else [])
        return plan
    _, side, c0, i, mirror, q, nrm, drop = best
    g.lab[i0:i1, c0:c0+5] = CORR
    hi, si = (i, i+7) if mirror else (i+7, i)
    sj = slice(c0-14, c0) if side < 0 else slice(c0+5, c0+19)
    col = slice(0, c0) if side < 0 else slice(c0+5, g.nj)
    b = g.lab[hi:hi+7, col]; reach = np.arange(g.nj)[col]; b[(b == -1) & (np.abs(reach - c0 - 2) * C < abs((q[0]-g.w(0, c0+2)[0])*g.v[0] + (q[1]-g.w(0, c0+2)[1])*g.v[1]) + 1)] = HALL
    g.lab[si:si+7, sj] = STAIR
    plan['_open'] = (1, c0 if side < 0 else c0+5)
    tried = g.lab != -1
    for _ in range(wings):                                       # give every other wing a corridor of its own
        d = flood(g.lab, g.m & (g.lab != STAIR), [tuple(c) for c in np.argwhere((g.lab == CORR) | (g.lab == HALL))])
        far = np.zeros(g.m.shape, bool)
        for c, k in d.items(): far[c] = k > 3
        far &= ~tried & (g.lab == -1)
        a0, b0, a1, b1 = largest(far)
        short, long_ = sorted((a1-a0, b1-b0))
        if max((d.get((a, b), 0) for a in (a0, a1-1) for b in (b0, b1-1)), default=0) < 24 or short < 9 or long_ < 14: break
        tried[a0:a1, b0:b1] = True; k = (short-5)//2 if short >= 19 else 0
        s = (slice(a0, a1), slice(b0+k, b0+k+5)) if a1-a0 >= b1-b0 else (slice(a0+k, a0+k+5), slice(b0, b1))
        was = g.lab[s].copy(); g.lab[s] = -7
        mid = [(a, b0+k+2) for a in range(a0+2, a1-2)] if a1-a0 >= b1-b0 else [(a0+k+2, b) for b in range(b0+2, b1-2)]
        if g.path(mid, lambda v: v in (CORR, HALL), 5): g.lab[g.lab == -7] = CORR
        else: g.lab[s] = was
    split(g, 16)
    rooms_and_walls(g, plan, False)
    near = c0 if side < 0 else c0+5
    s0 = g.w(si, near); hole = g.quad(si, near+3*side, si+7, near+14*side) if side > 0 else g.quad(si, near-14, si+7, near-3)
    plan.update(entries=[(*q, *nrm, 1.7, drop)], stair=(*s0, *g.dir(0, side), *g.dir(1, 0)), slab=cut(tri, hole))
    open_ = (g.lab == CORR) | (g.lab == HALL)
    if len(flood(g.lab, open_, [tuple(np.argwhere(open_)[0])])) != open_.sum():    # a corridor nobody can reach: fewer of them, or a closed building
        return standard(rings, tri, y, h, land, housed, within, wings-1) if wings else None
    del plan['_open']
    return plan

def landmark(kind, rings, tri, floor_h, levels, land, housed, within):
    g = Grid(rings); r = largest(g.m)
    if r[3]-r[1] > r[2]-r[0]: g = Grid(rings, 1)
    floor = max([land(*p) for q in rings for p in q] + [land(*g.w(i+.5, j+.5)) for i, j in np.argwhere(g.m)[::60]]) + .1
    plan = dict(y=floor, n=levels, f=floor_h, kind=kind, atria=[], flights=[]); free = g.m.copy(); holes = []
    need = int((2*floor_h + 5.2) / C) + 1
    for _ in range(3):
        i0, j0, i1, j1 = largest(free); s = min(i1-i0, j1-j0)
        if s < 34: break
        k = min(22, (s-20)//2); a = (i0+k, j0+k, i1-k, j1-k)
        if max(a[2]-a[0], a[3]-a[1]) < need: break
        free[i0:i1, j0:j1] = False; holes.append(a)
        g.lab[max(0, a[0]-8):a[2]+8, max(0, a[1]-8):a[3]+8][g.m[max(0, a[0]-8):a[2]+8, max(0, a[1]-8):a[3]+8]] = CORR
    for a in holes: g.lab[a[0]:a[2], a[1]:a[3]] = ATRIUM; plan['atria'].append(g.quad(*a))
    for a in holes[1:]:                                         # galleries of all atria hang together
        own = flood(g.lab, (g.lab == CORR) | (g.lab == ATRIUM), [(a[0], a[1])])
        if (holes[0][0], holes[0][1]) in own: continue
        keep = [c for c in own if g.lab[c] == CORR]
        for c in keep: g.lab[c] = -7
        g.path(keep, lambda v: v == CORR, 9)
        g.lab[g.lab == -7] = CORR
    a = holes[0]; along = a[2]-a[0] >= a[3]-a[1]; w = 6; run = int(round(2*floor_h / C))
    gaps = {}
    for lev in range(levels - 1):                               # straight flights beside the gallery, on alternating sides
        low = lev % 2 == 0
        if along: j = a[1] if low else a[3]-w; s, t = (a[0] + (a[2]-a[0]-run-12)//2, j + w/2); p, d, to = g.w(s, t), g.dir(1, 0), g.dir(0, -1 if low else 1)
        else: i = a[0] if low else a[2]-w; s, t = (a[1] + (a[3]-a[1]-run-12)//2, i + w/2); p, d, to = g.w(t, s), g.dir(0, 1), g.dir(-1 if low else 1, 0)
        plan['flights'].append((*p, *d, *to, run*C, lev, w*C))
    o = rings[0]; cand = []
    for e0, e1 in zip(o, o[1:] + o[:1]):
        L = math.dist(e0, e1)
        if L < 5: continue
        for t in ([.5] if L < 16 else [.25, .5, .75]):
            m = (e0[0]+(e1[0]-e0[0])*t, e0[1]+(e1[1]-e0[1])*t)
            for n in (((e1[1]-e0[1])/L, (e0[0]-e1[0])/L), ((e0[1]-e1[1])/L, (e1[0]-e0[0])/L)):
                c = (m[0]-n[0]*2.2, m[1]-n[1]*2.2); i, j = int(((c[0]*g.u[0]+c[1]*g.u[1])-g.a)/C), int(((c[0]*g.v[0]+c[1]*g.v[1])-g.b)/C)
                if not (0 <= i < g.ni and 0 <= j < g.nj and g.m[i, j]) or not outside_ok(m, n, housed, within, 1.8): continue
                drop = floor - land(m[0]+n[0]*1.5, m[1]+n[1]*1.5)
                if -.1 < drop < 1.6: cand.append((drop - L*.01, m, n, (i, j), drop))
    entries = []
    for _, m, n, c, drop in sorted(cand):
        if len(entries) == 4 or any(math.dist(m, e[:2]) < 35 for e in entries): continue
        near = [(i, j) for i in range(c[0]-2, c[0]+3) for j in range(c[1]-2, c[1]+3)]
        if not g.path(near, lambda v: v in (CORR, ATRIUM), 7): continue
        for i, j in np.argwhere(g.lab == -1):                   # open the last metres to the door
            x, z = g.w(i+.5, j+.5); f = (m[0]-x)*n[0] + (m[1]-z)*n[1]
            if 0 < f < 3.4 and abs(-(x-m[0])*n[1] + (z-m[1])*n[0]) < 1.7: g.lab[i, j] = CORR
        entries.append((*m, *n, 3.2, drop))
    if not entries: raise SystemExit('no entrance found for ' + kind)
    split(g, 20); rooms_and_walls(g, plan, True)
    rails = []
    for x0, z0, x1, z1 in plan['rails']:                        # per level, leaving gaps where a flight arrives or departs
        L = math.dist((x0, z0), (x1, z1)); d = ((x1-x0)/L, (z1-z0)/L)
        for lev in range(1, levels):
            holes_ = []
            for px, pz, dx, dz, tx, tz, length, at, wide in plan['flights']:
                q = (px + tx*wide/2, pz + tz*wide/2)
                if abs((q[0]-x0)*d[1] - (q[1]-z0)*d[0]) > .3: continue
                s = (q[0]-x0)*d[0] + (q[1]-z0)*d[1]; k = dx*d[0] + dz*d[1]
                if at + 1 == lev: holes_.append(sorted((s + k*(2.4+length), s + k*(4.8+length))))
                if at == lev: holes_.append(sorted((s, s + k*2.4)))
            t = 0
            for a_, b_ in sorted(holes_) + [[L, L]]:
                a_, b_ = max(0, min(L, a_)), max(0, min(L, b_))
                if a_ - t > .3: rails.append((x0+d[0]*t, z0+d[1]*t, x0+d[0]*a_, z0+d[1]*a_, lev))
                t = max(t, b_)
    plan['rails'] = rails; plan['entries'] = entries; slab = tri
    for q in plan['atria']: slab = cut(slab, q)
    plan['slab'] = slab
    return plan
