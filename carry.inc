  // ---- a motorbike or a bicycle taken along on foot. Included inside struct Player ----
  int pushes = -1;
  uint32_t pushGen = 0;
  float pushY = 0, pushP = 0;
  bool carrying() const { return pushes >= 0; }
  void putDown() {
    if (pushes < 0) return;
    Vehicle &c = cars.v[pushes];
    if (c.on && c.gen == pushGen) {
      c.v = c.w = {0, 0, 0};
      ignoreCar = pushes;
      ignoreT = .6f;
    }
    pushes = -1;
  }
  int bikeBeside() const {
    int o = -1;
    float best = 1.7f;
    for (auto &c : cars.v) {
      if (!c.on || !twoWheels(c) || c.wrecked || c.driver != DR_NONE || c.mission || len(c.v) > 1 || fabsf(c.p.y - hero.p.y) > .9f) continue;
      const float d = len(flat(c.p - hero.p));
      if (d < best && dot(norm(flat(c.p - hero.p)), norm(flat(hero.look))) > -.2f) best = d, o = c.id;
    }
    return o;
  }
  // Returns whether E has been used up.
  bool carryBike(const Input &in, float dt) {
    if (pushes >= 0) {
      Vehicle &c = cars.v[pushes];
      if (!c.on || c.gen != pushGen || c.driver != DR_NONE || len(c.p - hero.p) > 3) {
        pushes = -1;
        return false;
      }
      const bool put = in.hit[K_ACT] || in.hit[K_ENTER] || act == A_CLIMB || act == A_FENCE || act == A_VAULT || act == A_ROLL || act == A_LADDER || onWall();
      const float yaw = hero.yaw, half = c.s().axF;
      const vec3 f = yawDir(yaw), s{-f.z, 0, f.x};
      vec3 p = hero.p + s * .52f + f * .12f, n;
      W.collide(p, .25f, .5f, 1.f, n);  // it does not go through walls
      const float yf = floorAt(p + f * half, hero.p.y + .5f), yr = floorAt(p - f * half, hero.p.y + .5f);
      const float a = fabsf(yf - hero.p.y) < .7f ? yf : hero.p.y, b = fabsf(yr - hero.p.y) < .7f ? yr : hero.p.y, y = ground ? (a + b) * .5f : hero.p.y;
      pushY = fabsf(pushY - y) > 1 ? y : damp(pushY, y, 16, dt);
      pushP = damp(pushP, ground ? atan2f(a - b, 2 * half) : 0, 12, dt);
      c.mode = VM_PARKED;
      c.p = {p.x, pushY, p.z};
      c.q = qbasis(norm(f * cosf(pushP) + vec3{0, sinf(pushP), 0}), {0, 1, 0});
      c.v = c.w = {0, 0, 0};
      if (gBikes[c.id].gen == c.gen) gBikes[c.id].cam = gBikes[c.id].yaw = yaw;
      if (!put) {
        gDash.hint("[E] Put it down   F ride", .2f);
        return false;
      }
      putDown();
      if (in.hit[K_ENTER]) return false;
      snd.play(SX_THUD, .25f, 0, 1.2f);
      return in.hit[K_ACT];
    }
    if (act != A_MOVE || !ground || W.useDoor(hero.p, hero.look, false)) return false;
    const int i = bikeBeside();
    if (i < 0) return false;
    gDash.hint("[E] Take it along   F ride", .2f);
    if (!in.hit[K_ACT]) return false;
    pushes = i;
    pushGen = cars.v[i].gen;
    pushY = cars.v[i].p.y;
    pushP = 0;
    snd.play(SX_CATCH, .4f, 0, .8f);
    return true;
  }
  void holdBike(BodyIn &o, vec3 b) const {
    const Vehicle &c = cars.v[pushes];
    const auto &g = BIKE[bikeIdx(c.kind)];
    const vec3 F = yawDir(hero.yaw), U{0, 1, 0};
    (void)b;
    reachTo(o, 0, c.at({g.grip.x, g.grip.y + .03f, -g.grip.z}), U * -.9f - F * .3f, 1);
    reachTo(o, 1, c.at({c.s().seat.x, c.s().seat.y + .02f, 0}), U * -.9f - F * .4f, 1);
  }
