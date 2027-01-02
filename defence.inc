// ============================================================================
//  Self-defence. L on foot, with empty hands or a bat: a shove for whoever attacks, and holding it keeps the fists up, so that blows from the front do no harm.
//  Neither is a crime, nor is hitting back at somebody who struck first. Somebody rings the police about him; they take him away and the player is paid damages.
// ============================================================================
struct Defence {
  int slot = -1, id = 0, stage = 0, blocked = 0;  // whom the police are after. stage 1: they are on their way, 2: his hands are up, 3: to the car
  float t = 0, shoveT = 0, rest = 0;
  static const long DAMAGES = 125;
  bool his() const { return slot >= 0 && life.npc[slot].on && life.npc[slot].id == id; }
  static int attacker(float R, bool front = true) {
    int b = -1;
    for (int i = 0; i < NPC_N; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.rag >= 0 || n.mode != Life::M_FIGHT || fabsf(n.p.y - hero.p.y) > 1.2f) continue;
      const float d = len(flat(n.p - hero.p));
      if (d < R && (!front || d < .5f || dot(flat(n.p - hero.p) / d, yawDir(hero.yaw)) > -.2f)) R = d, b = i;
    }
    return b;
  }
  void repel(int i, float k) {
    auto &n = life.npc[i];
    n.slide = norm(flat(n.p - hero.p) + vec3{.01f, 0, 0}) * k;
    n.stun = .8f;
    n.a = 9;
    n.cool = 1.4f;
    n.react = 1;
    if (++blocked < 3) return;
    blocked = 0;  // he has had enough
    life.resume(n);
    n.dread = .1f;
    n.from = hero.p;
    n.fuss = 7;
  }
  // Every tick after the crowd has moved.
  void step(Input &k, float dt, bool control) {
    shoveT = std::max(0.f, shoveT - dt);
    rest = std::max(0.f, rest - dt);
    const bool can = control && hero.mode == PM_FOOT && !hero.dead && !hero.busted && !player.onWall() && !player.gunOut() && player.ground && player.act == Player::A_MOVE;
    gGuard = can && k.down[K_SHOVE] ? std::min(1.f, gGuard + dt * 9) : std::max(0.f, gGuard - dt * 6);
    if (can && k.down[K_SHOVE]) {
      const int i = attacker(2.5f, false);
      if (i >= 0) {  // he turns to face him
        const vec3 d = flat(life.npc[i].p - hero.p);
        hero.yaw = lerpAng(hero.yaw, atan2f(d.z, d.x), 1 - expf(-14 * dt));
        if (k.hit[K_SHOVE] && shoveT <= 0 && len(d) < 1.7f) {
          shoveT = .7f;
          repel(i, 4.2f);
          snd.play(SX_THUD, .5f, 0, 1.2f);
        }
      }
    }
    for (auto &e : gEvents.last)
      if (e.type == EV_PUNCH && e.who == PED_HERO && e.by == DR_CIVIL) {
        const int i = attacker(1.9f, false);
        if (i < 0) continue;
        auto &n = life.npc[i];
        if (!n.mine) n.began = true;
        if (gGuard > .5f) {
          repel(i, 2.6f);
          snd.play(SX_THUD, .45f, 0, 1.5f);
        }
        if (n.began && !stage && rest <= 0) {
          slot = i;
          id = n.id;
          stage = 1;
          t = 0;
          gDash.hint("[L] Defend yourself. The police are on their way", 6);
        }
      }
    if (!stage) return;
    t += dt;
    if (!his() || hero.dead || hero.busted) {
      if (his() || stage == 3 || t > 50) stage = 0, rest = 20;
      else if (stage < 3) pay();
      if (stage == 3) stage = 0;
      return;
    }
    auto &n = life.npc[slot];
    int car = -1;
    float near_ = 1e9f;
    for (auto &q : police.u)
      if (q.on && q.law && cars.v[q.car].on) {
        if (q.task == Squad::ANSWER) q.to = n.p;
        if (const float d = len(cars.v[q.car].p - n.p); d < near_) near_ = d, car = q.car;
      }
    float cop = 1e9f;
    for (int i = 0; i < LAW_N; i++)
      if (police.a[i].on && !police.a[i].out && police.a[i].role != AR_THUG) cop = std::min(cop, len(police.a[i].p - n.p));
    if (stage == 1) {
      if (fmodf(t, 8.f) < dt && hero.heat <= 0) {
        life.calls.push_back({n.p, gTime});
        police.answerT = std::min(police.answerT, .5f);
      }
      if (n.rag < 0 && n.mode != Life::M_DOWN && (cop < 9 || (near_ < 16 && len(cars.v[car].v) < 5))) {
        stage = 2;
        t = 0;
        if (n.mode == Life::M_SIT) life.unseat(n);
        life.leave(n);
        gDash.talk("POLICJA", "Stać, policja! Ręce do góry!");
      } else if (t > 50)
        pay(), stage = 0;  // they get him later
      return;
    }
    if (stage == 2) {
      n.mode = Life::M_HANDS;
      n.t = 0;
      n.fuss = 9;
      n.goal = n.p;
      if (t > 3.2f) {
        pay();
        stage = 3;
        t = 0;
      }
      return;
    }
    const vec3 to = car >= 0 && near_ < 40 ? cars.v[car].at({-.6f, 0, cars.v[car].s().half.z + .5f}) : n.p + norm(flat(n.p - hero.p) + vec3{.01f, 0, 0}) * 8.f;
    n.mode = Life::M_GO;
    n.act = Life::AC_NONE;
    n.goal = to;
    n.dread = n.cool = 0;
    if (len(flat(to - n.p)) < 1.2f || (t > 5 && !life.seen(n.p)) || t > 14) {
      if (car >= 0 && near_ < 6) noiseAt(SX_DOOR, n.p, .6f);
      life.drop(slot);
      stage = 0;
      slot = -1;
      rest = 20;
    }
  }
  void pay() {
    places.pay(DAMAGES);
    gDash.say("NAPASTNIK ZATRZYMANY", "Odszkodowanie " + cashText(DAMAGES), 0x66eac5, 4);
    rest = 20;
  }
};
static Defence defence;
