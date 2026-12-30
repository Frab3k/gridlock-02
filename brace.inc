  // ---- between two pillars. Included inside struct Player ----
  // Some smooth fronts have pillars in pairs. Nothing on them can be held, but he can stand between two of them with his hands and feet pressed outwards, as in
  // a chimney, and work his way up to the roof.
  Shaft shaft;
  static bool shaftAt(vec3 p, Shaft &o) {
    float best = 1.25f;
    for (Tile *t : W.houseTile) {
      if (t->state != Tile::LIVE || t->shafts.empty() || t->dist(p) > 3) continue;
      for (auto &s : t->shafts) {
        const vec3 d = p - s.p;
        const float out = dot(d, s.n), side = fabsf(dot(d, vec3{s.n.z, 0, -s.n.x}));
        if (side > .60f || out < -.1f || out > best || p.y < s.y0 - 1 || p.y > s.y1 - 1.3f) continue;
        best = out;
        o = s;
      }
    }
    return best < 1.2f;
  }
  void brace(const Shaft &s) {
    shaft = s;
    stopOnWall();
    shift({s.p.x + s.n.x * .33f, hero.p.y, s.p.z + s.n.z * .33f});
    hero.yaw = atan2f(-s.n.z, -s.n.x);
    beat = 0;
    go(A_BRACE, 0, .2f);
    snd.play(SX_CATCH, .35f, 0, .8f);
  }
  void bracing(const Input &in, float dt) {
    noGrab -= dt;
    wallT += dt;
    const vec3 n = shaft.n;
    if (in.hit[K_MANUAL] || in.hit[K_X]) {
      letGo(n * 1.4f, 0);
      noGrab = .8f;
      return;
    }
    if (in.hit[K_OLLIE] && wallT > .15f) {
      letGo(n * 4.2f, 4.2f);
      noGrab = .6f;
      return;
    }
    float go_ = in.down[K_UP] ? (in.down[K_SPRINT] ? 1.75f : 1.15f) : in.down[K_DOWN] || in.down[K_BACK] ? -2.1f : 0;
    const float was = beat;
    go_ *= body.walls();
    beat += go_ * dt * 3.4f;
    if (go_ && floorf(beat / PI) != floorf(was / PI)) snd.play(SX_CURB, .16f, 0, 1.3f);
    vec3 q{shaft.p.x + n.x * .33f, hero.p.y + go_ * (.75f + .25f * fabsf(cosf(beat))) * dt, shaft.p.z + n.z * .33f};
    hero.v = (q - hero.p) / dt;
    hero.p = q;
    hero.yaw = lerpAng(hero.yaw, atan2f(-n.z, -n.x), 1 - expf(-12 * dt));
    airTop = q.y;
    const float ground_ = landY(q.x, q.z, q.y + .4f);
    if (go_ < 0 && q.y < ground_ + .04f) {
      hero.p.y = ground_;
      stopOnWall();
      ground = true;
      go(A_MOVE, 0, .15f);
      return;
    }
    if (go_ > 0 && q.y > shaft.y1 - 1.45f) {
      Ledge l;
      l.n = n;
      l.edge = {shaft.p.x, shaft.y1, shaft.p.z};
      for (float d : {.5f, .7f, .95f}) {
        l.land = l.edge - n * d;
        l.land.y = floorAt(l.land, shaft.y1 + .3f);
        if (roomAt(l.land) && l.land.y > shaft.y1 - .5f) {
          l.h = shaft.y1 - hero.p.y;
          startClimb(l);
          return;
        }
      }
      hero.p.y = std::min(hero.p.y, shaft.y1 - 1.45f);
    }
    if (wallT > .4f && wallT < 8) gDash.hint("W up   CTRL faster   S down   SPACE jump off   SHIFT let go", .2f);
  }
  BodyIn bracePose(vec3 b) {
    const vec3 F = yawDir(hero.yaw), U{0, 1, 0}, rt = cross(F, U);
    PoseKey k = keyAt(CL_CLIMB, .2f);
    const float s = sinf(beat);
    k.v[KP_X] = -.10f;
    k.v[KP_Y] = .80f + .04f * fabsf(s);
    k.v[KP_TILT] = .06f;
    k.v[KP_BEND] = .10f;
    k.v[KP_SIDE] = .04f * s;
    k.v[KP_LX] = k.v[KP_RX] = .02f;
    k.v[KP_LZ] = k.v[KP_RZ] = .43f;
    k.v[KP_LP] = k.v[KP_RP] = .25f;
    k.v[KP_LY] = .10f + .16f * std::max(0.f, s);
    k.v[KP_RY] = .10f + .16f * std::max(0.f, -s);
    BodyIn o = poseBody(b, hero.yaw, k, look);
    for (int q = 0; q < 2; q++) {
      const float e = q ? 1.f : -1.f, h = 1.30f + .15f * std::max(0.f, -s * e);
      reachTo(o, q, b + rt * (e * .47f) + U * h + F * .10f, rt * (e * .5f) - U * .8f - F * .3f, 1, rt * (e * .075f));
    }
    return o;
  }
