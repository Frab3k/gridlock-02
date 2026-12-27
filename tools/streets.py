"""Networks for traffic and people, worked out from OpenStreetMap ways, and the small things that stand along the streets."""
import math
import numpy as np

RANK = dict(motorway=6, trunk=6, primary=5, secondary=4, tertiary=3, unclassified=2, residential=2, living_street=1)
SPEED = {6: 17, 5: 14, 4: 13.5, 3: 12, 2: 9, 1: 5.5}

def sub(a, b): return b[0]-a[0], b[1]-a[1]
def unit(a, b):
    d = sub(a, b); L = math.hypot(*d) or 1e-9; return d[0]/L, d[1]/L
def xz(p): return p[0], p[2]
def run(p): return [math.dist(xz(a), xz(b)) for a, b in zip(p, p[1:])]
def cut(p, t):
    """3D polyline without its first t metres."""
    p = list(p)
    while len(p) > 1:
        L = math.dist(xz(p[0]), xz(p[1]))
        if L > t: k = t / L; p[0] = tuple(u + (v-u)*k for u, v in zip(p[0], p[1])); return p
        t -= L; p.pop(0)
    return p
def resample(p, step):
    out = [p[0]]
    for a, b in zip(p, p[1:]):
        n = max(1, int(math.ceil(math.dist(xz(a), xz(b)) / step)))
        out += [tuple(u + (v-u)*i/n for u, v in zip(a, b)) for i in range(1, n + 1)]
    return out

def bridge_heights(ways, ground, dry):
    """Height of every bridge node: abutments stand on the land, what lies between them is spread evenly along the ways."""
    pin, pos, cond = {}, {}, {}
    ends = {}
    for w in ways:
        for n, q in zip(w['n'], w['p']): pos[n] = q
        for a, b, p, q in zip(w['n'], w['n'][1:], w['p'], w['p'][1:]):
            c = 1 / max(.05, math.dist(p, q)); cond.setdefault(a, {})[b] = c; cond.setdefault(b, {})[a] = c
        for n in (w['n'][0], w['n'][-1]): ends[n] = ends.get(n, 0) + 1
    seen = set()
    for s in cond:
        if s in seen: continue
        comp, todo = [], [s]; seen.add(s)
        while todo:
            c = todo.pop(); comp.append(c)
            for m in cond[c]:
                if m not in seen: seen.add(m); todo.append(m)
        fixed = [n for n in comp if n in ends and n in ground] or [n for n in comp if len(cond[n]) == 1] or comp[:1]
        for n in fixed: pin[n] = dry(*pos[n]) + .06
        free = [n for n in comp if n not in pin]
        if not free: continue
        at = {n: i for i, n in enumerate(free)}; A = np.zeros((len(free), len(free))); B = np.zeros(len(free))
        for n, i in at.items():
            for m, c in cond[n].items():
                A[i, i] += c
                if m in at: A[i, at[m]] -= c
                else: B[i] += c * pin[m]
        for n, h in zip(free, np.linalg.solve(A, B)): pin[n] = float(h)
    return pin

def traffic(ways, tunnels, lights, crossings, bounds, height):
    """Junctions and stretches of road between them. ways: dicts with n (node ids), p (x, z), t (tags), w, bridge."""
    X0, Z0, X1, Z1 = bounds; M = 24
    outside = lambda q: not (X0-M < q[0] < X1+M and Z0-M < q[1] < Z1+M)
    segs, deg, pos, sig = [], {}, {}, {}
    for w in ways:
        t = w['t']; ow = t.get('oneway'); one = ow in ('yes', '-1', 'true', '1') or t.get('junction') == 'roundabout'
        n, p = list(w['n']), list(w['p'])
        if ow == '-1': n.reverse(); p.reverse()
        rank = RANK.get(t['highway'].replace('_link', ''))
        try: L = int(float(t.get('lanes', 0)))
        except ValueError: L = 0
        if one: f, b = max(1, min(4, L or (2 if w['w'] > 6.4 else 1))), 0
        else:
            L = max(2, L)
            try: f = int(t.get('lanes:forward', 0)) or (L + 1) // 2
            except ValueError: f = (L + 1) // 2
            f = max(1, min(3, f)); b = max(1, min(3, L - f))
        key = (one, f, b, rank, bool(w['bridge']), round(w['w'], 1), t.get('junction') == 'roundabout')
        part = []
        for a, q in zip(n, p):                         # cut at the edge of the map
            if outside(q):
                if part: part.append((a, q)); segs.append((part, key, w)); part = []
                last = (a, q)
            else:
                if not part and a != n[0]: part.append(last)
                part.append((a, q)); last = (a, q)
        if len(part) > 1: segs.append((part, key, w))
    for part, key, w in segs:
        for i, (a, q) in enumerate(part):
            pos[a] = q; deg[a] = deg.get(a, 0) + (1 if i in (0, len(part)-1) else 2)
            sig.setdefault(a, set()).add((key, w['t'].get('name', '')))
    exits = {a for a in pos if outside(pos[a]) or a in tunnels}
    stop = {a for a in pos if deg[a] != 2 or a in exits or len(sig[a]) > 1}
    half = []                                          # pieces between stopping points
    for part, key, w in segs:
        s = 0
        for i in range(1, len(part)):
            if part[i][0] in stop or i == len(part) - 1:
                stop.update((part[s][0], part[i][0])); half.append(dict(p=part[s:i+1], key=key, w=w)); s = i
    # leave out dead ends and what no car could get out of
    edges = [e for e in half if len(e['p']) > 1]
    while True:
        cnt = {}
        for e in edges:
            for a in (e['p'][0][0], e['p'][-1][0]): cnt[a] = cnt.get(a, 0) + 1
        keep = [e for e in edges if all(cnt[a] > 1 or a in exits for a in (e['p'][0][0], e['p'][-1][0]))]
        if len(keep) == len(edges): break
        edges = keep
    def reach(back):
        g = {}
        for e in edges:
            a, b = (('x' if v in exits else v) for v in (e['p'][0][0], e['p'][-1][0]))
            if back: a, b = b, a
            g.setdefault(a, []).append(b)
            if not e['key'][0]: g.setdefault(b, []).append(a)
        seen, todo = {'x'}, ['x']
        while todo:
            for m in g.get(todo.pop(), ()):
                if m not in seen: seen.add(m); todo.append(m)
        return seen
    ok = reach(False) & reach(True)
    edges = [e for e in edges if all(a in ok or a in exits for a in (e['p'][0][0], e['p'][-1][0]))]
    ends = {}
    for e in edges:
        e['L'] = sum(math.dist(a[1], b[1]) for a, b in zip(e['p'], e['p'][1:]))
        for a in (e['p'][0][0], e['p'][-1][0]): ends.setdefault(a, []).append(e)
    # the several nodes where wide roads cross make one junction
    up = {a: a for a in ends}
    def find(a):
        while up[a] != a: a = up[a]
        return a
    for e in sorted(edges, key=lambda e: e['L']):
        a, b = e['p'][0][0], e['p'][-1][0]
        if e['L'] > 24 or e['key'][6] or a in exits or b in exits or len(ends[a]) < 3 or len(ends[b]) < 3: continue
        ra, rb = find(a), find(b)
        if ra == rb: continue
        q = [pos[m] for m in ends if find(m) in (ra, rb)]
        if max(math.dist(u, v) for u in q for v in q) < 42: up[ra] = rb
    edges = [e for e in edges if e['p'][0][0] in exits or find(e['p'][0][0]) != find(e['p'][-1][0]) or e['L'] > 60]
    group = {}
    for a in ends: group.setdefault(find(a), []).append(a)
    nodes, index = [], {}
    for r, m in group.items():
        q = [pos[a] for a in m]; c = (sum(v[0] for v in q)/len(q), sum(v[1] for v in q)/len(q))
        at = [e for e in edges for a in (e['p'][0][0], e['p'][-1][0]) if a in m]
        if not at: continue
        for a in m: index[a] = len(nodes)
        big = max(at, key=lambda e: (e['key'][3], e['key'][1] + e['key'][2]))
        lit = len(at) > 2 and m[0] not in exits and any(math.dist(v, l) < 16 for v in q for l in lights)
        far = max(math.dist(c, v) for v in q)
        axis = unit(big['p'][0][1], big['p'][1][1]) if big['p'][0][0] in m else unit(big['p'][-2][1], big['p'][-1][1])
        nodes.append(dict(c=c, r=far + 7, lit=lit, exit=any(a in exits for a in m), axis=axis, m=m))
    out = []
    for e in edges:
        one, f, b, rank, bridge, w, ring = e['key']; W = max(w, 3.1 * (f + b) * (.9 if one else 1)) if f + b > 2 else w
        P = [(q[0], height(a, q, bridge), q[1]) for a, q in e['p']]; ia, ib = index[e['p'][0][0]], index[e['p'][-1][0]]
        def trim(end, node, line):
            if nodes[node]['exit']: return 0
            o = [x['w']['w'] / 2 for x in edges if x is not e and any(x['p'][k][0] in nodes[node]['m'] for k in (0, -1))]
            t = (max(o) if len(o) > 1 else .5) + 2.6
            if len(o) < 2: return 2.6
            L = 0
            for u, v in zip(line, line[1:]):           # stop short of a crossing near the junction
                d = math.dist(u, v)
                for c in crossings.get((int(u[0]//40), int(u[1]//40)), []) + crossings.get((int(v[0]//40), int(v[1]//40)), []):
                    if d and abs(math.dist(u, c) + math.dist(c, v) - d) < .05: s = L + math.dist(u, c); t = max(t, s + 3.2) if s < 17 else t
                L += d
                if L > 17: break
            return t
        L = e['L']; q = [v[1] for v in e['p']]; ta, tb = min(trim(0, ia, q), .42*L), min(trim(1, ib, q[::-1]), .42*L)
        P = cut(cut(P, ta)[::-1], tb)[::-1]
        if len(P) < 2: continue
        P = resample(P, 7)
        lw = min(3.3, W / (f + b))
        fwd = [(i - (f-1)/2) * lw for i in range(f)] if one else [(i + .5) * lw + (W/2 - lw*max(f, b)) * .25 for i in range(f)]
        back = [] if one else [(i + .5) * lw + (W/2 - lw*max(f, b)) * .25 for i in range(b)]
        def phase(n, d): a = nodes[n]['axis']; return 0 if abs(d[0]*a[0] + d[1]*a[1]) > .72 else 1
        pe, ps = phase(ib, unit(xz(P[-2]), xz(P[-1]))), phase(ia, unit(xz(P[1]), xz(P[0])))
        out.append(dict(name=e['w']['t'].get('name', ''), a=ia, b=ib, hw=W/2, fwd=fwd, back=back, v=SPEED[rank] if not ring else 7.5, rank=rank, bridge=bridge, pa=ps, pb=pe, p=P))
    return nodes, out

SIDE, CROSS, PATH, DECK = 0, 1, 2, 5                       # as WalkNet::Kind in the game
def pavements(ways, green, height, land, free, inside, net, drive):
    """Where people walk: mapped footways, and made-up pavements along streets that have none mapped."""
    nodes, links, index = [], [], {}
    grid = {}
    def node(q, y, key=None):
        if key is not None and key in index: return index[key]
        nodes.append((round(q[0], 2), round(y, 2), round(q[1], 2)))
        if key is not None: index[key] = len(nodes) - 1
        return len(nodes) - 1
    def join(a, b, kind, lo, hi, bridge):
        p, q = nodes[a], nodes[b]; L = math.dist(xz(p), xz(q))
        if L < .3: return
        n = max(1, int(math.ceil(L / 36)))                 # follow the ground: no link leaves it by more than a hand
        while not bridge and n < L / 3 and any(abs(land(p[0] + (q[0]-p[0])*(i+.5)/n, p[2] + (q[2]-p[2])*(i+.5)/n) - (h(i) + h(i+1))/2) > .16
                                               for h in [lambda i: land(p[0] + (q[0]-p[0])*i/n, p[2] + (q[2]-p[2])*i/n)] for i in range(n)): n += 1
        last = a
        for i in range(1, n + 1):
            x, z = p[0] + (q[0]-p[0])*i/n, p[2] + (q[2]-p[2])*i/n
            m = b if i == n else node((x, z), p[1] + (q[1]-p[1])*i/n if bridge else land(x, z))
            links.append([last, m, kind, lo, hi, -1, 0]); last = m
    def near(q, r):
        i, j = int(q[0]//10), int(q[1]//10); k = int(r//10) + 1
        return [s for a in range(-k, k+1) for b in range(-k, k+1) for s in grid.get((i+a, j+b), ())]
    for w in ways:
        t = w['t']; cross = t.get('footway') == 'crossing' or t.get('path') == 'crossing' or t.get('cycleway') == 'crossing'
        h = max(.35, min(4, w['w']/2 - .35)); mid = w['p'][len(w['p'])//2]
        kind = CROSS if cross else DECK if w['bridge'] else PATH if w['k'] == 'steps' or green(*mid) else SIDE
        for a, b, p, q in zip(w['n'], w['n'][1:], w['p'], w['p'][1:]):
            L = math.dist(p, q)
            if not (inside(*p, 2) and inside(*q, 2)): continue
            if not w['bridge'] and any(not free(p[0] + (q[0]-p[0])*s, p[1] + (q[1]-p[1])*s, .25) for s in np.linspace(.05, .95, max(2, int(L/2)))): continue
            join(node(p, height(a, p, w['bridge']), a), node(q, height(b, q, w['bridge']), b), kind, -h, h, w['bridge'])
            for s in np.arange(0, L, 3): c = (p[0] + (q[0]-p[0])*s/max(L, .01), p[1] + (q[1]-p[1])*s/max(L, .01)); grid.setdefault((int(c[0]//10), int(c[1]//10)), []).append(c)
    made = []
    for r in drive:                                        # streets without a mapped pavement
        if r['bridge'] or r['rank'] is None or r['rank'] > 3: continue
        for side in (-1, 1):
            o = side * (r['w']/2 + 1.25); line = []
            def close():
                if len(line) > 3 and sum(math.dist(a, b) for a, b in zip(line, line[1:])) > 14: made.append((list(line), r))
                line.clear()
            for a, b in zip(r['p'], r['p'][1:]):
                L = math.dist(a, b)
                if L < 1: continue
                d = unit(a, b)
                for s in np.arange(0, L, 4):
                    c = (a[0] + d[0]*s - d[1]*o, a[1] + d[1]*s + d[0]*o)
                    if inside(*c, 4) and free(*c, .55) and all(math.dist(c, g) > 3.6 for g in near(c, 4)): line.append(c)
                    else: close()
            close()
    ties = []
    for line, r in made:
        ids = [node(c, land(*c)) for c in line]
        for a, b in zip(ids, ids[1:]): join(a, b, SIDE, -.55, .55, False)
        for i, c in ((ids[0], line[0]), (ids[-1], line[-1])):
            ties.append((i, c))
    # tie loose ends of the made-up pavements to whatever is close
    cell = {}
    for k, m in enumerate(nodes): cell.setdefault((int(m[0]//14), int(m[2]//14)), []).append(k)
    comp = list(range(len(nodes)))
    def find(a):
        while comp[a] != a: comp[a] = comp[comp[a]]; a = comp[a]
        return a
    for l in links: comp[find(l[0])] = find(l[1])
    for i, c in ties:
        o = sorted((math.dist(c, xz(nodes[k])), k) for a in (-1, 0, 1) for b in (-1, 0, 1) for k in cell.get((int(c[0]//14)+a, int(c[1]//14)+b), ()) if k != i)
        done = 0
        for d, k in o:
            if d > 14 or done == 2: break
            q = xz(nodes[k])
            if find(k) == find(i) or abs(nodes[k][1] - nodes[i][1]) > 2 or any(not free(c[0] + (q[0]-c[0])*s, c[1] + (q[1]-c[1])*s, .3) for s in np.linspace(0, 1, max(2, int(d)))): continue
            join(i, k, CROSS if d > 5 else SIDE, -.6, .6, False); comp[find(i)] = find(k); done += 1
    # crossings of lit junctions wait for the light
    J, E = net
    lit = [(k, n) for k, n in enumerate(J) if n['lit']]
    for l in links:
        if l[2] != CROSS: continue
        a, b = xz(nodes[l[0]]), xz(nodes[l[1]]); m = ((a[0]+b[0])/2, (a[1]+b[1])/2)
        best = min(((math.dist(m, n['c']), k) for k, n in lit), default=(99, -1))
        if best[0] > J[best[1]]['r'] + 22: continue
        d = unit(a, b); x = J[best[1]]['axis']; l[5] = best[1]; l[6] = 1 if abs(d[0]*x[0] + d[1]*x[1]) > .72 else 0      # the traffic it cuts runs across it
    # only parts large enough to stroll in
    comp = list(range(len(nodes)))
    size = {}
    for l in links: comp[find(l[0])] = find(l[1])
    for l in links: size[find(l[0])] = size.get(find(l[0]), 0) + math.dist(nodes[l[0]], nodes[l[1]])
    links = [l for l in links if size[find(l[0])] > 60]
    used = {n: i for i, n in enumerate(dict.fromkeys(v for l in links for v in l[:2]))}
    return [nodes[n] for n in used], [[used[l[0]], used[l[1]], *l[2:]] for l in links], [m[0] for m in made]
