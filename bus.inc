// ============================================================================
//  BY BUS
//     The buses of the traffic take passengers. Wait at a stop, press E beside
//     any bus that stands, and E again to ask for the next stop.
// ============================================================================
struct BusRide {
  bool on = false, asked = false, told = false;
  int car = -1;
  uint32_t gen = 0;
  float yaw = 0, turned = 0, askT = 0, stopT = 0, hintT = 0;  // turned: by how much the bus has turned since the camera last looked
  static constexpr float FARE = 2;
  static Traffic::Agent *driver(int id) {
    for (auto &a : traffic.ag)
      if (a.on && a.car == id && a.kind == VK_BUS) return &a;
    return nullptr;
  }
  static bool standing(const Traffic::Agent &a) { return a.halt == Traffic::H_BUS && a.v < .25f && a.st == Traffic::T_DRIVE; }
  // The bus that stands beside p, on either side, or -1.
  static int beside(vec3 p) {
    for (auto &c : cars.v) {
      if (!c.on || c.kind != VK_BUS || c.wrecked || len(c.p - p) > 9) continue;
      const vec3 l = c.local(p);
      if (fabsf(l.x) > 6.4f || fabsf(l.z) < .9f || fabsf(l.z) > 3.8f || fabsf(l.y) > 1.9f) continue;
      const auto *a = driver(c.id);
      if (a && a->st == Traffic::T_DRIVE && a->v < .8f) return c.id;  // at a stop, at a red light or in a jam
    }
    return -1;
  }
  static bool atStop(vec3 p, float R) {
    if (!city.osm) return false;
    for (auto &k : city.osm->stops)
      if (len(vec2{k.p.x - p.x, k.p.y - p.z}) < R) return true;
    return false;
  }
  vec3 place(const Vehicle &c) const { return c.at({1.55f, .28f, 0}); }  // standing in the aisle
  static vec3 kerb(const Vehicle &c) {
    vec3 q = c.at({3.6f, .3f, 2.1f});
    q.y = W.ground(q.x, q.z, c.p.y + 1).y;
    return q;
  }
  void board(int id) {
    Vehicle &c = cars.v[id];
    on = true;
    asked = told = false;
    car = id;
    gen = c.gen;
    yaw = c.yaw();
    turned = askT = stopT = 0;
    snd.play(SX_DOOR, .5f, 0, .8f);
    if (hero.cash >= long(FARE)) {
      hero.cash -= long(FARE);
      gDash.hint("On the bus. A ticket is $2. [E] Ask for the next stop", 5);
    } else
      gDash.hint("The driver lets you ride for free. [E] Ask for the next stop", 5);
  }
  // Pulls up at the kerb when there has been no stop for a while.
  static void pullUp(Traffic::Agent &a) {
    const Lane &l = gMap.lane[a.plan[0]];
    const Road &q = gMap.road[l.road];
    const float at = a.s + a.v * a.v / 2.6f + 9;
    if (l.link || a.halt != Traffic::H_NONE || l.right >= 0 || at > l.len - 12 || q.kind == RK_BRIDGE) return;
    a.halt = Traffic::H_BUS;
    a.haltLane = a.plan[0];
    a.haltS = at;
    a.haltT = 8;
    a.haltLat = std::max(0.f, q.hw - q.fwd[l.idx] - 1.27f - .45f);
  }
};
static BusRide busRide;
