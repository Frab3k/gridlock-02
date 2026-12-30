// ============================================================================
//  THE BODY
//     hero.hp is what is left of him, 0 to 1. This keeps where the rest has
//     gone: every wound sits in one part of the body and stays there until it
//     is bandaged. Hurt legs make him slow, hurt arms make him climb badly.
// ============================================================================
struct Limbs {
  enum Part { HEAD, TORSO, ARM_L, ARM_R, LEG_L, LEG_R, N, LEGS };  // LEGS: both, for hurt()
  static constexpr float CAP[N] = {.30f, .45f, .22f, .22f, .30f, .30f};
  static const char *name(int k) {
    static const char *n[] = {"Head", "Chest", "Left arm", "Right arm", "Left leg", "Right leg"};
    return n[k];
  }
  float miss[N] = {}, flash[N] = {}, was = 1, numb = 0;  // numb: seconds for which the pills still work
  Rng r{5077};
  float left(int k) const { return 1 - sat(miss[k] / CAP[k]); }  // 1 whole .. 0
  float legs() const { return numb > 0 ? 1.f : .5f * (left(LEG_L) + left(LEG_R)) * .6f + .4f * std::min(left(LEG_L), left(LEG_R)); }
  float arms() const { return numb > 0 ? 1.f : .5f * (left(ARM_L) + left(ARM_R)); }
  float pace() const { return lerp(.45f, 1.f, legs()); }                      // of running and walking
  float walls() const { return climb() * gEnv.hold() * fitness.grip(); }  // the same on a wall, which may be wet
  float climb() const { return lerp(.40f, 1.f, .5f * (legs() + arms())); }  // of climbing
  void put(int k, float a) {
    flash[k] = .5f;
    const float in = std::min(a, std::max(0.f, CAP[k] - miss[k]));
    miss[k] += in;
    a -= in;
    for (int j = 0; j < N && a > 1e-5f; j++) {  // what a part cannot take goes to the others, the chest first
      const int q = j == 0 ? TORSO : j <= TORSO ? HEAD : j;
      const float more = std::min(a, std::max(0.f, CAP[q] - miss[q]));
      miss[q] += more;
      a -= more;
    }
  }
  void step(float dt) {
    numb = std::max(0.f, numb - dt);
    for (float &f : flash) f = std::max(0.f, f - dt);
    const float d = was - hero.hp;
    if (d > 1e-5f) {
      const int at = hero.hitAt;
      if (at == LEGS) {
        const float a = r.r(.35f, .65f);
        put(LEG_L, d * a);
        put(LEG_R, d * (1 - a));
      } else if (at >= 0 && at < N)
        put(at, d);
      else {
        const float x = r.f();
        put(x < .38f ? TORSO : x < .53f ? ARM_L : x < .68f ? ARM_R : x < .80f ? HEAD : x < .90f ? LEG_L : LEG_R, d);
      }
    } else if (d < -1e-5f) {  // healed as a whole: at a hospital, or a new day
      float all = 0;
      for (float m : miss) all += m;
      const float k = hero.hp > .995f || all < 1e-4f ? 0 : std::max(0.f, all + d) / all;
      for (float &m : miss) m *= k;
    }
    hero.hitAt = -1;
    was = hero.hp;
  }
  void mend(int k, float share) {  // share: of the whole part
    const float a = std::min(miss[k], CAP[k] * share);
    miss[k] -= a;
    if (miss[k] < .004f) miss[k] = 0;
    float all = 0;
    for (float m : miss) all += m;
    hero.hp = was = all < .004f ? 1.f : std::min(1.f, hero.hp + a);
  }
};
constexpr float Limbs::CAP[];
static Limbs body;
