// ============================================================================
//  FITNESS
//     What he does today shows tomorrow. Running makes him last longer, the
//     machines of a gym make him faster and stronger. A new day begins at
//     midnight, awake or asleep.
// ============================================================================
struct Fitness {
  float lasting = 0, strength = 0, speed = 0;  // 0 to 1, for good
  float ran = 0;                               // metres run today
  int lifts = 0, runs = 0;                     // sessions at the gym today
  float was = -1;                              // the hour, a tick ago
  static constexpr int MOST = 3;               // more than this in a day does nothing
  float breath() const { return 1 + 1.4f * lasting; }  // how much longer he can run
  float pace() const { return 1 + .22f * speed; }
  float force() const { return 1 + .9f * strength; }
  float grip() const { return 1 + .35f * strength; }
  // What the night makes of the day.
  std::string night() {
    const float a = lasting, b = strength, c = speed;
    lasting = sat(lasting + .10f * sat(ran / 1200));
    strength = sat(strength + .06f * std::min(lifts, MOST));
    speed = sat(speed + .06f * std::min(runs, MOST));
    ran = 0;
    lifts = runs = 0;
    std::string s;
    auto add = [&](const char *n, float d) {
      if (d > .004f) s += (s.empty() ? "" : "   ") + fmt("%s +%d%%", n, (int)roundf(d * 100));
    };
    add("Stamina", lasting - a);
    add("Strength", strength - b);
    add("Speed", speed - c);
    return s;
  }
  // True once, when a new day has begun.
  bool dawn(float hour) {
    const bool next = was >= 0 && hour < was - 12;
    was = hour;
    return next;
  }
};
static Fitness fitness;
