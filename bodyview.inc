// The figure of a man that shows how he is, and the choice of what to bandage. Seen from behind: his left is on the left.
struct BodyView {
  static vec4 colour(float h, float flash) {
    vec3 c = h > .55f ? lerp(rgb(0xf6c21c), rgb(0x58cf76), sat((h - .55f) / .40f)) : h > .2f ? lerp(rgb(0xe5361f), rgb(0xf6c21c), (h - .2f) / .35f) : lerp(rgb(0x5a1410), rgb(0xe5361f), h / .2f);
    if (flash > 0 && fmodf(flash, .16f) > .07f) c = {1, 1, 1};
    return {c.x, c.y, c.z, 1};
  }
  struct R {
    float x, y, w, h;
  };
  static R rect(int k, float cx, float y, float H) {  // H: from head to heel
    const float u = H / 100;
    switch (k) {
      case Limbs::HEAD: return {cx - 9 * u, y, 18 * u, 18 * u};
      case Limbs::TORSO: return {cx - 14 * u, y + 19.5f * u, 28 * u, 34 * u};
      case Limbs::ARM_L: return {cx - 25.5f * u, y + 20.5f * u, 10 * u, 36 * u};
      case Limbs::ARM_R: return {cx + 15.5f * u, y + 20.5f * u, 10 * u, 36 * u};
      case Limbs::LEG_L: return {cx - 13.5f * u, y + 55 * u, 12.6f * u, 45 * u};
      default: return {cx + .9f * u, y + 55 * u, 12.6f * u, 45 * u};
    }
  }
  static void figure(float cx, float y, float H, int lit = -1) {
    for (int k = 0; k < Limbs::N; k++) {
      const R r = rect(k, cx, y, H);
      const vec4 c = colour(body.left(k), body.flash[k]), edge = k == lit ? Ink::C(0xffffff) : Ink::C(Ink::NIGHT, .9f);
      const float o = k == lit ? H * .022f + 1 : H * .012f + .8f;
      if (k == Limbs::HEAD)
        ink.disc(r.x + r.w * .5f, r.y + r.h * .5f, r.w * .5f, c, o, edge);
      else
        ink.box(r.x, r.y, r.w, r.h, k == Limbs::TORSO ? H * .06f : r.w * .46f, c, {0, 0, 0, -1}, o, edge);
    }
  }
  static constexpr float BIG = 380;
  static void open(int slot) {
    satchel.screen = 4;
    satchel.mending = slot;
    satchel.open = false;
    int worst = 0;
    for (int k = 1; k < Limbs::N; k++)
      if (body.left(k) < body.left(worst)) worst = k;
    const R r = rect(worst, ink.W * .5f, 150, BIG);
    satchel.cur = {r.x + r.w * .5f, r.y + r.h * .5f};
    snd.play(SX_CLICK, .35f, 0, 1.2f);
  }
  static int under() {
    for (int k = 0; k < Limbs::N; k++) {
      const R r = rect(k, ink.W * .5f, 150, BIG);
      const vec2 p = satchel.cur;
      if (p.x > r.x - 3 && p.x < r.x + r.w + 3 && p.y > r.y - 3 && p.y < r.y + r.h + 3) return k;
    }
    return -1;
  }
  static void steer(Input &in) {
    Satchel &q = satchel;
    q.cur = {clampf(q.cur.x + in.mx * .8f, ink.W * .5f - 200, ink.W * .5f + 200), clampf(q.cur.y + in.my * .8f, 130, 550)};
    const int go = in.hit[K_UP] ? 1 : in.hit[K_DOWN] ? 2 : in.hit[K_LEFT] ? 3 : in.hit[K_RIGHT] ? 4 : 0;
    if (go) {
      float best = 1e9f;
      vec2 to = q.cur;
      for (int k = 0; k < Limbs::N; k++) {
        const R r = rect(k, ink.W * .5f, 150, BIG);
        const vec2 c{r.x + r.w * .5f, r.y + r.h * .5f}, d = c - q.cur;
        const float along = go == 1 ? -d.y : go == 2 ? d.y : go == 3 ? -d.x : d.x, off = go < 3 ? fabsf(d.x) : fabsf(d.y);
        if (along > 6 && along + off * 1.6f < best) best = along + off * 1.6f, to = c;
      }
      q.cur = to;
    }
    const int k = under(), i = q.mending;
    const bool can = i >= 0 && i < q.places() && q.slot[i] && Things::kind(q.good(i)) == Things::MEDICINE;
    if (!can || in.hit[K_PAUSE] || in.hit[K_MUSIC] || in.hit[K_AIM] || in.hit[K_Q] || in.hit[K_ENTER])
      q.screen = 0;
    else if (k >= 0 && (in.hit[K_FIRE] || in.hit[K_ACT] || in.hit[K_OK])) {
      const Good &g = GOODS[q.good(i)];
      if (body.miss[k] <= 0)
        gDash.hint(fmt("%s: nothing wrong there", Limbs::name(k)), 2);
      else {
        body.mend(k, !strcmp(g.name, "Bandage") ? 1.f : .4f);
        gDash.hint(fmt("%s: %s", g.name, Limbs::name(k)), 2);
        q.take(i);
        snd.play(SX_CATCH, .5f, 0, 1.1f);
        if (!q.slot[i] || hero.hp > .995f) q.screen = 0;
      }
    }
    in.mx = in.my = 0;
    memset(in.hit, 0, sizeof in.hit);
  }
  static void draw() {
    const Satchel &q = satchel;
    ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x080c16, .6f));
    const int on = under();
    const float cx = ink.W * .5f;
    ink.text(FN_CAPS, 26, cx, 104, Ink::C(Ink::CAB), "WHERE DOES IT HURT?", 0);
    figure(cx, 150, BIG, on);
    if (on >= 0) {
      const std::string s = fmt("%s  %d%%", Limbs::name(on), (int)roundf(body.left(on) * 100));
      const float w = ink.width(FN_BODY, 22, s) + 32;
      ink.plate(cx - w * .5f, 546, w, 38, .85f, 8);
      ink.text(FN_BODY, 22, cx, 565, Ink::C(0xffffff), s, 0);
    }
    const char *help = "LMB bandage it    RMB back";
    const float w = ink.width(FN_BODY, 16, help) + 28;
    ink.plate(cx - w * .5f, 596, w, 30, .8f, 6);
    ink.text(FN_BODY, 16, cx, 611, Ink::C(Ink::PAPER), help, 0);
    ink.poly({{q.cur.x, q.cur.y}, {q.cur.x + 13, q.cur.y + 12}, {q.cur.x, q.cur.y + 18}}, Ink::C(0x15131a));
    ink.poly({{q.cur.x + 1.5f, q.cur.y + 3}, {q.cur.x + 10, q.cur.y + 11}, {q.cur.x + 1.5f, q.cur.y + 15}}, Ink::C(0xffffff));
  }
};
