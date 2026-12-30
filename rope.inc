// ============================================================================
//  ROPES
//     Some hang between the houses, from roof to roof and from window to window.
//     The hook on a line makes more of them: it holds in a wall or on the edge
//     of a roof. The other end can be tied to an aerial, a lamp post or
//     anything else that is thin and stands upright, or be left hanging.
// ============================================================================
struct Rope {
  vec3 a, b, na;      // na: out of the wall at a
  float sag = 0;
  bool loose = false, mine = false, edge = false, post0 = false, post1 = false;  // loose: b hangs free. edge: a holds on the edge of a roof
  float born = -9;
  float L() const { return std::max(.1f, len(b - a)); }
  vec3 at(float u) const {
    vec3 p = lerp(a, b, u);
    p.y -= sag * 4 * u * (1 - u);
    return p;
  }
  bool steep() const { return fabsf(b.y - a.y) > .60f * len(flat(b - a)); }
};
struct Ropes {
  static constexpr float REACH = 28, LINE = 34;  // how far the hook flies; how long the line is
  std::vector<Rope> all;
  int held = -1;      // the rope whose free end is in his hand
  bool planned = false;
  static bool inside(const OsmWorld::House &b, vec2 q) {
    if (q.x < b.lo.x || q.x > b.hi.x || q.y < b.lo.y || q.y > b.hi.y) return false;
    bool in = false;
    for (auto &r : b.rings)
      for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
        if ((r[i].y > q.y) != (r[j].y > q.y) && q.x < (r[j].x - r[i].x) * (q.y - r[i].y) / (r[j].y - r[i].y) + r[i].x) in = !in;
    return in;
  }
  struct Side {
    vec2 o, r, n;
    float L;
  };
  static std::vector<Side> sides(const OsmWorld::House &b) {  // as in worlds/interiors.inc
    std::vector<Side> v;
    if (b.rings.empty()) return v;
    auto &q = b.rings[0];
    const float turn = polyArea(q) > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < q.size(); i++) {
      const vec2 a = q[i], c = q[(i + 1) % q.size()], d = c - a;
      const float L = len(d);
      if (L < 3) continue;
      const vec2 n = vec2{d.y, -d.x} * (turn / L), rt{n.y, -n.x};
      v.push_back({d.x * rt.x + d.y * rt.y > 0 ? a : c, rt, n, L});
    }
    return v;
  }
  void plan() {
    if (planned || !city.osm) return;
    planned = true;
    const auto &H = city.osm->houses;
    using T = Kit::OsmTile;
    auto good = [&](const OsmWorld::House &b) { return b.plan && b.plan->kind == "house" && b.h > 5.5f; };
    auto open = [&](vec2 p, vec2 q, float y, int i, int j) {
      const float L = len(q - p);
      for (float s = .6f; s < L - .5f; s += 1.2f) {
        const vec2 at = p + (q - p) * (s / L);
        for (size_t k = 0; k < H.size(); k++)
          if (int(k) != i && int(k) != j && H[k].y + H[k].h > y - 1.5f && inside(H[k], at)) return false;
          else if ((int(k) == i || int(k) == j) && H[k].y + H[k].h > y + .2f && inside(H[k], at)) return false;
      }
      return true;
    };
    std::vector<char> roofed(H.size(), 0), windowed(H.size(), 0);
    int roofs = 0, windows = 0;
    for (size_t i = 0; i < H.size(); i++) {
      const auto &A = H[i];
      if (!good(A) || T::dice(A, 11) % 100 > 60) continue;
      const auto sa = sides(A);
      for (size_t j = i + 1; j < H.size() && !(roofed[i] && windowed[i]); j++) {
        const auto &B = H[j];
        if (!good(B) || B.lo.x > A.hi.x + 22 || B.hi.x < A.lo.x - 22 || B.lo.y > A.hi.y + 22 || B.hi.y < A.lo.y - 22) continue;
        const float ya = A.y + A.h, yb = B.y + B.h;
        const auto sb = sides(B);
        for (auto &p : sa) for (auto &q : sb) {
          if (dot(p.n, q.n) > -.8f) continue;
          if (!roofed[i] && !roofed[j] && roofs < 130 && fabsf(ya - yb) < 5) {
            const vec2 a = p.o + p.r * (p.L * .5f);
            const float at = clampf(dot(a - q.o, q.r), .8f, q.L - .8f);
            const vec2 b = q.o + q.r * at, d = b - a;
            const float D = len(d);
            if (D > 5 && D < 21 && dot(d, p.n) > .8f * D && open(a, b, std::min(ya, yb) + .9f, int(i), int(j))) {
              const vec2 u = d * (1 / D);
              Rope r;
              r.a = {a.x - u.x * .7f, ya + 1.0f, a.y - u.y * .7f};
              r.b = {b.x + u.x * .7f, yb + 1.0f, b.y + u.y * .7f};
              r.na = {p.n.x, 0, p.n.y};
              r.sag = .012f * D;
              r.post0 = r.post1 = true;
              all.push_back(r);
              roofed[i] = roofed[j] = 1;
              roofs++;
            }
          }
          if (!windowed[i] && !windowed[j] && windows < 90 && T::frontOf(A) == T::F_STONE && T::frontOf(B) == T::F_STONE && A.mat == 0 && B.mat == 0 && A.plan->n > 2 && B.plan->n > 2) {
            auto bays = [](const OsmWorld::House &h, const Side &s) { return s.L < 1.7f ? 0 : std::max(1, int(roundf(s.L / 3.2f))); };
            auto balcony = [&](const OsmWorld::House &h, size_t k, const Side &s, int bay) { return h.plan->use != "office" && s.L > 5 && (bay * 2 + int(k) + 1 + int(s.L)) % 5 <= 1; };
            const int na = bays(A, p), nb = bays(B, q);
            for (int m = 0; m < na && !windowed[i]; m++) {
              const vec2 a = p.o + p.r * ((m + .5f) * p.L / na);
              const float at = dot(a - q.o, q.r);
              const int k = int(floorf(at / (q.L / nb)));
              if (k < 0 || k >= nb || balcony(A, i, p, m) || balcony(B, j, q, k)) continue;
              const vec2 b = q.o + q.r * ((k + .5f) * q.L / nb), d = b - a;
              const float D = len(d);
              if (D < 4.5f || D > 17 || dot(d, p.n) < .85f * D) continue;
              for (int f = 2; f < A.plan->n && !windowed[i]; f++) for (int g_ = 2; g_ < B.plan->n; g_++) {
                const float y0 = A.plan->y + f * A.plan->f + .9f, y1 = B.plan->y + g_ * B.plan->f + .9f;
                if (fabsf(y0 - y1) > 1.6f || !open(a + p.n * .3f, b + q.n * .3f, std::min(y0, y1), int(i), int(j))) continue;
                Rope r;
                r.a = {a.x + p.n.x * .16f, y0 + .03f, a.y + p.n.y * .16f};
                r.b = {b.x + q.n.x * .16f, y1 + .03f, b.y + q.n.y * .16f};
                r.na = {p.n.x, 0, p.n.y};
                r.sag = .012f * D;
                all.push_back(r);
                windowed[i] = windowed[j] = 1;
                windows++;
                break;
              }
            }
          }
        }
      }
    }
    fprintf(stderr, "Ropes: %d between roofs, %d between windows\n", roofs, windows);
  }
  // The rope that can be taken hold of from p, and where on it.
  int near(vec3 p, float &u) const {
    int o = -1;
    float best = 1.35f;
    for (size_t i = 0; i < all.size(); i++) {
      if (int(i) == held) continue;
      const Rope &r = all[i];
      const vec3 e = r.b - r.a, d = p + vec3{0, 1, 0} - r.a;
      if (len(p - lerp(r.a, r.b, .5f)) > r.L() * .5f + 4) continue;
      for (float s : {-.1f, 0.f, .1f}) {
        const float t = sat(dot(d, e) / dot(e, e) + s);
        const vec3 q = r.at(t);
        const float dy = q.y - p.y, h = len(flat(q - p)) + .15f * fabsf(dy - .9f);
        if (dy < -.9f || dy > 2.5f || h > best) continue;
        best = h;
        o = int(i);
        u = t;
      }
    }
    return o;
  }
  // How long the free end is that hangs from p.
  static float bottom(vec3 p, float line) {
    const float g = W.ground(p.x, p.z, p.y - .3f).y;
    return std::max(g + .1f, p.y - line);
  }
  void letHang(int i) {
    Rope &r = all[i];
    r.loose = true;
    r.sag = 0;
    const vec3 p = r.a + r.na * .07f;
    r.b = {p.x, bottom(p + r.na * .45f, LINE), p.z};  // past sills and mouldings
    r.a = p;
    if (held == i) held = -1;
  }
  void draw(MB &m, const View &v, vec3 hand) {
    for (size_t i = 0; i < all.size(); i++) {
      Rope r = all[i];
      if (len(lerp(r.a, r.b, .5f) - v.eye) > 130) continue;
      if (int(i) == held) r.b = hand, r.sag = .06f * r.L();
      const float grow = sat((gTime - r.born) / .28f);
      m.X = mTrans({0, 0, 0});
      m.st = S(r.mine ? 0xb9742c : 0xcdbd98, M_CLOTH, .9f);
      const int n = r.loose ? 6 : 14;
      const float rad = len(v.eye - r.a) > 45 || len(v.eye - r.b) > 45 ? .022f : .016f;
      const vec3 from = int(i) == held ? r.b : r.a;
      auto pt = [&](int k) {
        const vec3 q = r.at(k / float(n));
        return grow < 1 ? lerp(int(i) == held ? hand : from, q, grow) : q;
      };
      for (int k = 0; k < n; k++) m.cyl(pt(k), pt(k + 1), rad, rad, 6, false);
      m.st = S(0x565b60, M_METAL, .4f, 0, .7f);
      for (int e = 0; e < 2; e++)
        if (e ? r.post1 : r.post0) {
          const vec3 p = e ? r.b : r.a;
          m.cyl({p.x, p.y - 1.05f, p.z}, {p.x, p.y + .08f, p.z}, .045f, .04f, 10, true);
          m.cyl({p.x, p.y - 1.05f, p.z}, {p.x, p.y - .98f, p.z}, .14f, .14f, 12, true);
        }
      if (r.mine) {
        const vec3 p = pt(0), t = norm(cross(r.na, vec3{0, 1, 0}));
        for (float s : {-1.f, 1.f}) m.cyl(p, p + t * (s * .11f) - r.na * .05f + vec3{0, .07f, 0}, .012f, .006f, 6, true);
        m.cyl(p - vec3{0, .12f, 0}, p + vec3{0, .03f, 0}, .014f, .014f, 6, true);
      }
    }
    m.X = mTrans({0, 0, 0});
  }
};
static Ropes ropes;
