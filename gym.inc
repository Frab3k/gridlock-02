// The gyms: what stands in them and the training. Included after shopping.inc.
struct Gym {
  static constexpr float LONG = 14;  // seconds of one session
  static constexpr long PRICE = 5;
  int kind = -1;  // what he is doing: 0 treadmill, 1 barbell
  float t = 0, rep = 0;
  vec3 at;
  float yaw = 0;
  bool on() const { return kind >= 0; }
  void stop() { kind = player.trains_ = -1; }
  // Before the player moves. Takes the keys while he trains.
  Input before(const Input &k, float dt) {
    Input o = k;
    if (hero.mode != PM_FOOT || hero.dead || hero.busted) {
      stop();
      return o;
    }
    if (on()) {
      t += dt;
      rep += dt;
      player.trains_ = kind;
      player.trainUp = up();
      hero.p = at;
      hero.yaw = yaw;
      hero.v = player.hv = {0, 0, 0};
      hero.stamina = std::max(.25f, 1 - .6f * t / LONG);
      gEnv.hour = fmodf(gEnv.hour + .5f * dt / LONG, 24.f);  // half an hour of the day
      gDash.hint(fmt(kind ? "Lifting  %d%%   [E] stop" : "Running  %d%%   [E] stop", (int)(100 * t / LONG)), .2f);
      if (t >= LONG) {
        int &n = kind ? fitness.lifts : fitness.runs;
        n++;
        gDash.say(kind ? "STRENGTH TRAINING" : "SPEED TRAINING", n > Fitness::MOST ? "Enough for one day" : "You will feel it tomorrow", 0x7af08a, 2.6f);
        snd.play(SX_CASH, .3f, 0, 1.4f);
        stop();
      } else if (k.hit[K_ACT] || k.hit[K_ENTER] || k.hit[K_OLLIE])
        stop();
      if (!on()) player.toFoot(at - yawDir(yaw) * .1f, yaw);
      Input none;
      none.mx = k.mx;
      none.my = k.my;
      return none;
    }
    if (!shopping.in || shopping.in->type != SH_GYM) return o;
    const ShopPlace &s = *shopping.in;
    for (auto &q : s.station) {
      if (len(flat(q.p - hero.p)) > 1.15f) continue;
      gDash.hint(fmt(q.kind ? "[E] Lift weights, $%ld: strength" : "[E] Run on the treadmill, $%ld: speed", PRICE), .2f);
      if (k.hit[K_ACT]) {
        o.hit[K_ACT] = false;
        if (hero.cash < PRICE) {
          gDash.hint("Not enough money", 2);
          break;
        }
        hero.cash -= PRICE;
        kind = q.kind;
        t = rep = 0;
        at = q.p;
        yaw = q.yaw;
        hero.weapon = WP_FISTS;
        snd.play(SX_CLICK, .5f);
      }
      break;
    }
    return o;
  }
  float up() const { return .5f - .5f * cosf(rep * TAU / 2.3f); }  // the barbell, 0 at the chest, 1 overhead
  void draw(MB &m, const Snap &s) const {
    if (kind != 1) return;
    const vec3 a = s.sk.j[J_HAL], b = s.sk.j[J_HAR], c = (a + b) * .5f + vec3{0, .02f, 0}, d = norm(b - a);
    m.X = mTrans({0, 0, 0});
    m.st = S(0xb4b8bc, M_METAL, .25f, 0, .8f);
    m.cyl(c - d * .95f, c + d * .95f, .014f, .014f, 12, true);
    for (float e : {-1.f, 1.f}) {
      m.st = S(0x17181a, M_RUBBER, .6f);
      m.cyl(c + d * (e * .70f), c + d * (e * .75f), .215f, .215f, 26, true);
      m.st = S(0xb8282c, M_RUBBER, .5f);
      m.cyl(c + d * (e * .755f), c + d * (e * .795f), .17f, .17f, 24, true);
    }
  }
};
static Gym gym;
