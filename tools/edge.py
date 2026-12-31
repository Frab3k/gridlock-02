"""The rim of the map. OpenStreetMap data is cut at a rectangle, so streets used to end in a hedge in the middle of nowhere.
Here the rectangle grows to the end of the elevation data and every street that leaves it gets a real junction: a two-way street, "Objazd",
runs along the rim and joins the ends, so nobody has to vanish there. What lies behind the junction is a building site, see worlds/rim.inc.

import_osm.py calls apply() at the end. By hand: py tools/edge.py  (does nothing if geo.json already has the rim)
"""
import json, math, os, sys

RING, OUT = 14.0, 23.0          # how far beyond the old rectangle the street runs, and where the fence stands
HW, WALK = 3.2, 5.0             # half of the roadway; middle of the pavement from the middle of the road

def apply(g, log=print):
    if g.get('rim'): log('rim: already there'); return g
    X0, Z0, X1, Z1 = g['bounds']; a, b, c, d = X0-RING, Z0-RING, X1+RING, Z1+RING
    T = g['terrain']; nx, nz, step, tx, tz, H = T['nx'], T['nz'], T['step'], T['x'], T['z'], T['h']
    def at(x, z):
        u = min(max((x-tx)/step, 0), nx-1.001); v = min(max((z-tz)/step, 0), nz-1.001); i, j = int(u), int(v); u -= i; v -= j
        p, q, r, s = H[j*nx+i]/100, H[j*nx+i+1]/100, H[(j+1)*nx+i]/100, H[(j+1)*nx+i+1]/100
        return p+(q-p)*u+(s-q)*v if u > v else p+(s-r)*u+(r-p)*v
    inside = lambda p: a < p[0] < c and b < p[2] < d
    W, D = c-a, d-b
    def along(x, z):                                           # clockwise on the map from the north-west corner
        k = min((abs(z-b), x-a), (abs(x-c), W+z-b), (abs(z-d), W+D+c-x), (abs(x-a), 2*W+D+d-z)); return k[1] % (2*(W+D))
    def spot(s):
        s %= 2*(W+D)
        return (a+s, b) if s < W else (c, b+s-W) if s < W+D else (c-(s-W-D), d) if s < 2*W+D else (a, d-(s-2*W-D))
    J, S = g['junctions'], g['streets']; hit = []; kept = []
    def cut(p, q):
        lo, hi = 0., 1.
        for _ in range(40):
            m = (lo+hi)/2; r = [p[i]+(q[i]-p[i])*m for i in range(3)]
            if inside(r) == inside(p): lo = m
            else: hi = m
        return r
    for s in S:
        P = [s['p'][i:i+3] for i in range(0, len(s['p']), 3)]
        if all(map(inside, P)): kept.append(dict(s, P=P)); continue
        runs, run = [], []; was = None
        for i, p in enumerate(P):
            now = inside(p)
            if i and now != was:
                x = cut(P[i-1], p)
                if now: run = [('x', x)]
                else: run.append(('x', x)); runs.append(run); run = []
            if now: run.append(('', p) if run or i else ('a', p))
            was = now
        if run: runs.append(run)
        for r in runs:
            q = dict(s, P=[p for _, p in r])
            if r[0][0] == 'x': q['a'] = None; q['pa'] = 0
            if was is False or r is not runs[-1]: q['b'] = None; q['pb'] = 0
            kept.append(q)
    L = lambda P: sum(math.dist(P[i], P[i+1]) for i in range(len(P)-1))
    def ends(S):
        i, o = set(), set()
        for s in S:
            if s['fwd']: o.add(s['a']); i.add(s['b'])
            if s['back']: o.add(s['b']); i.add(s['a'])
        return i ^ o
    loose = ends(S)
    # where streets meet the rim, and which of those places are one junction
    pts = []
    for i, s in enumerate(kept):
        for e, p in (('a', s['P'][0]), ('b', s['P'][-1])):
            if s[e] is None: pts.append(dict(i=i, e=e, p=p, s=along(p[0], p[2])))
    for n in ends(kept)-loose-{None}:                           # a junction that has lost the street which led out
        x, z = J[n][:2]
        if not J[n][4] and not (a+25 < x < c-25 and b+25 < z < d-25): pts.append(dict(i=None, e=n, p=[x, at(x, z), z], s=along(x, z)))
    pts.sort(key=lambda q: q['s']); groups = []
    for q in pts:
        if groups and q['s']-groups[-1][-1]['s'] < 23 and abs(q['p'][1]-groups[-1][-1]['p'][1]) < 2.5: groups[-1].append(q)
        else: groups.append([q])
    used = {s[e] for s in kept for e in 'ab' if s[e] is not None}; nodes = []
    for G in groups:
        cx, cz = (sum(q['p'][k] for q in G)/len(G) for k in (0, 2)); wide = max(math.dist((cx, cz), (q['p'][0], q['p'][2])) for q in G)
        near = [n for n in used if math.dist((cx, cz), J[n][:2]) < 13+J[n][2]+wide*.5]; H_ = [kept[q['i']] for q in G if q['i'] is not None]; rank = max([s['rank'] for s in H_] or [2])
        old = min(near, key=lambda n: math.dist((cx, cz), J[n][:2])) if near else None
        if old is not None: n = old; J[n][4] = 0
        else: n = len(J); J.append([round(cx, 1), round(cz, 1), round(max(7., wide+6), 1), int(rank > 2), 0])
        nodes.append(dict(n=n, s=along(cx, cz), rank=rank, new=old is None, y=G[0]['p'][1], bridge=any(s['bridge'] for s in H_)))
        for q in G:
            if q['i'] is not None: kept[q['i']][q['e']] = n
        for m in near:                                          # everything that close is one junction
            if m == n: continue
            J[n][2] = round(max(J[n][2], math.dist(J[n][:2], J[m][:2])+5), 1)
            for s in kept:
                for e in 'ab':
                    if s[e] == m: s[e] = n
    def trim(P, n, head):
        P = P if head else P[::-1]; o = J[n]; r = o[2]; P = list(P)
        while len(P) > 1 and math.dist((P[1][0], P[1][2]), o[:2]) < r: P.pop(0)
        if len(P) > 1 and math.dist((P[0][0], P[0][2]), o[:2]) < r:
            p, q = P[0], P[1]; lo, hi = 0., 1.
            for _ in range(30):
                m = (lo+hi)/2; x = [p[i]+(q[i]-p[i])*m for i in range(3)]
                if math.dist((x[0], x[2]), o[:2]) < r: lo = m
                else: hi = m
            P[0] = x
        return P if head else P[::-1]
    rim = {n['n'] for n in nodes}; res = []; gone = 0
    for s in kept:
        P = s['P']
        for e, h in (('a', True), ('b', False)):
            if s[e] in rim: P = trim(P, s[e], h)
        if (s['a'] in rim or s['b'] in rim) and (len(P) < 2 or L(P) < 2.5): gone += 1; continue
        t = {k: v for k, v in s.items() if k != 'P'}; t['p'] = [round(v, 2) for p in P for v in p]; res.append(t)
    # the street along the rim
    nodes = list({n['n']: n for n in nodes}.values()); nodes.sort(key=lambda n: n['s'])
    tracks = [[t['p'][i:i+3:2] for i in range(0, len(t['p']), 6)] for t in g['railway']['tracks']]; per = 2*(W+D); made = []
    rail_near = lambda x, z: any(math.dist((x, z), q) < 9 for t in tracks for q in t)
    segs = 0
    for i, m in enumerate(nodes):
        n = nodes[(i+1) % len(nodes)]; span = (n['s']-m['s']) % per
        if m['bridge'] or n['bridge'] or span < 10: continue
        k = max(2, int(span/6)); path = []
        A, B = J[m['n']], J[n['n']]
        for j in range(k+1):
            x, z = spot(m['s']+span*j/k); t0 = max(0, 1-span*j/k/22); t1 = max(0, 1-span*(k-j)/k/22)
            ax, az = spot(m['s']); bx, bz = spot(n['s'])
            x += (A[0]-ax)*t0+(B[0]-bx)*t1; z += (A[1]-az)*t0+(B[1]-bz)*t1; path.append([x, at(x, z), z])
        for q in range(4):                                      # corners of the rectangle become bends
            path = [path[0]]+[[(path[j-1][w]+2*path[j][w]+path[j+1][w])/4 for w in range(3)] for j in range(1, len(path)-1)]+[path[-1]]
        for p in path: p[1] = at(p[0], p[2])
        # level the ground under the street: no steeper than one in eleven, the ends as they are
        y = [p[1] for p in path]; run = [math.dist(path[j][::2], path[j+1][::2]) or .1 for j in range(len(path)-1)]
        for _ in range(4000):
            worst = 0
            for j, r_ in enumerate(run):
                e = y[j+1]-y[j]; over = abs(e)-.09*r_
                if over > .01:
                    worst = max(worst, over); e = math.copysign(over*.5, e)
                    if j: y[j] += e
                    if j+1 < len(run): y[j+1] -= e
            if worst < .02: break
        moved = max(abs(u-p[1]) for u, p in zip(y, path))
        why = 'river' if min(p[1] for p in path) < -1.2 else 'rails' if any(rail_near(p[0], p[2]) for p in path) else 'steep' if moved > 4.5 or worst > .3 else ''
        log(f"rim: {m['n']:4d} -> {n['n']:4d}  {span:5.0f} m  ({A[0]:6.0f},{A[1]:6.0f}) to ({B[0]:6.0f},{B[1]:6.0f}) moved {moved:.1f} {why}")
        if why: continue
        old = {}
        lo = [min(p[k] for p in path)-18 for k in (0, 2)]; hi = [max(p[k] for p in path)+18 for k in (0, 2)]
        for jz in range(max(0, int((lo[1]-tz)//step)), min(nz, int((hi[1]-tz)//step)+2)):
            for ix in range(max(0, int((lo[0]-tx)//step)), min(nx, int((hi[0]-tx)//step)+2)):
                X, Z = tx+ix*step, tz+jz*step
                if X0-1 < X < X1+1 and Z0-1 < Z < Z1+1: continue
                best = 1e9
                for q in range(len(path)-1):
                    (ax, _, az), (bx, _, bz) = path[q], path[q+1]; w2 = (bx-ax)**2+(bz-az)**2 or 1; t = min(1, max(0, ((X-ax)*(bx-ax)+(Z-az)*(bz-az))/w2))
                    e = math.dist((X, Z), (ax+(bx-ax)*t, az+(bz-az)*t))
                    if e < best: best = e; up = y[q]+(y[q+1]-y[q])*t
                if best < 17: f = min(1, max(0, (17-best)/9)); old[jz*nx+ix] = H[jz*nx+ix]*(1-f)+up*100*f
        for q, v in old.items(): H[q] = int(round(v))
        for p in path: p[1] = at(p[0], p[2])
        P = trim(trim(path, m['n'], True), n['n'], False)
        if len(P) < 2 or L(P) < 4: continue
        segs += 1; made.append((path, P, m['n'], n['n']))
        res.append(dict(name='Objazd', a=m['n'], b=n['n'], hw=HW, fwd=[1.6], back=[1.6], v=9, rank=2, bridge=0, pa=1, pb=1, p=[round(v, 2) for p in P for v in p]))
    for G in groups:                                            # on a bridge: a slab between the carriageways, to turn round on
        if any(q['i'] is not None and kept[q['i']]['bridge'] for q in G) and len(G) > 1:
            q = sorted((x['p'] for x in G), key=lambda p: (p[0], p[2])); u = q[-1]; v = q[0]; h = math.dist(u[::2], v[::2]) or 1
            g['decks'].append(dict(name='', k='road', w=17, p=[[round(v[0], 2), round(v[1]-.03, 2), round(v[2], 2)], [round(u[0], 2), round(u[1]-.03, 2), round(u[2], 2)]], piers=[]))
    W_ = g['walkers']['p']
    for i in range(0, len(W_), 3):                              # the paths of the people lie on the levelled ground
        x, z = W_[i], W_[i+2]
        if not (X0 < x < X1 and Z0 < z < Z1) and abs(W_[i+1]-at(x, z)) < 4: W_[i+1] = round(at(x, z), 2)
    # what is drawn: roadway, pavements, zebras, lamps, signs; and the paths of the people
    w = g['walkers']; N = w['p']; nw = len(N)//3
    F = (X0-OUT, Z0-OUT, X1+OUT, Z1+OUT); ok = lambda i: F[0]+1.5 < N[3*i] < F[2]-1.5 and F[1]+1.5 < N[3*i+2] < F[3]-1.5
    before = len(w['l']); w['l'] = [l for l in w['l'] if ok(l[0]) and ok(l[1])]; alive = sorted({i for l in w['l'] for i in l[:2]})
    rimwalk = [i for i in alive if min(N[3*i]-X0, X1-N[3*i], N[3*i+2]-Z0, Z1-N[3*i+2]) < 14]
    def node(x, z): N.extend([round(x, 2), round(at(x, z), 2), round(z, 2)]); return len(N)//3-1
    lanes = [(r['w']/2, r['p']) for r in g['roads'] if r['k'] in ('road', 'rail') and any(min(r['p'][i]-X0, X1-r['p'][i], r['p'][i+1]-Z0, Z1-r['p'][i+1]) < 30 for i in range(0, len(r['p']), 2))]
    def free(x, z, pad):
        for h, p in lanes:
            for i in range(0, len(p)-2, 2):
                ax, az, bx, bz = p[i:i+4]; q = (bx-ax)**2+(bz-az)**2 or 1; t = min(1, max(0, ((x-ax)*(bx-ax)+(z-az)*(bz-az))/q))
                if math.dist((x, z), (ax+(bx-ax)*t, az+(bz-az)*t)) < h+pad: return False
        return True
    for path, P, m, n in made:
        g['roads'].append(dict(name='Objazd', k='road', w=2*HW, p=[round(v, 2) for p in path for v in p[::2]]))
        mid = path[len(path)//2]; dx, dz = path[len(path)//2][0]-path[len(path)//2-1][0], path[len(path)//2][2]-path[len(path)//2-1][2]; an = math.atan2(dz, dx)
        if L(P) > 60: g['names'].append(dict(name='Objazd', x=round(mid[0], 1), z=round(mid[2], 1), a=round(an-math.pi if an > math.pi/2 else an+math.pi if an < -math.pi/2 else an, 3)))
        def off(o):
            r = []
            for j, p in enumerate(P):
                q, t = P[min(j+1, len(P)-1)], P[max(j-1, 0)]; h = math.hypot(q[0]-t[0], q[2]-t[2]) or 1; ux, uz = (q[0]-t[0])/h, (q[2]-t[2])/h
                r.append((p[0]-uz*o, p[2]+ux*o, ux, uz))
            return r
        for o in (-WALK, WALK):
            r = off(o); g['roads'].append(dict(name='', k='walk', w=2.6, p=[round(v, 2) for p in r for v in p[:2]])); ids = [node(*p[:2]) for p in r[::3]]
            if (len(r)-1) % 3: ids.append(node(*r[-1][:2]))
            for i, j in zip(ids, ids[1:]): w['l'].append([i, j, 0, -.8, .8, -1, 0])
            for i in (ids[0], ids[-1]):
                q = min(rimwalk, key=lambda k: math.dist(N[3*k:3*k+3], N[3*i:3*i+3]))
                if math.dist(N[3*q:3*q+3], N[3*i:3*i+3]) < 30: w['l'].append([i, q, 2, -.6, .6, -1, 0])
            if o < 0: near_ = ids
            else:
                for i, j in ((ids[0], near_[0]), (ids[-1], near_[-1])): w['l'].append([i, j, 1, -1.2, 1.2, -1, 0])
        for q, s_ in ((P[0], 1), (P[-1], -1)):
            t = P[1] if s_ > 0 else P[-2]; h = math.hypot(t[0]-q[0], t[2]-q[2]) or 1; ux, uz = (t[0]-q[0])/h, (t[2]-q[2])/h; ang = math.atan2(uz, ux)
            g['zebra'].append([round(q[0]+ux*1.2, 2), round(q[2]+uz*1.2, 2), round(ang, 3), 2*HW])
            g['signs'].append([round(q[0]+ux*4.2+uz*4.0, 2), round(q[2]+uz*4.2-ux*4.0, 2), round(ang, 3), 0])      # for those who come: on their right
        for j, (x, z, ux, uz) in enumerate(off(HW+.75)[2:-2:5]):
            if free(x, z, .8): g['lamps'].append([round(x, 1), round(z, 1)])
        for j, (x, z, ux, uz) in enumerate(off(-HW-.7)[4:-3:3]):
            if j % 2 == 0 and free(x, z, 1.6): g['trees'].append([round(x, 1), round(z, 1), 4.2+(j*7 % 5)*.3, 1])
    # streets that end inside: every lane needs a way on
    dead = [n for n in ends(res)-loose if not J[n][4]]
    for n in dead: J[n][4] = 1 if n not in rim else 2           # 2: the traffic comes and goes, but there is no tunnel
    log(f'rim: {len(nodes)} junctions ({sum(n["new"] for n in nodes)} new), {segs} stretches of road, {gone} stubs dropped, {before-len(w["l"])} paths of people net; open ends {[(n, J[n][:2]) for n in dead]}')
    g['streets'] = res; g['bounds'] = list(F); g['rim'] = [[J[n['n']][0], J[n['n']][1], n['rank']] for n in nodes]
    return g

if __name__ == '__main__':
    p = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'worlds', 'powisle-osm', 'geo.json')
    g = json.load(open(p, encoding='utf8')); had = bool(g.get('rim')); apply(g)
    if not had: json.dump(g, open(sys.argv[2] if len(sys.argv) > 2 else p, 'w', encoding='utf8', newline='\n'), ensure_ascii=False, separators=(',', ':'))
