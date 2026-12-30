  // ---- climbing. Included inside struct Player ----
  // Any solid edge can be caught: sills, lintels, cornices, slabs and railings of balconies, walls and roofs. There are no marked routes; a hold is found by
  // looking at the solids around him. He hangs by his hands (A_HANG), stands on something narrow (A_PERCH) or is on his way to the next hold (A_LEAP).
  struct Hold {
    vec3 p, n;  // a point on the top edge and the way out from the wall
    int sol = -1;
    vec3 a, e;  // the edge itself: where it starts, which way it runs
    float L = 0;
  };
  enum Above { UP_NONE, UP_ROOM, UP_NARROW, UP_OVER };  // what is on top of a hold: a floor, a strip as wide as a foot, or a railing with a floor behind it
  static constexpr float REACH = 1.98f, OFF = .31f, LEAP = 5.8f;  // hands above the feet when he hangs; how far from the edge his body is; longest leap
  Hold hd, leapTo;
  bool perching = false, toStand = false;  // perching: the climb in progress ends on a narrow strip. toStand: the leap ends on his feet
  float wallT = 0, noGrab = 0, beat = 0;
  vec3 leap0, leap1;
  float leapH = 0;
  bool onWall() const { return act == A_HANG || act == A_PERCH || act == A_LEAP || act == A_BRACE || act == A_ROPE; }

  static bool gripAt(vec3 p, vec3 n) {  // room for fingers on top and for a body in front
    const vec3 q = p + n * (OFF + .02f);
    for (float s = .12f; s < OFF; s += .05f)  // nothing between the edge and him: a cupboard behind a wall is no hold
      if (filled(p + n * s + vec3{0, .08f, 0}) || filled(p + n * s - vec3{0, .05f, 0}) || filled(p + n * s - vec3{0, .6f, 0})) return false;
    return !filled(p - n * .05f + vec3{0, .08f, 0}) && !filled(p + n * .07f - vec3{0, .05f, 0}) && !filled(q - vec3{0, .25f, 0}) && !filled(q - vec3{0, .95f, 0}) &&
           landY(q.x, q.z, p.y) < p.y - .6f;
  }
  // Calls fn(hold without a point) for every edge of a solid that may be held.
  template <class Fn>
  static void edgesOf(int i, const Solid &s, Fn &&fn) {
    if (s.prop >= 0 || (s.t != SOL_BOX && s.t != SOL_POLY) || (s.surf == SF_WOOD && std::min(s.hx, s.hz) < .05f)) return;
    vec2 q[6];
    int n = s.np;
    if (s.t == SOL_BOX) {
      n = 4;
      const vec2 c[4] = {{-s.hx, -s.hz}, {s.hx, -s.hz}, {s.hx, s.hz}, {-s.hx, s.hz}};
      for (int k = 0; k < 4; k++) q[k] = {c[k].x * s.cs - c[k].y * s.sn, c[k].x * s.sn + c[k].y * s.cs};
    } else
      for (int k = 0; k < n; k++) q[k] = s.pt[k];
    for (int k = 0; k < n; k++) {
      vec2 a = q[k], d = q[(k + 1) % n] - a;
      Hold h;
      h.L = len(d);
      if (h.L < .28f) continue;
      d = d * (1 / h.L);
      h.sol = i;
      h.a = {s.cx + a.x, s.yb, s.cz + a.y};
      h.e = {d.x, 0, d.y};
      h.n = {d.y, 0, -d.x};
      fn(h);
    }
  }
  static vec3 along(const Hold &h, float t) { return h.a + h.e * clampf(t, .13f, h.L - .13f); }
  static float spot(const Hold &h, vec3 q) { return dot(q - h.a, h.e); }
  // Out of a fall or a jump: the best edge within an arm's length in front of him.
  bool catchHold(vec3 d, Hold &best) const {
    float bs = 1e9f;
    W.near(hero.p.x, hero.p.z, 1.25f, [&](int i, const Solid &s) {
      const float h = s.yb - hero.p.y;
      if (h > 1.3f && h < 2.42f)
        edgesOf(i, s, [&](Hold q) {
          if (dot(q.n, d) > -.25f) return;
          q.p = along(q, spot(q, hero.p));
          const vec3 r = flat(hero.p - q.p);
          const float l = len(r), sc = l + .35f * fabsf(h - 2.05f);
          if (dot(r, q.n) > -.02f && l < 1.0f && sc < bs && gripAt(q.p, q.n) && clearWay(hero.p, hangAt(q), 0)) bs = sc, best = q;
        });
      return false;
    });
    return bs < 1e8f;
  }
  vec3 hangAt(const Hold &h) const {
    vec3 q = h.p + h.n * OFF;
    q.y = std::max(h.p.y - REACH, floorAt(q, h.p.y - 1.1f));
    return q;
  }
  // What he finds when he pulls himself up. l: where to, for startClimb.
  Above above(const Hold &h, Ledge &l) const {
    float s = .04f;
    bool wall = false, drop = false;
    for (; s < .62f; s += .04f) {
      const vec3 q = h.p - h.n * s;
      if ((wall = filled(q + vec3{0, .30f, 0}) || filled(q + vec3{0, .75f, 0}) || filled(q + vec3{0, 1.3f, 0}))) break;
      if ((drop = floorAt(q, h.p.y + .12f) < h.p.y - .30f)) break;
    }
    l = Ledge();
    l.n = h.n;
    l.edge = h.p;
    l.h = h.p.y - hero.p.y;
    if (!wall && !drop) {
      l.land = h.p - h.n * .42f;
      l.land.y = floorAt(l.land, h.p.y + .15f);
      if (roomAt(l.land) && passable(h.p + h.n * .06f, l.land, h.p.y)) return UP_ROOM;
    }
    // a railing, on the edge itself or behind a strip of floor
    const vec3 r = h.p - h.n * (s + (wall ? .01f : 0));
    const float rail = wall ? floorAt(r, h.p.y + 1.4f) : h.p.y;
    if ((wall && rail > h.p.y + .3f && rail < h.p.y + 1.35f) || (drop && s < .4f))
      for (float t : {.42f, .60f}) for (float o : {0.f, .3f, -.3f, .6f, -.6f, .9f, -.9f}) {
        const float at = spot(h, h.p) + o;
        if (o != 0 && (at < .2f || at > h.L - .2f)) continue;
        vec3 q = r - h.n * t + h.e * o;
        q.y = floorAt(q, rail + .05f);
        if (q.y > rail - 1.6f && roomAt(q) && passable(h.p + h.n * .06f, q, rail)) {
          l.land = q;
          l.over = true;
          l.edge = {r.x, rail, r.z};
          l.h = rail - hero.p.y;
          return UP_OVER;
        }
      }
    if (s < (drop ? .05f : .09f)) return UP_NONE;
    l.land = h.p - h.n * std::max(.02f, std::min(s * .5f, s - .17f));
    l.land.y = h.p.y;
    for (float y : {.5f, 1.05f, 1.6f})
      if (filled(l.land + vec3{0, y, 0})) return UP_NONE;
    return UP_NARROW;
  }
  bool pullUp() {
    Ledge l;
    const Above a = above(hd, l);
    if (a == UP_NONE) return false;
    startClimb(l);
    if (l.over && act == A_VAULT) act = A_FENCE;
    perching = a == UP_NARROW;
    return true;
  }
  void stopOnWall() {
    ground = false;
    plat = -1;
    vy = 0;
    hv = hero.v = {0, 0, 0};
    airT = 0;
    airTop = hero.p.y;
    aiming = false;
    aimW = 0;
    wallT = 0;
  }
  void hang(const Hold &h) {
    hd = h;
    hero.p = hangAt(h);
    stopOnWall();
    hero.yaw = atan2f(-h.n.z, -h.n.x);
    go(A_HANG, 0, .12f);
    snd.play(SX_CATCH, .35f, 0, .8f);
    shake = std::max(shake, .06f);
  }
  void perch() {
    perching = false;
    stopOnWall();
    go(A_PERCH, 0, .14f);
  }
  void letGo(vec3 v, float up) {
    stopOnWall();
    hv = v;
    vy = up;
    noGrab = up > 0 ? .22f : .45f;
    go(A_AIR, 0, .14f);
  }
  bool clearWay(vec3 a, vec3 b, float H) const {  // may a body fly from a to b?
    const int n = std::max(2, int(ceilf(len(b - a) / .07f)));  // closer together than any wall is thick
    for (int i = 1; i < n; i++) {
      const float u = float(i) / n;
      vec3 q = lerp(a, b, u);
      q.y += H * 4 * u * (1 - u);
      if (filled(q + vec3{0, .65f, 0}) || filled(q + vec3{0, 1.05f, 0}) || filled(q + vec3{0, 1.45f, 0})) return false;
    }
    return true;
  }
  static float arc(float d, float dy) { return clampf(.10f + d * .07f - dy * .05f, .06f, .55f); }
  // Leaps to the hold that lies best in the direction aim, near < distance < far. inside: he may stand behind the edge, as on a balcony below another one.
  bool leap(vec3 aim, float nearest, float farthest, float cone_, bool inside = false) {
    const bool hung = act == A_HANG;
    const vec3 eye = hero.p + vec3{0, hung ? REACH : 1.5f, 0};
    const float lift = hung ? 2.45f : 3.62f;  // how high above his hands, or feet, he can reach
    aim = norm(aim);
    farthest *= .5f + .5f * gEnv.hold();
    struct Try {
      float s;
      Hold h;
    };
    std::vector<Try> t;
    W.near(hero.p.x, hero.p.z, farthest + .6f, [&](int i, const Solid &s) {
      const float dy = s.yb - (hung ? eye.y : hero.p.y);
      if (dy > lift || dy < -5) return false;
      edgesOf(i, s, [&](Hold q) {
        const float side = dot(hero.p - q.a, q.n);
        if (side < (inside ? -1.3f : -.05f)) return;
        const float c = spot(q, eye), w = farthest;
        for (float o = -w; o <= w; o += .35f) {
          if (c + o < 0 || c + o > q.L) {
            if (o != -w && fabsf(o) > .2f && !(c + o < 0 && c + o > -.35f) && !(c + o > q.L && c + o < q.L + .35f)) continue;
          }
          q.p = along(q, c + o);
          const vec3 d = q.p - eye;
          const float l = len(d), k = dot(d, aim) / std::max(l, .01f);
          if (l < nearest || k < cone_ || len(flat(d)) > farthest - .55f * std::max(0.f, dy)) continue;
          t.push_back({k * 1.3f - l * .025f, q});
        }
      });
      return false;
    });
    std::sort(t.begin(), t.end(), [](const Try &a, const Try &b) { return a.s > b.s; });
    int left = 60;
    bool have = false;
    float first = 0, bestH = 0;
    Hold best;
    vec3 bestTo;
    for (auto &c : t) {
      if (!left-- || (have && c.s < first - .16f)) break;
      if (!gripAt(c.h.p, c.h.n)) continue;
      const vec3 to = hangAt(c.h);
      const float D = len(to - hero.p);
      float H = arc(D, to.y - hero.p.y);
      if (D < .2f) continue;
      if (D > .9f) {  // higher over a railing of his own
        int k = 0;
        while (k < 3 && !clearWay(hero.p, to, H)) k++, H += .4f;
        if (k == 3) continue;
      } else if (!clearWay(hero.p, to, H))
        continue;
      Ledge l;
      const Above up = farthest < LEAP ? UP_ROOM : above(c.h, l);  // on a long leap a balcony or a roof is worth more than a bare sill next to it
      if (have && up != UP_ROOM && up != UP_OVER) continue;
      if (!have) first = c.s;
      have = true;
      best = c.h;
      bestTo = to;
      bestH = H;
      if (up == UP_ROOM || up == UP_OVER) break;
    }
    if (have) flyTo(best, bestTo, bestH);
    return have;
  }
  // Straight up, else out from under a balcony or a cornice to its edge.
  bool leapUp() { return leap({0, 1, 0}, .4f, 2.6f, .86f) || leap(hd.n + vec3{0, .75f, 0}, .5f, 2.6f, .70f, true); }
  void flyTo(const Hold &h, vec3 to, float H) {
    leapTo = h;
    leap0 = hero.p;
    leap1 = to;
    leapH = H;
    toStand = false;
    const float D = len(to - hero.p);
    // a strip below his feet is landed on, not caught
    if (h.p.y < hero.p.y + .25f) {
      const Hold was = hd;
      Ledge l;
      hd = h;
      const Above a = above(h, l);
      hd = was;
      if (a == UP_ROOM || a == UP_NARROW) {
        toStand = true;
        leap1 = l.land;
        perching = a == UP_NARROW;
      }
    }
    stopOnWall();
    go(A_LEAP, .20f + .085f * D, .08f);
    snd.play(SX_PUSH, .3f, 0, 1.3f);
  }
  // From a floor high above the street, a roof or a balcony: to the hold he looks at. False when there is none and an ordinary jump will do.
  bool leapFromFloor(vec3 w, float wl) {
    const vec3 f = wl > .1f ? norm(flat(w)) : norm(flat(hero.look));
    bool high = false;
    for (float s : {.8f, 1.4f, 2.f}) {
      const vec3 q = hero.p + f * s;
      high |= floorAt(q, hero.p.y + .3f) < hero.p.y - 2.2f;
    }
    if (!high) return false;
    vec3 aim = f + vec3{0, wl > .1f && dot(f, norm(flat(hero.look))) < .8f ? .12f : hero.look.y + .10f, 0};
    return leap(aim, 1.1f, LEAP, .80f, true);
  }
  // Wet or icy stone: now and then a hand slides off, and he needs a moment to find the hold again.
  float slipT = 0;
  bool slipping(const Input &in, float dt) {
    if (slipT > 0) {
      slipT -= dt;
      hero.v = {0, 0, 0};
      return !in.hit[K_MANUAL];
    }
    const float ice = 1 - gEnv.hold();
    if (ice < .1f || len(wish(in)) < .1f || !r.chance(ice * .40f * dt)) return false;
    slipT = r.r(.45f, .8f);
    snd.play(SX_CATCH, .5f, 0, .6f);
    gDash.hint(gEnv.white > .4f ? "The wall is icy!" : "The wall is wet and slippery!", 1.5f);
    return true;
  }
  void onTheWall(const Input &in, float dt) {
    if (act == A_BRACE) {
      bracing(in, dt);
      return;
    }
    if (act == A_ROPE) {
      roping(in, dt);
      return;
    }
    if (act != A_LEAP && ropeNear(in)) return;
    if (act != A_LEAP && slipping(in, dt)) return;
    noGrab -= dt;
    actT += dt;
    wallT += dt;
    const vec3 p0 = hero.p;
    if (act == A_LEAP) {
      const float u = std::min(1.f, actT / actD);
      vec3 q = lerp(leap0, leap1, smooth(0, 1, u) * .35f + u * .65f);
      q.y += leapH * 4 * u * (1 - u);
      hero.v = (q - p0) / dt;
      hero.p = q;
      hero.yaw = lerpAng(hero.yaw, atan2f(-leapTo.n.z, -leapTo.n.x), 1 - expf(-9 * dt));
      if (u < 1) return;
      if (!toStand) {
        hang(leapTo);
        return;
      }
      hd = leapTo;
      snd.play(SX_LAND, .3f);
      if (perching)
        perch();
      else {
        stopOnWall();
        ground = true;
        go(A_MOVE, 0, .12f);
      }
      return;
    }
    const vec3 w = wish(in), n = hd.n, t{n.z, 0, -n.x};  // t: to his right when he faces the wall
    const float a = dot(w, t), b = -dot(w, n), wl = len(w);
    const bool space = in.hit[K_OLLIE], hung = act == A_HANG;
    if (in.hit[K_MANUAL]) {
      letGo(n * .4f, 0);
      return;
    }
    if (const Solid &s = W.sol[hd.sol]; fabsf(s.yb - hd.p.y) > .02f) {  // a door shut or a tile unloaded under his hands
      letGo({0, 0, 0}, 0);
      return;
    }
    if (space) {
      // The keys point along the wall, up it or away from it; without them the leap goes where he looks.
      const bool out = dot(hero.look, n) > .25f;
      vec3 aim = wl < .1f ? (out ? hero.look + vec3{0, .1f, 0} : vec3{0, 1, 0}) : t * a + vec3{0, std::max(b, 0.f) + .06f, 0} + n * std::max(-b, 0.f);
      if (wl > .1f && b < -.3f) aim.y += clampf(hero.look.y, -.6f, .6f);
      if (b > .5f && fabsf(a) < .4f && leapUp()) return;
      if (leap(aim, .45f, LEAP, wl < .1f && !out ? .80f : .74f)) return;
      if (b < -.3f || (out && wl < .1f)) {
        letGo((wl > .1f ? norm(flat(w)) : norm(flat(hero.look))) * 4.2f, 4.2f);
        return;
      }
      if (hung ? pullUp() : false) return;
      if (!hung) {
        letGo(t * (a * 3), 4.3f);
        return;
      }
    }
    if (fabsf(a) > .35f && fabsf(a) >= fabsf(b)) {  // hand over hand, or step by step
      const float side = sgn(a), v = (hung ? 1.25f : 1.05f) * body.walls(), dir = dot(hd.e, t) * side;
      Hold q = hd;
      const float at0 = spot(hd, hd.p), at1 = at0 + sgn(dir) * v * dt;
      q.p = along(q, at1);
      if (len(q.p - hd.p) > v * dt * .5f && gripAt(q.p, q.n)) {
        hd = q;
        beat += v * dt * 5;
      } else if (wallT > .18f) {
        if (leap(t * side, .22f, .95f, .55f)) return;  // the next sill, or round the corner
        wallT = 0;
      }
    } else if (b > .5f && wallT > (hung ? .20f : .26f)) {
      if (hung && pullUp()) return;
      if (!hung) {  // over a railing or through to a deeper floor, else on to the next hold
        Ledge l;
        hero.p = standing_();
        if (above(hd, l) == UP_OVER) {
          startClimb(l);
          if (act == A_VAULT) act = A_FENCE;
          return;
        }
      }
      if (leapUp()) return;
      wallT = 0;
    } else if (b < -.5f && wallT > .24f) {
      if (!hung) {
        const vec3 q = hangAt(hd);
        if (q.y > hd.p.y - REACH + .02f) {
          letGo(n * 1.2f, 0);
          return;
        }  // the ground is right below
        hang(hd);
        return;
      }
      if (floorAt(hero.p, hero.p.y + .3f) > hero.p.y - 1.6f) {
        letGo(n * .3f, 0);
        return;
      }
      if (leap({0, -1, 0}, 1.0f, 4.f, .88f)) return;
      wallT = 0;
    }
    if (hung) {
      hero.p = hangAt(hd);
      hero.yaw = lerpAng(hero.yaw, atan2f(-n.z, -n.x), 1 - expf(-14 * dt));
    } else {
      hero.p = standing_();
      const bool out = dot(norm(flat(hero.look)), n) > .1f;
      hero.yaw = lerpAng(hero.yaw, out ? atan2f(n.z, n.x) : atan2f(-n.z, -n.x), 1 - expf(-8 * dt));
    }
    hero.v = (hero.p - p0) / dt;
    hv = flat(hero.v);
    phase += len(hv) * dt * TAU / strideOf(std::max(len(hv), .5f));
    hero.stamina = std::min(1.f, hero.stamina + dt / 14);
    if (wallT > .5f && wallT < 6)
      gDash.hint(hung ? "W pull up   A D along   S down   SPACE + direction leap   SHIFT let go" : "W up   A D along   S hang   SPACE + direction leap   SHIFT let go", .2f);
  }
  vec3 standing_() const {  // feet on the narrow strip he stands on
    float s = .04f;
    for (; s < .6f; s += .04f) {
      const vec3 q = hd.p - hd.n * s;
      if (filled(q + vec3{0, .3f, 0}) || filled(q + vec3{0, .75f, 0}) || floorAt(q, hd.p.y + .12f) < hd.p.y - .3f) break;
    }
    vec3 q = hd.p - hd.n * std::max(.02f, std::min(s * .5f, s - .17f));
    q.y = hd.p.y;
    return q;
  }
  BodyIn wallPose(vec3 b) {
    const vec3 F = yawDir(hero.yaw), U{0, 1, 0}, rt = cross(F, U);
    PoseKey k = keyAt(CL_CLIMB, .2f);
    const float swing = act == A_LEAP ? sinf(std::min(1.f, actT / actD) * PI) : 0, s = sinf(beat);
    k.v[KP_LX] = .20f - .30f * swing;
    k.v[KP_RX] = .20f - .10f * swing;
    k.v[KP_LY] = .22f + .07f * s + .16f * swing;
    k.v[KP_RY] = .17f - .07f * s + .30f * swing;
    BodyIn o = poseBody(b, hero.yaw, k, look);
    const Hold &h = act == A_LEAP ? leapTo : hd;
    const float w = act == A_LEAP ? smooth(.35f, .8f, actT / actD) * (toStand ? 0.f : 1.f) : 1.f;
    for (int q = 0; q < 2; q++) {
      const float e = q ? 1.f : -1.f;
      reachTo(o, q, h.p + rt * (e * (.20f + .05f * s * e)) + F * .03f + U * .03f, F * -.4f + rt * (e * .6f) - U * .4f, w, F * .02f - U * .07f);
    }
    return o;
  }
