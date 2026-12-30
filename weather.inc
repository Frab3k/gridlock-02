// ============================================================================
//  THE WEATHER
//     Clear, cloudy, rain, storm, fog and snow. Left to itself it changes every
//     few minutes; the option holds one of them. gEnv carries what it does.
// ============================================================================
struct Weather {
  enum Kind { FREE, CLEAR, RAIN, FOG, CLOUDY, STORM, SNOW, N };
  int now = -1;       // -1: nothing has been decided yet, and the world is left alone
  float nextT = 150;  // seconds
  float boltT = 6, rumbleT = -1;
  Rng r{(unsigned)time(nullptr)};
  void step(int asked, float dt) {
    if (!asked && (nextT -= dt) < 0) {
      static const float share[N] = {0, .34f, .18f, .08f, .20f, .08f, .12f};
      const int was = now;
      for (int k = 0; k < 4 && now == was; k++) {
        float x = r.f();
        now = CLEAR;
        for (int i = 1; i < N; i++)
          if ((x -= share[i]) < 0) {
            now = i;
            break;
          }
      }
      nextT = r.r(200, 420);
    }
    const int k = asked ? asked : now;
    if (asked) now = asked;
    if (k > 0) {
      auto to = [&](float &v, float w, float q) { v = v < w ? std::min(w, v + q * dt) : std::max(w, v - q * dt); };
      const bool wet = k == RAIN || k == STORM;
      to(gEnv.rain, k == STORM ? 1.f : k == RAIN ? .80f : 0, .15f);
      to(gEnv.wet, wet ? 1.f : k == SNOW ? .35f : 0, wet ? .08f : .02f);
      to(gEnv.fog, k == FOG ? .75f : k == SNOW ? .12f : 0, .10f);
      to(gEnv.cloud, k == CLOUDY ? .62f : k == STORM ? 1.f : k == SNOW ? .80f : 0, .10f);
      to(gEnv.snow, k == SNOW ? .85f : 0, .12f);
      to(gEnv.white, k == SNOW ? 1.f : 0, k == SNOW ? .035f : gEnv.rain > .3f ? .06f : .02f);
      if (k == STORM && gEnv.rain > .8f && (boltT -= dt) < 0) {
        boltT = r.r(7, 20);
        gEnv.flash = r.r(.6f, 1.f);
        rumbleT = r.r(.6f, 2.8f);
      }
    }
    if (rumbleT > 0 && (rumbleT -= dt) <= 0) snd.play(SX_THUNDER, .55f, 0, r.r(.85f, 1.1f));
    gEnv.flash = std::max(0.f, gEnv.flash - dt * 3.2f);
  }
};
static Weather weather;
