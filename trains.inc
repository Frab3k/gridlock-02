// The railway: trains follow a timetable worked out once per track, so that their place depends on nothing but the time. That keeps replays right.
struct Trains {
  enum { MID, CAB, LEAF, COACH, LOCO, N };
  static constexpr float UNIT = 19.4f, LONG = 24.6f, FLOOR = .80f, HALF = 1.45f, DOOR = 5.f, WIDE = .7f;   // metres; the doors of a car are at x = -DOOR and DOOR
  GpuMesh mesh[N];
  bool built = false;
  struct Track {
    int k;                                 // 1, 2 long distance; 3, 4 suburban; odd ones run east
    std::vector<vec3> p;
    std::vector<float> s;
    float L = 0, period = 0, phase = 0, end = 0;
    std::vector<float> x;                  // how far the head has come, every quarter of a second
    struct Halt { float from, to; int stand; };
    std::vector<Halt> halt;
    float dir() const { return k % 2 ? 1.f : -1.f; }
    bool local() const { return k > 2; }
    int cars() const { return local() ? 6 : 8; }
    float unit() const { return local() ? UNIT : LONG; }
    float length() const { return cars() * unit(); }
    vec3 at(float d) const {               // beyond both ends the track runs straight on
      int i = std::max(0, std::min(int(p.size()) - 2, int(std::upper_bound(s.begin(), s.end(), d) - s.begin()) - 1));
      return p[i] + (p[i + 1] - p[i]) * ((d - s[i]) / std::max(.01f, s[i + 1] - s[i]));
    }
    float head(float t) const {            // place along the track of the front of a train that left t seconds ago
      float q = clampf(t * 4, 0, x.size() - 1.001f);
      int i = int(q);
      float d = lerp(x[i], x[i + 1], q - i);
      return dir() > 0 ? d : L + BEYOND - d;
    }
  };
  static constexpr float BEYOND = 900;
  std::vector<Track> track;
  struct Train {
    const Track *t;
    int n;                                 // running number
    float age, head, v, door;              // door: 0 shut .. 1 open
    int stand;                             // the platform it stands at, or -1
    float centre(int c) const { return head - t->dir() * (c + .5f) * t->unit(); }
    mat4 car(int c) const {
      const float s = centre(c), b = t->unit() * .36f;
      const vec3 p = t->at(s - b), q = t->at(s + b), X = norm(q - p), Z = norm(vec3{-X.z, 0, X.x}), Y = cross(Z, X), o = (p + q) * .5f;
      mat4 m;
      const vec3 a[4] = {X, Y, Z, o};
      for (int i = 0; i < 4; i++) m.m[i * 4] = a[i].x, m.m[i * 4 + 1] = a[i].y, m.m[i * 4 + 2] = a[i].z, m.m[i * 4 + 3] = i == 3;
      return m;
    }
  };
  static vec3 into(const mat4 &m, vec3 p) {
    const vec3 d = p - vec3{m.m[12], m.m[13], m.m[14]};
    return {dot(d, {m.m[0], m.m[1], m.m[2]}), dot(d, {m.m[4], m.m[5], m.m[6]}), dot(d, {m.m[8], m.m[9], m.m[10]})};
  }
  const OsmWorld *of = nullptr;
  void plan() {
    if (of == city.osm.get()) return;
    of = city.osm.get();
    track.clear();
    ride.on = false;
    if (!of) return;
    for (auto &r : of->tracks) {
      Track t;
      t.k = r.k;
      for (auto &q : r.p.p) t.p.push_back(q.p);
      t.s.push_back(0);
      for (size_t i = 1; i < t.p.size(); i++) t.s.push_back(t.s.back() + len(t.p[i] - t.p[i - 1]));
      t.L = t.s.back();
      t.period = t.local() ? 125.f : 200.f;
      t.phase = t.k * 41.f;
      std::vector<std::pair<float, int>> stop;                       // distance at which the head stands, platform
      if (t.local())
        for (size_t i = 0; i < of->platforms.size(); i++) {
          auto &f = of->platforms[i];
          if (f.track != t.k) continue;
          const float h = (f.s0 + f.s1) * .5f + t.dir() * t.length() * .5f;
          stop.push_back({t.dir() > 0 ? h : t.L + BEYOND - h, int(i)});
        }
      std::sort(stop.begin(), stop.end());
      const float all = t.L + BEYOND + t.length(), top = t.local() ? 20.f : 27.f, acc = .9f, brake = .85f;
      float x = 0, v = top;
      size_t next = 0;
      for (float now = 0; x < all && now < 1500;) {
        t.x.push_back(x);
        const float dt = .25f, left = next < stop.size() ? stop[next].first - x : 1e9f;
        if (left < .05f) {
          t.halt.push_back({now, now + 24, stop[next].second});
          x = stop[next++].first;
          for (int i = 0; i < 96; i++) t.x.push_back(x);
          now += 24;
          v = 0;
          now += dt;
          continue;
        }
        v = std::min({top, v + acc * dt, sqrtf(2 * brake * left) + .05f});
        x += std::min(v * dt, left);
        now += dt;
        t.end = now;
      }
      t.x.push_back(x);
      track.push_back(std::move(t));
    }
  }
  Train make(const Track &t, int n, float now) const {
    Train a{&t, n, now - t.phase - n * t.period, 0, 0, 0, -1};
    a.head = t.head(a.age);
    a.v = (t.head(a.age + .1f) - t.head(a.age - .1f)) / .2f;
    for (auto &h : t.halt)
      if (a.age > h.from && a.age < h.to) a.stand = h.stand, a.door = sat(std::min(a.age - h.from - 1, h.to - 2 - a.age) / 1.4f);
    return a;
  }
  template <class F> void each(float now, F &&f) const {
    for (auto &t : track) {
      const int last = int(floorf((now - t.phase) / t.period));
      for (int n = last; now - t.phase - n * t.period < t.end; n--) f(make(t, n, now));
    }
  }
  // ---- the hero as a passenger ----
  struct Ride {
    bool on = false;
    int track = 0, n = 0;
    float u = 0, v = 0;                    // distance behind the head, and to the right of the track's direction
    int last = -1;                         // the platform where the train stood last
  } ride;
  float jointT = 0;
  vec3 seat(float now, vec3 *ahead = nullptr) const {
    const Track &t = track[ride.track];
    const Train a = make(t, ride.n, now);
    const int c = std::max(0, std::min(t.cars() - 1, int(ride.u / t.unit())));
    const mat4 m = a.car(c);
    if (ahead) *ahead = vec3{m.m[0], 0, m.m[2]};
    return xform(m, {a.head - t.dir() * ride.u - a.centre(c), FLOOR, ride.v});
  }
  float along(float u) const {             // distance from the middle of the nearest door
    const float x = u - (floorf(u / UNIT) + .5f) * UNIT;
    return fabsf(fabsf(x) - DOOR);
  }
  std::string following(const Train &a) const {
    for (auto &h : a.t->halt)
      if (h.from > a.age) return of->platforms[h.stand].name;
    return "";
  }
  // Moves him with the train. w: where he wants to go, metres a second. Returns true when he has stepped off.
  bool carry(vec3 w, float dt, vec3 &pos, vec3 &vel, vec3 &walk) {
    const Track &t = track[ride.track];
    const Train a = make(t, ride.n, gTime);
    vec3 X;
    seat(gTime, &X);
    const vec3 Z{-X.z, 0, X.x};
    const float du = -dot(w, X) * t.dir() * dt, dv = dot(w, Z) * dt;
    if (a.stand >= 0) ride.last = a.stand;
    const bool open = a.door > .8f && a.stand >= 0;
    const int side = open ? of->platforms[a.stand].side : 0;
    const float u0 = ride.u, v0 = ride.v, aisle = .52f;
    float u = clampf(ride.u + du, 1.9f, t.length() - 1.9f), v = ride.v + dv;
    if (along(u) > WIDE - .05f && fabsf(ride.v) > aisle) u = ride.u;  // held by the seats
    const bool hall = along(u) < WIDE;
    float lim = hall ? 1.14f : std::max(aisle, 0.f);
    if (hall && open && along(u) < WIDE - .15f && v * side > 0) lim = 2;
    v = clampf(v, -lim, lim);
    if (!open && fabsf(v) > 1.14f) v = sgn(v) * 1.14f;                // the doors closed on him
    ride.u = u;
    ride.v = v;
    walk = X * (-(u - u0) * t.dir() / dt) + Z * ((v - v0) / dt);
    vec3 Y;
    pos = seat(gTime, &Y);
    vel = X * a.v + walk;
    if (fabsf(v) > 1.62f) {
      ride.on = false;
      vel = walk;
      return true;
    }
    return false;
  }
  bool ending() const {                    // about to leave the part of the line that is modelled
    const Track &t = track[ride.track];
    const float s = make(t, ride.n, gTime).head - t.dir() * ride.u;
    return t.dir() > 0 ? s > t.L - 14 : s < 14;
  }
  // The platform p stands on, or -1; when the next train stops there, in seconds (0: one is there), and where it goes.
  int platformAt(vec3 p, float &wait, std::string &to) const {
    for (size_t i = 0; i < of->platforms.size(); i++) {
      auto &f = of->platforms[i];
      bool in = false;
      for (int k = 0; !in && k + 1 < int(f.p.p.size()); k++) {
        float y = 0;
        in = f.p.in(k, p.x, p.z, &y) && fabsf(y - p.y) < 1.5f;
      }
      if (!in) continue;
      wait = 1e9f;
      for (auto &t : track) {
        if (t.k != f.track) continue;
        for (size_t h = 0; h < t.halt.size(); h++) {
          if (t.halt[h].stand != int(i)) continue;
          const float at = t.phase + t.halt[h].from, left = at + ceilf((gTime - at) / t.period) * t.period - gTime, here = left - t.period;
          const float w = here > -(t.halt[h].to - t.halt[h].from - 4) ? 0 : left;
          if (w < wait) wait = w, to = h + 1 < t.halt.size() ? of->platforms[t.halt[h + 1].stand].name : t.dir() > 0 ? "the east" : "the west";
        }
      }
      if (wait < 1e8f) return int(i);
    }
    return -1;
  }
  enum Meeting { NOTHING, BOARDED, PUSHED, HIT };
  Meeting meet(vec3 &p, vec3 &push) {      // somebody on foot near the trains
    Meeting r = NOTHING;
    each(gTime, [&](const Train &a) {
      if (r != NOTHING || len(flat(a.t->at(a.head - a.t->dir() * a.t->length() * .5f) - p)) > a.t->length() * .5f + 12) return;
      for (int c = 0; c < a.t->cars(); c++) {
        const float half = a.t->unit() * .5f;
        if (len(flat(a.t->at(a.centre(c)) - p)) > half + 3) continue;
        const mat4 m = a.car(c);
        const vec3 q = into(m, p);
        if (fabsf(q.x) > half + .3f || q.y < -1.6f || q.y > 3.7f || fabsf(q.z) > HALF + .3f) continue;
        if (a.t->local() && a.stand >= 0 && a.door > .8f && fabsf(fabsf(q.x) - DOOR) < WIDE - .08f && q.z * of->platforms[a.stand].side > 0 && q.y > .2f) {
          if (fabsf(q.z) > HALF + .02f) return;                      // on the threshold
          ride = {true, int(a.t - track.data()), a.n, a.t->dir() * (a.head - a.centre(c) - q.x), clampf(q.z, -1.44f, 1.44f), a.stand};
          r = BOARDED;
          return;
        }
        const vec3 X{m.m[0], m.m[1], m.m[2]}, Z{m.m[8], 0, m.m[10]};
        const bool front = fabsf(q.x) > half - 1.2f && fabsf(q.z) < HALF - .1f;
        if (fabsf(a.v) > 2 && (front || fabsf(q.z) < HALF - .45f)) {
          push = X * (a.v * .55f) + Z * (q.z < 0 ? -4.f : 4.f) + vec3{0, 2.5f, 0};
          p += Z * ((q.z < 0 ? -1.f : 1.f) * (HALF + .45f) - q.z);
          r = HIT;
          return;
        }
        p += Z * ((q.z < 0 ? -1.f : 1.f) * (HALF + .3f) - q.z);
        push = Z * (q.z < 0 ? -1.f : 1.f);
        r = PUSHED;
        return;
      }
    });
    return r;
  }
  void listen(float dt, vec3 ear) {        // wheels over the joints of the rails
    if ((jointT -= dt) > 0) return;
    jointT = .55f;
    each(gTime, [&](const Train &a) {
      if (fabsf(a.v) < 2) return;
      float best = 170;
      vec3 q;
      for (int c = 0; c < a.t->cars(); c++) {
        const vec3 p = a.t->at(a.centre(c));
        if (len(p - ear) < best) best = len(p - ear), q = p;
      }
      if (best < 170) snd.at(SX_JOINT, q, .25f + .022f * fabsf(a.v), .5f);
    });
  }
  // ---- looks ----
  void build() {
    built = true;
    for (int i = 0; i < N; i++) {
      Kit k;
      MB m = k.mb();
      const Finish dark = S(0x24272a, M_METAL, .7f), steel = S(0xb9bdc0, M_METAL, .4f);
      auto wheels = [&](float L) {
        for (float b : {-.36f, .36f}) {
          m.st = dark;
          m.box({b * L, .55f, 0}, {1.5f, .16f, 1.0f});
          for (float w : {-.95f, .95f}) for (float z : {-.72f, .72f}) m.cyl({b * L + w, .55f, z - .06f}, {b * L + w, .55f, z + .06f}, .4f, .4f, 14);
        }
      };
      if (i == LEAF) {                                                // half a door, its middle at the origin of the opening
        m.st = S(0xf2c21a, M_PLAIN, .4f);
        m.box({0, 1.18f, 0}, {.35f, .38f, .03f});
        m.box({0, 2.86f, 0}, {.35f, .09f, .03f});
        for (float x : {-.29f, .29f}) m.box({x, 2.16f, 0}, {.06f, .62f, .03f});
      } else if (i == MID || i == CAB) {
        const float H = UNIT * .5f, E = i == CAB ? H - 2.1f : H - .12f;   // E: where the passengers' part ends in front
        const unsigned red = 0xc3201f, white = 0xf1f0ec;
        wheels(UNIT);
        m.st = dark;
        m.box({0, .62f, 0}, {H - 3.4f - UNIT * .14f, .15f, 1.25f});
        m.st = S(0x6a6e72, M_PLAIN, .8f);
        m.box({0, .74f, 0}, {H - .1f, .06f, HALF - .02f});           // floor
        m.st = S(0xe9e9e4, M_PLAIN, .6f);
        m.box({0, 3.12f, 0}, {H - .1f, .04f, HALF - .05f});          // ceiling
        m.st = S(0x8b9094, M_METAL, .5f);
        m.box({0, 3.42f, 0}, {H - .3f, .20f, 1.05f});
        m.box({0, 3.28f, 0}, {H - .1f, .13f, HALF - .06f});
        if (i == MID) {
          m.box({-3, 3.75f, 0}, {1.6f, .12f, .7f});
          m.st = dark;
          m.cyl({3, 3.6f, 0}, {4.6f, 4.6f, 0}, .04f, .04f, 5);m.cyl({4.6f, 4.6f, 0}, {3.1f, 5.45f, 0}, .035f, .035f, 5);m.box({3.1f, 5.47f, 0}, {.12f, .03f, .8f});
        }
        for (float z : {-HALF + .04f, HALF - .04f}) {
          const float cut[][2] = {{-H + .05f, -DOOR - WIDE}, {-DOOR + WIDE, DOOR - WIDE}, {DOOR + WIDE, H - .05f}};
          for (auto &c : cut) {
            const float a = c[0], b = c[1], w = b - a, mid = (a + b) * .5f;
            m.st = S(red, M_PLAIN, .35f);m.box({mid, 1.13f, z}, {w * .5f, .45f, .04f});
            m.st = S(white, M_PLAIN, .35f);m.box({mid, 1.66f, z}, {w * .5f, .08f, .04f});
            m.st = S(red, M_PLAIN, .35f);m.box({mid, 2.99f, z}, {w * .5f, .19f, .04f});
            m.st = S(0x2b2e31, M_PLAIN, .4f);
            const int panes = std::max(1, int(roundf(w / 1.9f)));
            for (int j = 0; j <= panes; j++) m.box({clampf(a + w * j / panes, a + .07f, b - .07f), 2.27f, z}, {.07f, .53f, .04f});
          }
          m.st = S(red, M_PLAIN, .35f);
          for (float x : {-DOOR, DOOR}) m.box({x, 3.07f, z}, {WIDE, .12f, .04f});
          m.st = S(0xfff3d8, M_GLOW, .5f, .7f);
          m.box({0, 3.07f, z * .35f}, {H - 1, .015f, .06f});
        }
        auto wall = [&](float x) {                                    // end of a car, with the way through to the next
          m.st = S(0xd9d9d3, M_PLAIN, .6f);
          for (float s : {-1.f, 1.f}) m.box({x, 1.95f, s * 1.0f}, {.05f, 1.15f, .42f});
          m.box({x, 3.0f, 0}, {.05f, .12f, .6f});
        };
        wall(-H + .1f);
        m.st = S(0x2a2c2f, M_RUBBER, .9f);
        for (float s : {-1.f, 1.f}) m.box({-H, 1.95f, s * .66f}, {.12f, 1.15f, .06f});
        m.box({-H, 3.1f, 0}, {.12f, .06f, .72f});
        if (i == MID) {
          wall(H - .1f);
          m.st = S(0x2a2c2f, M_RUBBER, .9f);
          for (float s : {-1.f, 1.f}) m.box({H, 1.95f, s * .66f}, {.12f, 1.15f, .06f});
        } else {
          m.st = S(0xd9d9d3, M_PLAIN, .6f);m.box({E, 1.95f, 0}, {.05f, 1.17f, 1.38f});
          m.st = S(red, M_PLAIN, .35f);m.box({H - .1f, 1.2f, 0}, {.14f, .55f, HALF - .05f});
          m.st = S(white, M_PLAIN, .35f);m.box({H - .06f, 1.74f, 0}, {.12f, .07f, HALF - .08f});
          m.st = S(0x14181b, M_METAL, .1f, 0, .9f);m.box({H - .2f, 2.42f, 0}, {.1f, .62f, HALF - .1f});
          m.st = S(red, M_PLAIN, .35f);m.box({H - .25f, 3.16f, 0}, {.2f, .14f, HALF - .1f});
          m.st = S(0xfff6e0, M_GLOW, .4f, .9f);
          for (float s : {-1.f, 1.f}) m.box({H + .05f, 1.35f, s * 1.0f}, {.03f, .1f, .16f});
          m.st = dark;m.box({H + .1f, .72f, 0}, {.25f, .16f, .5f});
        }
        for (float x = -H + 1.1f; x < E - .8f; x += 1.62f) {
          if (fabsf(fabsf(x) - DOOR) < WIDE + .45f) continue;
          for (float s : {-1.f, 1.f}) {
            m.st = S(0x24508c, M_CLOTH, .9f);
            m.box({x, 1.22f, s * 1.0f}, {.24f, .06f, .38f}, 0);
            m.box({x - .26f, 1.62f, s * 1.0f}, {.05f, .42f, .38f}, 0);
            m.st = dark;m.box({x, .98f, s * 1.0f}, {.18f, .18f, .3f});
          }
        }
        m.st = S(0xf2c21a, M_PLAIN, .4f);
        for (float d : {-DOOR, DOOR}) for (float x : {-.86f, .86f}) for (float z : {-.62f, .62f}) m.cyl({d + x, .8f, z}, {d + x, 3.1f, z}, .02f, .02f, 6, false);
      } else {                                                        // long distance trains are looked at from outside only
        const float L = LONG, H = L * .5f - .15f;
        wheels(L);
        const unsigned body = i == LOCO ? 0x20345c : 0xe6e6e2, band = i == LOCO ? 0xe87a1e : 0x20345c;
        m.st = dark;m.box({0, .85f, 0}, {H - .3f, .25f, 1.25f});
        m.st = S(body, M_PLAIN, .35f);m.box({0, 2.25f, 0}, {H, 1.2f, HALF - .02f});
        m.st = S(0x6f7478, M_METAL, .5f);m.box({0, 3.5f, 0}, {H - .2f, .12f, HALF - .15f});m.box({0, 3.68f, 0}, {H - .4f, .1f, 1.0f});
        for (float z : {-HALF, HALF}) {
          m.st = S(band, M_PLAIN, .35f);m.box({0, 1.35f, z}, {H, .16f, .015f});
          if (i == COACH) {
            m.st = S(band, M_PLAIN, .35f);m.box({0, 2.45f, z}, {H - .1f, .52f, .012f});
            m.st = S(0x1a2228, M_PANE, .15f, 0, .4f);
            for (int j = 0; j < 9; j++) m.box({(j - 4) * 2.15f, 2.45f, z}, {.78f, .42f, .03f});
            m.st = S(0xd8d8d2, M_PLAIN, .4f);for (float x : {-H + 1.1f, H - 1.1f}) m.box({x, 2.15f, z}, {.42f, 1.0f, .035f});
          } else {
            m.st = S(0x3a4046, M_METAL, .6f);for (float x : {-4.f, 0.f, 4.f}) m.box({x, 2.5f, z}, {1.2f, .4f, .025f});
            m.st = S(0x14181b, M_METAL, .1f, 0, .9f);for (float x : {-H + 1.5f, H - 1.5f}) m.box({x, 2.7f, z}, {.4f, .35f, .03f});
          }
        }
        if (i == LOCO) {
          for (float s : {-1.f, 1.f}) {
            m.st = S(0x14181b, M_METAL, .1f, 0, .9f);m.box({s * H, 2.75f, 0}, {.05f, .42f, 1.2f});
            m.st = S(0xfff6e0, M_GLOW, .4f, .9f);for (float z : {-1.f, 1.f}) m.box({s * (H + .02f), 1.7f, z}, {.05f, .1f, .16f});
          }
          m.st = dark;m.cyl({-5, 3.7f, 0}, {-3.4f, 4.6f, 0}, .04f, .04f, 5);m.cyl({-3.4f, 4.6f, 0}, {-5, 5.45f, 0}, .035f, .035f, 5);m.box({-5, 5.47f, 0}, {.12f, .03f, .8f});
        } else {
          m.st = S(0x2a2c2f, M_RUBBER, .9f);for (float s : {-1.f, 1.f}) m.box({s * (H + .06f), 2.1f, 0}, {.12f, 1.1f, .6f});
        }
      }
      k.edges();
      mesh[i].upload(k.mesh);
    }
  }
  void draw(const View &v) {
    plan();
    if (track.empty()) return;
    if (!built) build();
    each(gTime, [&](const Train &a) {
      const int n = a.t->cars();
      for (int c = 0; c < n; c++) {
        const vec3 p = a.t->at(a.centre(c));
        const float far = len(p - v.eye);
        if (far > 1500) continue;
        mat4 m = a.car(c);
        // the front of the first car looks ahead, that of the last one back; the plain mesh looks along the track
        const bool turn = (c == 0) != (a.t->dir() > 0);
        const mat4 t = turn && (c == 0 || c == n - 1) ? m * mYaw(PI) : m;
        if (!a.t->local()) {R.inst(&mesh[c ? COACH : LOCO], t);continue;}
        R.inst(&mesh[c == 0 || c == n - 1 ? CAB : MID], t);
        if (far > 260) continue;
        const int side = a.stand >= 0 ? of->platforms[a.stand].side : 0;
        for (float d : {-DOOR, DOOR}) for (float z : {-1.f, 1.f}) for (float h : {-1.f, 1.f})
          R.inst(&mesh[LEAF], m * mTrans({d + h * (.35f + (z == side ? a.door * .68f : 0)), 0, z * (HALF + (z == side && a.door > 0 ? .06f : -.02f))}));
      }
    });
  }
};
static Trains trains;
