// ============================================================================
//  POCKETS AND BACKPACK
//     Seven pockets down the right edge of the screen hold what he has paid
//     for. A backpack from a sports or clothes shop adds 21 places; B
//     opens it. Mouse: left button moves a thing between pockets and backpack,
//     right button uses it, X throws it away. The mouse wheel
//     chooses the pocket whose thing he holds in his hand.
// ============================================================================
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};
SAY(L_GIFT, "For me? Thank you!", "Oh! That's so kind of you!", "Really? You made my day!", "Dziekuje! How nice!", "Wow, thanks, stranger!")
SAY(L_FLOWERS, "Flowers? For me? How lovely!", "Oh, they're beautiful!", "Nobody ever gives me flowers!", "You charmer! Thank you!")
SAY(L_PLAY, "Your turn!", "Ha! I am in Praga already!", "A six! Look at that, a six!", "One more game?")
SAY(L_PHOTO, "Did you get my good side?", "Cheese!", "Hey, no photos! ...Okay, one.", "Send me that one!")
#undef SAY
// What the things are good for. The mouse wheel chooses a pocket, the right button uses what is in it.
struct Things {
  struct Ball {
    vec3 p, v;
    int code;
    float t;
  };
  std::vector<Ball> ball;
  Look base;
  bool ready = false, torch = false;
  float flash = 0;
  Rng r{991};
  float tapT = 9;
  enum Use { EAT, WEAR, THROW, READ, MAP, TORCH, PHOTO, NEWS, GIVE, UNPACK, BUILD, PLAY, LEVEL, FILM, HOOK };
  enum Kind { FOOD, DRINK, MEDICINE };
  static int kind(int good) {
    const Good &g = GOODS[good];
    return g.shop == SH_CHEMIST ? MEDICINE : strstr(g.name, "water") || strstr(g.name, "Milk") || strstr(g.name, "juice") ? DRINK : FOOD;
  }
  static int part(int good) {  // where it is worn: 0 top, 1 trousers, 2 shoes, 3 hat, -1 not at all
    const Good &g = GOODS[good];
    if (!strcmp(g.name, "Fan scarf")) return -1;
    return g.shape == GS_HEADSET ? 4 : g.shape == GS_SHOE ? 2 : g.shape == GS_CAP ? 3 : !strcmp(g.name, "Jeans") ? 1 : g.shape == GS_FOLD || g.shape == GS_HANG ? 0 : -1;
  }
  static Use use(int good) {
    const Good &g = GOODS[good];
    if (g.heal > 0) return EAT;
    if (part(good) >= 0) return WEAR;
    if (g.shape == GS_BALL) return THROW;
    if (g.shape == GS_BOOK) return !strcmp(g.name, "City guide") ? MAP : READ;
    if (g.shape == GS_PHONE) return TORCH;
    if (g.shape == GS_LAPTOP) return NEWS;
    if (g.shape == GS_HOOK) return HOOK;
    if (unpacked(good) >= 0) return UNPACK;
    if (g.shape == GS_CAMERA) return !strcmp(g.name, "Video camera") ? FILM : PHOTO;
    if (g.shape == GS_TOWER) return BUILD;
    if (g.shape == GS_BOARD) return PLAY;
    if (g.shape == GS_GAME) return LEVEL;
    return GIVE;
  }
  const char *verb(int i) const {
    static const char *v[] = {"eat", "put on", "throw", "read", "open the map", "torch on or off", "take a photo", "open the screen", "give to somebody", "unpack", "build something else", "play with somebody", "play games", "start or stop filming", "throw the hook, tie the line"};
    const int u = use(satchel.good(i));
    if (u == EAT) {
      const int k = kind(satchel.good(i));
      return k == DRINK ? "drink" : k == MEDICINE ? "heal" : "eat";
    }
    return u == WEAR && satchel.worn[part(satchel.good(i))] == satchel.slot[i] ? "take off" : v[u];
  }
  static int screenOf(int good) { return GOODS[good].shape == GS_PHONE ? 1 : GOODS[good].shape == GS_LAPTOP ? 2 : GOODS[good].shape == GS_GAME ? 3 : 0; }
  static void openBody(int slot);
  static void look(int screen) {
    if (hero.mode != PM_FOOT) {
      gDash.hint("Not in the water!", 2);
      return;
    }
    satchel.screen = screen;
    satchel.app = 0;
    satchel.open = false;
    satchel.cur = {640, 300};
    snd.play(SX_CLICK, .35f, 0, 1.2f);
  }
  void act(int i) {
    Satchel &q = satchel;
    const int code = q.slot[i];
    if (!code) return;
    const int good = q.good(i);
    const Good &g = GOODS[good];
    q.shownT = 2.5f;
    switch (use(good)) {
      case EAT: {  // medicine is for one part of the body; food and drink give him his breath back
        const int k = kind(good);
        if (k == MEDICINE && hero.hp > .995f) {
          gDash.hint(fmt("%s: you are not hurt", g.name), 2);
          break;
        }
        if (k == MEDICINE && strcmp(g.name, "Painkillers")) {
          openBody(i);
          break;
        }
        if (k == MEDICINE)
          body.numb = 90;
        else
          hero.stamina = 1, player.windedT = 0;  // food and drink: he is fresh again
        q.take(i);
        snd.play(SX_CATCH, .4f, 0, k == DRINK ? 1.1f : .8f);
        gDash.hint(fmt(k == MEDICINE ? "%s: for a while it does not hurt" : k == DRINK ? "%s: that was good" : "%s: tasty", g.name), 2);
        break;
      }
      case WEAR: {
        int &w = q.worn[part(good)];
        w = w == code ? 0 : code;
        if (g.shape == GS_HEADSET) {  // music in the ears; the telephone chooses another
          if (!w) snd.pocket = 0, snd.tune(ST_OFF);
          else if (!snd.pocket) snd.pocket = ST_MIRROR, snd.tune(ST_MIRROR);
        }
        snd.play(SX_CATCH, .35f, 0, w ? 1.1f : .8f);
        gDash.hint(fmt(w ? "You put on: %s" : "You took off: %s", g.name), 2.5f);
        break;
      }
      case THROW: {
        const vec3 f = norm(hero.look);
        ball.push_back({hero.p + vec3{0, 1.45f, 0} + flat(f) * .45f, f * 9.f + vec3{0, 2.6f, 0} + hero.v, code, 0});
        if (ball.size() > 12) ball.erase(ball.begin());
        q.take(i);
        snd.play(SX_SWING, .4f);
        break;
      }
      case READ: {
        static const char *page[] = {"\"The key was in the piano all along,\" said the inspector.", "\"Nobody leaves Powi\u015ble before the fog lifts,\" it begins.",
                                     "Page 112: in 1904 the power station first lit the lamps by the river.", "\"The butler?\" - \"No. The butler's cat.\"",
                                     "The Poniatowski bridge, seen from the river. A fine photograph.", "\"She turned up her collar and walked towards Praga.\""};
        gDash.hint(page[r.i(6)], 6);
        snd.play(SX_FLUTTER, .3f);
        break;
      }
      case MAP: q.map = true; break;
      case TORCH:
        torch = !torch;
        snd.play(SX_CLICK, .4f, 0, torch ? 1.3f : .9f);
        break;
      case PHOTO: {
        flash = .25f;
        photos.snap = 1;
        snd.play(SX_SHUTTER, .7f);
        const int k = near(6);
        if (k >= 0) life.speak(life.npc[k], L_PHOTO, true);
        break;
      }
      case FILM: film.toggle(1); break;
      case HOOK: player.hook(); break;
      case UNPACK:
        {
          const int out = 1 + unpacked(good) * 4 + q.var(i);
          if (q.count(i) < 2)
            q.slot[i] = out, q.num[i] = 1;
          else if (q.lay(out))
            q.take(i);
          else {
            gDash.hint("No room for what is in the box", 3);
            break;
          }
        }
        snd.play(SX_FLUTTER, .5f, 0, .8f);
        gDash.hint(fmt("Out of the box: %s", GOODS[unpacked(good)].name), 3);
        if (q.slot[i] && q.slot[i] != code && use(q.good(i)) == WEAR) act(i);  // shoes go straight on his feet
        break;
      case BUILD:
        q.slot[i] = 1 + good * 4 + (q.var(i) + 1) % 4;
        snd.play(SX_CLICK, .5f, 0, 1.3f);
        break;
      case PLAY: {
        const int k = near(2.6f);
        if (k < 0) {
          gDash.hint("Stand next to somebody to play", 3);
          break;
        }
        life.speak(life.npc[k], L_PLAY, true);
        life.look(life.npc[k], hero.p, 5);
        if (r.chance(.5f))
          gDash.hint("You win the race across the Vistula!", 3);
        else
          gDash.hint("You fall into the river, three squares from the end", 3);
        break;
      }
      case LEVEL:
      case NEWS: look(screenOf(good)); break;
      case GIVE: {
        const int k = near(2.6f);
        if (k < 0) {
          gDash.hint(fmt("%s: stand next to somebody to give it away", g.name), 3);
          break;
        }
        life.speak(life.npc[k], g.shape == GS_FLOWER ? L_FLOWERS : L_GIFT, true);
        life.look(life.npc[k], hero.p, 4);
        q.take(i);
        snd.play(SX_CATCH, .4f);
        break;
      }
    }
  }
  static int near(float R) {  // somebody he could talk to, in front of him first
    int o = -1;
    float best = R;
    for (int i = 0; i < NPC_N; i++) {
      auto &n = life.npc[i];
      if (!n.on || n.rag >= 0 || n.puppet || fabsf(n.p.y - hero.p.y) > 1.5f) continue;
      const vec3 d = flat(n.p - hero.p);
      const float s = len(d) * (dot(d, flat(hero.look)) > 0 ? 1.f : 1.6f);
      if (s < best) best = s, o = i;
    }
    return o;
  }
  void turn(int by) {  // the wheel
    Satchel &q = satchel;
    q.sel = ((q.sel + by) % Satchel::POCKETS + Satchel::POCKETS) % Satchel::POCKETS;
    q.shownT = 2.5f;
    if (q.slot[q.sel] && hero.weapon) hero.weapon = WP_FISTS;  // one thing at a time in the hand
    snd.play(SX_CLICK, .15f, 0, 1.6f);
  }
  // One piece of what lies in place i flies a little way and stays on the ground, where it can be picked up again.
  void toss(int i) {
    Satchel &q = satchel;
    if (!q.slot[i]) return;
    const vec3 f = norm(flat(hero.look));
    gDash.hint(fmt("Thrown away: %s", GOODS[q.good(i)].name), 2);
    ball.push_back({hero.p + vec3{0, 1.2f, 0} + f * .45f, f * 3.2f + vec3{0, 1.6f, 0} + hero.v, q.slot[i], 0});
    if (ball.size() > 24) ball.erase(ball.begin());
    q.take(i);
    q.shownT = 2.5f;
    snd.play(SX_SWING, .3f);
  }
  bool held() const { return satchel.slot[satchel.sel] && (hero.mode == PM_FOOT || hero.mode == PM_SWIM) && !hero.weapon && !busRide.on && !player.onWall() && shopping.bag.empty() && !hero.dead; }
  // After the shop has had its say: takes the right mouse button when there is something to use.
  Input before(const Input &k) {
    Input o = k;
    if ((hero.mode != PM_FOOT && hero.mode != PM_SWIM) || hero.dead || hero.busted || player.onWall()) return o;
    if (satchel.slot[satchel.sel] && !player.gunOut() && !hero.weapon && k.hit[K_X]) toss(satchel.sel);
    if (shopping.in) {  // in a shop the right button points at the goods while it is held; a short click uses what he has in his hand
      if (k.hit[K_AIM]) tapT = 0;
      if (k.down[K_AIM])
        tapT = shopping.target >= 0 ? 9 : tapT + DT;
      else {
        if (tapT < .3f && satchel.slot[satchel.sel] && shopping.bag.empty()) act(satchel.sel);
        tapT = 9;
      }
    } else
      tapT = 9;
    if (!shopping.in && satchel.slot[satchel.sel] && !player.gunOut()) {
      if (k.hit[K_FIRE] && !hero.weapon && screenOf(satchel.good(satchel.sel))) {
        look(screenOf(satchel.good(satchel.sel)));
        o.hit[K_FIRE] = o.down[K_FIRE] = false;
        return o;
      }
      if (k.hit[K_AIM]) act(satchel.sel);
      o.down[K_AIM] = o.hit[K_AIM] = false;
    }
    for (size_t i = 0; i < ball.size(); i++) {
      Ball &b = ball[i];
      if (len(b.p - hero.p - vec3{0, .3f, 0}) > 1.4f || b.t < .6f || len(b.v) > 5) continue;
      gDash.hint(fmt("[E] Pick up: %s", GOODS[(b.code - 1) / 4].name), .2f);
      if (k.hit[K_ACT]) {
        const int s = satchel.slot[satchel.sel] ? -1 : satchel.sel;
        if (s >= 0) satchel.slot[s] = b.code, satchel.num[s] = 1;
        if (s < 0 && !satchel.lay(b.code))
          gDash.hint("No room for it", 2);
        else {
          ball.erase(ball.begin() + i);
          snd.play(SX_CATCH, .4f);
        }
        o.hit[K_ACT] = false;
      }
      break;
    }
    return o;
  }
  void step(float dt) {
    flash = std::max(0.f, flash - dt);
    satchel.shownT = std::max(0.f, satchel.shownT - dt);
    if (!ready) base = player.look, ready = true;
    if (ropes.held >= 0 && hero.mode != PM_FOOT) ropes.letHang(ropes.held);
    dress();
    if (torch && !held()) torch = false;
    if (film.on && !(satchel.screen == 1 && satchel.app == 1) && !(held() && use(satchel.good(satchel.sel)) == FILM)) film.stop();
    {  // music needs something to play it
      bool any = satchel.worn[4] != 0;
      for (int c : satchel.slot) any |= c && screenOf((c - 1) / 4) % 3;
      snd.phones = satchel.worn[4] != 0;
      if (!any && snd.pocket) snd.pocket = 0, snd.tune(ST_OFF);
    }
    for (size_t i = 0; i < ball.size();) {
      Ball &b = ball[i];
      const float R = GOODS[(b.code - 1) / 4].h.y;
      b.t += dt;
      b.v.y -= 9.8f * dt;
      const vec3 kick = flat(b.p - hero.p);
      if (b.t > .5f && GOODS[(b.code - 1) / 4].shape == GS_BALL && hero.mode == PM_FOOT && len(kick) < .42f && fabsf(b.p.y - hero.p.y) < .6f && len(hero.v) > .6f) {
        b.v = norm(kick + norm(flat(hero.v)) * .5f) * (len(flat(hero.v)) * 1.5f + 1) + vec3{0, .8f + len(hero.v) * .25f, 0};
        snd.play(SX_THUD, .3f, 0, 1.6f);
      }
      const vec3 was = b.p;
      b.p += b.v * dt;
      vec3 c{b.p.x, b.p.y - R, b.p.z}, z;
      const vec3 c0 = c;
      if (W.collide(c, R, .02f, 2 * R, z) && len(z) > .01f) {  // off a wall
        b.p += c - c0;
        z = norm(flat(z));
        const float in = dot(b.v, z);
        if (in < 0) b.v -= z * (in * 1.6f);
      }
      const float g = W.ground(b.p.x, b.p.z, std::max(was.y, b.p.y) + .1f).y + R;
      if (b.p.y < g) {
        b.p.y = g;
        if (b.v.y < -1.2f) snd.play(SX_THUD, clampf(-b.v.y * .05f, 0, .4f) * sat(1.2f - len(b.p - hero.p) / 25), 0, 1.8f);
        const bool round = GOODS[(b.code - 1) / 4].shape == GS_BALL;
        b.v.y = b.v.y < -1.f ? -b.v.y * (round ? .58f : .18f) : 0;
        const float s = expf(-(round ? 1.1f : 7.f) * dt);
        b.v.x *= s;
        b.v.z *= s;
      }
      if (len(b.p - hero.p) > 140 || b.p.y < -60 || !std::isfinite(b.p.x + b.p.y + b.p.z))
        ball.erase(ball.begin() + i);
      else
        i++;
    }
  }
  void dress() {
    Satchel &q = satchel;
    for (int &w : q.worn)
      if (w && !q.has(w)) w = 0;  // thrown away or given to somebody
    Look l = base;
    auto col = [&](int k) { return rgb(GOODS[(q.worn[k] - 1) / 4].col[(q.worn[k] - 1) & 3]); };
    if (q.worn[0]) {
      const Good &g = GOODS[(q.worn[0] - 1) / 4];
      const bool coat = !strcmp(g.name, "Jacket");
      l.top = col(0);
      l.top2 = l.top * .8f;
      l.topT = coat ? 2 : 0;
      l.longS = coat || !strcmp(g.name, "Shirt");
      l.baggy = 1.15f;
      l.hero = false;
    }
    if (q.worn[1]) l.pants = col(1);
    if (q.worn[2]) {
      const char *n = GOODS[(q.worn[2] - 1) / 4].name;
      l.shoe = col(2);
      l.shoeT = !strcmp(n, "Leather shoes") ? 1 : !strcmp(n, "Winter boots") ? 2 : 0;
    }
    if (q.worn[3]) l.hatT = 2, l.hat = col(3);
    if (q.worn[4]) l.phones = true;
    l.bag = player.look.bag;
    l.bagC = player.look.bagC;
    player.look = l;
  }
  void draw(MB &m, const Snap &s, const View &v, bool first) {
    ropes.draw(m, v, first ? v.eye + norm(v.at - v.eye) * .5f - vec3{0, .35f, 0} : s.sk.j[J_HAR]);
    for (auto &b : ball) drawGood(m, (b.code - 1) / 4, (b.code - 1) & 3, b.p - vec3{0, GOODS[(b.code - 1) / 4].h.y, 0}, b.t * std::min(3.f, len(flat(b.v))) * .3f, 1, len(b.p - v.eye) < 9 ? 2 : 1);
    m.X = mTrans({0, 0, 0});
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    if (flash > 0 && photos.snap <= 0) R.light(v.eye + f * .6f, vec3{1, 1, .95f} * (flash * 12), 16);  // after the picture, or it would be all white
    if (!held() || satchel.screen || photos.snap > 0 || film.on) return;
    const int good = satchel.good(satchel.sel);
    const Good &g = GOODS[good];
    const float k = std::min(1.f, (first ? .11f : .17f) / std::max(g.h.y, std::max(g.h.x, g.h.z)));
    vec3 at;
    if (first)
      at = v.eye + f * .52f + rt * .26f - up * .22f;
    else {
      const vec3 h = s.sk.j[J_HAR], d = norm(h - s.sk.j[J_ELR]);
      at = h + d * (.05f + g.h.y * k * .5f);
    }
    drawGood(m, good, satchel.var(satchel.sel), at - vec3{0, g.h.y * k, 0}, first ? atan2f(-f.z, -f.x) + .5f : hero.yaw, k);
    m.X = mTrans({0, 0, 0});
    if (torch) R.light(at + flat(f) * .3f, vec3{1, .96f, .86f} * 5.f, 17, f, .82f);
  }
};
static Things things;

struct SatchelView {
  static constexpr float CELL = 42, STEP = 46, TOP = 216;
  static vec2 at(int i) {  // upper left corner of place i
    const float x = ink.W - 28 - CELL;
    if (i < Satchel::POCKETS) return {x, TOP + i * STEP};
    i -= Satchel::POCKETS;
    if (i >= Satchel::ALL - Satchel::POCKETS) return {(satchel.pack ? at(Satchel::POCKETS).x : x) - 28 - WIDE, TOP + 24 + (i - Satchel::ALL + Satchel::POCKETS) * STEP};  // photographs
    return {x - 28 - (3 - i % 3) * STEP + (STEP - CELL), TOP + i / 3 * STEP};
  }
  static constexpr float WIDE = 74;
  static bool real(int i) { return i < satchel.places() || i >= Satchel::ALL; }
  static int under(vec2 p) {
    for (int i = 0; i < Satchel::ALL + Satchel::PHOTOS; i++) {
      if (!real(i)) continue;
      const vec2 a = at(i);
      if (p.x > a.x - 2 && p.x < a.x + (i < Satchel::ALL ? CELL : WIDE) + 2 && p.y > a.y - 2 && p.y < a.y + CELL + 2) return i;
    }
    return -1;
  }
  static void open(bool on) {
    satchel.open = on;
    snd.play(SX_CATCH, .3f, 0, on ? .9f : .7f);
    if (!on) return;
    int first = 0;
    while (first < satchel.places() - 1 && !satchel.slot[first]) first++;
    satchel.cur = at(satchel.slot[first] ? first : 0) + vec2{CELL * .6f, CELL * .6f};
  }
  // One frame with it open: everything pressed is meant for it.
  static void steer(Input &in) {
    Satchel &q = satchel;
    q.cur = q.cur + vec2{in.mx, in.my} * .8f;
    int i = under(q.cur);
    const int go = in.hit[K_UP] ? 1 : in.hit[K_DOWN] ? 2 : in.hit[K_LEFT] ? 3 : in.hit[K_RIGHT] ? 4 : 0;
    if (go) {
      const int from = std::max(0, i);
      float best = 1e9f;
      int to = from;
      for (int k = 0; k < Satchel::ALL + Satchel::PHOTOS; k++) {
        if (!real(k)) continue;
        const vec2 d = at(k) - at(from);
        const float along = go == 1 ? -d.y : go == 2 ? d.y : go == 3 ? -d.x : d.x, off = go < 3 ? fabsf(d.x) : fabsf(d.y);
        if (along > 5 && along + off * 4 < best) best = along + off * 4, to = k;
      }
      q.cur = at(to) + vec2{CELL * .6f, CELL * .6f};
      i = to;
    }
    q.cur = {clampf(q.cur.x, ink.W - 400, ink.W - 8), clampf(q.cur.y, TOP - 30, TOP + 7 * STEP + 40)};
    if (in.hit[K_MUSIC] || in.hit[K_PAUSE] || in.hit[K_ENTER])
      open(false);
    else if (i >= Satchel::ALL) {
      const int n = photos.mine(i - Satchel::ALL);
      if (n >= 0 && (in.hit[K_FIRE] || in.hit[K_ACT] || in.hit[K_AIM])) {
        photos.selected = n;
        missions.notebook = photos.page = true;
        open(false);
      } else if (n >= 0 && in.hit[K_X]) {
        photos.drop(n);
        snd.play(SX_FLUTTER, .4f);
      }
    } else if (i >= 0 && q.slot[i]) {
      const Good &g = GOODS[q.good(i)];
      if (in.hit[K_FIRE] || in.hit[K_ACT]) {
        if (!q.pack)
          gDash.hint("No backpack yet. Sports shops and clothes shops sell them", 3);
        else {
          const int from = i < Satchel::POCKETS ? int(Satchel::POCKETS) : 0, till = i < Satchel::POCKETS ? int(Satchel::ALL) : int(Satchel::POCKETS);
          if (q.freeIn(from, till) < 0 && q.pileIn(from, till, q.slot[i]) < 0)
            gDash.hint(i < Satchel::POCKETS ? "The backpack is full" : "The pockets are full", 2);
          else {
            q.move(i, from, till);
            snd.play(SX_CATCH, .35f, 0, 1.4f);
          }
        }
      } else if (in.hit[K_AIM] || in.hit[K_Q]) {
        things.act(i);
      } else if (in.hit[K_X]) {
        things.toss(i);
      }
    }
    in.mx = in.my = 0;
    memset(in.hit, 0, sizeof in.hit);
  }
  // A small picture of a thing, in a square of side z round (x, y).
  static void icon(int good, int var, float x, float y, float z) {
    if (const int p = goodPics.cell(good, var); p >= 0) {
      const float h = z * .68f;
      ink.local(11, x, y, h, h, 0, h, h, 0, (float)p, 0, Ink::C(0xffffff), Ink::C(0xffffff), {});
      return;
    }
    const Good &g = GOODS[good];
    const vec4 c = Ink::C(g.col[var & 3]), d = Ink::C(0x15131a, .8f), w = Ink::C(0xf4f0e4);
    const vec4 none{0, 0, 0, -1};
    const float u = z / 20;  // 20 units across
    auto box = [&](float ax, float ay, float bw, float bh, float r, vec4 q) { ink.box(x + ax * u, y + ay * u, bw * u, bh * u, r * u, q, none, u * .55f, d); };
    auto flat_ = [&](float ax, float ay, float bw, float bh, vec4 q) { ink.box(x + ax * u, y + ay * u, bw * u, bh * u, 0, q); };
    auto disc = [&](float ax, float ay, float r, vec4 q) { ink.disc(x + ax * u, y + ay * u, r * u, q, u * .55f, d); };
    auto line = [&](float ax, float ay, float bx, float by, float t, vec4 q) { ink.line({x + ax * u, y + ay * u}, {x + bx * u, y + by * u}, t * u, q); };
    switch (g.shape) {
      case GS_BOX: {
        const float h = clampf(g.h.y / std::max(g.h.y, g.h.z), .35f, 1.f) * 8, b = clampf(g.h.z / std::max(g.h.y, g.h.z), .4f, 1.f) * 8;
        box(-b, -h, 2 * b, 2 * h, 1, c);
        if (unpacked(good) >= 0) {  // what is inside is on the box
          const char *n = g.name;
          flat_(-b * .8f, -h * .62f, b * 1.6f, h * 1.1f, w);
          if (n[0] == 'H') {
            ink.arc(x, y - .5f * u, 3.4f * u, 1.2f * u, -PI, 0, d);
            disc(-3.4f, .8f, 1.7f, Ink::C(0x15131a)), disc(3.4f, .8f, 1.7f, Ink::C(0x15131a));
          } else if (n[0] == 'C')
            flat_(-4, -2.6f, 8, 5.2f, d), disc(0, 0, 2, w);
          else if (n[0] == 'V')
            flat_(-4, -1.6f, 8, 3.6f, d);
          else
            for (int i = 0; i < 4; i++) flat_(-3.6f + (i & 1) * 3.8f, -2.9f + (i >> 1) * 3.f, 3.2f, 2.5f, Ink::C(g.shop == SH_TOYS ? i == 0 ? 0xd8302c : i == 1 ? 0x2a62b8 : i == 2 ? 0xf0b81e : 0x3a9a4a : 0x26303c));
        } else
          flat_(-b * .7f, -h * .35f, b * 1.4f, h * .6f, w);
        break;
      }
      case GS_CAN: box(-5, -7, 10, 14, 2, c); flat_(-4.4f, -2.5f, 8.8f, 5, w); break;
      case GS_BOTTLE: box(-1.6f, -9, 3.2f, 5, .6f, w); box(-4, -5, 8, 14, 2, c); flat_(-3.4f, 0, 6.8f, 4.5f, w); break;
      case GS_FRUIT:
        disc(0, 1, 7, c);
        if (g.shop == SH_BAKER) disc(0, 1, 2.4f, Ink::C(0x15131a));
        else line(0, -5, 2, -9, 1.4f, Ink::C(0x4a7a2c));
        break;
      case GS_LOAF:
        box(-9, -4.5f, 18, 10, 5, c);
        for (float a : {-4.f, 0.f, 4.f}) line(a - 1, -2.5f, a + 1, 2, 1.1f, w);
        break;
      case GS_FOLD: box(-8, -5, 16, 11, 1.4f, c); line(-7, -1, 7, -1, .8f, d); line(-7, 2.5f, 7, 2.5f, .8f, d); break;
      case GS_HANG:
        ink.poly({{x - 4 * u, y - 8 * u}, {x + 4 * u, y - 8 * u}, {x + 10 * u, y - 3 * u}, {x + 7 * u, y}, {x - 7 * u, y}, {x - 10 * u, y - 3 * u}}, c);
        if (g.h.y > .45f) ink.poly({{x - 4 * u, y - u}, {x + 4 * u, y - u}, {x + 8 * u, y + 9 * u}, {x - 8 * u, y + 9 * u}}, c);
        else ink.box(x - 5.5f * u, y - 2 * u, 11 * u, 11 * u, u, c);
        disc(0, -8, 1.8f, d);
        break;
      case GS_SHOE: box(-8, -5, 8, 10, 2, c); box(-8, 0, 17, 5.5f, 2.5f, c); flat_(-8, 5, 17, 1.8f, w); break;
      case GS_BOOK: box(-6.5f, -8.5f, 13, 17, .8f, c); flat_(-4, -5, 8, 3, w); line(-4.8f, -8, -4.8f, 8, .8f, d); break;
      case GS_PHONE: box(-4.5f, -8.5f, 9, 17, 1.6f, c); flat_(-3.3f, -6.4f, 6.6f, 11, Ink::C(0x7fb6e0)); break;
      case GS_LAPTOP: box(-7.5f, -7, 15, 10, 1, c); flat_(-6, -5.6f, 12, 7.4f, Ink::C(0x6fa4d8)); box(-9.5f, 3.5f, 19, 3, 1, c); break;
      case GS_BALL: disc(0, 0, 8.2f, c); disc(0, 0, 2.6f, Ink::C(g.shop == SH_SPORT ? 0x1d1f23 : g.col[(var + 1) & 3])); for (int i = 0; i < 5; i++) line(cosf(i * TAU / 5) * 3, sinf(i * TAU / 5) * 3, cosf(i * TAU / 5) * 7, sinf(i * TAU / 5) * 7, .9f, d); break;
      case GS_BEAR: disc(-4.5f, -6, 2.6f, c); disc(4.5f, -6, 2.6f, c); disc(0, 5, 5, c); disc(0, -2, 6, c); disc(-2.2f, -3, .8f, Ink::C(0x15131a)); disc(2.2f, -3, .8f, Ink::C(0x15131a)); disc(0, 0, 1, Ink::C(0x15131a)); break;
      case GS_FLOWER: for (float a : {-4.f, 0.f, 4.f}) line(a, -3, a * .3f, 9, 1.2f, Ink::C(0x4a7a2c)); disc(-5, -4, 3, c); disc(5, -4, 3, c); disc(0, -6, 3.4f, c); break;
      case GS_CAP: box(-7, -5, 12, 9, 4, c); box(1, 1.5f, 9, 3, 1.5f, c); break;
      case GS_HEADSET:
        ink.arc(x, y - .5f * u, 6.5f * u, 2.2f * u, -PI, 0, c);
        box(-9, 0, 5, 8, 2, c), box(4, 0, 5, 8, 2, c);
        break;
      case GS_CAMERA: box(-3, -7, 6, 4, 1, c); box(-9, -4.5f, 18, 11.5f, 2, c); disc(0, 1.4f, 4.4f, Ink::C(0xb8bcc0)); disc(0, 1.4f, 2.8f, Ink::C(0x2a3a78)); break;
      case GS_GAME: box(-6, -8, 12, 16, 1.5f, Ink::C(0x8a8c92)); flat_(-4.5f, -6, 9, 9, c); break;
      case GS_TOWER:
        for (int j = 0; j < 3; j++)
          for (int i = 0; i < 3 - j; i++) box(-7.5f + j * 2.5f + i * 5, 3.5f - j * 5, 5, 5, .6f, Ink::C((i + j) % 3 == 0 ? 0xd8302c : (i + j) % 3 == 1 ? 0x2a62b8 : 0xf0b81e));
        break;
      case GS_BOARD:
        box(-8, -8, 16, 16, 1, c);
        for (int i = 0; i < 8; i++) flat_(-7 + (i & 3) * 3.6f + (i >> 2 & 1) * 1.8f, -6 + (i >> 2) * 7.f, 1.8f, 3, w);
        disc(2, 1, 1.8f, Ink::C(0xe23a30));
        break;
      case GS_PACK: box(-2.5f, -9.5f, 5, 4, 1.5f, w); box(-7, -7.5f, 14, 16.5f, 4, c); box(-5, 1, 10, 6.5f, 1.5f, c); line(-5, -2, 5, -2, .9f, d); break;
    }
  }
  static void cell(int i, bool lit) {
    const vec2 a = at(i);
    ink.shade(a.x - 1, a.y + 1, CELL + 2, CELL + 2, 8, 4, Ink::C(0, .3f));
    ink.box(a.x, a.y, CELL, CELL, 7, Ink::C(Ink::NIGHT, lit ? .92f : .62f), {0, 0, 0, -1}, lit ? 2.4f : 1.2f, Ink::C(lit ? Ink::CAB : Ink::PAPER, lit ? 1.f : .45f));
    if (satchel.slot[i]) icon(satchel.good(i), satchel.var(i), a.x + CELL * .5f, a.y + CELL * .5f, 29);
    if (satchel.count(i) > 1) {
      Ink::Fx f;
      f.ol = 2.2f;
      ink.text(FN_CAPS, 14, a.x + CELL - 5, a.y + CELL - 10, Ink::C(0xffffff), fmt("%d", satchel.count(i)), 1, f);
    }
    if (satchel.slot[i])
      for (int w : satchel.worn)
        if (w == satchel.slot[i]) ink.disc(a.x + CELL - 7, a.y + 7, 4, Ink::C(0x7af08a), 1.2f, Ink::C(Ink::NIGHT));  // he has it on
  }
  static void draw() {
    Satchel &q = satchel;
    const int over = q.open ? under(q.cur) : -1, on = over < Satchel::ALL ? over : -1;
    photos.sheetOn = q.open;
    if (q.open) {
      const float x = at(0).x, y = TOP - 34, x0 = q.pack ? at(Satchel::POCKETS).x : x;
      if (q.pack) {
        ink.plate(x0 - 10, y, 3 * STEP + 16, 34 + 7 * STEP + 8, .85f, 10);
        ink.text(FN_CAPS, 14, x0 + 1.5f * STEP - 2, y + 18, Ink::C(Ink::CAB), "BACKPACK", 0);
      }
      std::string line[2] = {on >= 0 && q.slot[on] ? GOODS[q.good(on)].name + (q.count(on) > 1 ? fmt("  x%d", q.count(on)) : std::string()) : on >= 0 ? "Empty" : "", ""};
      if (on >= 0 && q.slot[on]) line[1] = std::string(q.pack ? on < Satchel::POCKETS ? "LMB into the backpack   " : "LMB into a pocket   " : "") + "RMB " + things.verb(on) + "   " + "X throw away";
      else line[1] = q.pack ? "B close" : "No backpack yet. Sports and clothes shops sell them.   B close";
      {
        const vec2 a = at(Satchel::ALL);
        ink.plate(a.x - 10, a.y - 34, WIDE + 20, 34 + Satchel::PHOTOS * STEP + 6, .85f, 10);
        ink.text(FN_CAPS, 14, a.x + WIDE * .5f, a.y - 16, Ink::C(Ink::CAB), "PHOTOS", 0);
        for (int k = 0; k < Satchel::PHOTOS; k++) {
          const vec2 c = at(Satchel::ALL + k);
          const bool lit = over == Satchel::ALL + k, some = photos.mine(k) >= 0;
          ink.box(c.x, c.y, WIDE, CELL, 3, Ink::C(some ? Ink::PAPER : Ink::NIGHT, some ? 1.f : .62f), {0, 0, 0, -1}, lit ? 2.4f : 1.2f, Ink::C(lit ? Ink::CAB : Ink::PAPER, lit ? 1.f : .45f));
          if (some) ink.local(10, c.x + WIDE * .5f, c.y + CELL * .5f, WIDE * .5f - 3, CELL * .5f - 3, 0, WIDE * .5f - 3, CELL * .5f - 3, 0, (float)k, 0, Ink::C(0xffffff), Ink::C(0xffffff), {});
        }
        if (over >= Satchel::ALL) {
          const bool some = photos.mine(over - Satchel::ALL) >= 0;
          line[0] = some ? "Photo" : "Empty";
          line[1] = some ? "LMB enlarge   X throw away" : "Take photos with a camera or a telephone";
        }
      }
      const float w = std::max(ink.width(FN_BODY, 20, line[0]), ink.width(FN_BODY, 15, line[1])) + 28, bx = ink.W - 28 - w, by = TOP + 7 * STEP + 12;
      ink.plate(bx, by, w, 54, .88f, 8);
      ink.text(FN_BODY, 20, bx + 14, by + 18, Ink::C(0xffffff), line[0]);
      ink.text(FN_BODY, 15, bx + 14, by + 39, Ink::C(Ink::PAPER), line[1]);
    }
    for (int i = 0; i < (q.open ? q.places() : int(Satchel::POCKETS)); i++) cell(i, q.open ? i == on : i == q.sel);
    if (!q.open && q.shownT > 0 && (hero.mode == PM_FOOT || hero.mode == PM_SWIM)) {  // what has been chosen and what it is for
      Ink::Dim d(ink, sat(q.shownT * 3));
      const vec2 a = at(q.sel);
      const bool some = q.slot[q.sel];
      const std::string n = some ? GOODS[q.good(q.sel)].name : "Empty", u = some ? std::string(Things::screenOf(q.good(q.sel)) ? "LMB open the screen   " : "") + "RMB " + things.verb(q.sel) : "";
      const float w = std::max(ink.width(FN_BODY, 19, n), ink.width(FN_BODY, 15, u)) + 24, h = some ? 46 : 28;
      ink.plate(a.x - 10 - w, a.y + CELL * .5f - h * .5f, w, h, .85f, 7);
      ink.text(FN_BODY, 19, a.x - 22, a.y + CELL * .5f - (some ? 9.f : 0.f), Ink::C(0xffffff), n, 1);
      if (some) ink.text(FN_BODY, 15, a.x - 22, a.y + CELL * .5f + 12, Ink::C(Ink::CAB), u, 1);
    }
    if (q.pack && !q.open && hero.mode == PM_FOOT) {  // a reminder that there is more
      const vec2 a = at(Satchel::POCKETS - 1);
      icon(q.packGood(), q.pack - 1, a.x + 11, a.y + CELL + 17, 21);
      ink.key(a.x + 24, a.y + CELL + 17, "B", 12);
    }
    if (q.open) {
      ink.poly({{q.cur.x, q.cur.y}, {q.cur.x + 13, q.cur.y + 12}, {q.cur.x, q.cur.y + 18}}, Ink::C(0x15131a));
      ink.poly({{q.cur.x + 1.5f, q.cur.y + 3}, {q.cur.x + 10, q.cur.y + 11}, {q.cur.x + 1.5f, q.cur.y + 15}}, Ink::C(0xffffff));
    }
  }
};
