// ============================================================================
//  SHOPPING AND THIEVES
//     Right mouse button points at something on a shelf, the left one puts it
//     in the bag, E at the till pays. Whoever walks out without paying sets
//     off the alarm. Now and then somebody else steals: a bag from a passer-by,
//     money from the player, or goods from a shop.
// ============================================================================
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};
SAY(L_CLERK, "Dzien dobry!", "Can I help you?", "The new stock is over there.", "We close at nine.", "Need a bag?", "Cash or card?", "That one is on offer today.")
SAY(L_PAID, "Thank you, come again!", "Have a nice day!", "Do widzenia!", "Here's your receipt.", "Enjoy!")
SAY(L_SHOPTHIEF, "HEY! You didn't pay for that!", "Stop! THIEF!", "Security! SECURITY!", "Come back here with that!", "I'm calling the police!")
SAY(L_ROBBED, "My bag! He took my BAG!", "Stop him! THIEF!", "Hey! That's MINE!", "Somebody stop that man!", "My wallet was in there!")
SAY(L_CAUGHT, "Okay, okay! Take it!", "Ow! All right, you got me!", "It was just lying there!", "I was going to give it back!", "Easy! Here, have it!")
SAY(L_RETURNED, "You got it back! Thank you!", "You're a hero!", "I can't believe it. Thank you!", "There are still decent people!")
#undef SAY

struct Shopping {
  struct Piece {
    uint8_t good, var;
    bool hot;  // carried out without paying
  };
  struct Flying {
    vec3 p;
    float yaw, t;
    uint8_t good, var;
  };
  std::vector<Piece> bag;
  std::vector<Flying> fly;
  ShopPlace *in = nullptr;       // the shop he is in; only valid during the tick that set it
  vec3 inC{0, -999, 0};          // where the shop is that the unpaid things come from
  vec3 homeC{0, -999, 0};        // the shop whose staff is there
  int target = -1, staff[3] = {-1, -1, -1}, staffId[3] = {};
  vec3 goal[3];
  float wait[3] = {}, chime = 0, sayT = 0;
  Rng r{8123};
  int lookBag = -1;
  vec3 lookBagC;

  template <class F>
  static void each(vec3 p, float R, F &&f) {  // f(shop) for the shops of loaded houses within R of p
    for (Tile *t : W.houseTile) {
      if (t->state != Tile::LIVE || t->stores.empty() || t->dist(p) > R) continue;
      for (auto &s : t->stores)
        if (len(flat(s.c - p)) < R + 12 && fabsf(s.c.y - p.y) < 9) f(s);
    }
  }
  static ShopPlace *find(vec3 c) {
    ShopPlace *o = nullptr;
    each(c, 1, [&](ShopPlace &s) {
      if (len(s.c - c) < .05f) o = &s;
    });
    return o;
  }
  long owed() const {
    long s = 0;
    for (auto &b : bag) s += GOODS[b.good].price;
    return s;
  }
  void reset() {
    bag.clear();
    fly.clear();
    in = nullptr;
    target = -1;
    inC = {0, -999, 0};
  }
  // Before the player moves: takes the mouse and E when they are meant for the shop.
  Input before(const Input &k, float dt) {
    Input o = k;
    in = nullptr;
    target = -1;
    if (hero.dead || hero.busted) {
      if (!bag.empty()) reset();
      return o;
    }
    if (hero.mode != PM_FOOT || player.onWall()) return o;
    each(hero.p, 1, [&](ShopPlace &s) {
      if (!in && s.inside(hero.p)) in = &s;
    });
    if (!in) return o;
    ShopPlace &s = *in;
    if (s.type == SH_GYM) return o;  // see gym.inc
    const vec3 chest = hero.p + vec3{0, 1.35f, 0};
    if (k.down[K_AIM]) {  // the piece nearest to the middle of the screen, within reach
      const vec3 eye = player.camEye, d = norm(hero.look);
      float best = 1e9f;
      for (size_t i = 0; i < s.item.size(); i++) {
        const ShopItem &q = s.item[i];
        if (q.gone) continue;
        const Good &g = GOODS[q.good];
        const vec3 c = q.p + vec3{0, g.h.y, 0};
        if (len2(c - chest) > 2.5f * 2.5f) continue;
        const vec3 e = c - eye;
        const float a = dot(e, d), off = len(e - d * a);
        if (a < .2f || off > .16f + std::max(g.h.y, g.h.z)) continue;
        const float score = off + a * .35f;
        if (score < best) best = score, target = int(i);
      }
      if (target >= 0) {
        const ShopItem &q = s.item[target];
        const Good &g = GOODS[q.good];
        gDash.hint(fmt("%s  $%d   left click: into the bag", g.name, g.price), .2f);
        if (k.hit[K_FIRE]) {
          if (bag.size() >= 30)
            gDash.hint("The bag is full. Pay at the till first.", 2);
          else {
            fly.push_back({q.p, q.yaw, 0, q.good, q.var});
            bag.push_back({q.good, q.var, false});
            s.item[target].gone = true;
            s.touch(target);
            inC = s.c;
            snd.play(SX_CATCH, .35f, 0, 1.5f);
            target = -1;
          }
        }
      } else if (k.hit[K_ACT] && !bag.empty() && len(s.c - inC) < .1f)
        back(s);
      else
        gDash.hint(bag.empty() ? "Point at something on a shelf" : fmt("In the bag: %d, $%ld   [E] put the last one back", int(bag.size()), owed()), .2f);
      o.hit[K_FIRE] = o.down[K_FIRE] = o.hit[K_KICK] = o.hit[K_ACT] = false;
      return o;
    }
    const vec3 q = flat(hero.p - s.till);
    if (len(q) < 1.25f) {
      if (bag.empty())
        gDash.hint("The till. Right mouse button points at goods, left click takes them", .2f);
      else {
        gDash.hint(fmt("[E] Pay $%ld for %d thing%s", owed(), int(bag.size()), bag.size() == 1 ? "" : "s"), .2f);
        if (k.hit[K_ACT]) pay(s);
      }
      o.hit[K_ACT] = false;
    } else if (!bag.empty() && len(s.c - inC) < .1f)
      gDash.hint(fmt("In the bag: %d, $%ld. Pay at the till", int(bag.size()), owed()), .2f);
    else if (player.actT > 0 && bag.empty())
      gDash.hint("Hold the right mouse button to look at the goods", .2f);
    return o;
  }
  int tooMany() const {
    Satchel q = satchel;  // tried out on a copy
    int left = 0;
    for (int k = 0; k < 2; k++)
      for (auto &b : bag)
        if ((GOODS[b.good].shape == GS_PACK) == !k) left += !q.add(b.good, b.var);
    return left;
  }
  void stash() {  // a new backpack first, then there is room for the rest
    for (int k = 0; k < 2; k++)
      for (auto &b : bag)
        if ((GOODS[b.good].shape == GS_PACK) == !k) satchel.add(b.good, b.var);
    bag.clear();
  }
  void back(ShopPlace &s) {
    const Piece b = bag.back();
    for (auto &q : s.item)
      if (q.gone && q.good == b.good) {
        q.gone = false;
        s.touch(&q - s.item.data());
        break;
      }
    bag.pop_back();
    snd.play(SX_CATCH, .3f, 0, 1.2f);
  }
  void pay(ShopPlace &s) {
    const long sum = owed();
    const int over = tooMany();
    if (over > 0) {
      gDash.hint(satchel.pack ? fmt("No room for %d of these. Throw something away: [B]", over)
                              : fmt("No room in the pockets for %d of these. Put some back or buy a backpack too", over), 4);
      snd.play(SX_CLICK, .6f, 0, .7f);
      return;
    }
    if (hero.cash < sum) {
      gDash.hint(fmt("That is $%ld and you have $%ld. Right mouse button and [E]: put things back", sum, hero.cash), 4);
      snd.play(SX_CLICK, .6f, 0, .7f);
      return;
    }
    hero.cash -= sum;
    bool hot = false, food = false;
    for (auto &b : bag) food |= GOODS[b.good].heal > 0, hot |= b.hot;
    const bool had = satchel.pack;
    stash();
    snd.play(SX_CASH, .7f);
    gDash.say("PAID $" + commas(sum), s.title(), 0x7af08a, 2.2f);
    if (satchel.pack && !had)
      gDash.hint("Press [B] to open the backpack", 6);
    else if (food)
      gDash.hint("Choose it with the mouse wheel, the right button eats or drinks it", 5);
    if (hot && s.alarm > 0 && hero.heat <= 1.01f) hero.heat = 0;  // he came back and paid
    s.alarm = 0;
    bag.clear();
    if (up(0)) life.speak(life.npc[staff[0]], L_PAID, true);
  }
  // After everybody has moved.
  void after(float dt) {
    for (auto &f : fly) f.t += dt * 3.2f;
    fly.erase(std::remove_if(fly.begin(), fly.end(), [](const Flying &f) { return f.t >= 1; }), fly.end());
    leave();
    chime -= dt;
    each(hero.p, 60, [&](ShopPlace &s) {
      if (s.alarm <= 0) return;
      s.alarm -= dt;
      if (chime <= 0) {
        chime = 1.02f;
        const float d = len(s.door() - hero.p);
        snd.play(SX_ALARM, .9f * clampf(1.15f - d / 60, .05f, 1.f));
      }
      R.light(s.door() + vec3{0, 2.6f, 0}, vec3{1.f, .12f, .08f} * (fmodf(s.alarm, .5f) < .25f ? 2.2f : .1f), 9);
    });
    people(dt);
    if (!bag.empty() && bag.back().hot && hero.heat <= 0) {  // nobody is after him any more
      ShopPlace *s = find(inC);
      if (!s || s->alarm <= 0) {
        stash();
        gDash.hint("The stolen things are in your pockets now", 3);
      }
    }
    // the shopping bag in his hand, the backpack on his back
    if (lookBag < 0) lookBag = player.look.bag, lookBagC = player.look.bagC;
    player.look.bag = !bag.empty() ? 2 : satchel.pack ? 1 : lookBag;
    player.look.bagC = !bag.empty() ? rgb(0xe8e4da) : satchel.pack ? rgb(GOODS[satchel.packGood()].col[satchel.pack - 1]) : lookBagC;
  }
  void leave() {
    if (bag.empty() || bag.back().hot || hero.dead) return;
    ShopPlace *s = find(inC);
    if (!s) {  // carried off somewhere else altogether, by a mission or a loaded game
      bag.clear();
      return;
    }
    const vec2 q = s->in(hero.p);
    if (s->inside(hero.p) || (q.x < s->doorX + .25f && fabsf(hero.p.y - s->c.y) < 2)) return;
    raise(*s);
    for (auto &b : bag) b.hot = true;
    gDash.say("ALARM!", fmt("$%ld not paid for. Go back and pay, or run", owed()), 0xff4030, 3.5f);
    police.crime(1, 1, hero.p, true);
    if (up(0)) life.speak(life.npc[staff[0]], L_SHOPTHIEF, true);
  }
  void raise(ShopPlace &s) {
    s.alarm = 14;
    chime = 0;
  }
  // ---- the clerk and two customers of the nearest shop ----
  bool up(int k) const { return staff[k] >= 0 && life.npc[staff[k]].on && life.npc[staff[k]].id == staffId[k]; }
  void dismiss() {
    for (int k = 0; k < 3; k++) {
      if (up(k)) life.drop(staff[k]);
      staff[k] = -1;
    }
    homeC = {0, -999, 0};
  }
  void people(float dt) {
    if (!gScene.folk) {  // nobody in the shops either; the till still takes money
      dismiss();
      return;
    }
    ShopPlace *near = nullptr;
    float best = 1e9f;
    each(hero.p, 10, [&](ShopPlace &s) {
      const float d = s.inside(hero.p) ? 0 : len(flat(s.door() - hero.p)) + (len(s.c - homeC) < .1f ? -2.5f : 0);
      if (d < best) best = d, near = &s;
    });
    if (near && best > 15) near = nullptr;
    if (!near || len(near->c - homeC) > .1f) {
      dismiss();
      if (!near) return;
      homeC = near->c;
      for (int k = 0; k < 3; k++) {
        const vec3 p = k ? spot(*near) : near->clerk;
        if (k && (len(p - hero.p) < 1.5f || p.y < -900)) continue;
        Look l = citizenLook(r);
        if (!k) l.hatT = l.bag = l.hold = 0, l.top = rgb(SHOP_NAME[near->type][near->name].bg);
        l.hold = 0;
        if (l.bag == 3) l.bag = 0;
        staff[k] = life.hire(l, p, atan2f(-near->n.z, -near->n.x));
        if (staff[k] < 0) continue;
        staffId[k] = life.npc[staff[k]].id;
        goal[k] = p;
        wait[k] = r.r(1, 6);
      }
    }
    for (int k = 0; k < 3; k++) {
      if (!up(k)) continue;
      auto &n = life.npc[staff[k]];
      if (n.rag >= 0) continue;
      n.pose = PK_NONE;
      n.p.y = near->c.y;
      if (!k) {
        n.v = {0, 0, 0};
        n.p = n.p + (near->clerk - n.p) * (1 - expf(-3 * dt));
        const vec3 to = near->inside(hero.p) ? hero.p - n.p : near->till - n.p;
        n.yaw = lerpAng(n.yaw, atan2f(to.z, to.x), 1 - expf(-4 * dt));
        if (near->inside(hero.p) && (sayT -= dt) < 0) {
          sayT = r.r(14, 30);
          life.speak(n, L_CLERK);
        }
        continue;
      }
      const vec3 d = flat(goal[k] - n.p);
      const float D = len(d);
      if (D < .15f || wait[k] > 0) {
        n.v = damp(n.v, {0, 0, 0}, 8, dt);
        if ((wait[k] -= dt) <= 0) {
          const vec3 g = spot(*near);
          const vec3 a = n.p + vec3{0, .9f, 0}, e = flat(g - n.p);
          if (g.y > -900 && len(e) > .5f && W.ray(a, norm(e), len(e), true) >= len(e) - .05f && W.ray(a - vec3{0, .55f, 0}, norm(e), len(e), true) >= len(e) - .05f)
            goal[k] = g;
          else
            wait[k] = .3f;
          if (wait[k] <= 0 && r.chance(.5f)) wait[k] = 0;
        }
        const vec2 q = near->in(n.p);
        const vec3 w = fabsf(q.y) > near->Z * .5f ? near->s * sgn(q.y) : near->n * -1.f;
        n.yaw = lerpAng(n.yaw, atan2f(w.z, w.x), 1 - expf(-3 * dt));
      } else {
        const vec3 v = d / D * std::min(1.05f, D * 2 + .2f);
        vec3 z;
        n.v = damp(n.v, v, 6, dt);
        n.p += n.v * dt;
        W.collide(n.p, .24f, .3f, 1.6f, z);
        n.p.y = near->c.y;
        n.yaw = lerpAng(n.yaw, atan2f(v.z, v.x), 1 - expf(-6 * dt));
        if (len(n.v) < .1f || len(flat(goal[k] - n.p)) < .15f) wait[k] = r.r(3, 9);
      }
    }
  }
  vec3 spot(const ShopPlace &s) {  // somewhere free to stand; y -999 when there is none
    for (int k = 0; k < 14; k++) {
      const vec3 p = s.at(r.r(-s.X + .9f, s.X - 1.6f), r.r(-s.Z + .9f, s.Z - .9f), .02f);
      vec3 q = p, z;
      if (!W.collide(q, .30f, .3f, 1.6f, z) && len(flat(p - s.clerk)) > 1) return p;
    }
    return {0, -999, 0};
  }
  // ---- drawing ----
  void draw(MB &m, vec3 eye) {
    std::vector<std::pair<float, ShopPlace *>> close;
    each(eye, 60, [&](ShopPlace &s) {
      const float d = len(flat(s.c - eye));
      if (d > 48 && !s.goods.empty()) s.pack();
      if (d > 36) return;
      if (s.fine ? d > 17 : d < 13) s.fine = !s.fine;  // close by the goods are modelled in full
      const size_t lots = (s.item.size() + ShopPlace::LOT - 1) / ShopPlace::LOT;
      s.goods.resize(lots);
      s.state.resize(lots, 0);
      close.push_back({d, &s});
      if (s.alarm > 0)
        for (float e : {-1.f, 1.f}) {
          m.X = mTrans(s.door() + s.s * (e * (s.doorW * .5f + .15f)) + vec3{0, 2.35f, 0});
          m.st = S(0xff2a18, M_GLOW, .4f, fmodf(s.alarm, .5f) < .25f ? 1.f : .1f);
          m.ball({0, 0, 0}, {.09f, .09f, .09f}, 8, 6);
        }
    });
    // First something on every shelf, then the finer models, always the nearest shop first and only so much in one frame.
    std::sort(close.begin(), close.end(), [](const std::pair<float, ShopPlace *> &a, const std::pair<float, ShopPlace *> &b) { return a.first < b.first; });
    int work = 12;
    for (int pass = 0; pass < 2; pass++)
      for (auto &c : close) {
        ShopPlace &s = *c.second;
        for (size_t i = 0; i < s.goods.size() && work > 0; i++) {
          const bool fresh = !s.goods[i];
          const int want = s.fine && !fresh ? 2 : 1;
          if (s.state[i] == want || (!pass && !fresh)) continue;
          work -= want > 1 ? 9 : 1;
          static Mesh g;
          g.clear();
          MB b(&g);
          for (size_t j = i * ShopPlace::LOT; j < std::min(s.item.size(), (i + 1) * ShopPlace::LOT); j++) {
            const ShopItem &q = s.item[j];
            if (!q.gone) drawGood(b, q.good, q.var, q.p, q.yaw, 1, want - 1);
          }
          if (fresh) s.goods[i] = std::make_shared<GpuMesh>();
          s.goods[i]->upload(g);
          s.state[i] = (uint8_t)want;
        }
      }
    for (auto &c : close)
      for (auto &q : c.second->goods)
        if (q && q->n) R.inst(q.get(), mat4());
    if (in && target >= 0 && target < int(in->item.size())) {  // the chosen piece comes forward a little, with a frame round it
      const ShopItem &q = in->item[target];
      const Good &g = GOODS[q.good];
      m.X = mAt(q.p, q.yaw);
      m.st = S(0xffd040, M_GLOW, .4f, .9f);
      const vec3 h = g.h + vec3{.012f, .012f, .012f};
      const float e = .004f;
      for (float a : {-1.f, 1.f})
        for (float b : {-1.f, 1.f}) {
          m.box({a * h.x, g.h.y, b * h.z}, {e, h.y, e});
          m.box({0, g.h.y + a * h.y, b * h.z}, {h.x, e, e});
          m.box({a * h.x, g.h.y + b * h.y, 0}, {e, e, h.z});
        }
    }
    for (auto &f : fly) {
      const float u = smooth(0, 1, f.t);
      const vec3 to = hero.p + vec3{0, .75f, 0} + yawDir(hero.yaw) * .1f;
      vec3 p = lerp(f.p, to, u);
      p.y += .25f * sinf(PI * u);
      drawGood(m, f.good, f.var, p, f.yaw + u * 2, 1 - .5f * u);
    }
    m.X = mTrans({0, 0, 0});
  }
};
static Shopping shopping;

// One thief at a time. He walks up like anybody else, grabs something and runs along the pavements; who catches him gets it back.
struct Thieves {
  enum Kind { T_BAG, T_HERO, T_SHOP };
  enum Stage { IDLE, SNEAK, LEAVING, RUN };
  int stage = IDLE, kind = T_BAG, who = -1, id = 0, prey = -1, preyId = 0;
  float next = 45, t = 0, heroT = 0;
  long loot = 0;
  vec3 door, out;
  bool past = false;
  Rng r{4711};
  int caught = 0, lost = 0, byLaw = 0, done[3] = {};
  bool rung = false;
  static bool there(int i, int id_) { return i >= 0 && life.npc[i].on && life.npc[i].id == id_; }
  void end(float pause) {
    if (there(who, id) && life.npc[who].puppet) life.release(who);
    stage = IDLE;
    who = prey = -1;
    next = pause;
  }
  static bool plain(const Life::Npc &n) {
    return Life::up(n) && n.mode == Life::M_WALK && !n.puppet && !n.vendor && !n.jog && !n.kit && n.mate < 0 && n.link >= 0 && n.stun <= 0;
  }
  bool begin(int k) {
    kind = k;
    t = 0;
    if (k == T_SHOP) {
      ShopPlace *s = nullptr;
      float best = 1e9f;
      Shopping::each(hero.p, 26, [&](ShopPlace &q) {
        const float d = len(q.door() - hero.p);
        if (q.type != SH_GYM && !q.inside(hero.p) && q.alarm <= 0 && d > 5 && d < 26 && d < best) best = d, s = &q;
      });
      if (!s) return false;
      Look l = citizenLook(r);
      l.bag = 2;
      l.bagC = rgb(0xe8e4da);
      l.hold = 0;
      who = life.hire(l, s->at(s->doorX - 1.9f, s->doorZ, .02f), atan2f(s->n.z, s->n.x));
      if (who < 0) return false;
      id = life.npc[who].id;
      door = s->c;
      out = s->door() + s->n * 2.4f;
      past = false;
      stage = LEAVING;
      return true;
    }
    who = -1;
    if (k == T_BAG) {
      for (int a = 0, i0 = r.i(NPC_N); a < NPC_N && prey < 0; a++) {
        const int i = (a + i0) % NPC_N;
        auto &n = life.npc[i];
        if (plain(n) && n.look.bag > 1 && len(n.p - hero.p) < 34 && len(n.p - hero.p) > 5) prey = i, preyId = n.id;
      }
      if (prey < 0) return false;
    }
    const vec3 at = k == T_BAG ? life.npc[prey].p : hero.p;
    float best = 1e9f;
    for (int i = 0; i < NPC_N; i++) {
      auto &n = life.npc[i];
      const float d = len(n.p - at);
      if (i == prey || !plain(n) || n.look.fem || d < 3 || d > 24 || d > best || fabsf(n.p.y - at.y) > 1) continue;
      if (!W.clear(n.p + vec3{0, 1, 0}, at + vec3{0, 1, 0})) continue;
      best = d;
      who = i;
    }
    if (who < 0) {
      prey = -1;
      return false;
    }
    auto &n = life.npc[who];
    id = n.id;
    n.puppet = true;
    n.mode = Life::M_PUPPET;
    n.pose = PK_NONE;
    n.hold = 0;
    stage = SNEAK;
    return true;
  }
  // Walks the thief towards g; true when he is within `near`.
  bool walk(vec3 g, float v, float near_, float dt) {
    auto &n = life.npc[who];
    const vec3 d = flat(g - n.p);
    const float D = len(d);
    vec3 dir = D > .01f ? d / D : yawDir(n.yaw), z;
    const vec3 a = n.p + vec3{0, .8f, 0};
    if (W.ray(a, dir, std::min(1.4f, D), true) < std::min(1.4f, D) - .01f)
      for (float o : {.6f, -.6f, 1.1f, -1.1f, 1.6f, -1.6f}) {
        const vec3 e{dir.x * cosf(o) - dir.z * sinf(o), 0, dir.x * sinf(o) + dir.z * cosf(o)};
        if (W.ray(a, e, 1.4f, true) >= 1.4f) {
          dir = e;
          break;
        }
      }
    n.v = damp(n.v, dir * v, 6, dt);
    n.p += n.v * dt;
    W.collide(n.p, .23f, .34f, 1.7f, z);
    const float gy = W.ground(n.p.x, n.p.z, n.p.y + .45f).y;
    n.p.y = damp(n.p.y, gy, 14, dt);
    n.yaw = lerpAng(n.yaw, atan2f(dir.z, dir.x), 1 - expf(-7 * dt));
    n.pose = v > 2.1f ? PK_RUN : PK_NONE;
    n.b = 0;
    return D < near_;
  }
  void run(vec3 from) {
    auto &n = life.npc[who];
    life.release(who);
    n.guts = .9f;  // so that he does not duck
    life.flee(who, from, 16);
    stage = RUN;
    rung = false;
    t = 0;
    done[kind]++;
  }
  void grab() {
    auto &n = life.npc[who];
    if (kind == T_BAG) {
      auto &v = life.npc[prey];
      n.look.bag = v.look.bag;
      n.look.bagC = v.look.bagC;
      n.lk = gWardrobe.put(n.look);
      v.look.bag = 0;
      v.kit &= ~KT_LEFT;
      v.lk = gWardrobe.put(v.look);
      v.stun = 1.1f;
      v.react = .8f;
      life.look(v, n.p, 5);
      life.speak(v, L_ROBBED, true);
      life.shout(v, .4f);
      loot = r.i(4) * 5 + 15;
    } else {
      loot = std::max(3L, std::min(60L, hero.cash / 8));
      hero.cash -= loot;
      heroT = 240;
      snd.play(SX_SWING, .5f);
      gDash.say("PICKPOCKET!", fmt("$%ld gone. Catch him!", loot), 0xff8030, 3);
    }
    run(kind == T_BAG ? life.npc[prey].p : hero.p);
  }
  void got() {  // the player has him
    auto &n = life.npc[who];
    life.speak(n, L_CAUGHT, true);
    caught++;
    if (kind == T_HERO) {
      hero.cash += loot;
      gDash.say("GOT HIM!", fmt("Your $%ld back", loot), 0x7af08a, 2.6f);
    } else {
      hero.cash += loot;
      gDash.say("GOT HIM!", fmt("Reward  +$%ld", loot), 0x7af08a, 2.6f);
      if (kind == T_BAG && there(prey, preyId)) {
        auto &v = life.npc[prey];
        v.look.bag = n.look.bag;
        v.look.bagC = n.look.bagC;
        v.lk = gWardrobe.put(v.look);
        life.speak(v, L_RETURNED, true);
      }
    }
    snd.play(SX_CASH, .7f);
    n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    end(r.r(70, 150));
  }
  // For the punches of the player: hitting a thief on the run is no crime.
  bool isThief(int i) const { return stage == RUN && i == who; }
  void step(const Input &k, float dt) {
    heroT -= dt;
    if (!gScene.folk) {
      if (stage == RUN && kind == T_HERO) hero.cash += loot;  // he vanishes, the player's money does not
      if (stage != IDLE) end(60);
      return;
    }
    if (stage == IDLE) {
      if ((next -= dt) > 0) return;
      next = 6;  // nobody suitable about: try again soon
      if (hero.dead || hero.busted || hero.stars() > 0 || hero.mode == PM_RAGDOLL) return;
      const bool foot = hero.mode == PM_FOOT && !player.onWall() && !shopping.in && !trains.ride.on;
      const float u = r.f();
      if (u < .30f && foot && heroT <= 0 && hero.cash >= 20 && hero.weapon < WP_PISTOL && begin(T_HERO)) return;
      if (u < .65f && begin(T_SHOP)) return;
      begin(T_BAG);
      return;
    }
    if (!there(who, id)) {
      end(r.r(60, 120));
      return;
    }
    t += dt;
    auto &n = life.npc[who];
    if (n.rag >= 0 || n.mode == Life::M_DOWN) {
      if (stage == RUN)
        got();
      else
        end(r.r(60, 120));
      return;
    }
    if (stage == SNEAK) {
      const bool bagged = kind == T_BAG;
      if (t > 22 || (bagged && (!there(prey, preyId) || !Life::up(life.npc[prey]))) || (!bagged && (hero.mode != PM_FOOT || hero.dead || shopping.in))) {
        end(12);
        return;
      }
      const vec3 g = bagged ? life.npc[prey].p : hero.p;
      if (walk(g, bagged ? 1.9f : 2.05f, .72f, dt)) grab();
      return;
    }
    if (stage == LEAVING) {
      if (W.useDoor(n.p, norm(flat(out - n.p)), false) == 1) W.useDoor(n.p, norm(flat(out - n.p)), true);
      const bool there_ = walk(out, 4.2f, .5f, dt);
      ShopPlace *s = Shopping::find(door);
      if (s && !past && s->in(n.p).x > s->doorX + .1f) {
        past = true;
        shopping.raise(*s);
        loot = r.i(4) * 5 + 20;
        if (len(n.p - hero.p) < 45) gDash.say("SHOPLIFTER!", s->title(), 0xff8030, 2.6f);
      }
      if (there_ || t > 6) {
        if (past)
          run(door);
        else
          end(30);
      }
      return;
    }
    const float d = len(n.p - hero.p);
    police.chase = n.p;  // whoever of the police is near runs after him, and a car is sent for
    police.chaseT = t > 3 ? .4f : 0;  // the player has a head start
    if (!rung && t > 1.5f) rung = true, life.calls.push_back({n.p, gTime});
    for (auto &q : police.a)
      if (q.on && !q.out && q.rag < 0 && q.role != AR_THUG && len(q.p - n.p) < 1.35f) {
        police.say(q, "Got you!");
        life.hit(who, n.p + vec3{0, 1.1f, 0}, norm(flat(n.p - q.p) + vec3{.01f, 0, 0}) * 2.4f + vec3{0, .3f, 0}, .02f);
        life.speak(n, L_CAUGHT, true);
        if (kind == T_HERO) hero.cash += loot;
        if (len(n.p - hero.p) < 70) gDash.say("THIEF ARRESTED", kind == T_HERO ? fmt("The police return your $%ld", loot) : std::string("by the police"), 0x7ab8ff, 2.6f);
        byLaw++;
        end(r.r(70, 150));
        return;
      }
    if (n.mode != Life::M_FLEE && t < 15) life.flee(who, hero.p, 12);
    gDash.blip(n.p, 0xff6020, BI_DOT, true, "Thief");
    if (hero.mode == PM_FOOT && d < 1.25f) {
      gDash.hint("[E] Grab him!", .2f);
      if (k.hit[K_ACT] || (d < .55f && t > 1)) {
        const vec3 v = norm(flat(n.p - hero.p) + yawDir(hero.yaw) * .1f) * 2.8f;
        life.hit(who, n.p + vec3{0, 1.1f, 0}, v + vec3{0, .4f, 0}, .02f);
        n.ran = true;
        got();
        return;
      }
    }
    if (t > 24 || d > 85) {
      lost++;
      if (kind == T_HERO) gDash.hint("He got away.", 3);
      end(r.r(70, 150));
    }
  }
};
static Thieves thieves;
