// ============================================================================
//  TELEPHONE, LAPTOP AND GAME CONSOLE
//     The left mouse button opens the screen of the one in his hand. Mouse or
//     arrows choose, left button or E presses, right button or Q goes back,
//     Esc or B puts it away. The games are played with the arrows.
// ============================================================================
struct Arcade {
  enum { SNAKE, ROAD, BRICKS, GAMES };
  static const char *name(int g) {
    static const char *n[] = {"RIVER SNAKE", "BRIDGE TRAFFIC", "BRICK WALL"};
    return n[g];
  }
  static constexpr int N = 16;
  int game = 0, score = 0, best[GAMES] = {}, lives = 3;
  bool over = false;
  float t = 0;
  Rng r{4711};
  std::vector<std::pair<int, int>> body;
  int dx = 1, dy = 0, nx = 1, ny = 0, ax = 0, ay = 0;
  struct Car {
    int lane, col;
    float y;
  };
  std::vector<Car> car;
  int lane = 2;
  float due = 0, pad = .5f, bx = .5f, by = .8f, vx = .3f, vy = -.5f;
  bool brick[5][8] = {};
  void apple() {
    do ax = r.i(N), ay = r.i(N);
    while (std::find(body.begin(), body.end(), std::make_pair(ax, ay)) != body.end());
  }
  void serve() { bx = pad, by = .86f, vx = r.chance(.5f) ? .32f : -.32f, vy = -.55f; }
  void start(int g) {
    game = g;
    score = 0;
    over = false;
    t = due = 0;
    lives = 3;
    body = {{6, 8}, {5, 8}, {4, 8}};
    dx = nx = 1, dy = ny = 0;
    car.clear();
    lane = 2;
    pad = .5f;
    for (auto &q : brick)
      for (bool &b : q) b = true;
    apple();
    serve();
  }
  void lose() {
    over = true;
    best[game] = std::max(best[game], score);
    snd.play(SX_THUD, .4f, 0, .8f);
  }
  void step(const Input &in, float dt) {
    if (over) {
      if (in.hit[K_FIRE] || in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_OK]) start(game);
      return;
    }
    if (game == SNAKE) {
      if (in.hit[K_LEFT] && !dx) nx = -1, ny = 0;
      if (in.hit[K_RIGHT] && !dx) nx = 1, ny = 0;
      if (in.hit[K_UP] && !dy) nx = 0, ny = -1;
      if (in.hit[K_DOWN] && !dy) nx = 0, ny = 1;
      const float pace = std::max(.07f, .16f - score * .003f);
      if ((t += dt) < pace) return;
      t = 0;
      dx = nx, dy = ny;
      const std::pair<int, int> h{body[0].first + dx, body[0].second + dy};
      const bool eat = h.first == ax && h.second == ay;
      if (!eat) body.pop_back();
      if (h.first < 0 || h.second < 0 || h.first >= N || h.second >= N || std::find(body.begin(), body.end(), h) != body.end()) return lose();
      body.insert(body.begin(), h);
      if (eat) {
        score++;
        if ((int)body.size() >= N * N - 1) return lose();
        apple();
        snd.play(SX_CATCH, .3f, 0, 1.6f);
      }
    } else if (game == ROAD) {
      if (in.hit[K_LEFT] && lane > 0) lane--;
      if (in.hit[K_RIGHT] && lane < 4) lane++;
      const float v = std::min(1.5f, .55f + score * .015f);
      if ((due -= dt) < 0) {
        due = .42f / v;
        car.push_back({r.i(5), r.i(4), -.1f});
      }
      for (size_t i = 0; i < car.size();) {
        car[i].y += v * dt;
        if (car[i].lane == lane && car[i].y > .76f && car[i].y < .98f) return lose();
        if (car[i].y > 1.1f)
          car.erase(car.begin() + i), score++;
        else
          i++;
      }
    } else {
      pad = clampf(pad + ((int)in.down[K_RIGHT] - (int)in.down[K_LEFT]) * .95f * dt, .11f, .89f);
      for (int k = 0; k < 4; k++) {
        const float h = dt / 4;
        bx += vx * h, by += vy * h;
        if (bx < .02f) bx = .02f, vx = fabsf(vx);
        if (bx > .98f) bx = .98f, vx = -fabsf(vx);
        if (by < .02f) by = .02f, vy = fabsf(vy);
        if (vy > 0 && by > .90f && by < .94f && fabsf(bx - pad) < .13f) {
          vy = -fabsf(vy);
          vx = (bx - pad) * 5.5f;
          snd.play(SX_CLICK, .25f, 0, 1.4f);
        }
        const int row = (int)floorf((by - .08f) / .055f), col = (int)(bx * 8);
        if (row >= 0 && row < 5 && col >= 0 && col < 8 && brick[row][col]) {
          brick[row][col] = false;
          vy = -vy * 1.01f;
          score++;
          snd.play(SX_CLICK, .3f, 0, 1.9f);
          bool any = false;
          for (auto &q : brick)
            for (bool b : q) any |= b;
          if (!any) {
            for (auto &q : brick)
              for (bool &b : q) b = true;
            serve();
          }
        }
        if (by > 1.02f) {
          if (--lives <= 0) return lose();
          serve();
          return;
        }
      }
    }
  }
  void draw(float x, float y, float z) const {  // in a square of side z
    ink.box(x, y, z, z, 0, Ink::C(game == ROAD ? 0x34363c : 0x10202a));
    if (game == SNAKE) {
      const float c = z / N;
      ink.disc(x + (ax + .5f) * c, y + (ay + .5f) * c, c * .42f, Ink::C(0xe8463a));
      for (size_t i = 0; i < body.size(); i++) ink.box(x + body[i].first * c + .5f, y + body[i].second * c + .5f, c - 1, c - 1, 2.5f, Ink::C(i ? 0x5bd07a : 0xb6f0a0));
    } else if (game == ROAD) {
      static const unsigned col[] = {0xe5361f, 0x3d7bff, 0xf7f0de, 0x9a4ab0};
      const float w = z / 5;
      for (int i = 1; i < 5; i++)
        for (int k = 0; k < 8; k++) ink.box(x + i * w - 1, y + k * z / 8 + 6, 2, z / 16, 0, Ink::C(0xffffff, .35f));
      auto one = [&](int l, float cy, unsigned c) {
        const float cx = x + (l + .5f) * w, a = std::max(y, y + cy * z - z * .055f), b = std::min(y + z, y + cy * z + z * .055f);
        if (b - a < 3) return;
        ink.box(cx - w * .27f, a, w * .54f, b - a, 4, Ink::C(c));
        if (b - a > z * .09f) ink.box(cx - w * .2f, a + z * .03f, w * .4f, z * .022f, 2, Ink::C(0x15202a));
      };
      for (auto &q : car) one(q.lane, q.y, col[q.col]);
      one(lane, .87f, Ink::CAB);
    } else {
      static const unsigned col[] = {0xe5361f, 0xf08a1e, 0xfbb51c, 0x5bd07a, 0x3d7bff};
      for (int j = 0; j < 5; j++)
        for (int i = 0; i < 8; i++)
          if (brick[j][i]) ink.box(x + i * z / 8 + 1, y + (.08f + j * .055f) * z + 1, z / 8 - 2, .055f * z - 2, 2, Ink::C(col[j]));
      ink.box(x + (pad - .11f) * z, y + .92f * z, .22f * z, .025f * z, 3, Ink::C(Ink::PAPER));
      ink.disc(x + bx * z, y + std::min(by, .98f) * z, .017f * z, Ink::C(0xffffff));
      for (int i = 0; i < lives; i++) ink.disc(x + 10 + i * 13, y + 10, 4, Ink::C(0xe5361f));
    }
    if (over) {
      ink.box(x, y + z * .32f, z, z * .36f, 0, Ink::C(Ink::NIGHT, .85f));
      ink.text(FN_CAPS, z * .085f, x + z * .5f, y + z * .43f, Ink::C(Ink::CAB), "GAME OVER", 0);
      ink.text(FN_BODY, z * .06f, x + z * .5f, y + z * .57f, Ink::C(0xffffff), "SPACE: play again", 0);
    }
  }
};
static Arcade arcade;

#include "bodyview.inc"
void Things::openBody(int slot) { BodyView::open(slot); }
struct GadgetView {
  enum App { HOME, CAMERA, PHOTOS, MUSIC, GAMES, SHOP, NEWS, MAP, TORCH, PLAYING };
  enum { BACK = 90, PREV = 100, NEXT, BIG, UP = 110, DOWN, GOODS_ = 200, SONG = 300, GAME = 400 };
  struct Btn {
    float x, y, w, h;
    int id;
  };
  struct Rect {
    float x, y, w, h;
  };
  static bool phone() { return satchel.screen == 1; }
  static Rect glass() {  // the part that shines
    const float w = satchel.screen == 1 ? 250.f : satchel.screen == 2 ? 700.f : 330.f, h = satchel.screen == 1 ? 470.f : satchel.screen == 2 ? 420.f : 370.f;
    return {ink.W * .5f - w * .5f, ink.H * .5f - h * .5f - (satchel.screen == 1 ? 0 : 30), w, h};
  }
  static std::vector<int> stock() {
    std::vector<int> o;
    for (int i = 0; i < GOOD_N; i++)
      if (forSale(i)) o.push_back(i);
    return o;
  }
  static int rows() { return phone() ? 7 : 6; }
  static int cols() { return phone() ? 1 : 2; }
  static std::vector<Btn> buttons() {
    const Rect g = glass();
    std::vector<Btn> b;
    const int app = satchel.app;
    if (app == HOME && satchel.screen != 3) {
      static const int A[] = {CAMERA, PHOTOS, MUSIC, GAMES, SHOP, NEWS, MAP, TORCH}, L[] = {PHOTOS, MUSIC, GAMES, SHOP, NEWS, MAP};
      const int n = phone() ? 8 : 6, per = phone() ? 2 : 3;
      const float w = phone() ? 96 : 150, h = phone() ? 84 : 130, sx = (g.w - per * w) / (per + 1);
      for (int i = 0; i < n; i++) b.push_back({g.x + sx + i % per * (w + sx), g.y + 52 + i / per * (h + (phone() ? 12 : 26)), w, h, phone() ? A[i] : L[i]});
      return b;
    }
    if (app != HOME && app != CAMERA) b.push_back({g.x + 8, g.y + 7, 62, 26, BACK});
    if ((app == HOME && satchel.screen == 3) || app == GAMES)
      for (int i = 0; i < Arcade::GAMES; i++) b.push_back({g.x + g.w * .5f - 112, g.y + 74 + i * 78, 224, 62, GAME + i});
    if (app == PHOTOS && !photos.files.empty()) {
      const float y = g.y + g.h - 52;
      b.push_back({g.x + g.w * .5f - 112, y, 66, 34, PREV});
      b.push_back({g.x + g.w * .5f - 38, y, 76, 34, BIG});
      b.push_back({g.x + g.w * .5f + 46, y, 66, 34, NEXT});
    }
    if (app == MUSIC) {
      const float w = std::min(300.f, g.w - 24);
      for (int i = 1; i < ST_N; i++) b.push_back({g.x + g.w * .5f - w * .5f, g.y + 46 + (i - 1) * 42, w, 38, SONG + i});
      b.push_back({g.x + g.w * .5f - w * .5f, g.y + 46 + (ST_N - 1) * 42, w, 34, SONG});
    }
    if (app == SHOP) {
      const auto s = stock();
      const int per = rows() * cols(), pages = ((int)s.size() + per - 1) / per;
      satchel.page = (satchel.page % pages + pages) % pages;
      const float w = (g.w - 12) / cols() - 8;
      for (int i = 0; i < per && satchel.page * per + i < (int)s.size(); i++)
        b.push_back({g.x + 10 + i / rows() * (w + 8), g.y + 46 + i % rows() * 53, w, 48, GOODS_ + s[satchel.page * per + i]});
      b.push_back({g.x + g.w * .5f - 76, g.y + g.h - 38, 70, 28, UP});
      b.push_back({g.x + g.w * .5f + 6, g.y + g.h - 38, 70, 28, DOWN});
    }
    return b;
  }
  static void enter(int app) {
    static int was = 0;
    if (app == CAMERA && satchel.app != CAMERA) was = mcam.mode, mcam.mode = 0;
    if (app != CAMERA && satchel.app == CAMERA) mcam.mode = was;
    satchel.app = app;
  }
  static void close() {
    enter(HOME);
    satchel.screen = 0;
    snd.play(SX_CLICK, .3f, 0, .8f);
  }
  static void back() {
    if (satchel.app == HOME) return close();
    enter(satchel.app == PLAYING && satchel.screen != 3 ? GAMES : HOME);
    snd.play(SX_CLICK, .25f, 0, 1.f);
  }
  static void press(int id) {
    snd.play(SX_CLICK, .3f, 0, 1.4f);
    if (id == BACK)
      back();
    else if (id == MAP) {
      close();
      satchel.map = true;
    } else if (id == TORCH) {
      things.torch = !things.torch;
      gDash.hint(things.torch ? "Torch on" : "Torch off", 2);
    } else if (id < BACK)
      enter(id);
    else if (id == PREV || id == NEXT) {
      const int n = (int)photos.files.size();
      if (n) photos.selected = (photos.selected + n + (id == NEXT ? 1 : -1)) % n;
    } else if (id == BIG) {
      close();
      if (!photos.files.empty()) missions.notebook = photos.page = true;
    } else if (id == UP || id == DOWN)
      satchel.page += id == UP ? -1 : 1;
    else if (id >= GAME) {
      arcade.start(id - GAME);
      enter(PLAYING);
    } else if (id >= SONG) {
      snd.pocket = id - SONG;
      snd.tune(snd.pocket);
    } else {
      const Good &g = GOODS[id - GOODS_];
      if (hero.cash < g.price)
        gDash.hint(fmt("%s costs $%d and you have $%ld", g.name, g.price, hero.cash), 3);
      else if (!satchel.add(id - GOODS_, arcade.r.i(4)))
        gDash.hint("No room for it. Throw something away first", 3);
      else {
        hero.cash -= g.price;
        snd.play(SX_CASH, .6f);
        gDash.hint(fmt("%s: delivered for $%d", g.name, g.price), 3);
      }
    }
  }
  static int under(const std::vector<Btn> &b, vec2 p) {
    for (size_t i = 0; i < b.size(); i++)
      if (p.x > b[i].x && p.x < b[i].x + b[i].w && p.y > b[i].y && p.y < b[i].y + b[i].h) return (int)i;
    return -1;
  }
  static void steer(Input &in, float dt) {
    Satchel &q = satchel;
    if (q.screen == 4) {
      BodyView::steer(in);
      return;
    }
    const bool shut = in.hit[K_PAUSE] || in.hit[K_MUSIC] || in.hit[K_ENTER], undo = in.hit[K_AIM] || in.hit[K_Q];
    if (shut)
      close();
    else if (undo)
      back();
    else if (q.app == CAMERA) {  // he looks through it: the mouse turns the head
      if (in.hit[K_ACT]) film.toggle(.8f);
      if (in.hit[K_FIRE]) {
        photos.snap = .8f;
        snd.play(SX_SHUTTER, .7f);
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    } else if (q.app == PLAYING)
      arcade.step(in, std::min(dt, .05f));
    else {
      const Rect g = glass();
      q.cur = {clampf(q.cur.x + in.mx * .8f, g.x, g.x + g.w), clampf(q.cur.y + in.my * .8f, g.y, g.y + g.h)};
      const auto b = buttons();
      const int go = in.hit[K_UP] ? 1 : in.hit[K_DOWN] ? 2 : in.hit[K_LEFT] ? 3 : in.hit[K_RIGHT] ? 4 : 0;
      if (go) {
        float best = 1e9f;
        int to = -1;
        for (size_t k = 0; k < b.size(); k++) {
          const vec2 d = vec2{b[k].x + b[k].w * .5f, b[k].y + b[k].h * .5f} - q.cur;
          const float along = go == 1 ? -d.y : go == 2 ? d.y : go == 3 ? -d.x : d.x, off = go < 3 ? fabsf(d.x) : fabsf(d.y);
          if (along > 5 && along + off * 3 < best) best = along + off * 3, to = (int)k;
        }
        if (to >= 0) q.cur = {b[to].x + b[to].w * .5f, b[to].y + b[to].h * .5f};
      }
      const int i = under(b, q.cur);
      if (i >= 0 && (in.hit[K_FIRE] || in.hit[K_ACT] || in.hit[K_OK])) press(b[i].id);
    }
    in.mx = in.my = 0;
    memset(in.hit, 0, sizeof in.hit);
  }
  static void draw() {
    Satchel &q = satchel;
    photos.big = false;
    if (film.on) {
      const float x = ink.W * .5f - 62, y = 14 + ink.H * .1f;
      ink.plate(x, y, 124, 32, .8f, 6);
      if (fmodf(film.secs, 1.f) < .6f) ink.disc(x + 18, y + 16, 7, Ink::C(0xff2d1c));
      ink.text(FN_TAPE, 18, x + 34, y + 16, Ink::C(0xffffff), fmt("REC %02d:%02d", (int)film.secs / 60, (int)film.secs % 60));
    }
    if (!q.screen) return;
    if (q.screen == 4) {
      BodyView::draw();
      return;
    }
    const vec4 dark = Ink::C(0x15171b), white = Ink::C(0xffffff), paper = Ink::C(Ink::PAPER);
    if (q.app == CAMERA) {  // the street itself is the picture
      const float h = ink.H * .8f, w = h * 16 / 9, x = ink.W * .5f - w * .5f, y = ink.H * .1f, e = 13;
      ink.box(x - e, y - e, w + 2 * e, e, 0, dark);
      ink.box(x - e, y + h, w + 2 * e, e, 0, dark);
      ink.box(x - e, y, e, h, 0, dark);
      ink.box(x + w, y, e, h, 0, dark);
      ink.disc(x + w - 38, ink.H * .5f, 25, Ink::C(0xffffff, .3f), 3, white);
      ink.disc(x + w - 38, ink.H * .5f, 17, white);
      ink.plate(ink.W * .5f - 220, y + h - 42, 440, 30, .7f, 6);
      ink.text(FN_BODY, 16, ink.W * .5f, y + h - 27, paper, film.on ? "LMB take a photo    E stop the film    RMB back" : "LMB take a photo    E make a film    RMB back", 0);
      return;
    }
    ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x080c16, .5f));
    const Rect g = glass();
    if (q.screen == 1)
      ink.box(g.x - 11, g.y - 24, g.w + 22, g.h + 48, 26, dark, {0, 0, 0, -1}, 2, Ink::C(0x6a6e76));
    else if (q.screen == 2) {
      ink.box(g.x - 14, g.y - 14, g.w + 28, g.h + 30, 12, dark, {0, 0, 0, -1}, 2, Ink::C(0x6a6e76));
      ink.poly({{g.x - 14, g.y + g.h + 16}, {g.x + g.w + 14, g.y + g.h + 16}, {g.x + g.w + 64, g.y + g.h + 74}, {g.x - 64, g.y + g.h + 74}}, Ink::C(0xa9adb2));
      for (int j = 0; j < 3; j++)
        for (int i = 0; i < 14; i++) ink.box(g.x - 4 - j * 12 + i * (g.w + 8 + j * 24) / 14 + 2, g.y + g.h + 21 + j * 13, (g.w + 8 + j * 24) / 14 - 4, 9, 2, Ink::C(0x33363c));
    } else {
      ink.box(g.x - 24, g.y - 22, g.w + 48, g.h + 132, 20, Ink::C(0x8a8c92), {0, 0, 0, -1}, 2, Ink::C(0x4a4c52));
      const float cx = g.x + 44, cy = g.y + g.h + 54;
      ink.box(cx - 36, cy - 11, 72, 22, 3, dark), ink.box(cx - 11, cy - 36, 22, 72, 3, dark);
      ink.disc(g.x + g.w - 26, cy - 10, 17, Ink::C(0xa82a3a)), ink.disc(g.x + g.w - 72, cy + 10, 17, Ink::C(0xa82a3a));
    }
    ink.box(g.x, g.y, g.w, g.h, 5, Ink::C(0x20364e), Ink::C(0x101824));
    ink.box(g.x, g.y, g.w, 38, 5, Ink::C(0x0b1018, .75f));
    static const char *title[] = {"", "", "PHOTOS", "MUSIC", "GAMES", "SHOP", "NEWS", "", "", ""};
    const std::string clock = fmt("%02d:%02d", (int)gEnv.hour % 24, (int)(gEnv.hour * 60) % 60);
    ink.text(FN_BODY, 15, g.x + g.w - 10, g.y + 20, paper, clock, 1);
    ink.text(FN_CAPS, 15, g.x + g.w * .5f, g.y + 20, Ink::C(Ink::CAB), q.app == PLAYING ? Arcade::name(arcade.game) : q.app == HOME ? q.screen == 3 ? "GAMES" : "" : title[q.app], 0);
    if (q.app == HOME && q.screen != 3) ink.text(FN_BODY, 15, g.x + 10, g.y + 20, paper, fmt("$%ld", hero.cash));
    const auto b = buttons();
    const int on = under(b, q.cur);
    if (q.app == PHOTOS) {
      const float w = std::min(g.w - 20, (g.h - 112) * 16 / 9), h = w * 9 / 16, cy = g.y + 40 + (g.h - 100) * .5f;
      if (photos.files.empty()) {
        ink.text(FN_BODY, 17, g.x + g.w * .5f, cy - 10, paper, "No photos yet", 0);
      } else {
        photos.big = true;
        ink.box(g.x + g.w * .5f - w * .5f - 3, cy - h * .5f - 3, w + 6, h + 6, 0, paper);
        ink.local(9, g.x + g.w * .5f, cy, w * .5f, h * .5f, 0, w * .5f, h * .5f, 0, 0, 0, white, white, {});
        ink.text(FN_BODY, 14, g.x + g.w * .5f, g.y + g.h - 64, paper, fmt("%d / %d", photos.selected + 1, (int)photos.files.size()), 0);
      }
    }
    if (q.app == NEWS) {
      const char *sky = gEnv.snow > .02f ? "Snow over Warsaw" : gEnv.rain > .9f ? "Storm over Warsaw" : gEnv.rain > .02f ? "Rain over Warsaw" : gEnv.fog > .4f ? "Fog over the river" : gEnv.cloud > .3f ? "Clouds over Warsaw" : "Dry in Warsaw";
      const std::string l[] = {std::string(sky), fmt("Thieves caught: %d", thieves.caught), fmt("Your money: $%ld", hero.cash), fmt("Health: %d%%", (int)(hero.hp * 100)), fmt("Photos in the album: %d", (int)photos.files.size()),
                               fmt("Stamina +%d%%  Strength +%d%%  Speed +%d%%", (int)roundf(fitness.lasting * 100), (int)roundf(fitness.strength * 100), (int)roundf(fitness.speed * 100)), fmt("Today: %.1f km run, %d trainings", fitness.ran / 1000, fitness.lifts + fitness.runs)};
      for (int i = 0; i < 7; i++) ink.text(FN_BODY, i ? 17 : 21, g.x + 18, g.y + 68 + i * 38, i ? paper : white, l[i]);
    }
    if (q.app == PLAYING) {
      const float z = std::min(g.w - 16, g.h - 72);
      arcade.draw(g.x + g.w * .5f - z * .5f, g.y + 42, z);
      ink.text(FN_BODY, 15, g.x + 12, g.y + g.h - 13, paper, fmt("Points %d", arcade.score));
      ink.text(FN_BODY, 15, g.x + g.w - 12, g.y + g.h - 13, paper, fmt("Best %d", std::max(arcade.best[arcade.game], arcade.score)), 1);
    }
    for (size_t i = 0; i < b.size(); i++) {
      const Btn &k = b[i];
      const bool lit = (int)i == on;
      const float cx = k.x + k.w * .5f, cy = k.y + k.h * .5f;
      ink.box(k.x, k.y, k.w, k.h, 8, Ink::C(lit ? 0x3a6ea0 : 0x26425e, .95f), {0, 0, 0, -1}, lit ? 2.f : 0.f, Ink::C(Ink::CAB));
      auto label = [&](const char *s, float z = 15) { ink.text(FN_BODY, z, cx, cy, white, s, 0); };
      if (k.id < BACK) {
        static const char *n[] = {"", "Camera", "Photos", "Music", "Games", "Shop", "News", "Map", "Torch"};
        static const int ic[] = {0, IC_TAPE, IC_PIN, IC_RADIO, IC_STAR, IC_CASH, IC_SUN, IC_MAP, IC_MOON};
        ink.icon(k.id == TORCH && things.torch ? IC_SUN : ic[k.id], cx, cy - 12, phone() ? 34 : 52, Ink::C(Ink::CAB));
        ink.text(FN_BODY, phone() ? 15 : 18, cx, k.y + k.h - 15, white, n[k.id], 0);
      } else if (k.id == BACK)
        label("Back");
      else if (k.id == PREV || k.id == UP)
        label("<", 20);
      else if (k.id == NEXT || k.id == DOWN)
        label(">", 20);
      else if (k.id == BIG)
        label("Enlarge");
      else if (k.id >= GAME)
        label(Arcade::name(k.id - GAME), 18);
      else if (k.id == SONG)
        label("Stop the music");
      else if (k.id > SONG) {
        const bool now = snd.pocket == k.id - SONG;
        ink.text(FN_BODY, 15, k.x + 12, cy - 8, now ? Ink::C(Ink::CAB) : white, ST_NAME[k.id - SONG]);
        ink.text(FN_BODY, 12, k.x + 12, cy + 9, paper, ST_STYLE[k.id - SONG]);
        if (now) ink.icon(IC_RADIO, k.x + k.w - 20, cy, 20, Ink::C(Ink::CAB));
      } else {
        const Good &o = GOODS[k.id - GOODS_];
        SatchelView::icon(k.id - GOODS_, 0, k.x + 24, cy, 28);
        ink.fit(FN_BODY, 15, k.x + 48, cy, white, o.name, k.w - 100);
        ink.text(FN_BODY, 16, k.x + k.w - 9, cy, Ink::C(hero.cash >= o.price ? 0x7af08a : 0xff7a66), fmt("$%d", o.price), 1);
      }
    }
    const char *help = q.app == PLAYING ? "ARROWS play    RMB back    ESC put it away" : "LMB choose    RMB back    ESC put it away";
    const float w = ink.width(FN_BODY, 15, help) + 28;
    ink.plate(ink.W * .5f - w * .5f, ink.H - 34, w, 27, .8f, 6);
    ink.text(FN_BODY, 15, ink.W * .5f, ink.H - 20, paper, help, 0);
    if (q.app != PLAYING) {
      ink.poly({{q.cur.x, q.cur.y}, {q.cur.x + 13, q.cur.y + 12}, {q.cur.x, q.cur.y + 18}}, Ink::C(0x15131a));
      ink.poly({{q.cur.x + 1.5f, q.cur.y + 3}, {q.cur.x + 10, q.cur.y + 11}, {q.cur.x + 1.5f, q.cur.y + 15}}, white);
    }
  }
};
