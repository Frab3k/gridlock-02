  // ---- on a rope. Included inside struct Player ----
  int ropeAt = -1;
  float ropeU = 0, ropeT = 0;
  bool onRope() const { return act == A_ROPE; }
  static vec3 ropeFeet(const Rope &r, float u) {  // where his feet are: on a rope across, or below his hands on a steep one
    const vec3 p = r.at(u);
    if (!r.steep()) return p + vec3{0, .02f, 0};
    vec3 n = r.loose ? r.na : flat(r.at(std::min(1.f, u + .02f)) - r.at(std::max(0.f, u - .02f)));
    n = len(n) > .001f ? norm(n) : r.na;
    if (!r.loose) return p - vec3{0, 1.62f, 0};
    return p + n * .27f - vec3{0, 1.62f, 0};
  }
  void mountRope(int i, float u) {
    ropeAt = i;
    ropeU = u;
    const Rope &r = ropes.all[i];
    if (r.steep()) {  // the hands go where they are now
      const float y = hero.p.y + 1.62f, top = std::max(r.a.y, r.b.y), low = std::min(r.a.y, r.b.y), h = sat((y - low) / std::max(.1f, top - low));
      ropeU = r.a.y > r.b.y ? 1 - h : h;
    }
    stopOnWall();
    shift(ropeFeet(r, ropeU));
    beat = 0;
    ropeT = 0;
    go(A_ROPE, 0, .22f);
    snd.play(SX_CATCH, .35f, 0, .9f);
  }
  // Off at one end. Returns whether there was somewhere to go.
  bool offRope(const Rope &r, bool atA) {
    const vec3 e = atA ? r.a : r.b;
    vec3 d = flat(atA ? r.a - r.b : r.b - r.a);
    if (r.loose || len(d) < .1f) d = r.na * -1.f;
    d = norm(d);
    if (r.loose && !r.edge) return false;
    for (float s : {.45f, .7f, 1.f, 1.4f}) {
      vec3 q = e + d * s;
      const float g = floorAt(q, e.y + .7f);
      if (g < e.y - 1.7f) continue;
      q.y = g;
      if (!roomAt(q)) continue;
      if (!r.steep() && !r.post0 && !r.mine) {  // not through the glass of a shut window
        const vec3 from = e - d * .4f + vec3{0, .8f, 0};
        if (W.ray(from, d, s + .5f, true) < s + .4f) break;
      }
      if (r.steep()) {
        Ledge l;
        l.n = d * -1.f;
        l.edge = {e.x + d.x * .06f, g, e.z + d.z * .06f};
        l.land = q;
        l.h = g - hero.p.y;
        if (l.h > .3f) {
          startClimb(l);
          return true;
        }
      }
      stopOnWall();
      shift(q);
      ground = true;
      go(A_MOVE, 0, .16f);
      return true;
    }
    hero.p = e - d * .38f - vec3{0, 2.03f, 0};  // a window: he hangs from the sill
    Hold h;
    if (catchHold(d, h)) {
      hang(h);
      return true;
    }
    hero.p = ropeFeet(r, ropeU);
    return false;
  }
  void roping(const Input &in, float dt) {
    noGrab -= dt;
    wallT += dt;
    ropeT += dt;
    if (ropeAt < 0 || ropeAt >= int(ropes.all.size())) {
      letGo({0, 0, 0}, 0);
      return;
    }
    const Rope &r = ropes.all[ropeAt];
    const bool steep = r.steep();
    const vec3 along_ = norm(r.b - r.a);
    if (in.hit[K_MANUAL] || (in.hit[K_ACT] && ropeT > .3f)) {
      letGo(steep ? r.na * .5f : vec3{0, 0, 0}, 0);
      noGrab = .6f;
      return;
    }
    if (in.hit[K_OLLIE] && ropeT > .2f) {
      const vec3 f = norm(flat(hero.look));
      letGo((steep && dot(f, r.na) < 0 ? r.na : f) * 3.6f, 3.9f);
      noGrab = .5f;
      return;
    }
    const float fwd = (float)in.down[K_UP] - (float)(in.down[K_DOWN] || in.down[K_BACK]);
    float dir;  // which way u grows
    if (steep)
      dir = r.a.y > r.b.y ? -1.f : 1.f;
    else
      dir = dot(flat(hero.look), flat(along_)) >= 0 ? 1.f : -1.f;
    const float v = fwd * (steep ? (fwd > 0 ? 1.25f : 2.4f) : in.down[K_SPRINT] ? 2.5f : 1.5f) * lerp(body.climb(), body.walls(), .5f);
    const vec3 p0 = hero.p;
    const float was = beat;
    beat += fabsf(v) * dt * (steep ? 4.2f : 5.5f) * (fwd < 0 ? -1.f : 1.f);
    if (v != 0 && floorf(beat / PI) != floorf(was / PI)) snd.play(SX_CURB, .10f, 0, 1.6f);
    const float L = r.L(), next = ropeU + v * dir * dt / L;
    ropeU = sat(next);
    const float hands = steep ? .25f / L : .30f / L;
    if (v != 0) {
      const bool toA = v * dir < 0;
      if (toA ? next < hands : next > 1 - hands) {
        ropeU = toA ? std::min(hands, .5f) : std::max(1 - hands, .5f);
        if (!(r.loose && !toA) && offRope(r, toA)) return;
        if (steep && r.loose && toA) gDash.hint("The hook holds in the wall. SPACE jump off   SHIFT let go", .3f);
      }
    }
    hero.p = ropeFeet(r, ropeU);
    if (steep) {
      const float g = floorAt(hero.p, hero.p.y + .5f);
      if (g > hero.p.y - .02f && fwd < 0) {
        hero.p.y = g;
        stopOnWall();
        ground = true;
        go(A_MOVE, 0, .15f);
        return;
      }
      hero.p.y = std::max(hero.p.y, g);
    } else
      hero.p.y += .012f * sinf(ropeT * 2.3f);
    hero.v = (hero.p - p0) / dt;
    hv = flat(hero.v);
    airTop = hero.p.y;
    const vec3 face = steep ? (r.loose ? r.na * -1.f : norm(flat(r.a.y > r.b.y ? r.a - r.b : r.b - r.a))) : flat(along_) * dir;
    hero.yaw = lerpAng(hero.yaw, atan2f(face.z, face.x), 1 - expf(-9 * dt));
    if (ropeT > .4f && ropeT < 9)
      gDash.hint(steep ? "W up   S down   SPACE jump off   SHIFT let go" : "W walk where you look   CTRL faster   SPACE jump   SHIFT let go", .2f);
  }
  BodyIn ropePose(vec3 b) {
    const vec3 F = yawDir(hero.yaw), U{0, 1, 0}, rt = cross(F, U);
    const Rope &r = ropes.all[std::max(0, std::min(ropeAt, int(ropes.all.size()) - 1))];
    PoseKey k = keyAt(CL_CLIMB, .2f);
    const float s = sinf(beat), sway = .05f * sinf(ropeT * 1.9f) + .03f * sinf(ropeT * 3.1f);
    if (r.steep()) {
      k.v[KP_X] = -.10f;
      k.v[KP_Y] = .86f;
      k.v[KP_LX] = .22f, k.v[KP_RX] = .22f;
      k.v[KP_LZ] = k.v[KP_RZ] = .05f;
      k.v[KP_LY] = .16f + .14f * s;
      k.v[KP_RY] = .16f - .14f * s;
    } else {
      k.v[KP_X] = 0;
      k.v[KP_Y] = .90f;
      k.v[KP_TILT] = .04f;
      k.v[KP_BEND] = .06f;
      k.v[KP_SIDE] = sway;
      k.v[KP_LX] = .27f * s;
      k.v[KP_RX] = -.27f * s;
      k.v[KP_LZ] = k.v[KP_RZ] = .012f;
      k.v[KP_LY] = .07f * std::max(0.f, cosf(beat));
      k.v[KP_RY] = .07f * std::max(0.f, -cosf(beat));
      k.v[KP_LP] = k.v[KP_RP] = 0;
    }
    BodyIn o = poseBody(b, hero.yaw, k, look);
    for (int q = 0; q < 2; q++) {
      const float e = q ? 1.f : -1.f;
      if (r.steep())
        reachTo(o, q, b + F * .26f + U * (1.68f + .17f * s * e) + rt * (e * .03f), rt * (e * .7f) - U * .5f, 1, rt * (-e * .10f));
      else
        reachTo(o, q, b + rt * (e * .66f) + U * (1.33f + (sway * 2.2f + .04f * s) * e) + F * .05f, U * -.6f - F * .4f, 1);
    }
    return o;
  }
  // ---- the hook ----
  static vec3 outOf(vec3 o, vec3 d, float t) {  // the way out of the wall that a ray has met
    const vec3 rt = norm(cross(d, vec3{0, 1, 0})), up = cross(rt, d), p = o + d * t;
    const vec3 a = o + rt * .12f, b = o + up * .12f;
    const vec3 q = a + d * W.ray(a, d, t + 2, true), w = b + d * W.ray(b, d, t + 2, true);
    vec3 n = cross(q - p, w - p);
    n = len(n) > 1e-6f ? norm(n) : d * -1.f;
    if (dot(n, d) > 0) n = n * -1.f;
    return n;
  }
  void throwHook() {
    const vec3 f = norm(hero.look), o = camEye + f * std::max(.2f, dot(hero.p + vec3{0, 1.5f, 0} - camEye, f));
    const float t = W.ray(o, f, Ropes::REACH + 6, true);
    const vec3 hand = hero.p + vec3{0, 1.4f, 0};
    vec3 p = o + f * t;
    if (t > Ropes::REACH + 5 || len(p - hand) > Ropes::REACH) {
      snd.play(SX_SWING, .4f, 0, .8f);
      gDash.hint(fmt("Too far: the hook reaches %d m", (int)Ropes::REACH), 2.5f);
      return;
    }
    vec3 n = outOf(o, f, t);
    if (len(p - hand) < 2 || (fabsf(n.y) > .6f && n.y > 0 && p.y < hero.p.y + 1)) {
      gDash.hint("Aim at a wall or at the edge of a roof", 2.5f);
      return;
    }
    n = flat(n);
    n = len(n) > .2f ? norm(n) : norm(flat(hand - p));
    Rope r;
    r.mine = true;
    r.na = n;
    r.a = p + n * .03f;
    for (float y = .05f; y < 4.2f; y += .15f) {  // right below the edge of a roof it catches the edge
      const vec3 q = p - n * .30f + vec3{0, y, 0};
      if (filled(q) || filled(q + vec3{0, .4f, 0})) continue;
      const float g = floorAt(q - n * .25f, q.y + .3f);
      if (fabsf(g - q.y) > .5f || !roomAt({q.x - n.x * .4f, g, q.z - n.z * .4f})) continue;
      if (W.ray(vec3{p.x, g + .5f, p.z} + n * .3f, n * -1.f, 1.2f, true) < 1.1f) continue;  // the floor of a room, not a roof
      r.edge = true;
      r.a = {p.x + n.x * .06f, g + .03f, p.z + n.z * .06f};
      break;
    }
    r.b = hand;
    r.born = gTime;
    if (ropes.held >= 0) ropes.letHang(ropes.held);
    int own = 0;
    for (auto &q : ropes.all) own += q.mine;
    if (own >= 6)
      for (size_t i = 0; i < ropes.all.size(); i++)
        if (ropes.all[i].mine && int(i) != ropeAt) {
          ropes.all.erase(ropes.all.begin() + i);
          if (ropeAt > int(i)) ropeAt--;
          break;
        }
    ropes.all.push_back(r);
    ropes.held = int(ropes.all.size()) - 1;
    snd.play(SX_SWING, .5f);
    snd.play(SX_CATCH, .6f, 0, 1.5f);
    gDash.hint("The hook holds. RMB by an aerial or a post: tie the line   RMB elsewhere: let it hang", 6);
  }
  void tieHook() {
    Rope &r = ropes.all[ropes.held];
    float best = 2.6f;
    vec3 to;
    bool have = false;
    W.near(hero.p.x, hero.p.z, 2.6f, [&](int, const Solid &s) {
      const float rad = s.t == SOL_CYL ? s.hx : std::max(s.hx, s.hz), d = len(vec2{s.cx - hero.p.x, s.cz - hero.p.z}) - rad;
      if (rad > .30f || s.t == SOL_POLY || s.y0 > hero.p.y + .9f || s.yb < hero.p.y + .8f || d > best) return false;
      best = d;
      have = true;
      to = {s.cx, std::min(s.yb - .06f, hero.p.y + 1.15f), s.cz};
      return false;
    });
    for (auto &q : ropes.all)  // or to the post of another rope
      for (int e = 0; e < 2; e++)
        if (e ? q.post1 : q.post0) {
          const vec3 p = e ? q.b : q.a;
          if (const float d = len(p - hero.p - vec3{0, 1, 0}); d < best) best = d, have = true, to = p;
        }
    if (!have) {
      ropes.letHang(ropes.held);
      snd.play(SX_CATCH, .3f, 0, .7f);
      gDash.hint("One end holds, the other hangs free. [E] beside it: climb", 4);
      return;
    }
    const vec3 d = r.a - to;
    const float L = len(d);
    if (L > Ropes::LINE || W.ray(to + norm(d) * .5f, norm(d), L - 1.f) < L - 1.05f) {
      gDash.hint(L > Ropes::LINE ? "The line is too short" : "There is something in the way of the line", 3);
      return;
    }
    r.b = to;
    r.sag = .012f * L;
    ropes.held = -1;
    snd.play(SX_CATCH, .5f, 0, 1.2f);
    gDash.hint("The line is tight. [E] Get on it", 4);
  }
  void hook() {
    if (ropes.held >= 0)
      tieHook();
    else
      throwHook();
  }
  // Every tick on foot: the end in his hand, and whether there is a rope to get on. Returns true when he got on one.
  bool ropeNear(const Input &in) {
    ropes.plan();
    if (ropes.held >= 0) {
      Rope &r = ropes.all[ropes.held];
      r.b = hero.p + vec3{0, 1.2f, 0};
      if (len(r.b - r.a) > Ropes::LINE) {
        ropes.letHang(ropes.held);
        gDash.hint("The line was too short and slipped out of your hand", 3);
      }
    }
    if (hero.mode != PM_FOOT || act == A_ROPE || act == A_CLIMB || act == A_VAULT || act == A_FENCE || act == A_LADDER || (noGrab > 0 && !in.hit[K_ACT])) return false;
    float u = 0;
    const int i = ropes.near(hero.p, u);
    if (i < 0) return false;
    if (act != A_AIR) gDash.hint(ropes.all[i].steep() ? "[E] Climb the rope" : "[E] Get on the rope", .2f);
    if (!in.hit[K_ACT]) return false;
    mountRope(i, u);
    return true;
  }
